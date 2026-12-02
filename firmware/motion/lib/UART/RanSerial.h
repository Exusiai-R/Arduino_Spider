
#ifndef RAN_SERIAL_H
#define RAN_SERIAL_H

#include <Arduino.h>

class RanSerial {
public:
    /**
     * @brief 构造函数
     * @param rxPin ESP32的接收引脚
     * @param txPin ESP32的发送引脚
     * @param uartNum 使用哪个硬件串口 (0, 1, 2)
     */
    RanSerial(int rxPin, int txPin, int uartNum = 2);//RX:18,TX:19

    // 初始化串口
    void begin(unsigned long baudRate = 115200);

    /**
     * @brief 尝试读取最新指令 (贪婪模式，只留最后一条)
     * @return 如果接收到了有效的新指令，返回 true
     */
    bool tryRead();

    // 获取读取到的命令字符串
    String getCommand();

    // (可选) 获取命令并尝试转换为整数
    int getCommandInt();

private:
    HardwareSerial* _serial; 
    int _rxPin;
    int _txPin;
    String _latestCommand;
};

#endif