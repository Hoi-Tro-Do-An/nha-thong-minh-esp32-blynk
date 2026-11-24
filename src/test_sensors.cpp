/**********************************************************************************
 * SKETCH TEST CẢM BIẾN (build: env:test_sensors)
 *  - D33 : Cảm biến mưa (AO, ADC1 - dùng chung WiFi OK)
 *  - D26 : HC-SR04 TRIG  |  D27 : HC-SR04 ECHO
 *  - D32 : Cảm biến độ ẩm đất (AO)
 *  - D25 : DS18B20 nhiệt độ nước (OneWire)
 *  - D4  : DHT22 / DHT11 (tự dò)
 *  - D35 : MQ-3 chân DO (digital) - AO không dùng
 *  - D34 : Cảm biến chuyển động PIR (HC-SR501: HIGH = có chuyển động)
 *  - D5 / D18 / D19 / D21 : 4 Relay (IN1..IN4)
 *  - D15 / D12 : Động cơ (2 chân điều hướng)
 *
 *  Module MQ-3 có 2 đầu ra:
 *    AO = analog (0..Vcc) -> cho raw để tính nồng độ
 *    DO = digital qua biến trở so sánh -> chỉ 0 hoặc 1 (vượt ngưỡng hay không)
 *
 * LƯU Ý PHẦN CỨNG:
 *  - Module mưa / đất / MQ đều có 2 chân ra: AO (analog) và DO (digital).
 *    Phải cắm vào AO. Cắm DO thì chân luôn ở mức HIGH = ADC bão hoà 4095.
 *  - GPIO34/35/36/39 là input-only VÀ không có trở kéo nội -> không dùng cho DHT.
 *  - HC-SR04 cần VCC 5V; ECHO ra 5V phải chia áp 1k/2k về <3.3V.
 *  - D12 và D15 là STRAPPING PIN: xem cảnh báo ở phần setup.
 **********************************************************************************/

#include <Arduino.h>
#include <DHT.h>
#include <OneWire.h>
#include <DallasTemperature.h>

// ==========================================
// 1. SƠ ĐỒ CHÂN
// ==========================================
// ----- CẢM BIẾN -----
#define PIN_RAIN        33   // AO cảm biến mưa (ADC1)
#define PIN_TRIG        26   // HC-SR04 Trig (OUTPUT)
#define PIN_ECHO        27   // HC-SR04 Echo (INPUT)
#define PIN_SOIL        32   // AO cảm biến độ ẩm đất
#define PIN_DS18B20     25   // DS18B20 nhiệt độ nước (cần trở 4.7k DATA->3V3)
#define PIN_DHT         4    // DHT DATA (chân 2 chiều, bắt buộc)
#define PIN_MQ          35   // MQ-3 chân DO (digital, 0/1)
#define PIN_PIR         34   // Cảm biến chuyển động PIR (HIGH = có chuyển động)

// ----- CƠ CẤU CHẤP HÀNH -----
// 4 relay (module thường active LOW: LOW = BAT)
#define PIN_RELAY_1     5    // Relay 1
#define PIN_RELAY_2     18   // Relay 2
#define PIN_RELAY_3     19   // Relay 3
#define PIN_RELAY_4     21   // Relay 4
#define PIN_MOTOR_A     15   // Động cơ - chân A (strapping pin!)
#define PIN_MOTOR_B     12   // Động cơ - chân B (strapping pin!)

#define RELAY_ON        LOW
#define RELAY_OFF       HIGH

const int RELAY_PINS[] = {PIN_RELAY_1, PIN_RELAY_2, PIN_RELAY_3, PIN_RELAY_4};
const int RELAY_COUNT  = 4;

// ==========================================
// 2. HẰNG SỐ HIỆU CHUẨN
// ==========================================
#define RAIN_WET_LEVEL      2000   // raw nhỏ hơn -> có mưa

#define SOIL_RAW_DRY        3200   // hiệu chuẩn lại theo đất thực tế
#define SOIL_RAW_WET        1400

#define ULTRASONIC_TIMEOUT_US  30000UL   // ~5 mét

// ==========================================
// 3. DHT: tự dò DHT11 / DHT22
// ==========================================
DHT dht22(PIN_DHT, DHT22);
DHT dht11(PIN_DHT, DHT11);
bool useDht11 = false;

bool readDht(float &tempC, float &hum) {
  DHT &sensor = useDht11 ? dht11 : dht22;
  tempC = sensor.readTemperature();
  hum   = sensor.readHumidity();
  return !isnan(tempC) && !isnan(hum);
}

// ==========================================
// 3. DS18B20 - nhiệt độ nước
// ==========================================
OneWire oneWire(PIN_DS18B20);
DallasTemperature ds18b20(&oneWire);
int dsDeviceCount = 0;

void initDs18b20() {
  ds18b20.begin();
  dsDeviceCount = ds18b20.getDeviceCount();
  ds18b20.setResolution(11);   // 11 bit = 0.125°C, đọc nhanh hơn 12 bit
}

// Trả về DEVICE_DISCONNECTED_C (-127) nếu không đọc được
float readWaterTemp() {
  if (dsDeviceCount == 0) return DEVICE_DISCONNECTED_C;
  ds18b20.requestTemperatures();
  return ds18b20.getTempCByIndex(0);
}

// ==========================================
// 4. ĐỌC ANALOG + CHẨN ĐOÁN
// ==========================================
struct AnalogSample {
  int raw;      // trung bình raw 0-4095
  int mv;       // trung bình mV (đã hiệu chuẩn eFuse)
  int spread;   // max-min raw: chân lơ lửng thường nhiễu, spread lớn
};

AnalogSample readAnalog(int pin) {
  AnalogSample s;
  long sumRaw = 0;
  long sumMv  = 0;
  int mn = 4096;
  int mx = -1;

  for (int i = 0; i < 16; i++) {
    int r = analogRead(pin);
    sumRaw += r;
    sumMv  += analogReadMilliVolts(pin);
    if (r < mn) mn = r;
    if (r > mx) mx = r;
    delay(2);
  }

  s.raw    = (int)(sumRaw / 16);
  s.mv     = (int)(sumMv / 16);
  s.spread = mx - mn;
  return s;
}

// GPIO34..39 là input-only, KHÔNG có trở kéo nội -> test pull-down vô nghĩa
bool hasInternalPull(int pin) {
  return pin < 34;
}

int readMvWithPulldown(int pin) {
  if (!hasInternalPull(pin)) return -1;   // không kéo được

  pinMode(pin, INPUT_PULLDOWN);
  delay(50);
  long sum = 0;
  for (int i = 0; i < 8; i++) {
    sum += analogReadMilliVolts(pin);
    delay(2);
  }
  pinMode(pin, INPUT);
  return (int)(sum / 8);
}

// Chẩn đoán 1 chân analog: lơ lửng / quá áp / ổn
void diagnoseAnalogPin(const char *name, int pin, bool saturationIsNormal) {
  AnalogSample s = readAnalog(pin);
  int mvPull = readMvWithPulldown(pin);

  Serial.printf("  %-11s: %4d mV (spread %3d)", name, s.mv, s.spread);
  if (mvPull >= 0) Serial.printf(" | keo GND %4d mV", mvPull);
  Serial.print(" -> ");

  if (mvPull >= 0 && mvPull < 300) {
    Serial.println(">>> LO LUNG: khong co gi dieu khien chan (dut day / cam sai chan)");
  } else if (s.mv < 30) {
    Serial.println("chan bi keo cung xuong GND");
  } else if (s.mv > 2900) {
    if (saturationIsNormal) {
      Serial.println("bao hoa - binh thuong khi kho");
    } else {
      Serial.println(">>> BÃO HOA: xem lai day dang cam vao AO hay DO");
    }
  } else if (s.spread > 300) {
    Serial.println("nhieu manh - day dai / thieu GND chung");
  } else {
    Serial.println("OK (co tin hieu that)");
  }
}

// Quét mọi chân ADC để xem chân nào thật sự có tín hiệu.
// Cứu cánh khi nghi cắm nhầm chân: rút dây AO ra cắm thử từng chân, xem số nào đổi.
void scanAdcPins() {
  // Chỉ quét chân ADC THẬT SỰ TRỐNG.
  // Đã dùng: 32(dat) 33(mua) 34(PIR) 35(MQ-3) 25(DS18B20) 4(DHT) 26/27(sieu am)
  const int adc1[] = {36, 39};       // ADC1: dùng chung WiFi OK
  const int adc2[] = {14};           // ADC2: chỉ đọc được khi TẮT WiFi

  Serial.println("[QUET ADC1 - dung duoc voi WiFi]");
  for (unsigned i = 0; i < sizeof(adc1) / sizeof(adc1[0]); i++) {
    int pin = adc1[i];
    int mv = 0;
    long sum = 0;
    for (int k = 0; k < 8; k++) { sum += analogReadMilliVolts(pin); delay(2); }
    mv = (int)(sum / 8);
    Serial.printf("  GPIO%-2d : %4d mV%s\n", pin, mv, mv > 2900 ? "  <== BAO HOA" : "");
  }

  Serial.println("[QUET ADC2 - tat WiFi moi doc duoc]");
  for (unsigned i = 0; i < sizeof(adc2) / sizeof(adc2[0]); i++) {
    int pin = adc2[i];
    long sum = 0;
    for (int k = 0; k < 8; k++) { sum += analogReadMilliVolts(pin); delay(2); }
    int mv = (int)(sum / 8);
    Serial.printf("  GPIO%-2d : %4d mV%s\n", pin, mv, mv > 2900 ? "  <== BAO HOA" : "");
  }
}

void diagnoseEchoPin() {
  pinMode(PIN_ECHO, INPUT);
  delay(20);
  AnalogSample s = readAnalog(PIN_ECHO);
  int mvPull = readMvWithPulldown(PIN_ECHO);

  Serial.printf("  ECHO D27   : %4d mV", s.mv);
  if (mvPull >= 0) Serial.printf(" | keo GND %4d mV", mvPull);
  Serial.print(" -> ");

  if (mvPull >= 0 && mvPull < 300) {
    Serial.println(">>> LO LUNG: ECHO chua noi / module chua co nguon");
  } else {
    Serial.println("co tin hieu that");
  }
}

// ==========================================
// 5. SIÊU ÂM
// ==========================================
float readDistanceOnce() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  unsigned long duration = pulseIn(PIN_ECHO, HIGH, ULTRASONIC_TIMEOUT_US);
  if (duration == 0) return -1.0f;

  return (duration * 0.0343f) / 2.0f;   // cm
}

float readDistanceCm() {
  float samples[5];
  int valid = 0;

  for (int i = 0; i < 5; i++) {
    float d = readDistanceOnce();
    if (d > 0) samples[valid++] = d;
    delay(30);
  }

  if (valid == 0) return -1.0f;

  for (int i = 0; i < valid - 1; i++) {
    for (int j = i + 1; j < valid; j++) {
      if (samples[j] < samples[i]) {
        float t = samples[i];
        samples[i] = samples[j];
        samples[j] = t;
      }
    }
  }
  return samples[valid / 2];
}

// ==========================================
// 7. TEST RELAY + ĐỘNG CƠ QUA SERIAL
//    TU DONG: moi 2s chuyen sang relay ke tiep (mac dinh BAT)
//    a = bat/tat che do tu dong
//    1 2 3 4 = bat/tat tung relay (tat che do tu dong)
//    q = tat het relay
//    f = motor tien | b = lui | s = dung
//    t = chay chuoi test tat ca
// ==========================================
bool relayState[RELAY_COUNT] = {false, false, false, false};

// Chế độ tự động chuyển relay mỗi 2 giây
bool autoCycle    = true;
int  autoIdx      = 0;
unsigned long autoLast = 0;
#define AUTO_CYCLE_MS  2000UL

void setRelay(int idx, bool on) {
  if (idx < 0 || idx >= RELAY_COUNT) return;
  relayState[idx] = on;
  digitalWrite(RELAY_PINS[idx], on ? RELAY_ON : RELAY_OFF);
  Serial.printf("  [RELAY %d - D%d] %s\n", idx + 1, RELAY_PINS[idx], on ? "BAT" : "TAT");
}

void setAllRelays(bool on) {
  for (int i = 0; i < RELAY_COUNT; i++) setRelay(i, on);
}

// Gọi liên tục trong loop: cứ 2s tắt hết rồi bật relay kế tiếp
void updateAutoRelay() {
  if (!autoCycle) return;
  if (millis() - autoLast < AUTO_CYCLE_MS) return;
  autoLast = millis();

  setAllRelays(false);
  setRelay(autoIdx, true);
  autoIdx = (autoIdx + 1) % RELAY_COUNT;
}

void setMotor(int dir) {   // 1 = tien, -1 = lui, 0 = dung
  digitalWrite(PIN_MOTOR_A, dir > 0 ? HIGH : LOW);
  digitalWrite(PIN_MOTOR_B, dir < 0 ? HIGH : LOW);
  Serial.printf("  [MOTOR D15/D12] %s\n", dir > 0 ? "TIEN" : (dir < 0 ? "LUI" : "DUNG"));
}

void runHardwareTest() {
  Serial.println("  >>> CHUOI TEST: tung relay -> motor tien -> lui -> dung");
  autoCycle = false;
  for (int i = 0; i < RELAY_COUNT; i++) {
    setRelay(i, true);  delay(800);
    setRelay(i, false); delay(400);
  }
  setMotor(1);  delay(2000);
  setMotor(0);  delay(1000);
  setMotor(-1); delay(2000);
  setMotor(0);
  Serial.println("  >>> XONG CHUOI TEST");
}

void handleSerialCommand() {
  if (!Serial.available()) return;
  char c = Serial.read();
  switch (c) {
    case '1': case '2': case '3': case '4': {
      autoCycle = false;
      int i = c - '1';
      setRelay(i, !relayState[i]);
      break;
    }
    case 'q': autoCycle = false; setAllRelays(false); break;
    case 'a':
      autoCycle = !autoCycle;
      autoLast  = millis();
      autoIdx   = 0;
      Serial.printf("  [AUTO] %s\n", autoCycle ? "BAT - moi 2s chuyen relay" : "TAT");
      break;
    case 'f': setMotor(1); break;
    case 'b': setMotor(-1); break;
    case 's': setMotor(0); break;
    case 't': runHardwareTest(); break;
    case '\r': case '\n': break;
    default: break;
  }
}

// ==========================================
// 8. SETUP / LOOP
// ==========================================
void setup() {
  Serial.begin(115200);
  delay(1500);   // chờ Serial Monitor bắt kịp để không mất banner

  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  digitalWrite(PIN_TRIG, LOW);

  pinMode(PIN_RAIN, INPUT);
  pinMode(PIN_SOIL, INPUT);
  pinMode(PIN_MQ, INPUT);
  pinMode(PIN_PIR, INPUT);
  analogSetAttenuation(ADC_11db);
  analogReadResolution(12);

  // 4 relay + động cơ
  for (int i = 0; i < RELAY_COUNT; i++) {
    pinMode(RELAY_PINS[i], OUTPUT);
    digitalWrite(RELAY_PINS[i], RELAY_OFF);   // mặc định tắt
  }
  pinMode(PIN_MOTOR_A, OUTPUT);
  pinMode(PIN_MOTOR_B, OUTPUT);
  digitalWrite(PIN_MOTOR_A, LOW);
  digitalWrite(PIN_MOTOR_B, LOW);

  dht22.begin();
  dht11.begin();
  initDs18b20();

  Serial.println();
  Serial.println("=======================================================");
  Serial.println("        TEST CAM BIEN - NHA THONG MINH ESP32           ");
  Serial.println("=======================================================");
  Serial.println("D33=Mua | D26=Trig D27=Echo | D32=Dat | D25=DS18B20");
  Serial.println("D4=DHT | D35=MQ-3(DO) | D34=PIR | Relay D5/D18/D19/D21 | Motor D15/D12");
  Serial.println();

  // Cảnh báo strapping pin: D12 LOW lúc boot = flash voltage 1.8V -> treo board
  Serial.println("[CANH BAO] D12/D15 la strapping pin. Neu dong co keo D12 xuong LOW");
  Serial.println("           ngay luc boot, board se khong khoi dong. Xem cuoi file.");
  Serial.println();

  scanAdcPins();
  Serial.println();

  Serial.println("[CHAN DOAN] Chan co tin hieu that hay dang lo lung?");
  diagnoseAnalogPin("Mua (D33)",  PIN_RAIN, true);
  diagnoseAnalogPin("Dat (D32)",  PIN_SOIL, false);
  diagnoseEchoPin();

  // MQ-3 chân DO: chỉ 0/1, xem mức hiện tại + có đổi khi có cồn không
  {
    pinMode(PIN_MQ, INPUT);
    delay(20);
    int d = digitalRead(PIN_MQ);
    Serial.printf("  MQ-3 D35   : DO = %d (%s)\n", d,
                  d == HIGH ? "chua vuot nguong" : "DANG VUOT NGUONG (co con)");
  }

  // PIR: OUT = HIGH khi phát hiện chuyển động
  {
    pinMode(PIN_PIR, INPUT);
    delay(20);
    int p = digitalRead(PIN_PIR);
    Serial.printf("  PIR  D34   : OUT = %d (%s)\n", p,
                  p == HIGH ? "CO CHUYEN DONG" : "khong co chuyen dong");
  }

  // DS18B20: in số lượng cảm biến tìm thấy trên bus OneWire
  if (dsDeviceCount > 0) {
    Serial.printf("  DS18B20 D25: tim thay %d cam bien tren bus OneWire\n", dsDeviceCount);
  } else {
    Serial.println("  DS18B20 D25: >>> KHONG TIM THAY <<< kiem tra tro 4.7k DATA->3V3, 3V3, GND");
  }

  // Dò loại DHT: thử DHT22 trước, không được thì chuyển DHT11
  float t, h;
  bool ok = false;
  for (int i = 0; i < 3 && !ok; i++) {
    ok = readDht(t, h);
    delay(2500);
  }
  if (!ok) {
    useDht11 = true;
    for (int i = 0; i < 3 && !ok; i++) {
      ok = readDht(t, h);
      delay(2500);
    }
  }
  if (ok) {
    Serial.printf("  DHT (D4)   : OK - %s | %.1f C | %.1f %%RH\n",
                  useDht11 ? "DHT11" : "DHT22", t, h);
  } else {
    Serial.println("  DHT (D4)   : FAIL ca DHT22 lan DHT11 -> kiem tra 3V3, GND, tro keo 10k");
  }

  Serial.println("-------------------------------------------------------");
  Serial.println("MQ-3 can warm-up 2-3 phut (burn-in 24h de on dinh).");
  Serial.println("-------------------------------------------------------");
  Serial.println("[LENH] a = bat/tat auto 2s | 1/2/3/4 = bat/tat tung relay");
  Serial.println("       q = tat het | f = motor tien | b = lui | s = dung | t = test tat ca");
  Serial.println("-------------------------------------------------------");

  delay(1500);
}

void loop() {
  // ---------- 1. Cảm biến mưa ----------
  AnalogSample rain = readAnalog(PIN_RAIN);
  bool isRaining = (rain.raw < RAIN_WET_LEVEL);

  // ---------- 2. Siêu âm ----------
  float distance = readDistanceCm();

  // ---------- 3. Độ ẩm đất ----------
  AnalogSample soil = readAnalog(PIN_SOIL);
  int soilPercent = map(soil.raw, SOIL_RAW_DRY, SOIL_RAW_WET, 0, 100);
  soilPercent = constrain(soilPercent, 0, 100);

  // ---------- 4. DS18B20 nhiệt độ nước ----------
  float waterTemp = readWaterTemp();

  // ---------- 5. DHT ----------
  float airTemp, airHum;
  bool dhtOk = readDht(airTemp, airHum);

  // ---------- 6. MQ-3 (chân DO: chỉ 0/1) ----------
  int mqDigital = digitalRead(PIN_MQ);

  // ---------- 7. PIR (chân OUT: HIGH = có chuyển động) ----------
  int pirDigital = digitalRead(PIN_PIR);

  // ---------- In kết quả ----------
  Serial.println("----------------- DOC CAM BIEN -----------------");

  Serial.printf("Mua     (D33) : raw=%4d | %4d mV | %s\n",
                rain.raw, rain.mv, isRaining ? ">>> CO MUA <<<" : "TANH");

  if (distance < 0) {
    Serial.printf("Sieu am (D26/27): KHONG CO ECHO | ECHO muc %d\n",
                  digitalRead(PIN_ECHO));
  } else {
    Serial.printf("Sieu am (D26/27): %.1f cm\n", distance);
  }

  Serial.printf("Dat     (D32) : raw=%4d | %4d mV | do am = %d%%\n",
                soil.raw, soil.mv, soilPercent);

  if (waterTemp == DEVICE_DISCONNECTED_C) {
    Serial.println("Nuoc   (D25)  : >>> LOI DOC (kiem tra tro 4.7k / day)");
  } else {
    Serial.printf("Nuoc   (D25)  : %.2f C\n", waterTemp);
  }

  if (dhtOk) {
    Serial.printf("%-5s   (D4)  : %.1f C | %.1f %%RH\n",
                  useDht11 ? "DHT11" : "DHT22", airTemp, airHum);
  } else {
    Serial.println("DHT      (D4)  : >>> LOI DOC <<<");
  }

  Serial.printf("MQ-3    (D35) : DO = %d | %s\n",
                mqDigital,
                mqDigital == HIGH ? "chua vuot nguong" : ">>> VUOT NGUONG (co con) <<<");

  Serial.printf("PIR     (D34) : OUT = %d | %s\n",
                pirDigital,
                pirDigital == HIGH ? ">>> CO CHUYEN DONG <<<" : "khong co chuyen dong");

  Serial.printf("Relay (D5/D18/D19/D21): %d %d %d %d | Motor D15/D12: %s\n",
                relayState[0], relayState[1], relayState[2], relayState[3],
                digitalRead(PIN_MOTOR_A) && digitalRead(PIN_MOTOR_B) ? "PHANH"
                    : (digitalRead(PIN_MOTOR_A) ? "TIEN"
                    : (digitalRead(PIN_MOTOR_B) ? "LUI" : "DUNG")));

  Serial.println("------------------------------------------------");
  Serial.println();

  // Chờ 2s nhưng vẫn nhận lệnh Serial và chạy auto relay trong lúc chờ
  unsigned long t0 = millis();
  while (millis() - t0 < 2000) {
    handleSerialCommand();
    updateAutoRelay();
    delay(10);
  }
}
