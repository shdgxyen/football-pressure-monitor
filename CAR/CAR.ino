/////////////////// TB6612 引脚接线 /////////////////////////// 
// 第一块 TB6612 控制前轮
#define PWMA1 3
#define AIN1 5
#define AIN2 6
#define PWMB1 10
#define BIN1 8
#define BIN2 9
#define STBY1 7   // 第一块 STBY → D7

// 第二块 TB6612 控制后轮
#define PWMA2 11
#define AIN3 22
#define AIN4 23
#define PWMB2 12
#define BIN3 25
#define BIN4 24
#define STBY2 26  // 第二块 STBY → D26

#define Voltage A0 // 电池电压采样

double V;

// -------------------- 速度控制参数 --------------------
int currentSpeed = 0;          // 当前速度
int targetSpeed = 0;           // 目标速度
int maxSpeed = 255;            // 最大速度
int accelStep = 5;             // 每次速度变化步进（小一点更平滑）
unsigned long lastUpdate = 0;
String currentDirection = "stop";  // 当前运动方向

// -------------------- 初始化 --------------------
void setup() {
  // 前轮
  pinMode(AIN1, OUTPUT);
  pinMode(AIN2, OUTPUT);
  pinMode(BIN1, OUTPUT);
  pinMode(BIN2, OUTPUT);
  pinMode(PWMA1, OUTPUT);
  pinMode(PWMB1, OUTPUT);

  // 后轮
  pinMode(AIN3, OUTPUT);
  pinMode(AIN4, OUTPUT);
  pinMode(BIN3, OUTPUT);
  pinMode(BIN4, OUTPUT);
  pinMode(PWMA2, OUTPUT);
  pinMode(PWMB2, OUTPUT);

  // STBY
  pinMode(STBY1, OUTPUT);
  pinMode(STBY2, OUTPUT);
  digitalWrite(STBY1, HIGH);
  digitalWrite(STBY2, HIGH);

  // 串口
  Serial.begin(115200);
  Serial2.begin(9600);   // 与 ESP32 通信
  pinMode(Voltage, INPUT);

  Serial.println("Mega Ready, waiting for ESP32 gesture commands...");
}

// -------------------- 驱动控制函数 --------------------
void enableDriver(int driver) {
  if (driver == 1) digitalWrite(STBY1, HIGH);
  else if (driver == 2) digitalWrite(STBY2, HIGH);
}
void disableDriver(int driver) {
  if (driver == 1) digitalWrite(STBY1, LOW);
  else if (driver == 2) digitalWrite(STBY2, LOW);
}

void SetPWM(int motor, int pwm) {
  if (pwm > 255) pwm = 255;
  if (pwm < -255) pwm = -255;

  switch (motor) {
    case 1: // 前左
      if (pwm >= 0) { digitalWrite(AIN1, HIGH); digitalWrite(AIN2, LOW);  analogWrite(PWMA1, pwm); }
      else          { digitalWrite(AIN1, LOW);  digitalWrite(AIN2, HIGH); analogWrite(PWMA1, -pwm); }
      break;
    case 2: // 前右
      if (pwm >= 0) { digitalWrite(BIN1, HIGH); digitalWrite(BIN2, LOW);  analogWrite(PWMB1, pwm); }
      else          { digitalWrite(BIN1, LOW);  digitalWrite(BIN2, HIGH); analogWrite(PWMB1, -pwm); }
      break;
    case 3: // 后左
      if (pwm >= 0) { digitalWrite(AIN3, HIGH); digitalWrite(AIN4, LOW);  analogWrite(PWMA2, pwm); }
      else          { digitalWrite(AIN3, LOW);  digitalWrite(AIN4, HIGH); analogWrite(PWMA2, -pwm); }
      break;
    case 4: // 后右
      if (pwm >= 0) { digitalWrite(BIN3, HIGH); digitalWrite(BIN4, LOW);  analogWrite(PWMB2, pwm); }
      else          { digitalWrite(BIN3, LOW);  digitalWrite(BIN4, HIGH); analogWrite(PWMB2, -pwm); }
      break;
  }
}

// -------------------- 基本动作（方向函数） --------------------
void forward(int speed) {
  enableDriver(1); enableDriver(2);
  SetPWM(1, speed); SetPWM(2, speed); SetPWM(3, speed); SetPWM(4, speed);
}
void backward(int speed) {
  enableDriver(1); enableDriver(2);
  SetPWM(1, -speed); SetPWM(2, -speed); SetPWM(3, -speed); SetPWM(4, -speed);
}
void left(int speed) {
  enableDriver(1); enableDriver(2);
  SetPWM(1, 50); SetPWM(2, speed); SetPWM(3, speed); SetPWM(4, 50);
}
void right(int speed) {
  enableDriver(1); enableDriver(2);
  SetPWM(1, speed); SetPWM(2, 50); SetPWM(3, 50); SetPWM(4, speed);
}
void stopCar() {
  SetPWM(1, 0); SetPWM(2, 0); SetPWM(3, 0); SetPWM(4, 0);
}

// -------------------- 平滑速度更新 --------------------
void updateSpeed() {
  unsigned long now = millis();
  if (now - lastUpdate > 50) {  // 每 50ms 调整一次速度
    if (currentSpeed < targetSpeed) currentSpeed += accelStep;
    else if (currentSpeed > targetSpeed) currentSpeed -= accelStep;

    if (currentSpeed > maxSpeed) currentSpeed = maxSpeed;
    if (currentSpeed < 0) currentSpeed = 0;

    if (currentDirection == "forward")      forward(currentSpeed);
    else if (currentDirection == "backward") backward(currentSpeed);
    else if (currentDirection == "left")    left(currentSpeed);
    else if (currentDirection == "right")   right(currentSpeed);
    else if (currentDirection == "stop")    stopCar();

    lastUpdate = now;
  }
}

// -------------------- 主循环 --------------------
void loop() {
  updateSpeed();  // 持续调整速度

  if (Serial2.available() > 0) {
    String cmd = Serial2.readStringUntil('\n');
    cmd.trim();
    Serial.println("Received: " + cmd);

    // 处理数字指令（ESP32发送的手势指令）
    int gestureCommand = cmd.toInt();
    Serial.println(gestureCommand);
    
    if (gestureCommand >= 1 && gestureCommand <= 5) {
      processGestureCommand(gestureCommand);
    }
    else if (cmd == "forward")       { currentDirection = "forward"; targetSpeed = maxSpeed; }
    else if (cmd == "backward")      { currentDirection = "backward"; targetSpeed = maxSpeed; }
    else if (cmd == "left")          { currentDirection = "left"; targetSpeed = maxSpeed / 2; }
    else if (cmd == "right")         { currentDirection = "right"; targetSpeed = maxSpeed / 2; }
    else if (cmd == "stop")          { targetSpeed = 0; }
    else if (cmd == "brake")         { currentSpeed = 0; targetSpeed = 0; stopCar(); currentDirection="stop"; Serial.println("Brake!"); }
    else if (cmd == "voltage") {
      V = analogRead(Voltage);
      Serial.print("Voltage: "); Serial.print(V * 0.05371); Serial.println(" V");
    }
    else if (cmd == "disable1")      { disableDriver(1); Serial.println("Front Driver Disabled"); }
    else if (cmd == "disable2")      { disableDriver(2); Serial.println("Rear  Driver Disabled"); }
    else if (cmd == "enable1")       { enableDriver(1);  Serial.println("Front Driver Enabled"); }
    else if (cmd == "enable2")       { enableDriver(2);  Serial.println("Rear  Driver Enabled"); }
    else                             { Serial.println("Unknown Command: " + cmd); }
  }
}

// -------------------- 处理手势指令函数 --------------------
void processGestureCommand(int command) {
  switch (command) {
    case 1:  // 前进
      Serial.println("Gesture: Forward");
      currentDirection = "forward";
      targetSpeed = maxSpeed;
      break;
      
    case 2:  // 停止
      Serial.println("Gesture: Stop");
      currentDirection = "stop";
      targetSpeed = 0;
      break;
      
    case 3:  // 左转
      Serial.println("Gesture: Left Turn");
      currentDirection = "left";
      targetSpeed = maxSpeed / 2;  // 转弯速度稍慢
      break;
      
    case 4:  // 右转
      Serial.println("Gesture: Right Turn");
      currentDirection = "right";
      targetSpeed = maxSpeed / 2;  // 转弯速度稍慢
      break;
      
    case 5:  // 后退
      Serial.println("Gesture: Backward");
      currentDirection = "backward";
      targetSpeed = maxSpeed;
      break;
      
    default:
      Serial.println("Unknown gesture command: " + String(command));
      break;
  }
}