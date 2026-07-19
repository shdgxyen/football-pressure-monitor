#include <Wire.h>
#include <JY901.h>
#include <esp_now.h>
#include <WiFi.h>
#include <esp_wifi.h>

// === 定义数据结构 ===
typedef struct {
  int command;  // 1=前进, 2=停止, 3=左转, 4=右转, 5=后退
} GestureCommand;

GestureCommand gestureData;

uint8_t receiverMAC[] = { 0x8C, 0xBF, 0xEA, 0x8E, 0xA5, 0x84 };

// === ESP-NOW 发送回调 ===
void OnDataSent(const uint8_t *mac_addr, esp_now_send_status_t status) {
  Serial.print("ESP-NOW发送状态: ");
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "成功" : "失败");
}

void setup() {
  Serial.begin(115200);
  Serial2.begin(9600, SERIAL_8N1, 8, 9);  // JY901串口, RX=D8, TX=D9
  delay(1000);  // 等待串口稳定
  Serial.println("正在初始化WiFi...");

  esp_err_t wifi_result = esp_wifi_set_mode(WIFI_MODE_STA);
  if (wifi_result != ESP_OK) {
    Serial.print("设置WiFi模式失败: ");
    Serial.println(wifi_result);
  }

  wifi_result = esp_wifi_start();
  if (wifi_result != ESP_OK) {
    Serial.print("启动WiFi失败: ");
    Serial.println(wifi_result);
  }

  // 方法2: 同时使用Arduino WiFi库确保兼容性
  WiFi.mode(WIFI_STA);
  delay(2000);  // 增加等待时间

  // 验证WiFi模式
  wifi_mode_t mode;
  esp_wifi_get_mode(&mode);  // 取消注释这行！
  Serial.print("当前WiFi模式: ");
  Serial.println(mode);

  if (mode != WIFI_MODE_STA) {
    Serial.println("WiFi模式不正确，尝试重新设置...");
    WiFi.disconnect();
    delay(1000);
    WiFi.mode(WIFI_STA);
    delay(2000);

    esp_wifi_get_mode(&mode);
    Serial.print("重试后WiFi模式: ");
    Serial.println(mode);

    if (mode != WIFI_MODE_STA) {
      Serial.println("WiFi模式设置失败，无法继续");
      return;
    }
  }

  // === 初始化 ESP-NOW ===
  Serial.println("正在初始化ESP-NOW...");
  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW初始化失败!");
    return;
  }
  Serial.println("ESP-NOW初始化成功");

  // 注册发送回调
  esp_now_register_send_cb(OnDataSent);

  // 配置对等设备
  esp_now_peer_info_t peerInfo;
  memset(&peerInfo, 0, sizeof(peerInfo));  // 清零结构体
  memcpy(peerInfo.peer_addr, receiverMAC, 6);
  peerInfo.channel = 0;
  peerInfo.encrypt = false;
  peerInfo.ifidx = WIFI_IF_STA;  // 明确指定接口

  // 添加对等设备 - 只调用一次！
  esp_err_t result = esp_now_add_peer(&peerInfo);
  if (result != ESP_OK) {
    Serial.println("添加ESP-NOW设备失败!");
    Serial.print("错误代码: ");
    Serial.print(result);
    Serial.print(" (0x");
    Serial.print(result, HEX);
    Serial.println(")");

    //Serial.print("目标MAC地址: ");
    // for (int i = 0; i < 6; i++) {
    //   Serial.printf("%02X", peerInfo.peer_addr[i]);
    //   if (i < 5) Serial.print(":");
    // }
    // Serial.println();

    // 打印具体错误信息
    // switch (result) {
    //   case ESP_ERR_ESPNOW_NOT_INIT:
    //     Serial.println("原因: ESP-NOW未初始化");
    //     break;
    //   case ESP_ERR_ESPNOW_ARG:
    //     Serial.println("原因: 参数无效");
    //     break;
    //   case ESP_ERR_ESPNOW_FULL:
    //     Serial.println("原因: 对等设备列表已满");
    //     break;
    //   case ESP_ERR_ESPNOW_NO_MEM:
    //     Serial.println("原因: 内存不足");
    //     break;
    //   case ESP_ERR_ESPNOW_EXIST:
    //     Serial.println("原因: 对等设备已存在");
    //     break;
    //   default:
    //     Serial.println("原因: 未知错误");
    // }
    return;
  }

  Serial.println("ESP-NOW设备添加成功!");

  // 打印本机MAC地址
  // uint8_t mac[6];
  // esp_wifi_get_mac(WIFI_IF_STA, mac);
  // Serial.print("本机MAC地址: ");
  // for (int i = 0; i < 6; i++) {
  //   Serial.printf("%02X", mac[i]);
  //   if (i < 5) Serial.print(":");
  // }
  // Serial.println();

  Serial.println("系统已启动，等待手势数据...");
}

void loop() {
  while (Serial2.available()) {
    JY901.CopeSerialData(Serial2.read());
  }
  float pitch = (float)JY901.stcAngle.Angle[0] / 32768 * 180;  // 俯仰
  float roll = (float)JY901.stcAngle.Angle[1] / 32768 * 180;   // 横滚
  float yaw = (float)JY901.stcAngle.Angle[2] / 32768 * 180;    // 偏航
  // 判定手势
  int cmd = 2;                    // 默认停止
  if (pitch > 20) cmd = 1;        // 前进
  else if (pitch < -15) cmd = 5;  // 后退
  else if (roll > 15) cmd = 4;    // 右转
  else if (roll < -15) cmd = 3;   // 左转

  gestureData.command = cmd;
  Serial.print("Pitch=");
  Serial.print(pitch, 2);
  Serial.print("  Roll=");
  Serial.print(roll, 2);
  Serial.print("  Yaw=");
  Serial.print(yaw, 2);
  Serial.print("  → 指令: ");
  if (cmd == 1) {
    Serial.print(cmd);
    Serial.println("前进");
  } else if (cmd == 2) {
    Serial.print(cmd);
    Serial.println("停止");
  } else if (cmd == 3) {
    Serial.print(cmd);
    Serial.println("左转");
  } else if (cmd == 4) {
    Serial.print(cmd);
    Serial.println("右转");
  } else if (cmd == 5) {
    Serial.print(cmd);
    Serial.println("后退");
  }
  
  esp_err_t send_result = esp_now_send(receiverMAC, (uint8_t *)&gestureData, sizeof(gestureData));
  if (send_result != ESP_OK) {
    Serial.print("发送失败: ");
    Serial.println(send_result);
  }

  delay(200);
}