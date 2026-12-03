# Arduino Spider

[English](README.en.md)

## 概述

Arduino Spider 是一套支持 Xbox 遥控、语音交互和摄像头感知的六足机器人。ESP32 负责六足运动、机械臂、夹爪和灯光；MaixPy 开发板运行视觉程序，并转发运行小智的 ESP32-S3 发来的指令。

![《设计与自然》课程成果展示上的六足机器人](docs/media/course-exhibition.webp)

《设计与自然》课程成果展示，任课老师摄。

## 灯光测试

| 拆下外壳，测试 LED 灯带 | 装壳后的灯光效果 |
| --- | --- |
| <img src="docs/media/led-bench.webp" alt="LED strip" height="220"> | <img src="docs/media/illuminated-shell.webp" alt="Illuminated hexapod" height="220"> |

## 架构

![系统架构](docs/architecture.zh-CN.svg)

<details>
<summary>Mermaid 源码</summary>

```text
flowchart TD
    X["Xbox 手柄"] -->|Bluetooth| M["运动控制 ESP32"]
    V["语音 ESP32-S3"] <-->|UART| C["MaixPy 视觉"]
    C -->|UART| M
```

</details>

两路 UART 均使用 115200 波特率。视觉端向语音助手返回识别标签，并向运动端转发动作指令。消息格式见 [通信协议](docs/protocol.md)。

## 目录

| 路径 | 内容 |
| --- | --- |
| `firmware/motion/` | PlatformIO 工程、Arduino 固件及运动控制库 |
| `firmware/voice/` | 小智 ESP-IDF 工程、机器人工具及字体资源 |
| `vision/` | MaixPy 应用、手势分类器及训练数据 |
| `assets/` | 语音端资源包 |
| `scripts/` | 资源准备脚本 |
| `docs/` | 硬件接线与 UART 协议 |

## 硬件

| 组件 | 用途 |
| --- | --- |
| ESP32 六足机器人控制板 | 控制腿部舵机、机械臂和夹爪 |
| Xbox 蓝牙手柄 | 控制行走、机身姿态和机械臂 |
| 带摄像头、显示屏及触摸输入的 MaixPy 开发板 | 视觉识别和 UART 转发 |
| 带麦克风、扬声器和 LCD 的 ESP32-S3 | 小智语音交互 |
| 17 颗 WS2812B LED | 机身灯光 |

语音端配置选用 `bread-compact-wifi-lcd` 板型与 240×240 ST7789 七针屏。接线和引脚分配见 [hardware.md](docs/hardware.md)。

## 功能

- 手柄控制行走、转向、机身倾斜、机械臂位置和夹爪开合。
- 通过语音工具调用打招呼、唤醒、撒娇、攻击、防御和敬礼动作。
- 物体检测、已录入人脸识别和手势分类。
- 通过视觉查询工具向语音助手返回物体、人脸和手势标签。
- 根据手柄操作、聆听状态和部分情绪切换灯光。

## 部署

部署各端前，先回到仓库根目录。

### 运动固件

安装 PlatformIO，然后创建本地配置：

```sh
cd firmware/motion
cp include/spider_config.example.h include/spider_config.h
```

将 `SPIDER_XBOX_MAC` 设为手柄的蓝牙地址，再编译并烧录到运动控制 ESP32：

```sh
pio run -e esp32dev
pio run -e esp32dev -t upload
pio device monitor
```

使用预录动作前，将机器人的 `ActionGroup*.rob` 文件复制到其 SPIFFS 文件系统。

### 语音固件

在 ESP-IDF 5.5.0 环境中执行。准备脚本会将 `assets/voice-resources.zip` 中的提示音、字体和图像还原到语音工程：

```sh
cd firmware/voice
python ../../scripts/prepare_voice_assets.py
idf.py menuconfig
idf.py build
idf.py -p PORT flash monitor
```

将 `PORT` 替换为语音开发板的串口。工程配置的目标芯片为 ESP32-S3。在 `Xiaozhi Assistant > Default OTA URL` 中设置服务地址，然后按设备提示完成 Wi-Fi 配网和服务激活。

### 视觉应用

```sh
cd vision
cp config.example.py config.py
```

按照人脸数据库中的顺序设置 `FACE_LABELS`。将 Python 文件和两个 `.npz` 文件放在 MaixPy 开发板的同一应用目录中，并部署以下模型及其配套资源：

```text
/root/models/yolov8n_face.mud
/root/models/insghtface_webface_r50.mud
/root/models/hand_landmarks.mud
/root/models/yolo11n.mud
```

使用已录入人脸识别时，将自己的数据库放在 `/root/faces.bin`。随后在开发板上的应用目录中运行：

```sh
cp clf_dump.npz /root/clf_dump.npz
python3 main.py
```

## 操作

启动视觉程序，将语音助手连接到配置的服务，并按配置的地址连接 Xbox 手柄。

| 手柄输入 | 动作 |
| --- | --- |
| 左摇杆 | 行走 |
| 右摇杆 | 调整机身倾斜 |
| LB / RB | 转向 |
| 方向键 | 移动机械臂 |
| A / B | 夹爪闭合 / 张开 |
| 按下左 / 右摇杆 | 唤醒动作 / 打招呼 |

向语音助手提出动作请求，或询问它看到了什么。对应的 MCP 工具为 `robot.express_body_language` 和 `robot.look_around`。

## 致谢与许可

运动端使用 Hiwonder 库及 asukiaaa 的 Xbox 手柄库。语音固件基于 [xiaozhi-esp32](https://github.com/78/xiaozhi-esp32)，视觉程序运行于 MaixPy。

手势分类使用了 MaixPy [手势分类示例](https://github.com/sipeed/MaixPy/tree/main/projects/app_hand_gesture_classifier)中的 `LinearSVC.py`。

仓库的许可证文本见 [LICENSE](LICENSE)。随附依赖遵循各自的许可证，详见 [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)。
