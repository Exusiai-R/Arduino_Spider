#include <Arduino.h>
#include "spider_config.h"
#include "hiwonder_robot.h" // 确保引用了你的头文件
#include <XboxRemote.h>
#include <RanSerial.h>
#include "RobotLight.h"  // 引入灯光库

#define LED_PIN     14
#define NUM_LEDS    17
RobotLight lights(NUM_LEDS);

Robot minihexa;
XboxRemote Xbox(SPIDER_XBOX_MAC);
Velocity_t vel = {0.0f,0.0f,0.0f};
Vector_t pos = {0.0f,0.0f,2.0f};
Euler_t att = {0.0f,0.0f,0.0f};
RanSerial vision(18, 19, 2);
float arm_x = 100;
float arm_y = 100;
unsigned long lastActionTime = 0;       // 记录最后一次动作的时间戳
const unsigned long TIMEOUT_MS = 5000;  // 定义静止超时时间 (5秒)
bool isMoving = false;
void setup() {
  Serial.begin(115200); // 启动串口，波特率设为 115200
  minihexa.begin();     // 你的初始化代码
  Xbox.begin();
  vision.begin(115200);

  // --- 灯光初始化步骤 ---
  lights.begin(); // 分配内存
  // lights.getLeds() 返回的是库内部管理的 CRGB 数组指针
  FastLED.addLeds<WS2812B, LED_PIN, GRB>(lights.getLeds(), NUM_LEDS);
  FastLED.setBrightness(128); // 全局亮度

  lastActionTime = millis();

  minihexa.arm.joint_a.set_angle(true,90,500,true);
  delay(500);
  minihexa.arm.joint_b.set_angle(true,5,500,true);
  delay(500);
  minihexa.arm.set_hand_action(false);
  delay(500);
}



void loop(){
  Xbox.loop();
  // 2. 检查连接并控制
  if (Xbox.isAnyActivity()) {
    isMoving = true;
    lastActionTime = millis();
    Serial.print("Xbox State: On");
      XboxState state = Xbox.getState();
      String debugStr = Xbox.getDebugString();
      Serial.print("Xbox State: ");
      Serial.println(debugStr);
      //机体灯光模式切换
      if (state.trigLT > 0.5) {
        Xbox.pulse(70);
        lights.setMode(MODE_CHARGING);
        minihexa.action_group_run(13);
      }
      if (state.trigRT > 0.5) {
        lights.setMode(MODE_SCAN);
        Xbox.pulse(70);
        minihexa.action_group_run(6);
      }
      // 2. 摇杆在动 -> 遥控模式 (绿色流动)
      else if (abs(state.joyLHori) > 0.1 || abs(state.joyLVert) > 0.1) {
          lights.setMode(MODE_REMOTE);
      }
      // 3. 否则 -> 待机模式 (青色呼吸)
      else {
          lights.setMode(MODE_STANDBY);
      }
      // 更新灯光效果
      lights.update();
      FastLED.show();
      //机体水平移动
      if(state.joyLVert != 0.0 || state.joyLHori != 0.0 ||state.joyRVert != 0.0 || state.joyRHori != 0.0) {
        // 根据摇杆控制机体移动
        vel = {state.joyLHori * 3.0f, state.joyLVert * 3.0f, 0.0f};
        Serial.print("Velocity -> X: ");
        Serial.print(vel.vx);
        Serial.print(" | Y: ");
        Serial.print(vel.vy);
        Serial.print(" | RotZ: ");
        Serial.println(vel.omega);
        // 根据摇杆控制机体移动
        att = {state.joyRVert * 12.0f, -state.joyRHori * 12.0f, 0.0f};
        minihexa.move(&vel, &pos, &att);
        Serial.println(vel.omega);
      }
      else if(state.btnLB) {
        vel = {0.0f, 0.0f, 2.0f};
        minihexa.move(&vel, &pos, &att);
      }
      else if(state.btnRB) {
        vel = {0.0f, 0.0f, -2.0f};
        minihexa.move(&vel, &pos, &att);
      }
      if (state.btnY) {
        minihexa.action_group_run(16);

      }
      if(state.btnX) {
        minihexa.action_group_run(15);
      }
      //机械臂控制
      if(state.dpadUp || state.dpadDown || state.dpadLeft || state.dpadRight) {
        // 根据 XboxState 控制机械臂
        // 这里假设十字按钮控制 X 和 Y
        float delta = 1.0;
        if(state.dpadUp) arm_y += delta;
        if(state.dpadDown) arm_y -= delta;
        if(state.dpadLeft) arm_x -= delta;
        if(state.dpadRight) arm_x += delta;
        // 限制机械臂范围
        bool result = minihexa.ArmGoto(arm_x, arm_y);
        if(!result) {
          Serial.println("Arm Position Out of Range!");
          Xbox.pulse(100);
          if(state.dpadUp) arm_y -= delta;
          if(state.dpadDown) arm_y += delta;
          if(state.dpadLeft) arm_x += delta;
          if(state.dpadRight) arm_x -= delta;
        }
        Serial.print("Arm Position -> X: ");
        Serial.print(arm_x);
        Serial.print(" | Y: ");
        Serial.println(arm_y);
      }
      // 控制爪子
      if(state.btnA) minihexa.arm.set_hand_action(true); // 关闭爪子
      if(state.btnB) minihexa.arm.set_hand_action(false); // 打开爪子

      if(state.btnLS) minihexa.wake_up();
      if(state.btnRS) minihexa.action_group_run(14);
  } 
  else if (vision.tryRead()) {
    isMoving = true;
    lastActionTime = millis();
    Serial.println("New Vision Command Received:");
    String cmd = vision.getCommand();
    Serial.println(cmd);
    // 根据接收到的命令执行相应动作
    if(cmd == "QUERY_VISION") {
        vel = {0.0f,0.0f,0.0f};
        pos = {0.0f,0.0f,0.0f};
        att = {0.0f,0.0f,812.0f};
        minihexa.move(&vel, &pos, &att, 500);
        delay(500);
        vel = {0.0f,0.0f,0.0f};
        pos = {0.0f,0.0f,0.0f};
        att = {0.0f,0.0f,-12.0f};
        minihexa.move(&vel, &pos, &att, 1000);
        delay(1000);
        vel = {0.0f,0.0f,0.0f};
        pos = {0.0f,0.0f,0.0f};
        att = {0.0f,0.0f,0.0f};
        minihexa.move(&vel, &pos, &att, 500);
        delay(500);
        Serial.println("Robot is Looking...");
    } 
    if(cmd == "STATE:LISTENING") {
      lights.setMode(MODE_SCAN);//紫色雷达
      Serial.println("Robot is Listening...");
    } 
    if(cmd == "STATE:Speaking") {
        lights.setMode(MODE_MATRIX);//矩阵
        Serial.println("Robot is Speaking...");
    } 
    if(cmd == "EMOTION:neutral") {
        lights.setMode(MODE_STANDBY);//青色呼吸
        Serial.println("Robot is Speaking...");
    } 
    if(cmd == "EMOTION:happy" or cmd == "EMOTION:kissy" or cmd == "EMOTION:winking" or cmd == "EMOTION:laughing") {
        lights.setMode(MODE_RAINBOW);//彩虹循环
        Serial.println("Robot is Speaking...");
    } 
    if(cmd == "EMOTION:angry") {
        lights.setMode(MODE_COMBAT);//红色过载
        Serial.println("Robot is Speaking...");
    } 
    if(cmd == "ACTING_CUTE" or cmd == "DANCE") {
        minihexa.acting_cute();
        Serial.println("Executing Acting Cute!");
    } 
    if(cmd == "WAKE_UP" or cmd == "STAND") {
        minihexa.wake_up();
        Serial.println("Executing Wake Up!");
    }
    if(cmd == "TWIST") {
        minihexa.twist(30.0f, 2, 20, CLOCKWISE);
        Serial.println("Executing Twist!");
    }
    if(cmd == "HELLO") {
        minihexa.action_group_run(14);
        Serial.println("Executing Acting Cute(HELLO)!");
    }
    if(cmd == "ATTACK") {
        minihexa.action_group_run(7);
        lights.setMode(MODE_COMBAT);//红色过载
        Serial.println("Executing Acting Cute(HELLO)!");
    }
    if(cmd == "DEFENCE") {
        minihexa.action_group_run(16);
        Serial.println("Executing Acting Cute(HELLO)!");
    }
    if(cmd == "RESPECT") {
        minihexa.action_group_run(17);
        Serial.println("Executing RESPECT!");
    }
    }
    else {
      // 无操作时，保持静止
    if(millis() - lastActionTime > TIMEOUT_MS){
    lights.setMode(MODE_STANDBY);
    }
    lights.update();
    FastLED.show();
    vel = {0.0f, 0.0f, 0.0f};
    pos = {0.0f, 0.0f, 2.0f};
    att = {0.0f, 0.0f, 0.0f};
    if(isMoving) {
    minihexa.move(&vel, &pos, &att,100);
    isMoving = false;
    }
  }
  delay(20); // 控制循环频率
}