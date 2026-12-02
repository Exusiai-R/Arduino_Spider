#!/usr/bin/env python3
"""Verify and restore the bundled ESP32 voice firmware resources."""

import hashlib
import io
import json
from pathlib import Path, PurePosixPath
import sys
import zipfile


class AssetError(Exception):
    pass


def sha256(data):
    return hashlib.sha256(data).hexdigest()


def relative_path(value):
    if not isinstance(value, str) or not value or "\\" in value:
        raise AssetError("Invalid resource path: {!r}".format(value))
    path = PurePosixPath(value)
    if path.is_absolute() or any(part in ("", ".", "..") for part in value.split("/")):
        raise AssetError("Invalid resource path: {!r}".format(value))
    if ":" in value:
        raise AssetError("Invalid resource path: {!r}".format(value))
    return path


def stays_within(path, base):
    try:
        path.resolve().relative_to(base.resolve())
    except ValueError:
        return False
    return True


def restore(project_root):
    manifest_path = project_root / "assets" / "voice-resources.json"
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    archive_relative = relative_path(manifest["archive"])
    archive_path = project_root.joinpath(*archive_relative.parts)
    if not stays_within(archive_path, project_root):
        raise AssetError("Resource archive resolves outside the project directory")
    archive_bytes = archive_path.read_bytes()
    if sha256(archive_bytes) != manifest["archive_sha256"]:
        raise AssetError("Archive SHA256 mismatch: {}".format(archive_path))

    records = {}
    for record in manifest["files"]:
        path = relative_path(record["path"])
        name = path.as_posix()
        if name in records:
            raise AssetError("Duplicate manifest path: {}".format(name))
        if not isinstance(record["size"], int) or record["size"] < 0:
            raise AssetError("Invalid resource size: {}".format(name))
        records[name] = record

    # Read and verify every member before creating any output directories/files.
    verified = {}
    with zipfile.ZipFile(io.BytesIO(archive_bytes)) as archive:
        members = archive.infolist()
        names = [member.filename for member in members]
        if len(names) != len(set(names)):
            raise AssetError("Duplicate archive member")
        if set(names) != set(records):
            raise AssetError("Archive members do not match the resource manifest")
        for member in members:
            name = relative_path(member.filename).as_posix()
            if member.is_dir():
                raise AssetError("Unexpected directory member: {}".format(name))
            data = archive.read(member)
            record = records[name]
            if len(data) != record["size"] or sha256(data) != record["sha256"]:
                raise AssetError("Resource checksum or size mismatch: {}".format(name))
            verified[name] = data

    voice_root = project_root / "firmware" / "voice"
    if not stays_within(voice_root, project_root):
        raise AssetError("Voice firmware directory resolves outside the project")
    pending = []
    skipped = 0
    conflicts = []
    for name in sorted(verified):
        destination = voice_root.joinpath(*PurePosixPath(name).parts)
        if not stays_within(destination, voice_root):
            raise AssetError("Resource destination escapes voice directory: {}".format(name))
        if destination.is_symlink():
            conflicts.append(name + " (symbolic link)")
        elif destination.exists():
            if destination.is_file() and sha256(destination.read_bytes()) == records[name]["sha256"]:
                skipped += 1
            else:
                conflicts.append(name)
        else:
            parent = destination.parent
            while parent != voice_root.parent:
                if parent.exists() and not parent.is_dir():
                    conflicts.append(name + " (parent is not a directory)")
                    break
                parent = parent.parent
            else:
                pending.append((destination, verified[name]))

    if conflicts:
        raise AssetError(
            "Refusing to overwrite existing assets; no files were restored:\n  "
            + "\n  ".join(conflicts)
        )

    restored = 0
    for destination, data in pending:
        destination.parent.mkdir(parents=True, exist_ok=True)
        try:
            with destination.open("xb") as output:
                output.write(data)
        except FileExistsError:
            raise AssetError("Asset appeared during restore; refusing to overwrite: {}".format(destination))
        restored += 1
    print("Verified {} resources: restored {}, skipped {} unchanged files.".format(
        len(records), restored, skipped
    ))
    return restored, skipped


def main():
    project_root = Path(__file__).resolve().parent.parent
    try:
        restore(project_root)
    except (AssetError, OSError, ValueError, KeyError, TypeError, zipfile.BadZipFile) as error:
        print("Voice asset preparation failed: {}".format(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
