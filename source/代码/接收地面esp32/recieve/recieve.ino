#include <esp_now.h>
#include <WiFi.h>

// 【已修改】使用 4 号引脚控制继电器
#define OUTPUT_PIN 4 

typedef struct struct_message {
  int cmd; 
} struct_message;

struct_message incomingData;

void OnDataRecv(const uint8_t * mac, const uint8_t *incomingDataPtr, int len) {
  memset(&incomingData, 0, sizeof(incomingData));
  memcpy(&incomingData, incomingDataPtr, sizeof(incomingData));
  
  Serial.print("【收到指令】cmd = ");
  Serial.println(incomingData.cmd);

  // 【已修改】标准高电平激活逻辑
  if (incomingData.cmd == 1) {
    digitalWrite(OUTPUT_PIN, HIGH); // 收到 1，引脚输出高电平（3.3V）
    Serial.println("====== 动作：4号引脚拉高 (HIGH) ======");
  } 
  else if (incomingData.cmd == 0) {
    digitalWrite(OUTPUT_PIN, LOW);  // 收到 0，引脚输出低电平（0V）
    Serial.println("====== 动作：4号引脚拉低 (LOW) ======");
  }
}

void setup() {
  Serial.begin(115200);
  
  // 初始化 4 号引脚
  pinMode(OUTPUT_PIN, OUTPUT);
  digitalWrite(OUTPUT_PIN, LOW); // 默认上电拉低
  Serial.println("4号引脚已初始化为低电平");

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW 初始化失败");
    return;
  }
  
  esp_now_register_recv_cb(esp_now_recv_cb_t(OnDataRecv));
  Serial.println("接收端准备就绪...");
}

void loop() {
  // 保持空闲
}