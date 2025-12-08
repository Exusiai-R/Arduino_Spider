#include "ble_server.h"

RecData_t BLEServerManager::rec = {}; 
RECState_t BLEServerManager::rec_state = RECEIVE_DATA_FAILD;

// void BLEServerManager::data_parsing(RecData_t *self)
// {
//   float deg = 0.0f;

//   deg = fmod((atan2f((float)(int8_t)self->data[1], (float)(int8_t)self->data[0]) * 57.29578049044297f) + 360.0f, 360.0f);
//   if(self->data[0] == 0 && (self->data[1] == 0 || (int8_t)self->data[1] == -2)) {
//     self->data[0] = 0;
//     self->data[1] = 0;
//     return;
//   }

//   if(deg >= 0.0f && deg <= 22.5f) {
//     self->data[0] = 50;
//     self->data[1] = 0;
//   }
//   else if(deg > 22.5f && deg <= 67.5f) {
//     self->data[0] = 35;
//     self->data[1] = 35;
//   }
//   else if(deg > 67.5f && deg <= 112.5f) {
//     self->data[0] = 0;
//     self->data[1] = 50;
//   }
//   else if(deg > 112.5f && deg <= 157.5f) {
//     self->data[0] = -35;
//     self->data[1] = 35;
//   }
//   else if(deg > 157.5f && deg <= 202.5f) {
//     self->data[0] = -50;
//     self->data[1] = 0;
//   }
//   else if(deg > 202.5f && deg <= 247.5f) {
//     self->data[0] = -35;
//     self->data[1] = -35;
//   }
//   else if(deg > 247.5f && deg <= 292.5f) {
//     self->data[0] = 0;
//     self->data[1] = -50;
//   }
//   else if(deg > 292.5f && deg <= 337.5f) {
//     self->data[0] = 35;
//     self->data[1] = -35;
//   }
//   else if(deg > 337.5f && deg < 360.0f) {
//     self->data[0] = 50;
//     self->data[1] = 0;
//   }

//   // if(deg == 0.0f && self->data[0] == 0 && self->data[1] == 0) {
//   //   self->data[0] = 0;
//   //   self->data[1] = 0;
//   // }
//   // else if(deg == 0.0f && (self->data[0] != 0 || self->data[1] != 0)){
//   //   self->data[0] = 50;
//   //   self->data[1] = 0;
//   // }
// }

RecData_t BLEServerManager::read_data(String data)
{
  String rec_data[7];
  String data_update;
  RecData_t rec;
  uint8_t index = 0;

  data_update = data;

  while (data_update.indexOf('|') != -1) {
    rec_data[index] = data_update.substring(0, data_update.indexOf('|'));  /* Extract string (提取字符串) */
    data_update = data_update.substring(data_update.indexOf('|') + 1);       /* Update string, remove extracted substring and delimiter (更新字符串，去掉已提取的子字符串和分隔符) */
    index++;      /* Update index (更新索引) */
  }
  rec_data[index] = data_update;
  
  if(rec_data[0] == "C") {
    rec.mode = MINIHEXA_MOVING_CONTROL;
    for(uint8_t i = 0; i < 3; i++) {
      rec.data[i] = (uint8_t)atoi(rec_data[1 + i].c_str());
    } 
    // data_parsing(&rec);
  }
  else if(rec_data[0] == "D") {
    rec.mode = MINIHEXA_ARM_CONTROL;
  }
  else if(rec_data[0] == "F") {
    rec.mode = MINIHEXA_POSE_CONTROL;
    for(uint8_t i = 0; i < 6; i++) {
      rec.data[i] = (uint8_t)atoi(rec_data[1 + i].c_str());
    }  
  }
  else if(rec_data[0] == "H") {
    rec.mode = MINIHEXA_RGB_ADJUST;
    for(uint8_t i = 0; i < 3; i++) {
      rec.data[i] = (uint8_t)atoi(rec_data[1 + i].c_str());
    }  
  }
  else if(rec_data[0] == "I") {
    rec.mode = MINIHEXA_AVOID;
    rec.data[0] = (uint8_t)atoi(rec_data[1].c_str());
  }  
  else if(rec_data[0] == "J") {
    rec.mode = MINIHEXA_BALANCE;
    rec.data[0] = (uint8_t)atoi(rec_data[1].c_str());
  }    
  else if(rec_data[0] == "K") {
    if(atoi(rec_data[1].c_str()) == 1) {
      rec.mode = MINIHEXA_ACTION_GROUP_RUN;
      rec.data[0] = (uint8_t)atoi(rec_data[2].c_str());
    }
  }  
  else if(rec_data[0] == "O") {
    rec.mode = MINIHEXA_RESET;
  }  
  else {
    rec.mode = MINIHEXA_NULL;
  } 

  return rec;
}

void BLEServerManager::MyCallbacks::onWrite(BLECharacteristic *pCharacteristic)
{
  std::string value = pCharacteristic->getValue();
  if (value.length() > 0) {
    ble_buf += value;  // Append received data to buffer (将接收到的数据追加到缓冲区)
    size_t endPos = ble_buf.find('&');
    if(endPos != std::string::npos) {
      rec_state = RECEIVE_DATA_SUCCESS;
      std::string completeData = ble_buf.substr(0, endPos);  // Extract complete data (提取完整数据)
      ble_buf.erase(0, endPos + 1);  // Remove processed data (移除已处理的数据)
      rec = BLEServerManager::read_data(completeData.c_str());
      ESP_LOGI("BLE", "receive %s\n", completeData.c_str());
    }
  }
}

void BLEServerManager::MyServerCallbacks::onConnect(BLEServer* pServer)
{
  manager->state = SWITCH_BLE;
  ESP_LOGI("BLE", "BLE client connected.\n");
  BLEDevice::getAdvertising()->stop();
}

void BLEServerManager::MyServerCallbacks::onDisconnect(BLEServer* pServer)
{
  manager->state = SWITCH_UART;
  BLEDevice::getAdvertising()->start();
  ESP_LOGI("BLE", "Device disconnected, restarting advertising...\n");
}

void BLEServerManager::begin()
{
  pTxCharacteristic = NULL;
  pServer = NULL;
  state = SWITCH_UART;
  memset(&rec, 0, sizeof(RecData_t));

  BLEDevice::init(BLUETOOTH_NAME);
  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks(this));

  BLEService *pService = pServer->createService(SERVICE_UUID);

  BLECharacteristic *pRxCharacteristic = pService->createCharacteristic(
                                          UART_RX_CHARACTERISTIC_UUID,
                                          BLECharacteristic::PROPERTY_WRITE);

  pTxCharacteristic = pService->createCharacteristic(
                                          UART_TX_CHARACTERISTIC_UUID,
                                          BLECharacteristic::PROPERTY_NOTIFY);

  pTxCharacteristic->addDescriptor(new BLE2902());

  pRxCharacteristic->setCallbacks(new MyCallbacks(this));

  pService->start();

  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->start();  
  ESP_LOGI("BLE", "The BLE server has started and is waiting for client connections.\n");
}

void BLEServerManager::send_message(uint16_t value_1, uint16_t value_2)
{
  std::string message = "$" + std::to_string(value_1) + "$"+ std::to_string(value_2) +"$";
  if (!message.empty())
  {
    pTxCharacteristic->setValue(message);
    pTxCharacteristic->notify();
  }
}