# Hardware connections

The motion firmware targets an ESP32 using the Arduino framework. The voice firmware targets an ESP32-S3 with the `bread-compact-wifi-lcd` board configuration. Vision runs on a MaixPy camera board.

## Controller links

| Signal | Source | Destination |
| --- | --- | --- |
| Voice commands | Voice ESP32-S3 GPIO18, UART1 TX | Vision A18, UART1 RX |
| Vision results | Vision A19, UART1 TX | Voice ESP32-S3 GPIO17, UART1 RX |
| Motion commands | Vision A16, UART0 TX | Motion ESP32 GPIO18, UART2 RX |
| Motion UART TX | Motion ESP32 GPIO19, UART2 TX | Vision A17, UART0 RX |

These links use 115200 baud, 8 data bits, no parity and 1 stop bit. Connect a common ground and match the boards' logic levels.

## Motion board

| Peripheral | Configuration |
| --- | --- |
| Servo controller UART | GPIO17 TX, GPIO16 RX; 230400 baud |
| Leg servos | IDs 1 through 18; three joints per leg |
| Arm joints | IDs 19 and 20 |
| Gripper | ID 21 |
| WS2812B strip | GPIO14, 17 LEDs, GRB order |
| QMI8658 IMU | I2C SDA GPIO22, SCL GPIO23 |
| Xbox controller | Bluetooth address in `include/spider_config.h` |

The ESP32 sends servo positions and movement durations to the servo controller. Recorded actions use `/ActionGroup<ID>.rob` in the motion board's SPIFFS filesystem. Keep the action files matched to the robot's servo layout.

## Voice board

| Peripheral | Pins or setting |
| --- | --- |
| I2S microphone | WS 4, SCK 5, DIN 6; 16 kHz input |
| I2S speaker | DOUT 7, BCLK 15, LRCK 16; 24 kHz output |
| ST7789 LCD | 240 × 240, 7-pin configuration, SPI mode 3 |
| LCD SPI | MOSI 47, CLK 21, DC 40, RST 45, CS 41 |
| LCD backlight | GPIO42 |
| Status LED | GPIO48 |
| BOOT button | GPIO0 |

Use `idf.py menuconfig` to select the voice service endpoint and hardware settings before flashing. Press BOOT during startup to enter network configuration; during normal operation it toggles the chat state.

