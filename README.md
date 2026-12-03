# Arduino Spider

[简体中文](README.zh-CN.md)

## Overview

Arduino Spider is a hexapod robot with Xbox control, voice interaction and camera perception. An ESP32 controls the legs, arm, gripper and lighting. A MaixPy board runs vision and relays commands from an ESP32-S3 running Xiaozhi.

![Assembled hexapod at the Design and Nature course exhibition](docs/media/course-exhibition.webp)

Photographed by the course instructor at the *Design and Nature* exhibition.

## Lighting test

| LED strip with the shell removed | Lighting through the assembled shell |
| --- | --- |
| <img src="docs/media/led-bench.webp" alt="LED strip" height="220"> | <img src="docs/media/illuminated-shell.webp" alt="Illuminated hexapod" height="220"> |

## Architecture

![System architecture](docs/architecture.svg)

<details>
<summary>Mermaid source</summary>

```text
flowchart TD
    X["Xbox controller"] -->|Bluetooth| M["Motion ESP32"]
    V["Voice ESP32-S3"] <-->|UART| C["MaixPy vision"]
    C -->|UART| M
```

</details>

Both UART links use 115200 baud. The vision board returns detected labels to the voice assistant and forwards motion commands. See [the protocol reference](docs/protocol.md) for message formats.

## Repository layout

| Path | Contents |
| --- | --- |
| `firmware/motion/` | PlatformIO project, Arduino firmware and motion libraries |
| `firmware/voice/` | Xiaozhi ESP-IDF project, robot tools and fonts |
| `vision/` | MaixPy application, gesture classifier and training data |
| `assets/` | Voice resource archive |
| `scripts/` | Resource preparation scripts |
| `docs/` | Hardware connections and UART protocol |

## Hardware

| Component | Role |
| --- | --- |
| ESP32 hexapod controller | Leg servos, arm and gripper |
| Xbox Bluetooth controller | Walking, body attitude and arm control |
| MaixPy board with camera, display and touch input | Vision and UART relay |
| ESP32-S3 with microphone, speaker and LCD | Xiaozhi voice interface |
| 17 WS2812B LEDs | Robot lighting |

The voice configuration selects `bread-compact-wifi-lcd` with a 240×240 ST7789 7-pin display. Wiring and pin assignments are in [hardware.md](docs/hardware.md).

## Features

- Controller input for walking, turning, body tilt, arm positioning and gripping.
- Voice tools for a wake-up routine and actions such as greeting, acting cute, attack, defence and salute.
- Object detection, recognition of saved faces and hand gesture classification.
- A visual query tool that returns object, face and gesture labels to the assistant.
- Lighting for controller activity, listening and selected emotions.

## Setup

Start each component's setup from the repository root.

### Motion firmware

Install PlatformIO, then create the local configuration:

```sh
cd firmware/motion
cp include/spider_config.example.h include/spider_config.h
```

Set `SPIDER_XBOX_MAC` to the controller's Bluetooth address. Build and upload to the motion ESP32:

```sh
pio run -e esp32dev
pio run -e esp32dev -t upload
pio device monitor
```

Copy the robot's `ActionGroup*.rob` files to its SPIFFS filesystem before using recorded actions.

### Voice firmware

Use an ESP-IDF 5.5.0 shell. The preparation script restores sound prompts, fonts and images from `assets/voice-resources.zip` into the voice project:

```sh
cd firmware/voice
python ../../scripts/prepare_voice_assets.py
idf.py menuconfig
idf.py build
idf.py -p PORT flash monitor
```

Replace `PORT` with the voice board's serial port. The saved configuration targets ESP32-S3. Set the service endpoint under `Xiaozhi Assistant > Default OTA URL`, then complete Wi-Fi and service activation on the device.

### Vision application

```sh
cd vision
cp config.example.py config.py
```

Set `FACE_LABELS` in the order used by your saved face database. Copy the Python files and both `.npz` files together to the MaixPy board. Install these model files with their companion assets:

```text
/root/models/yolov8n_face.mud
/root/models/insghtface_webface_r50.mud
/root/models/hand_landmarks.mud
/root/models/yolo11n.mud
```

For known-face recognition, place your database at `/root/faces.bin`. On the board, run from the deployed application directory:

```sh
cp clf_dump.npz /root/clf_dump.npz
python3 main.py
```

## Operation

Start vision and connect the voice assistant to its service. Pair the Xbox controller using the configured address.

| Xbox input | Action |
| --- | --- |
| Left stick | Walk |
| Right stick | Tilt the body |
| LB / RB | Turn |
| D-pad | Move the arm |
| A / B | Close / open the gripper |
| Left / right stick press | Wake-up routine / greet |

Ask the assistant to perform a body action or describe what it sees. Its MCP tools are `robot.express_body_language` and `robot.look_around`.

## Credits and license

Motion control uses Hiwonder libraries and the Xbox controller library by asukiaaa. Voice firmware is based on [xiaozhi-esp32](https://github.com/78/xiaozhi-esp32); vision runs on MaixPy.

Gesture classification uses `LinearSVC.py` from the MaixPy [hand gesture classifier example](https://github.com/sipeed/MaixPy/tree/main/projects/app_hand_gesture_classifier).

The repository's license text is in [LICENSE](LICENSE). Bundled dependencies retain their own licenses; see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
