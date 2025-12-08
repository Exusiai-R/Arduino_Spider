#include "hiwonder_robot.h"

//Initialize miniHexa object (初始化miniHexa对象)
Robot minihexa;
RobotJoint servo1;
//Define variable count to record the action mode (定义变量count来记录动作的模式)
uint8_t count = 0;
//Initialize movement state (初始化运动状态)
Velocity_t vel = {0.0f,0.0f,0.0f};
Vector_t pos = {0.0f,0.0f,0.0f};
Euler_t att = {0.0f,0.0f,0.0f};

void setup() {
  Serial.begin(115200);
  minihexa.begin();

  servo1.attach_servo(1);
}


void loop(){
  servo1.set_angle(true, 180, 100, true);
  delay(1000);
  servo1.set_angle(true, 10, 100, true);
  delay(1000);
}





/*
//Initialize miniHexa object (初始化miniHexa对象)
Robot minihexa;

//Define variable count to record the action mode (定义变量count来记录动作的模式)
uint8_t count = 0;
//Initialize movement state (初始化运动状态)
Velocity_t vel = {0.0f,0.0f,0.0f};
Vector_t pos = {0.0f,0.0f,0.0f};
Euler_t att = {0.0f,0.0f,0.0f};

void setup() {
  Serial.begin(115200);
  minihexa.begin();
}

void loop() {
  switch(count) {
    case 0://Move forward (前进)
      count++;
      vel = {0.0f, 3.0f, 0.0f};
      break;
  
    case 1:// Move forward-right (右前进)
      count++;
      vel = {2.0f, 2.0f, 0.0f};
      break;

    case 2://Move right (右移)
      count++;
      vel = {3.0f, 0.0f, 0.0f};
      break;

    case 3://Move backward-right (右后退)
      count++;
      vel = {2.0f, -2.0f, 0.0f};
      break;

    case 4:// Move backward (后退)
      count++;
      vel = {0.0f, -3.0f, 0.0f};
      break;

    case 5:// Move backward-left (左后退)
      count++;
      vel = {-2.0f, -2.0f, 0.0f};
      break;

    case 6://Move left (左移动)
      count++;
      vel = {-3.0f, 0.0f, 0.0};
      break;

    case 7://Move forward-left (左前进)
      count++;
      vel = {-2.0f, 2.0f, 0.0f};;
      break;

    case 8://Rotate left in place (原地左转)
      count++;
      vel = {0.0f, 0.0f, 2.0f};
      break;

    case 9://Rotate right in place (原地右转)
      count = 0;
      vel = {0.0f, 0.0f, -2.0f};
      break;
  }
  delay(5500);
  minihexa.move(&vel, &pos, &att, 1800, 3);
}
*/