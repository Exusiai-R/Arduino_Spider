#ifndef ROBOT_LIGHT_H
#define ROBOT_LIGHT_H

#include <Arduino.h>
#include <FastLED.h>

// 定义所有灯光模式
enum LightMode {
    MODE_STANDBY,   // 待机 (青色呼吸)
    MODE_REMOTE,    // 遥控 (绿色流动)
    MODE_COMBAT,    // 战斗 (红色过载)
    MODE_SCAN,      // 扫描 (紫色雷达)
    MODE_WARNING,   // 警告 (橙色故障)
    MODE_CHARGING,  // 充能 (冰蓝进度条)
    MODE_MATRIX,    // 矩阵 (黑客数据流)
    MODE_RAINBOW    // 彩虹 (全彩循环)
};

class RobotLight {
public:
    // 构造函数：传入灯珠数量
    RobotLight(int numLeds);

    // 初始化：分配内存
    void begin();

    // 在 loop 中调用：更新动画帧
    void update();

    // 切换模式
    void setMode(LightMode mode);

    // 获取 LED 数组指针 (用于 FastLED.addLeds)
    CRGB* getLeds();

private:
    int _numLeds;
    CRGB* _leds;        // 最终显示层
    CRGB* _targetLayer; // 目标渲染层 (用于计算下一帧)
    
    LightMode _currentMode;
    uint8_t _blendSpeed; // 混合速度 (控制过渡平滑度)

    // === 内部特效函数 ===
    void drawBreathing(CRGB color, int bpm, int minBright = 20);
    void drawFlow(CRGB color, int speed);
    void drawSolid(CRGB color);
    void drawPulse(CRGB color, int bpm);
    void drawSparkles(int chance);
    
    // === 创意特效函数 ===
    void drawScanner(CRGB color, int speed);
    void drawGlitch(CRGB color);
    void drawCharging(CRGB color, int speed);
    void drawMatrix(CRGB color);
    void drawRainbow(int speed);
};

#endif