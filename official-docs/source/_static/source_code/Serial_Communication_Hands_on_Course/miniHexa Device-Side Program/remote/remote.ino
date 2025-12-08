#include "hiwonder_robot.h"
#include "uart_server.h"
#include "ble_server.h"
#include "wifi_server.h"

Robot minihexa;

UartServerManager uart;
BLEServerManager ble_server;
WiFiServerManager wifi_server;

uint8_t servo_num;
uint8_t set_rgb[3] = {0,0,0};
uint8_t rgb[3] = {0,0,0};

uint16_t dis;
uint16_t set_time;
uint32_t tick1_start = 0;
uint32_t tick2_start = 0;

ServoArg_t servo[18];
RecData_t message;
Vector_t read_offset;
float speed = 0.1f;
Velocity_t vel = {0.0f,0.0f,0.0f};
Vector_t pos = {0.0f,0.0f,0.0f};
Euler_t att = {0.0f,0.0f,0.0f};

void  uart_receive_callback() {
  uart.receive_message();
  Serial.println(uart.rec.mode);
  if(uart.rec.mode == MINIHEXA_ACTION_GROUP_STOP) {
    minihexa.action_group_stop();
  }
}

void setup() {
  minihexa.begin();
  
  uart.begin();
  uart.on_receive(uart_receive_callback);
}

void loop() {
  message = uart.rec;
  if(millis() - tick2_start > 100) {
    dis = minihexa.sensor.get_distance();
    // Serial.printf("A|%d&", minihexa.board.bat_voltage);
    Serial.println(uart.rec.mode);
    tick2_start = millis();
  } 

  switch(message.mode) {

  case MINIHEXA_CRAWL_STATE:
    minihexa.crawl_state();

    break;

  case MINIHEXA_MOVING_CONTROL:
    vel.vx = (float)(int8_t)message.data[0] / 10;
    vel.vy = (float)(int8_t)message.data[1] / 10;

    switch(message.data[2]) {
    case 0:
      vel.omega = 0.0f;
      break;

    case 1:
      if(vel.vx == 0.0f && vel.vy == 0.0f) {
        vel.omega = 5.0f;
      }
      else {
        vel.omega = 0.2f;
      }
      break;

    case 2:
      if(vel.vx == 0.0f && vel.vy == 0.0f) {
        vel.omega = -5.0f;
      }
      else {
        vel.omega = -0.2f;
      }
      break;
    
    default:
      break;
    }
    minihexa.move(&vel, &pos, &att);
    break;

  case MINIHEXA_POSE_CONTROL:
    pos.z = (float)((int8_t)message.data[5]) / 10.0f;
    pos.x = (float)(int8_t)message.data[3] / 15.0f;
    pos.y = (float)(int8_t)message.data[4] / 15.0f;

    pos.z = fmap((float)(int8_t)message.data[5], 0.0f, 30.0f, 0.0f, 3.0f);
    pos.x = fmap((float)(int8_t)message.data[3], -50.0f, 50.0f, -3.0f, 3.0f);
    pos.y = fmap((float)(int8_t)message.data[4], -50.0f, 50.0f, -3.0f, 3.0f);

    att.yaw = fmap(-(float)(int8_t)message.data[0], -50.0f, 50.0f, -20.0f, 20.0f);

    if(pos.z >= 0.0f && pos.z < 1.0f ) {
      att.roll = fmap((float)(int8_t)message.data[2], -50.0f, 50.0f, -10.0f, 10.0f);
      att.pitch = fmap((float)(int8_t)message.data[1], -50.0f, 50.0f, -5.0f, 5.0f);
    }
    else if(pos.z >= 1.0f && pos.z < 2.0f ) {
      att.roll = fmap((float)(int8_t)message.data[2], -50.0f, 50.0f, -15.0f, 15.0f);
      att.pitch = fmap((float)(int8_t)message.data[1], -50.0f, 50.0f, -8.3f, 8.3f);
    }
    else if(pos.z >= 2.0f && pos.z <= 3.0f ) {
      att.roll = fmap((float)(int8_t)message.data[2], -50.0f, 50.0f, -20.0f, 20.0f);
      att.pitch = fmap((float)(int8_t)message.data[1], -50.0f, 50.0f, -12.5f, 12.5f);
    }

    if(vel.vx == 0.0f && vel.vy == 0.0f && vel.omega == 0.0f) {
      minihexa.move(&vel, &pos, &att, 200);
    }
    else {
      minihexa.move(&vel, &pos, &att);
    }
    break;

  case MINIHEXA_ACTION_GROUP_RUN:
    switch(message.data[0]) {
    case 1:
      minihexa.twist(8.0f, 3, 12, COUNTER_CLOCKWISE);
      break;

    case 2:
      minihexa.twist(8.0f, 3, 12, CLOCKWISE);
      break;

    case 3:
      minihexa._wake_up();
      break;

    case 4:
      minihexa.wake_up();
      break;

    case 5:
      minihexa.acting_cute();
      break;

    default:
      minihexa.action_group_run(message.data[0]);
      break;
    }
    
    break;

  case MINIHEXA_ACTION_GROUP_DOWNLOAD:
    minihexa.action_group_download(message.data[0], message.data, sizeof(message.data));
    Serial.print("K|3&");
    if(message.data[1] == message.data[2]) {
      ledcWriteTone(LEDC_CHANNEL_0, 3000);
      delay(100);
      ledcWriteTone(LEDC_CHANNEL_0, 0);
    }
    memset(&message, 0, sizeof(message));
    memset(&uart.rec, 0, sizeof(uart.rec));
    break;

  case MINIHEXA_ACTION_GROUP_ERASE:
    minihexa.action_group_erase(message.data[0]);
    ledcWriteTone(LEDC_CHANNEL_0, 3000);
    delay(100);
    ledcWriteTone(LEDC_CHANNEL_0, 0);
    Serial.print("K&");
    break;

  case MINIHEXA_ACTION_GROUP_ALL_ERASE:
    for(uint8_t i = 0; i < 50; i++) {
       if(minihexa.action_group_erase(i) != true) {
          Serial.printf("ID: %d erase fail!\n", i);
          break;
       }
       if(i == 49) {
          Serial.printf("All action group is erase!\n");
          ledcWriteTone(LEDC_CHANNEL_0, 3000);
          delay(100);
          ledcWriteTone(LEDC_CHANNEL_0, 0);
          Serial.print("K&");
       }
    }
    break;

  case MINIHEXA_SERVO_CONTROL:
    servo_num = message.data[0];
    set_time = BYTE_TO_HW(message.data[2], message.data[1]);
    for(uint8_t i = 0; i < servo_num; i++) {
      servo[i].id = message.data[3 + i * 3];
      servo[i].duty = BYTE_TO_HW(message.data[5 + i * 3], message.data[4 + i * 3]);
    }
    minihexa.multi_servo_control(servo, servo_num, set_time);
    break; 

  case MINIHEXA_SERVO_DUTY_READ:
    Serial.printf("M|1|%d|2|%d|3|%d|4|%d|5|%d|6|%d|7|%d|8|%d|9|%d|10|%d|11|%d|12|%d|13|%d|14|%d|15|%d|16|%d|17|%d|18|%d&", 
                  minihexa.leg1.joint_a.duty, minihexa.leg1.joint_b.duty, minihexa.leg1.joint_c.duty,
                  minihexa.leg2.joint_a.duty, minihexa.leg2.joint_b.duty, minihexa.leg2.joint_c.duty,
                  minihexa.leg3.joint_a.duty, minihexa.leg3.joint_b.duty, minihexa.leg3.joint_c.duty,
                  minihexa.leg4.joint_a.duty, minihexa.leg4.joint_b.duty, minihexa.leg4.joint_c.duty,
                  minihexa.leg5.joint_a.duty, minihexa.leg5.joint_b.duty, minihexa.leg5.joint_c.duty,
                  minihexa.leg6.joint_a.duty, minihexa.leg6.joint_b.duty, minihexa.leg6.joint_c.duty);               
    break;

  case MINIHEXA_RGB_ADJUST:
    set_rgb[0] = message.data[0];
    set_rgb[1] = message.data[1];
    set_rgb[2] = message.data[2];

    rgb[0] = set_rgb[0];
    rgb[1] = set_rgb[1];
    rgb[2] = set_rgb[2];

    minihexa.sensor.set_ultrasound_rgb(RGB_WORK_SOLID_MODE, rgb, rgb);
    break;

  case MINIHEXA_AVOID:
    if(message.data[0] == 1) {
      if(dis > 220) {
        rgb[0] = 0;
        rgb[1] = 237;
        rgb[2] = 178;
      }
      else if(dis < 220){
        rgb[0] = 255;
        rgb[1] = 0;
        rgb[2] = 0;
      }
      minihexa.avoid(dis);
    }
    else {
      vel = {0.0f,0.0f,0.0f};
      rgb[0] = set_rgb[0];
      rgb[1] = set_rgb[1];
      rgb[2] = set_rgb[2];
      minihexa.move(&vel, &pos, &att);
      minihexa.avoid_state = minihexa.FORWARD;
    }
    minihexa.sensor.set_ultrasound_rgb(RGB_WORK_SOLID_MODE, rgb, rgb);
    break;
  case MINIHEXA_BALANCE:
    if(message.data[0] == 1) {
      minihexa.balance();
    }
    else {
      att = {0.0f,0.0f,0.0f};
      minihexa.move(&vel, &pos, &att);
    } 
    break;

  case MINIHEXA_RESET:
    vel = {0.0f,0.0f,0.0f};
    pos = {0.0f,0.0f,0.0f};
    att = {0.0f,0.0f,0.0f};
    minihexa.reset();
    break;

  case MINIHEXA_ARM_CONTROL:
    break;

  default:
    break;
  }

  if(message.mode != MINIHEXA_AVOID && message.mode != MINIHEXA_BALANCE) {
    memset(&uart.rec, 0, sizeof(uart.rec));
  }
}
