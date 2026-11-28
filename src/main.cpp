#define BLYNK_TEMPLATE_ID "TMPL6V0T5IG_N"
#define BLYNK_TEMPLATE_NAME "Smart Parking System"
#define BLYNK_AUTH_TOKEN "2LcjFHTqUSOsTGPOuDTG2IFr7pymig5A"

#define AUTO_SLOT_SIMULATION true

#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ESP32Servo.h>

void updateOLED(String statusMsg, int emptySlots);
void updateLEDs();
void setupWiFi();
void reconnectMQTT();
void publishParkingData(const char* eventType);
void sendDataToBlynk();
void mqttCallback(char* topic, byte* payload, unsigned int length);
bool occupyNextFreeSlot();
bool releaseOccupiedSlot();
void handleCarEntry(bool isRemote = false);
void handleCarExit(bool isRemote = false);
void buzzerBeepShort();
void buzzerBeepLong();
void buzzerBeepDouble();
void delayAndKeepAlive(unsigned long ms);

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// ================= THÔNG TIN WI-FI & MQTT =================
const char* ssid = "Wokwi-GUEST";
const char* password = "";

const char* mqtt_server   = "o96119fd.ala.us-east-1.emqxsl.com";
const int   mqtt_port     = 8883;
const char* mqtt_user     = "esp32_user";
const char* mqtt_password = "Parking123";

const char* topic_data    = "smartparking/data";
const char* topic_control = "smartparking/control";

WiFiClientSecure espClient;
PubSubClient mqttClient(espClient);

// Chân điều khiển Servo
#define SERVO_ENTRY_PIN 18
#define SERVO_EXIT_PIN  19

// Chân Cảm biến Cổng
#define IR_ENTRY_PIN    13
#define IR_EXIT_PIN     14

// Chân Cảm biến 3 Ô đỗ (Switch / LM393 DO: Mức LOW khi có xe)
#define SLOT1_PIN       23
#define SLOT2_PIN       32
#define SLOT3_PIN       33

// Chân LED và Còi
#define LED_GREEN       25
#define LED_RED         26
#define BUZZER_PIN      27

#define GATE_SENSOR_ACTIVE HIGH

Servo servoEntry;
Servo servoExit;

int totalSlots = 3;
int availableSlots = 3;
int occupiedSlots = 0;
int lastOccupied = -1;
unsigned long lastMqttPublish = 0;
unsigned long lastRemoteCmdTime = 0; // Chống nhận đúp lệnh mở cổng

// Biến lưu trạng thái trước đó của cảm biến cổng để bắt sườn xung (chỉ kích 1 lần)
int lastEntrySensorState = !GATE_SENSOR_ACTIVE;
int lastExitSensorState  = !GATE_SENSOR_ACTIVE;

// Mảng lưu trạng thái 3 ô đỗ: true = Có xe, false = Trống
bool slotOccupied[3] = {false, false, false};

// ================= HÀM ĐIỀU KHIỂN CÒI (KHÔNG XUNG ĐỘT SERVO) =================
// Dùng hàm băm xung phần mềm để tạo tần số cho còi Wokwi kêu mà KHÔNG đụng đến Timer của Servo
void playTone(int freq, int durationMs) {
  int halfPeriodUs = 1000000 / (freq * 2);
  unsigned long cycles = (unsigned long)freq * durationMs / 1000;
  for (unsigned long i = 0; i < cycles; i++) {
    digitalWrite(BUZZER_PIN, HIGH);
    delayMicroseconds(halfPeriodUs);
    digitalWrite(BUZZER_PIN, LOW);
    delayMicroseconds(halfPeriodUs);
  }
}

void buzzerBeepShort() {
  playTone(2000, 100); // Bíp thanh 2000Hz trong 100ms
}

void buzzerBeepLong() {
  playTone(1000, 450); // Bíp trầm 1000Hz trong 450ms khi bãi đầy
}

void buzzerBeepDouble() {
  playTone(1500, 100); // Bíp nhịp 1
  delay(80);
  playTone(1500, 100); // Bíp nhịp 2
}

// Chờ không chặn luồng mạng: vừa delay vừa duy trì xử lý gói tin MQTT & Blynk
void delayAndKeepAlive(unsigned long ms) {
  unsigned long start = millis();
  while (millis() - start < ms) {
    if (mqttClient.connected()) {
      mqttClient.loop();
    }
    if (Blynk.connected()) {
      Blynk.run();
    }
    delay(10);
  }
}

// ================= KHỞI TẠO HỆ THỐNG =================
void setup() {
  Serial.begin(115200);

  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);

  servoEntry.setPeriodHertz(50);
  servoExit.setPeriodHertz(50);

  servoEntry.attach(SERVO_ENTRY_PIN, 500, 2400);
  servoExit.attach(SERVO_EXIT_PIN, 500, 2400);

  servoEntry.write(0);
  servoExit.write(0);

  // Kéo trở nội bộ cho chân cảm biến cổng để chống nhiễu thả nổi gây tự mở barie
  #if GATE_SENSOR_ACTIVE == HIGH
    pinMode(IR_ENTRY_PIN, INPUT_PULLDOWN);
    pinMode(IR_EXIT_PIN, INPUT_PULLDOWN);
  #else
    pinMode(IR_ENTRY_PIN, INPUT_PULLUP);
    pinMode(IR_EXIT_PIN, INPUT_PULLUP);
  #endif

  // Đọc trạng thái ban đầu lúc khởi động
  lastEntrySensorState = digitalRead(IR_ENTRY_PIN);
  lastExitSensorState  = digitalRead(IR_EXIT_PIN);

  pinMode(SLOT1_PIN, INPUT_PULLUP);
  pinMode(SLOT2_PIN, INPUT_PULLUP);
  pinMode(SLOT3_PIN, INPUT_PULLUP);

  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_RED, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  updateLEDs();
  digitalWrite(BUZZER_PIN, LOW);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED init failed");
  }

  display.clearDisplay();
  display.setTextColor(WHITE);
  display.setTextSize(1);
  display.setCursor(15, 20);
  display.println("HE THONG BAI XE");
  display.setCursor(25, 35);
  display.println("SAN SANG...");
  display.display();

  setupWiFi();
  Serial.println("Dang ket noi Blynk...");

  Blynk.config(BLYNK_AUTH_TOKEN);
  if (Blynk.connect(5000)) {
    Serial.println("Blynk da ket noi!");
  } else {
    Serial.println("Blynk chua ket noi!");
  }

  espClient.setInsecure();
  mqttClient.setServer(mqtt_server, mqtt_port);
  mqttClient.setCallback(mqttCallback);
  mqttClient.setBufferSize(512);

  reconnectMQTT();
  lastOccupied = occupiedSlots;
  publishParkingData("SYSTEM_BOOT");

  updateOLED("SMART PARKING", availableSlots);
}

// ================= VÒNG LẶP CHÍNH =================
void loop() {
  if (!mqttClient.connected()) {
    reconnectMQTT();
  }
  mqttClient.loop();

  if (!Blynk.connected()) {
    Blynk.connect(1000);
  }
  Blynk.run();

  // Đọc từ cảm biến vật lý ở 3 ô đỗ (khi dùng trên sa bàn thật) kèm lọc chống dội 300ms
  if (!AUTO_SLOT_SIMULATION) {
    bool s1 = (digitalRead(SLOT1_PIN) == LOW);
    bool s2 = (digitalRead(SLOT2_PIN) == LOW);
    bool s3 = (digitalRead(SLOT3_PIN) == LOW);

    if (s1 != slotOccupied[0] || s2 != slotOccupied[1] || s3 != slotOccupied[2]) {
      delayAndKeepAlive(300); // Chống dội 300ms cho ô đỗ
      s1 = (digitalRead(SLOT1_PIN) == LOW);
      s2 = (digitalRead(SLOT2_PIN) == LOW);
      s3 = (digitalRead(SLOT3_PIN) == LOW);

      slotOccupied[0] = s1;
      slotOccupied[1] = s2;
      slotOccupied[2] = s3;
      occupiedSlots = (s1 ? 1 : 0) + (s2 ? 1 : 0) + (s3 ? 1 : 0);
      availableSlots = totalSlots - occupiedSlots;
      if (availableSlots < 0) availableSlots = 0;

      if (occupiedSlots != lastOccupied) {
        lastOccupied = occupiedSlots;
        updateLEDs();
        updateOLED("SMART PARKING", availableSlots);
        publishParkingData("SLOT_CHANGED");
      }
    }
  }

  // Gửi heartbeat định kỳ 30 giây
  if (millis() - lastMqttPublish > 30000) {
    lastMqttPublish = millis();
    publishParkingData("HEARTBEAT");
  }

  // ==========================================
  // 1. CẢM BIẾN CỔNG VÀO (Bắt sườn xung + Chống dội 50ms)
  // ==========================================
  int currentEntryState = digitalRead(IR_ENTRY_PIN);
  if (currentEntryState == GATE_SENSOR_ACTIVE && lastEntrySensorState != GATE_SENSOR_ACTIVE) {
    delayAndKeepAlive(50);
    if (digitalRead(IR_ENTRY_PIN) == GATE_SENSOR_ACTIVE) {
      handleCarEntry(false);
    }
  }
  lastEntrySensorState = currentEntryState;

  // ==========================================
  // 2. CẢM BIẾN CỔNG RA (Bắt sườn xung + Chống dội 50ms)
  // ==========================================
  int currentExitState = digitalRead(IR_EXIT_PIN);
  if (currentExitState == GATE_SENSOR_ACTIVE && lastExitSensorState != GATE_SENSOR_ACTIVE) {
    delayAndKeepAlive(50);
    if (digitalRead(IR_EXIT_PIN) == GATE_SENSOR_ACTIVE) {
      handleCarExit(false);
    }
  }
  lastExitSensorState = currentExitState;

  delay(50);
}

// ================= XỬ LÝ XE VÀO CỔNG =================
void handleCarEntry(bool isRemote) {
  if (isRemote) {
    if (millis() - lastRemoteCmdTime < 3000) return;
    lastRemoteCmdTime = millis();
  }

  Serial.printf("[CONG VAO] %s - Cho trong hien tai: %d/3\n", isRemote ? "Lenh tu xa" : "Phat hien xe", availableSlots);

  if (availableSlots > 0) {
    buzzerBeepShort();
    servoEntry.write(90);
    updateOLED("XE DANG VAO...", availableSlots);
    publishParkingData("GATE_ENTRY_OPEN");

    delayAndKeepAlive(2000);
    servoEntry.write(0);

    // Tự động tắt nút Manual Gate (V5) về OFF trên Blynk để tránh lặp lệnh
    if (isRemote && Blynk.connected()) {
      Blynk.virtualWrite(V5, 0);
    }

    // Tự động gán xe vào ô trống gần nhất (Slot 1 -> 2 -> 3)
    if (AUTO_SLOT_SIMULATION) {
      occupyNextFreeSlot();
      lastOccupied = occupiedSlots;
      updateLEDs();
      publishParkingData("SLOT_CHANGED");
    }

    publishParkingData("GATE_ENTRY_CLOSED");
    updateOLED("SMART PARKING", availableSlots);

    if (!isRemote) {
      unsigned long waitStart = millis();
      while (digitalRead(IR_ENTRY_PIN) == GATE_SENSOR_ACTIVE && (millis() - waitStart < 3000)) {
        delayAndKeepAlive(50);
      }
      lastEntrySensorState = digitalRead(IR_ENTRY_PIN);
      delayAndKeepAlive(300);
    }
  } else {
    Serial.println("[CONG VAO] Tu choi: BAI DA FULL!");
    buzzerBeepLong();
    updateOLED("BAI XE DA FULL!", 0);
    updateLEDs();
    publishParkingData("GATE_ENTRY_BLOCKED_FULL");

    if (isRemote) {
      // Mở cổng khẩn cấp VIP khi bãi đầy
      servoEntry.write(90);
      updateOLED("MO KHAN CAP!", 0);
      publishParkingData("GATE_ENTRY_OPEN");
      delayAndKeepAlive(2000);
      servoEntry.write(0);
      if (Blynk.connected()) {
        Blynk.virtualWrite(V5, 0);
      }
      publishParkingData("GATE_ENTRY_CLOSED");
    } else {
      unsigned long waitStart = millis();
      while (digitalRead(IR_ENTRY_PIN) == GATE_SENSOR_ACTIVE && (millis() - waitStart < 3000)) {
        delayAndKeepAlive(50);
      }
      lastEntrySensorState = digitalRead(IR_ENTRY_PIN);
      delayAndKeepAlive(500);
    }
    updateOLED("SMART PARKING", availableSlots);
  }
}

// ================= XỬ LÝ XE RA CỔNG =================
void handleCarExit(bool isRemote) {
  if (isRemote) {
    if (millis() - lastRemoteCmdTime < 3000) return;
    lastRemoteCmdTime = millis();
  }

  Serial.printf("[CONG RA] %s - Xe dang do: %d | Cho trong: %d/3\n", isRemote ? "Lenh tu xa" : "Phat hien xe", occupiedSlots, availableSlots);

  if (occupiedSlots > 0) {
    buzzerBeepShort();
    servoExit.write(90);
    updateOLED("XE DANG RA...", availableSlots);
    publishParkingData("GATE_EXIT_OPEN");

    delayAndKeepAlive(2000);
    servoExit.write(0);

    // Tự động giải phóng 1 ô đang có xe
    if (AUTO_SLOT_SIMULATION) {
      releaseOccupiedSlot();
      lastOccupied = occupiedSlots;
      updateLEDs();
      publishParkingData("SLOT_CHANGED");
    }

    publishParkingData("GATE_EXIT_CLOSED");
    updateOLED("SMART PARKING", availableSlots);

    if (!isRemote) {
      unsigned long waitStart = millis();
      while (digitalRead(IR_EXIT_PIN) == GATE_SENSOR_ACTIVE && (millis() - waitStart < 3000)) {
        delayAndKeepAlive(50);
      }
      lastExitSensorState = digitalRead(IR_EXIT_PIN);
      delayAndKeepAlive(300);
    }
  } else {
    Serial.println("[CONG RA] Tu choi: BAI DANG TRONG, khong co xe de ra!");
    buzzerBeepDouble();
    updateOLED("BAI DANG TRONG!", availableSlots);
    publishParkingData("GATE_EXIT_BLOCKED_EMPTY");

    if (!isRemote) {
      unsigned long waitStart = millis();
      while (digitalRead(IR_EXIT_PIN) == GATE_SENSOR_ACTIVE && (millis() - waitStart < 3000)) {
        delayAndKeepAlive(50);
      }
      lastExitSensorState = digitalRead(IR_EXIT_PIN);
      delayAndKeepAlive(500);
    }
    updateOLED("SMART PARKING", availableSlots);
  }
}

// ================= HÀM TỰ ĐỘNG PHÂN BỔ Ô ĐỖ =================
bool occupyNextFreeSlot() {
  for (int i = 0; i < 3; i++) {
    if (!slotOccupied[i]) {
      slotOccupied[i] = true;
      occupiedSlots++;
      availableSlots = totalSlots - occupiedSlots;
      Serial.printf("[AUTO SLOT] Xe da vao vi tri Slot %d (Tong xe: %d, Con trong: %d)\n", i + 1, occupiedSlots, availableSlots);
      return true;
    }
  }
  return false;
}

bool releaseOccupiedSlot() {
  for (int i = 0; i < 3; i++) {
    if (slotOccupied[i]) {
      slotOccupied[i] = false;
      occupiedSlots--;
      availableSlots = totalSlots - occupiedSlots;
      Serial.printf("[AUTO SLOT] Xe da roi khoi Slot %d (Tong xe: %d, Con trong: %d)\n", i + 1, occupiedSlots, availableSlots);
      return true;
    }
  }
  return false;
}

// ================= CẬP NHẬT ĐÈN CHỈ BÁO LED =================
void updateLEDs() {
  if (availableSlots == 0) {
    digitalWrite(LED_RED, HIGH);
    digitalWrite(LED_GREEN, LOW);
  } else {
    digitalWrite(LED_RED, LOW);
    digitalWrite(LED_GREEN, HIGH);
  }
}

// ================= CẬP NHẬT MÀN HÌNH OLED =================
void updateOLED(String statusMsg, int emptySlots) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(10, 0);
  display.println(statusMsg);
  display.drawLine(0, 10, 128, 10, WHITE);

  display.setTextSize(2);
  display.setCursor(10, 20);
  display.print("TRONG: ");
  display.print(emptySlots);
  display.print("/3");

  display.setTextSize(1);
  display.setCursor(0, 48);
  display.print("S1:");
  display.print(slotOccupied[0] ? "[X] " : "[ ] ");
  display.print("S2:");
  display.print(slotOccupied[1] ? "[X] " : "[ ] ");
  display.print("S3:");
  display.print(slotOccupied[2] ? "[X]" : "[ ]");

  display.display();
}

// ================= ĐỒNG BỘ CLOUD (BLYNK & MQTT) =================
void sendDataToBlynk() {
  if (Blynk.connected()) {
    Blynk.virtualWrite(V1, availableSlots);
    Blynk.virtualWrite(V2, slotOccupied[0] ? 1 : 0);
    Blynk.virtualWrite(V3, slotOccupied[1] ? 1 : 0);
    Blynk.virtualWrite(V4, slotOccupied[2] ? 1 : 0);
  }
}

void publishParkingData(const char* eventType) {
  sendDataToBlynk();

  if (!mqttClient.connected()) return;

  JsonDocument doc;
  doc["event"]           = eventType;
  doc["total_slots"]     = totalSlots;
  doc["available_slots"] = availableSlots;
  doc["occupied_slots"]  = occupiedSlots;
  doc["slot1"]           = slotOccupied[0];
  doc["slot2"]           = slotOccupied[1];
  doc["slot3"]           = slotOccupied[2];

  char jsonBuffer[300];
  serializeJson(doc, jsonBuffer);

  mqttClient.publish(topic_data, jsonBuffer);
  Serial.print("[MQTT PUBLISH] -> ");
  Serial.println(jsonBuffer);
}

// ================= CÁC HÀM XỬ LÝ WI-FI & MQTT =================
void setupWiFi() {
  Serial.print("Dang ket noi WiFi: ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi da ket noi!");
  Serial.print("IP ESP32: ");
  Serial.println(WiFi.localIP());
}

void reconnectMQTT() {
  while (!mqttClient.connected()) {
    Serial.print("Dang ket noi MQTT EMQX...");
    String clientId = "ESP32_SmartParking_" + String(random(0xffff), HEX);
    if (mqttClient.connect(clientId.c_str(), mqtt_user, mqtt_password)) {
      Serial.println(" THANH CONG!");
      mqttClient.subscribe(topic_control);
      Serial.print("Da subscribe kenh dieu khien: ");
      Serial.println(topic_control);
    } else {
      Serial.print(" That bai, ma loi rc=");
      Serial.print(mqttClient.state());
      Serial.println(" Thu lai sau 3 giay...");
      delay(3000);
    }
  }
}

// ================= ĐIỀU KHIỂN TỪ XA QUA MQTT =================
void mqttCallback(char* topic, byte* payload, unsigned int length) {
  String message = "";
  for (unsigned int i = 0; i < length; i++) {
    message += (char)payload[i];
  }
  Serial.print("[MQTT RECEIVE] Topic: ");
  Serial.print(topic);
  Serial.print(" | Noi dung: ");
  Serial.println(message);

  if (message.indexOf("OPEN_ENTRY") != -1 || message.indexOf("FORCE_ENTRY_OPEN") != -1 || message.indexOf("FORCE_GATE_OPEN") != -1) {
    handleCarEntry(true);
  } 
  else if (message.indexOf("OPEN_EXIT") != -1 || message.indexOf("FORCE_EXIT_OPEN") != -1) {
    handleCarExit(true);
  }
}

// ================= ĐIỀU KHIỂN TỪ XA QUA BLYNK APP =================
BLYNK_CONNECTED() {
  Serial.println("[BLYNK] Da ket noi thanh cong!");
  sendDataToBlynk();
}

// Nút bấm mở Cổng Vào trên Blynk (Datastream V5)
BLYNK_WRITE(V5) {
  int value = param.asInt();
  Serial.printf("[BLYNK] Nhan lenh mo cong Vao (V5): %d\n", value);
  if (value == 1) {
    handleCarEntry(true);
  }
}