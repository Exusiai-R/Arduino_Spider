# Third-party notices

The root `LICENSE` retains the repository's Apache License 2.0 text. Third-party components keep their own copyright notices and license terms.

| Component | Location | Source and notice |
| --- | --- | --- |
| Hiwonder robot support | `firmware/motion/lib/Hiwonder/` | Hiwonder MiniHexa support code; original file headers are retained |
| Kinematics library | `firmware/motion/lib/kinematics/` | Bundled ESP32 static library; its package metadata names `mobius` |
| SensorLib 0.2.1 | `firmware/motion/lib/SensorLib/` | [lewisxhe/SensorsLib](https://github.com/lewisxhe/SensorsLib); MIT, Lewis He; see the included `LICENSE` and source headers |
| Xbox controller support | `firmware/motion/lib/Xbox/` | [Controller](https://github.com/asukiaaa/arduino-XboxSeriesXControllerESP32), [HID report builder](https://github.com/asukiaaa/arduino-XboxSeriesXHIDReportBuilder), [notification parser](https://github.com/asukiaaa/arduino-XboxControllerNotificationParser); MIT, Asuki Kono; see the included `LICENSE` |
| Madgwick AHRS | `firmware/motion/lib/Hiwonder/MadgwickAHRS.*` | S. O. H. Madgwick / x-io; GNU General Public License notice in the original source headers |
| Xiaozhi ESP32 2.1.0 | `firmware/voice/` | [78/xiaozhi-esp32](https://github.com/78/xiaozhi-esp32); MIT; see `firmware/voice/LICENSE` and the retained upstream documentation |
| Xiaozhi fonts 1.5.5 | `firmware/voice/components/78__xiaozhi-fonts/` | [78/xiaozhi-fonts](https://github.com/78/xiaozhi-fonts); component metadata declares MIT; source and asset notices are retained |
| MaixPy gesture classifier | `vision/LinearSVC.py` | [MaixPy gesture example](https://github.com/sipeed/MaixPy/tree/main/projects/app_hand_gesture_classifier), Taorye@Sipeed; Apache-2.0; see `vision/LICENSE.Sipeed-MaixPy` and `vision/NOTICE` |

PlatformIO resolves NimBLE-Arduino and FastLED from the declarations in `firmware/motion/platformio.ini`. ESP-IDF Component Manager resolves the dependencies declared by the voice firmware. Their distributions include their respective licenses.

