// Kredensial Blynk
#define BLYNK_TEMPLATE_ID "TMPL6X5RZv81E"
#define BLYNK_TEMPLATE_NAME "Monitoring Air"
#define BLYNK_AUTH_TOKEN "RG-M80dUaE4-DYJ3TyaUWjfgJ1QQIluT"

#define BLYNK_PRINT Serial
#include <ESP8266WiFi.h>
#include <BlynkSimpleEsp8266.h>

char ssid[] = "y";
char pass[] = "apasih12345";

// =====================================
// PENGATURAN PIN NODEMCU V3 (ESP8266)
// =====================================

// 1. Sensor Air
#define POWER_PIN D1
#define SIGNAL_PIN A0

// 2. Traffic Light LED
#define LED_HIJAU D5
#define LED_KUNING D6
#define LED_MERAH D7

// 3. Tes Lampu LED 1 Langsung Nyala (Pin D3)
#define LAMPU_1_PIN D3

// 4. Sensor Gas MQ-2 & Modul Buzzer 3-Pin (VCC di VU 5V)
#define GAS_PIN D4     // Terhubung ke DO sensor MQ-2
#define BUZZER_PIN D0  // Terhubung ke I/O modul buzzer

// Kalibrasi sensor air
const int NILAI_KERING = 10;
const int NILAI_PENUH = 500;

// Pengaman anti-spam notifikasi
bool sudahNotifAir = false;
bool sudahNotifGas = false;

BlynkTimer timer;

// Fungsi cek sensor gas (Sirine nyaring 5V & mati total saat aman)
void cekSensorGas() {
  int statusGas = digitalRead(GAS_PIN);

  Serial.print("Status Pin Gas (D4): ");
  Serial.print(statusGas);

  if (statusGas == LOW) {
    Serial.println(" -> !!! BAHAYA: GAS TERDETEKSI !!!");
    Blynk.virtualWrite(V3, "BAHAYA GAS!");

    // Aktifkan pin OUTPUT dan bunyikan sirine nyaring di 5V
    pinMode(BUZZER_PIN, OUTPUT);
    tone(BUZZER_PIN, 2800);
    delay(250);
    tone(BUZZER_PIN, 3200);
    delay(250);
    noTone(BUZZER_PIN);

    // Putus jalur arus agar diam total di sela-sela bunyi
    pinMode(BUZZER_PIN, INPUT);

    if (!sudahNotifGas) {
      Blynk.logEvent("bahaya_gas", "PERINGATAN! Terdeteksi kebocoran gas atau asap!");
      sudahNotifGas = true;
    }
  } else {
    Serial.println(" -> Aman");
    noTone(BUZZER_PIN);
    pinMode(BUZZER_PIN, INPUT); // Putus jalur agar buzzer 5V mati total tanpa bunyi bocor
    Blynk.virtualWrite(V3, "Aman");
    sudahNotifGas = false;
  }
}

// Fungsi cek ketinggian air
void bacaKetinggianAir() {
  digitalWrite(POWER_PIN, HIGH);
  delay(20);
  int nilaiSensor = analogRead(SIGNAL_PIN);
  digitalWrite(POWER_PIN, LOW);

  int persentase = map(nilaiSensor, NILAI_KERING, NILAI_PENUH, 0, 100);
  persentase = constrain(persentase, 0, 100);

  if (persentase < 10) {
    digitalWrite(LED_MERAH, LOW);
    digitalWrite(LED_KUNING, LOW);
    digitalWrite(LED_HIJAU, LOW);
    sudahNotifAir = false;
  } else if (persentase < 40) {
    digitalWrite(LED_MERAH, LOW);
    digitalWrite(LED_KUNING, LOW);
    digitalWrite(LED_HIJAU, HIGH);
    sudahNotifAir = false;
  } else if (persentase <= 75) {
    digitalWrite(LED_MERAH, LOW);
    digitalWrite(LED_KUNING, HIGH);
    digitalWrite(LED_HIJAU, LOW);
    sudahNotifAir = false;
  } else {
    digitalWrite(LED_MERAH, HIGH);
    digitalWrite(LED_KUNING, LOW);
    digitalWrite(LED_HIJAU, LOW);

    if (!sudahNotifAir) {
      Blynk.logEvent("air_penuh", "Peringatan! Air sudah mencapai batas penuh!");
      Serial.println(">> NOTIFIKASI AIR PENUH DIKIRIM!");
      sudahNotifAir = true;
    }
  }

  Serial.print("Air: ");
  Serial.print(persentase);
  Serial.println("%");

  Blynk.virtualWrite(V0, nilaiSensor);
  Blynk.virtualWrite(V1, persentase);
}

void setup() {
  Serial.begin(115200);

  // Pin Sensor Air
  pinMode(POWER_PIN, OUTPUT);
  digitalWrite(POWER_PIN, LOW);

  // Pin LED Indikator
  pinMode(LED_HIJAU, OUTPUT);
  pinMode(LED_KUNING, OUTPUT);
  pinMode(LED_MERAH, OUTPUT);
  digitalWrite(LED_HIJAU, LOW);
  digitalWrite(LED_KUNING, LOW);
  digitalWrite(LED_MERAH, LOW);

  // Tes Lampu 1 di D3 langsung menyala sejak awal
  pinMode(LAMPU_1_PIN, OUTPUT);
  digitalWrite(LAMPU_1_PIN, HIGH);

  // Pin Gas & Buzzer (Mati total di awal saat VCC di 5V VU)
  pinMode(GAS_PIN, INPUT);
  pinMode(BUZZER_PIN, INPUT);

  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  timer.setInterval(1000L, cekSensorGas);      // Cek gas tiap 1 detik
  timer.setInterval(3000L, bacaKetinggianAir); // Cek air tiap 3 detik
}

void loop() {
  Blynk.run();
  timer.run();
}