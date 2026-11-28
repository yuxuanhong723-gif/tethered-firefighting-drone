#include <Servo.h>
#include <esp_now.h>
#include <WiFi.h>

// ==================== ESP-NOW 配置 ====================
uint8_t broadcastAddress[] = {0xE8,0x31,0xCD,0x29,0x7D,0x40}; // B板MAC地址

typedef struct struct_message {
  int cmd; // 1=开，0=闭
} struct_message;

struct_message myData;
esp_now_peer_info_t peerInfo;
unsigned long lastSendTime = 0; // 心跳重发计时

// ==================== 引脚定义 ====================
#define CH6_PIN       4     // 遥控器通道6信号输入（原开关通道）
#define CH7_PIN      26     // 遥控器通道7信号输入（SWC三档开关）
#define SERVO_PIN    18     // 270°舵机控制引脚

// ==================== 270°舵机参数 ====================
// 500μs → 0° ，2500μs → 270°，线性对应
#define SERVO_MIN_US  500   
#define SERVO_MAX_US 2500   
Servo myservo;

// 档位对应角度
const int ANGLE_LOW  = 0;  // SWC低档 → 舵机135°（对应1500μs/1.5ms）
const int ANGLE_MID  = 100;  // SWC中档 → 舵机235°
const int ANGLE_HIGH = 200;  // SWC高档 → 舵机235°

// ==================== 通道7 三档档位配置 ====================
#define CH7_THRESHOLD_LOW  1250   // 低于此值判定低档
#define CH7_THRESHOLD_HIGH 1750   // 高于此值判定高档

// 通道7 中断读取变量
volatile uint32_t ch7_riseTime = 0;
volatile uint16_t ch7_pulseUs = 1500; // 初始中档，开机缓冲
volatile bool ch7_newData = false;

// 通道7 防抖变量
int ch7_lastGear = 0;       // 0=低档, 1=中档, 2=高档（开机默认低档）
int ch7_stableCount = 0;
#define CH7_DEBOUNCE_CNT 5  // 连续5次一致才切换档位

// ==================== 通道6 开关量配置 ====================
#define CH6_THRESHOLD 1500      // 脉宽判断阈值
int ch6_stableState = -1;       // -1=初始未确定，0=关，1=开
int ch6_debounceCnt = 0;
#define CH6_DEBOUNCE_TIMES 3    // 连续3次一致才确认状态

// ==================== 通道7 PWM中断服务函数 ====================
void IRAM_ATTR ch7_ISR() {
  uint32_t now = micros();
  if (digitalRead(CH7_PIN) == HIGH) {
    ch7_riseTime = now; // 上升沿记录起始时间
  } else {
    // 下降沿计算高电平脉宽
    if (ch7_riseTime != 0) {
      uint16_t pulse = now - ch7_riseTime;
      // 过滤异常信号：航模标准PWM范围800~2200μs
      if (pulse > 800 && pulse < 2200) {
        ch7_pulseUs = pulse;
        ch7_newData = true;
      }
    }
  }
}

// ==================== 通道7 档位识别函数 ====================
int ch7_getGear(uint16_t pulse) {
  if (pulse < CH7_THRESHOLD_LOW) return 0;
  else if (pulse > CH7_THRESHOLD_HIGH) return 2;
  else return 1;
}

void setup() {
  Serial.begin(115200);

  // ---------- 输入引脚与中断初始化 ----------
  pinMode(CH6_PIN, INPUT);
  pinMode(CH7_PIN, INPUT);
  attachInterrupt(digitalPinToInterrupt(CH7_PIN), ch7_ISR, CHANGE);

  // ---------- 舵机初始化 ----------
  myservo.attach(SERVO_PIN, SERVO_MIN_US, SERVO_MAX_US);
  myservo.write(ANGLE_LOW); // 开机默认低档 135°（1500μs）

  // ---------- WiFi 与 ESP-NOW 初始化 ----------
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW 初始化失败");
    return;
  }

  memcpy(peerInfo.peer_addr, broadcastAddress, 6);
  peerInfo.channel = 0;  
  peerInfo.encrypt = false;
  
  if (esp_now_add_peer(&peerInfo) != ESP_OK){
    Serial.println("绑定B板失败");
    return;
  }
  
  Serial.println("系统启动完毕");
  Serial.println("通道6:开关量 → ESP-NOW发送指令");
  Serial.println("通道7:SWC三档 → 舵机 低档135° / 中/高档235°");
  Serial.println("开机默认档位：低档 135°");
}

void loop() {
  // ==============================================
  // 第一部分：通道7 三档舵机控制（非阻塞中断读取）
  // ==============================================
  if (ch7_newData) {
    // 关中断安全读取变量，避免数值被中途修改
    noInterrupts();
    uint16_t currentCh7Pulse = ch7_pulseUs;
    ch7_newData = false;
    interrupts();

    int currentGear = ch7_getGear(currentCh7Pulse);
    
    // 防抖处理
    if (currentGear != ch7_lastGear) {
      ch7_stableCount++;
      if (ch7_stableCount >= CH7_DEBOUNCE_CNT) {
        ch7_lastGear = currentGear;
        ch7_stableCount = 0;
        
        // 切换舵机角度
        switch (ch7_lastGear) {
          case 0:
            myservo.write(ANGLE_LOW);
            Serial.print("[通道7] 低档 → 舵机");
            Serial.print(ANGLE_LOW);
            Serial.println("° (1500μs)");
            break;
          case 1:
            myservo.write(ANGLE_MID);
            Serial.print("[通道7] 中档 → 舵机");
            Serial.print(ANGLE_MID);
            Serial.println("°");
            break;
          case 2:
            myservo.write(ANGLE_HIGH);
            Serial.print("[通道7] 高档 → 舵机");
            Serial.print(ANGLE_HIGH);
            Serial.println("°");
            break;
        }
      }
    } else {
      ch7_stableCount = 0;
    }
  }

  // ==============================================
  // 第二部分：通道6 开关量读取 + ESP-NOW发送
  // ==============================================
  unsigned long ch6Pulse = pulseIn(CH6_PIN, HIGH, 25000); // 超时25ms
  bool stateChanged = false;

  if (ch6Pulse != 0) {
    int nowState = (ch6Pulse > CH6_THRESHOLD) ? 1 : 0;

    // 防抖逻辑
    if (nowState == ch6_stableState) {
      ch6_debounceCnt = 0;
    } else {
      ch6_debounceCnt++;
      if (ch6_debounceCnt >= CH6_DEBOUNCE_TIMES) {
        ch6_stableState = nowState;
        ch6_debounceCnt = 0;
        stateChanged = true;
        
        Serial.print("[通道6] 状态切换: ");
        Serial.println(ch6_stableState ? "开" : "关");
      }
    }
  } else {
    // 无有效信号时保持上一状态，短延时避免CPU空转
    delayMicroseconds(100);
  }

  // ---------- ESP-NOW 发送逻辑：状态翻转立即发 + 500ms心跳 ----------
  if (ch6_stableState != -1) {
    if (stateChanged || (millis() - lastSendTime > 500)) {
      myData.cmd = ch6_stableState;
      esp_now_send(broadcastAddress, (uint8_t *)&myData, sizeof(myData));
      lastSendTime = millis();
    }
  }

  delay(10);
}