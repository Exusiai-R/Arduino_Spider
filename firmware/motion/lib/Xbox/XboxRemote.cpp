#include "XboxRemote.h"

XboxRemote::XboxRemote(String macAddress) 
    : _xboxController(macAddress), _macAddress(macAddress) {
}

void XboxRemote::begin() {
    Serial.println("Starting NimBLE Client...");
    _xboxController.begin();
}

void XboxRemote::loop() {
    _xboxController.onLoop();
    if (!_xboxController.isConnected() && _xboxController.getCountFailedConnection() > 2) {
        ESP.restart();
    }
}

bool XboxRemote::isConnected() {
    return _xboxController.isConnected();
}

bool XboxRemote::isAnyActivity() {
    if (!isConnected()) return false;

    // 为了写起来方便，定义一个引用指向 notify 结构体
    auto& n = _xboxController.xboxNotif;

    // 1. 检查所有普通按键 (如果有任意一个为 true)
    if (n.btnA || n.btnB || n.btnX || n.btnY ||
        n.btnLB || n.btnRB || 
        n.btnSelect || n.btnStart || n.btnXbox || n.btnShare ||
        n.btnLS || n.btnRS || 
        n.btnDirUp || n.btnDirRight || n.btnDirDown || n.btnDirLeft) {
        return true;
    }

    // 2. 检查扳机键 (LT/RT)
    // 阈值设为 50 (最大 1023)，防止轻微抖动误判
    if (n.trigLT > 50 || n.trigRT > 50) {
        return true;
    }

    // 3. 检查摇杆 (左右摇杆的 X/Y 轴)
    // Xbox 摇杆中心值约为 32767。我们设定一个宽容度 3000
    // 意味着只有大幅度推摇杆才算“活动”，微小的漂移不算
    const int center = 32767;
    const int deadzone = 3000;

    if (abs((int)n.joyLHori - center) > deadzone || 
        abs((int)n.joyLVert - center) > deadzone ||
        abs((int)n.joyRHori - center) > deadzone || 
        abs((int)n.joyRVert - center) > deadzone) {
        return true;
    }

    // 如果以上都没有发生，说明没人碰手柄
    return false;
}

// === 核心逻辑：摇杆数值映射 ===
// 将 0~65535 映射到 -1.0~1.0，并切除中间的死区
float XboxRemote::mapJoystick(uint16_t val) {
    int diff = (int)val - (int)JOY_CENTER;
    
    // 如果在死区内，直接返回 0
    if (abs(diff) < JOY_DEADZONE) {
        return 0.0f;
    }

    // 归一化处理
    // 这里的逻辑是：(当前值 - 中心点) / 最大可能的偏移量
    // 最大偏移量大约是 32767
    float result = (float)diff / (float)JOY_CENTER;

    // 限制范围在 -1.0 到 1.0 之间（防止溢出）
    if (result > 1.0f) result = 1.0f;
    if (result < -1.0f) result = -1.0f;

    return result;
}

// === 核心逻辑：扳机数值映射 ===
// 将 0~1023 映射到 0.0~1.0
float XboxRemote::mapTrigger(uint16_t val) {
    float result = (float)val / (float)TRIG_MAX;
    if (result > 1.0f) result = 1.0f;
    return result;
}

// === 实现 getState 函数 ===
XboxState XboxRemote::getState() {
    XboxState state;
    
    // 如果没连接，返回全空状态（安全机制）
    if (!isConnected()) {
        memset(&state, 0, sizeof(XboxState)); // 内存清零
        return state;
    }

    auto& n = _xboxController.xboxNotif;

    // 1. 映射摇杆 (注意 Y 轴通常需要反转，这取决于你的习惯)
    // 这里我保持标准坐标系：上是正还是负由你决定，通常手柄原始数据上是最大值(65535)或最小值(0)
    // 在 XboxSeriesXControllerESP32 库中，上通常是 0，下是 65535。
    // 所以如果是 "上正下负"，你需要取反。这里我先按标准逻辑输出：
    
    state.joyLHori = mapJoystick(n.joyLHori); 
    state.joyLVert = -mapJoystick(n.joyLVert); // 取反，让推上去变成正数(1.0)
    
    state.joyRHori = mapJoystick(n.joyRHori);
    state.joyRVert = -mapJoystick(n.joyRVert); // 取反

    // 2. 映射扳机
    state.trigLT = mapTrigger(n.trigLT);
    state.trigRT = mapTrigger(n.trigRT);

    // 3. 映射按钮
    state.btnA = n.btnA;
    state.btnB = n.btnB;
    state.btnX = n.btnX;
    state.btnY = n.btnY;
    state.btnLB = n.btnLB;
    state.btnRB = n.btnRB;
    state.btnStart = n.btnStart;
    state.btnSelect = n.btnSelect;
    state.btnXbox = n.btnXbox;
    state.btnShare = n.btnShare;
    state.btnLS = n.btnLS;
    state.btnRS = n.btnRS;

    // 4. 映射 D-Pad
    state.dpadUp = n.btnDirUp;
    state.dpadDown = n.btnDirDown;
    state.dpadLeft = n.btnDirLeft;
    state.dpadRight = n.btnDirRight;

    return state;
}

String XboxRemote::getDebugString() {
    if (!isConnected()) {
        return "Status: Disconnected";
    }

    // 1. 获取标准化后的状态
    XboxState s = getState();
    String str = "";

    // 2. 显示摇杆数据 (保留2位小数)
    // 格式: LX:0.00 LY:1.00 | RX:-0.50 RY:0.00
    str += "LX:" + String(s.joyLHori, 2) + " ";
    str += "LY:" + String(s.joyLVert, 2) + "  "; // 多加个空格区分左右
    str += "RX:" + String(s.joyRHori, 2) + " ";
    str += "RY:" + String(s.joyRVert, 2);

    // 3. 显示扳机数据 (如果有按下)
    if (s.trigLT > 0.01 || s.trigRT > 0.01) {
        str += " | T:[";
        if (s.trigLT > 0.01) str += "L:" + String(s.trigLT, 2) + " ";
        if (s.trigRT > 0.01) str += "R:" + String(s.trigRT, 2);
        str += "]";
    }

    // 4. 显示按下的按键 (只显示被按下的，保持界面干净)
    String pressed = "";
    if (s.btnA) pressed += "A ";
    if (s.btnB) pressed += "B ";
    if (s.btnX) pressed += "X ";
    if (s.btnY) pressed += "Y ";
    if (s.btnLB) pressed += "LB ";
    if (s.btnRB) pressed += "RB ";
    if (s.btnStart) pressed += "Start ";
    if (s.btnSelect) pressed += "Select ";
    if (s.btnXbox) pressed += "Xbox ";
    if (s.btnShare) pressed += "Share ";
    if (s.btnLS) pressed += "LS ";
    if (s.btnRS) pressed += "RS ";
    
    // 十字键
    if (s.dpadUp) pressed += "UP ";
    if (s.dpadDown) pressed += "DOWN ";
    if (s.dpadLeft) pressed += "LEFT ";
    if (s.dpadRight) pressed += "RIGHT ";

    if (pressed.length() > 0) {
        str += " | BTN: " + pressed;
    }

    return str;
}

// 在 XboxRemote.cpp 末尾添加

void XboxRemote::vibrate(uint8_t leftPower, uint8_t rightPower, uint16_t duration_ms) {
    if (!isConnected()) return;

    XboxSeriesXHIDReportBuilder_asukiaaa::ReportBase repo;
    
    // 初始化所有状态为关闭
    repo.setAllOff();

    // 1. 设置时间
    // 硬件单位是 10ms。例如 500ms -> 50
    uint8_t timeVal = duration_ms / 10;
    // 如果时间太短但不是0，至少给1个单位(10ms)，防止没反应
    if (timeVal == 0 && duration_ms > 0) timeVal = 1; 
    // 硬件最大只支持 uint8 (255)，即 2.55秒
    if (timeVal > 255) timeVal = 255;

    repo.v.timeActive = timeVal;

    // 2. 设置左马达 (大锤)
    if (leftPower > 0) {
        repo.v.select.left = true;
        repo.v.power.left = leftPower;
    }

    // 3. 设置右马达 (小锤)
    if (rightPower > 0) {
        repo.v.select.right = true;
        repo.v.power.right = rightPower;
    }

    // 只有当有力的时候才发送指令，避免无意义的通信
    if (leftPower > 0 || rightPower > 0) {
        _xboxController.writeHIDReport(repo);
    }
}

void XboxRemote::pulse(uint8_t intensity) {
    // 快速震动 150毫秒，左右马达同时开启
    vibrate(intensity, intensity, 150);
}

void XboxRemote::stopVibration() {
    if (!isConnected()) return;
    
    XboxSeriesXHIDReportBuilder_asukiaaa::ReportBase repo;
    repo.setAllOff(); // 清除所有震动位
    _xboxController.writeHIDReport(repo);
}

void XboxRemote::feedbackTriggers() {
    if (!isConnected()) return;
    
    // 获取当前扳机数值 (使用我们之前的 getState 也可以，这里直接读原始值更快)
    uint16_t lt = _xboxController.xboxNotif.trigLT;
    uint16_t rt = _xboxController.xboxNotif.trigRT;
    
    // 简单的阈值，只有按下一点点后才开始震动
    if (lt < 10 && rt < 10) return;

    // 映射 0-1023 到 0-100
    uint8_t leftPower = map(lt, 0, 1023, 0, 100);
    uint8_t rightPower = map(rt, 0, 1023, 0, 100);

    // 持续时间给短一点 (50ms)，因为这个函数会在 loop 中被频繁调用
    // 这样能形成连贯的震动感
    vibrate(leftPower, rightPower, 50);
}


XboxSeriesXControllerESP32_asukiaaa::Core* XboxRemote::getController() {
    return &_xboxController;
}