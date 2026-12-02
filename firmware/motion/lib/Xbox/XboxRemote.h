#ifndef XBOX_REMOTE_H
#define XBOX_REMOTE_H

#include <Arduino.h>
#include <XboxSeriesXControllerESP32_asukiaaa.hpp>

// === 定义标准化的控制器状态结构体 ===
struct XboxState {
    // 摇杆：范围 -1.0 到 1.0
    float joyLHori; // 左摇杆水平
    float joyLVert; // 左摇杆垂直
    float joyRHori; // 右摇杆水平
    float joyRVert; // 右摇杆垂直

    // 扳机：范围 0.0 到 1.0
    float trigLT;   // 左扳机
    float trigRT;   // 右扳机

    // 功能键：按下为 true
    bool btnA, btnB, btnX, btnY;
    bool btnLB, btnRB;
    bool btnStart, btnSelect, btnXbox, btnShare;
    bool btnLS, btnRS; // 摇杆按下去的按键

    // 十字键 (D-Pad)：按下为 true
    bool dpadUp, dpadDown, dpadLeft, dpadRight;
};

class XboxRemote {
public:
    XboxRemote(String macAddress);
    void begin();
    void loop();
    bool isConnected();
    bool isAnyActivity();

    // === 新增：获取所有按键的标准状态 ===
    XboxState getState(); 
    String getDebugString();
    // 在 class XboxRemote 的 public: 里添加

    // === 新增：震动控制 API ===
    /**
     * @brief 通用震动控制
     * @param leftPower  左马达力度 (0-100)，通常是大震动
     * @param rightPower 右马达力度 (0-100)，通常是细碎震动
     * @param duration_ms 持续时间(毫秒)，最大约 2500ms
     */
    void vibrate(uint8_t leftPower, uint8_t rightPower, uint16_t duration_ms = 200);

    /**
     * @brief 短促震动反馈 (适合模拟开枪、点击)
     * @param intensity 力度 (0-100)
     */
    void pulse(uint8_t intensity = 50);
    
    /**
     * @brief 扳机力反馈 (按下扳机越深，震动越大)
     */
    void feedbackTriggers();

    /**
     * @brief 停止所有震动
     */
    void stopVibration();
    // 获取原始控制器对象（备用）
    XboxSeriesXControllerESP32_asukiaaa::Core* getController();

private:
    XboxSeriesXControllerESP32_asukiaaa::Core _xboxController;
    String _macAddress;
    
    // 内部参数配置
    const uint16_t JOY_CENTER = 32767;
    const uint16_t JOY_DEADZONE = 3000; // 死区，防止漂移
    const uint16_t TRIG_MAX = 1023;

    // 内部辅助函数
    float mapJoystick(uint16_t val);
    float mapTrigger(uint16_t val);
};

#endif