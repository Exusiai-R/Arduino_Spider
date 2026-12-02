
#include "RanSerial.h"

// 构造函数
RanSerial::RanSerial(int rxPin, int txPin, int uartNum) 
    : _rxPin(rxPin), _txPin(txPin) {
    _serial = new HardwareSerial(uartNum);
    _latestCommand = "";
}

void RanSerial::begin(unsigned long baudRate) {
    _serial->begin(baudRate, SERIAL_8N1, _rxPin, _txPin);
    
    // 设置极短的超时，防止阻塞主程序
    _serial->setTimeout(20); 
}

bool RanSerial::tryRead() {
    if (!_serial->available()) {
        return false;
    }

    String tempLast = "";
    bool receivedNew = false;

    // --- 贪婪读取循环 ---
    // 只要缓冲区还有数据，就一直读，直到读空，只保留最后一条
    while (_serial->available()) {
        String line = _serial->readStringUntil('\n');
        line.trim(); 
        
        if (line.length() > 0) {
            tempLast = line; 
            receivedNew = true;
        }
    }

    if (receivedNew) {
        _latestCommand = tempLast;
        return true; 
    }

    return false;
}

String RanSerial::getCommand() {
    return _latestCommand;
}

int RanSerial::getCommandInt() {
    return _latestCommand.toInt();
}