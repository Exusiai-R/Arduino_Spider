#include "RobotLight.h"

// 构造函数
RobotLight::RobotLight(int numLeds) : _numLeds(numLeds) {
    _currentMode = MODE_STANDBY;
    _blendSpeed = 25; // 默认平滑速度
}

// 初始化
void RobotLight::begin() {
    _leds = new CRGB[_numLeds];
    _targetLayer = new CRGB[_numLeds];
    // 开机全黑
    fill_solid(_leds, _numLeds, CRGB::Black);
    fill_solid(_targetLayer, _numLeds, CRGB::Black);
}

// 获取指针
CRGB* RobotLight::getLeds() {
    return _leds;
}

// 切换模式
void RobotLight::setMode(LightMode mode) {
    if (_currentMode != mode) {
        _currentMode = mode;
        // 特殊处理：如果是警告模式，切换速度要极快 (瞬变)
        if(mode == MODE_WARNING) _blendSpeed = 100; 
        else _blendSpeed = 25; 
    }
}

// 更新逻辑
void RobotLight::update() {
    // 1. 每一帧先清空目标层 (准备重新绘制)
    fill_solid(_targetLayer, _numLeds, CRGB::Black);

    // 2. 根据当前模式绘制图形到 targetLayer
    switch (_currentMode) {
        case MODE_STANDBY:
            // 青色呼吸
            drawBreathing(CRGB::Cyan, 12, 30);
            break;

        case MODE_REMOTE:
            // 绿色流动 + 暗绿背景
            drawSolid(CRGB(0, 20, 0));
            drawFlow(CRGB::Green, 80);
            break;

        case MODE_COMBAT:
            // 红色脉冲 + 随机白闪
            drawPulse(CRGB::Red, 110);
            drawSparkles(30);
            break;

        case MODE_SCAN:
            // 紫色雷达来回扫描
            drawScanner(CRGB::Purple, 30);
            break;

        case MODE_WARNING:
            // 橙色故障闪烁
            drawGlitch(CRGB::Orange);
            break;

        case MODE_CHARGING:
            // 冰蓝色充能进度条
            drawCharging(CRGB::DeepSkyBlue, 20);
            break;

        case MODE_MATRIX:
            // 绿色数据流跳动
            drawMatrix(CRGB::Green);
            break;

        case MODE_RAINBOW:
            // 彩虹流动
            drawRainbow(10);
            break;
    }

    // 3. 核心魔法：平滑混合
    // 将 _leds (当前显示) 慢慢推向 _targetLayer (目标计算)
    for(int i = 0; i < _numLeds; i++) {
        nblend(_leds[i], _targetLayer[i], _blendSpeed);
    }
}

// ==========================================
//              具体特效实现算法
// ==========================================

void RobotLight::drawBreathing(CRGB color, int bpm, int minBright) {
    uint8_t brightness = beatsin8(bpm, minBright, 255);
    for(int i = 0; i < _numLeds; i++) {
        _targetLayer[i] = color;
        _targetLayer[i].nscale8(brightness);
    }
}

void RobotLight::drawSolid(CRGB color) {
    fill_solid(_targetLayer, _numLeds, color);
}

void RobotLight::drawFlow(CRGB color, int speed) {
    uint16_t pos = beat16(speed) * _numLeds / 65536;
    if(pos < _numLeds) {
        _targetLayer[pos] = color;
        // 简单的拖尾效果
        for(int i = 1; i <= 4; i++) {
            if(pos >= i) {
                _targetLayer[pos - i] = color;
                _targetLayer[pos - i].nscale8(255 - (i * 50));
            }
        }
    }
}

void RobotLight::drawPulse(CRGB color, int bpm) {
    uint8_t pulse = beatsin8(bpm, 50, 255);
    CRGB c = color;
    c.nscale8(pulse);
    fill_solid(_targetLayer, _numLeds, c);
}

void RobotLight::drawSparkles(int chance) {
    if(random8() < chance) {
        _targetLayer[random16(_numLeds)] = CRGB::White;
    }
}

void RobotLight::drawScanner(CRGB color, int speed) {
    // beatsin16 生成正弦波，实现往复运动
    int pos = beatsin16(speed, 0, _numLeds - 1);
    _targetLayer[pos] = color;
    // 前后光晕
    if(pos > 0) { _targetLayer[pos-1] = color; _targetLayer[pos-1].nscale8(100); }
    if(pos < _numLeds - 1) { _targetLayer[pos+1] = color; _targetLayer[pos+1].nscale8(100); }
}

void RobotLight::drawGlitch(CRGB color) {
    fill_solid(_targetLayer, _numLeds, color);
    // 随机黑屏 (接触不良)
    if(random8() < 40) fill_solid(_targetLayer, _numLeds, CRGB::Black);
    // 随机白噪点 (干扰)
    else if(random8() < 30) _targetLayer[random16(_numLeds)] = CRGB::White;
}

void RobotLight::drawCharging(CRGB color, int speed) {
    uint8_t progress = beat8(speed);
    int litLeds = map(progress, 0, 255, 0, _numLeds);
    for(int i = 0; i < litLeds; i++) {
        _targetLayer[i] = color;
    }
    // 充满瞬间闪白光
    if(litLeds >= _numLeds - 1) fill_solid(_targetLayer, _numLeds, CRGB::White);
}

void RobotLight::drawMatrix(CRGB color) {
    // 随机点亮
    if(random8() < 80) {
        int pos = random16(_numLeds);
        _targetLayer[pos] = color;
        // 偶尔高亮
        if(random8() < 20) _targetLayer[pos] = CRGB::White;
    }
}

void RobotLight::drawRainbow(int speed) {
    static uint8_t hue = 0;
    EVERY_N_MILLISECONDS(20) { hue++; }
    fill_rainbow(_targetLayer, _numLeds, hue, 255 / _numLeds);
}