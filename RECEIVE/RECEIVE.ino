#include <WiFi.h>
#include <esp_now.h>

// 串口定义 (ESP32-S3 mini D8/D9)
#define RXD2 9
#define TXD2 8

// 与 Mega 通信的结构体
typedef struct {
  int command;  // 1=前进, 2=停止, 3=左转, 4=右转, 5=后退
} GestureCommand;

void setup() {
  Serial.begin(115200);                         // 调试串口
  Serial2.begin(9600, SERIAL_8N1, RXD2, TXD2);  // ESP32 <-> Mega

  WiFi.mode(WIFI_STA);

  // 初始化 ESP-NOW
  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW 初始化失败!");
    return;
  }
  Serial.print("MAC地址: ");
  Serial.println(WiFi.macAddress());
  // 注册接收回调函数
  esp_now_register_recv_cb(OnDataRecv);

  Serial.println("ESP-NOW 接收端启动完成，等待手势数据...");
}

// ESP-NOW 数据接收回调
void OnDataRecv(const uint8_t *mac_addr, const uint8_t *data, int len) {
  if (len == sizeof(GestureCommand)) {
    GestureCommand gesture;
    memcpy(&gesture, data, sizeof(GestureCommand));

    Serial.print("接收到手势指令: ");
    Serial.println(gesture.command);

    // 直接转发给 Mega
    if (Serial2) {
      Serial2.println(gesture.command);  // 数字 1~5
      Serial.print("已转发给 Mega: ");
      Serial.println(gesture.command);
    }
  }
}

void loop() {
  // 不需要处理 WebServer，所有操作由 ESP-NOW 回调处理
}
