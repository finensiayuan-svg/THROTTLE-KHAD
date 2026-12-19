#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ===============================
// KONFIGURASI PIN
// ===============================

const int POT_PIN = 34;
const int BUZZER_PIN = 25;

const int OLED_SDA = 21;
const int OLED_SCL = 22;

// ===============================
// KONFIGURASI OLED
// ===============================

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1

Adafruit_SSD1306 display(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  &Wire,
  OLED_RESET
);

// ===============================
// KONSTANTA SISTEM
// ===============================

const int ADC_MAX = 4095;

const float MAX_THROTTLE = 100.0;
const float MAX_CURRENT = 30.0;

const float OVER_CURRENT_LIMIT = 25.0;
const float RESET_CURRENT_LIMIT = 22.0;

const float DEADZONE_LOW = 2.0;
const float DEADZONE_HIGH = 98.0;

// Waktu pembaruan
const unsigned long DISPLAY_INTERVAL = 200;
const unsigned long BUZZER_INTERVAL = 250;

// Pengaturan respons arus
const float CURRENT_RESPONSE_TIME = 350.0;

// Pengaturan buzzer
const int BUZZER_FREQUENCY = 2000;

// ===============================
// VARIABEL
// ===============================

float throttle = 0.0;
float filteredThrottle = 0.0;

float targetCurrent = 0.0;
float batteryCurrent = 0.0;

bool overCurrent = false;
bool buzzerState = false;

unsigned long previousDisplay = 0;
unsigned long previousBuzzer = 0;
unsigned long previousCurrent = 0;

unsigned long buzzerStart = 0;

// ===============================
// SETUP
// ===============================

void setup() {

  Serial.begin(115200);

  pinMode(POT_PIN, INPUT);

  // Inisialisasi ADC
  analogReadResolution(12);

  // Inisialisasi I2C
  Wire.begin(OLED_SDA, OLED_SCL);

  // Inisialisasi OLED
  if (!display.begin(
    SSD1306_SWITCHCAPVCC,
    0x3C
  )) {
    Serial.println("OLED tidak ditemukan!");
    while (true) {
      delay(100);
    }
  }

  // Inisialisasi buzzer PWM
  ledcAttach(BUZZER_PIN, BUZZER_FREQUENCY, 8);
  ledcWriteTone(BUZZER_PIN, 0);

  // Tampilan awal
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(15, 20);
  display.println("ECO-THROTTLE");
  display.setCursor(20, 35);
  display.println("SYSTEM READY");
  display.display();

  previousCurrent = millis();

  Serial.println("ECO-THROTTLE STARTED");
}

// ===============================
// MEMBACA THROTTLE
// ===============================

void readThrottle() {

  const int SAMPLE_COUNT = 10;

  long total = 0;

  for (int i = 0; i < SAMPLE_COUNT; i++) {
    total += analogRead(POT_PIN);
  }

  float adcValue = total / (float)SAMPLE_COUNT;

  float rawPercent = (adcValue / ADC_MAX) * 100.0;

  // Deadzone bawah
  if (rawPercent <= DEADZONE_LOW) {
    rawPercent = 0;
  }

  // Deadzone atas
  else if (rawPercent >= DEADZONE_HIGH) {
    rawPercent = 100;
  }

  // Filter throttle
  const float FILTER_FACTOR = 0.25;

  filteredThrottle +=
    FILTER_FACTOR * (rawPercent - filteredThrottle);

  throttle = constrain(
    filteredThrottle,
    0.0,
    100.0
  );
}

// ===============================
// MENGHITUNG ARUS BATERAI
// ===============================

void calculateCurrent() {

  unsigned long currentTime = millis();

  float deltaTime = currentTime - previousCurrent;

  previousCurrent = currentTime;

  // Target arus berdasarkan throttle
  targetCurrent = (throttle / 100.0) * MAX_CURRENT;

  // Efek kenaikan dan penurunan arus bertahap
  float alpha = deltaTime /
    (CURRENT_RESPONSE_TIME + deltaTime);

  batteryCurrent +=
    alpha * (targetCurrent - batteryCurrent);

  // Memastikan arus menjadi nol saat throttle dilepas
  if (throttle == 0.0 && batteryCurrent < 0.05) {
    batteryCurrent = 0.0;
  }
}

// ===============================
// DETEKSI OVER CURRENT
// ===============================

void checkOverCurrent() {

  // Alarm menyala jika arus lebih dari 25 A
  if (!overCurrent &&
      batteryCurrent > OVER_CURRENT_LIMIT) {

    overCurrent = true;
  }

  // Alarm mati jika arus turun di bawah 22 A
  else if (overCurrent &&
           batteryCurrent < RESET_CURRENT_LIMIT) {

    overCurrent = false;
  }
}

// ===============================
// MENGATUR BUZZER
// ===============================

void controlBuzzer() {

  unsigned long currentTime = millis();

  if (!overCurrent) {

    buzzerState = false;

    ledcWriteTone(BUZZER_PIN, 0);

    return;
  }

  if (currentTime - previousBuzzer >= BUZZER_INTERVAL) {

    previousBuzzer = currentTime;

    buzzerState = !buzzerState;

    if (buzzerState) {
      ledcWriteTone(
        BUZZER_PIN,
        BUZZER_FREQUENCY
      );
    } else {
      ledcWriteTone(BUZZER_PIN, 0);
    }
  }
}

// ===============================
// MENAMPILKAN DATA OLED
// ===============================

void updateOLED() {

  unsigned long currentTime = millis();

  if (currentTime - previousDisplay < DISPLAY_INTERVAL) {
    return;
  }

  previousDisplay = currentTime;

  display.clearDisplay();

  // Judul
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("ECO-THROTTLE");

  display.drawLine(0, 10, 127, 10, SSD1306_WHITE);

  // Persentase throttle
  display.setCursor(0, 14);
  display.print("THROTTLE:");

  display.setTextSize(2);
  display.setCursor(0, 25);
  display.print(throttle, 0);
  display.print("%");

  // Bar throttle
  display.drawRect(75, 28, 48, 10, SSD1306_WHITE);

  int barWidth = map(
    (int)throttle,
    0,
    100,
    0,
    44
  );

  display.fillRect(
    77,
    30,
    barWidth,
    6,
    SSD1306_WHITE
  );

  // Arus baterai
  display.setTextSize(1);
  display.setCursor(0, 47);
  display.print("CURRENT:");

  display.print(batteryCurrent, 1);
  display.print(" A");

  // Peringatan
  if (overCurrent) {

    if ((currentTime / 400) % 2 == 0) {

      display.fillRect(
        0, 56, 128, 8, SSD1306_WHITE
      );

      display.setTextColor(SSD1306_BLACK);
      display.setCursor(29, 56);
      display.print("OVER CURRENT");

      display.setTextColor(SSD1306_WHITE);
    }

  } else {

    display.setCursor(0, 56);
    display.print("STATUS: NORMAL");
  }

  display.display();
}

// ===============================
// PROGRAM UTAMA
// ===============================

void loop() {

  readThrottle();

  calculateCurrent();

  checkOverCurrent();

  controlBuzzer();

  updateOLED();
}