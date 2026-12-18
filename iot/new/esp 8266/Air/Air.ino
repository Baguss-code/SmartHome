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
// PENGATURAN PIN NODEMCU V3
// =====================================

// 1. Sensor Air
#define POWER_PIN D1
#define SIGNAL_PIN A0

// 2. Traffic Light LED
#define LED_HIJAU D5
#define LED_KUNING D6
#define LED_MERAH D7

// 3. Relay Smart Kipas
#define RELAY_KIPAS D2

// 4. Lampu di Pin D3 (Dikontrol via Blynk V4)
#define LAMPU_D3_PIN D3

// 5. Sensor Gas MQ-2 & Modul Buzzer 3-Pin (VCC di VU 5V)
#define GAS_PIN D4     // Terhubung ke DO sensor MQ-2
#define BUZZER_PIN D0  // Terhubung ke I/O modul buzzer

// =====================================
// KALIBRASI SENSOR AIR
// =====================================
// Batas warna langsung dalam nilai ADC (hasil ukur dari Serial Monitor).
// Hanya SATU lampu menyala di tiap zona.
const int ADC_BATAS_HIJAU  = 220; // <= ini: Hijau saja (0-30%)
const int ADC_BATAS_KUNING = 350; // <= ini: Kuning saja (31-80%), di atasnya Merah
const int ADC_PENUH        = 368; // Merah penuh (100%). Nilai STABIL di level atas (bukan lonjakan awal celup)

const int PERSEN_MERAH      = 80; // >80% : merah
const int PERSEN_HISTERESIS = 3;  // merah baru padam saat turun ke <= 77%

// Nilai ADC tertinggi yang pernah terbaca sejak ESP menyala
int adcMaks = 0;

// Pengaman anti-spam notifikasi
bool sudahNotifAir = false;
bool sudahNotifGas = false;

BlynkTimer timer;

// Sinkronisasi tombol kipas dan lampu saat koneksi terhubung
BLYNK_CONNECTED() {
  Blynk.syncVirtual(V2);
  Blynk.syncVirtual(V4);
}

// Kontrol tombol Kipas (V2) dari Blynk
BLYNK_WRITE(V2) {
  int statusTombol = param.asInt();

  if (statusTombol == 1) {
    pinMode(RELAY_KIPAS, OUTPUT);
    digitalWrite(RELAY_KIPAS, LOW);
    Serial.println(">> KIPAS: ON");
  } else {
    pinMode(RELAY_KIPAS, INPUT);
    Serial.println(">> KIPAS: OFF");
  }
}

// Kontrol tombol Lampu D3 (V4) dari Blynk
BLYNK_WRITE(V4) {
  int statusLampu = param.asInt();

  if (statusLampu == 1) {
    digitalWrite(LAMPU_D3_PIN, HIGH);
    Serial.println(">> LAMPU D3: ON");
  } else {
    digitalWrite(LAMPU_D3_PIN, LOW);
    Serial.println(">> LAMPU D3: OFF");
  }
}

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

// Konversi ADC ke persentase sesuai ambang batas fisik sensor
int hitungPersentaseAir(int adc) {
  if (adc <= 0) return 0;
  if (adc >= ADC_PENUH) return 100;

  if (adc <= ADC_BATAS_HIJAU) {
    return map(adc, 0, ADC_BATAS_HIJAU, 0, 30);
  }
  if (adc <= ADC_BATAS_KUNING) {
    return map(adc, ADC_BATAS_HIJAU + 1, ADC_BATAS_KUNING, 31, 80);
  }
  return map(adc, ADC_BATAS_KUNING + 1, ADC_PENUH, 81, 100);
}

// Fungsi cek ketinggian air (dibaca setiap 1 detik)
void bacaKetinggianAir() {
  digitalWrite(POWER_PIN, HIGH);
  delay(30);

  int sampel[5];
  for (int i = 0; i < 5; i++) {
    sampel[i] = analogRead(SIGNAL_PIN);
    delay(8);
  }
  digitalWrite(POWER_PIN, LOW);

  // Urutkan sederhana lalu ambil rata-rata 3 nilai tengah (buang min & max)
  for (int i = 0; i < 5; i++) {
    for (int j = i + 1; j < 5; j++) {
      if (sampel[j] < sampel[i]) {
        int t = sampel[i];
        sampel[i] = sampel[j];
        sampel[j] = t;
      }
    }
  }
  int nilaiSensor = (sampel[1] + sampel[2] + sampel[3]) / 3;

  // Penghalus: meredam lonjakan sesaat saat sensor baru dicelup
  static float nilaiHalus = -1;
  if (nilaiHalus < 0) {
    nilaiHalus = nilaiSensor;
  } else {
    nilaiHalus = 0.7 * nilaiHalus + 0.3 * nilaiSensor;
  }
  nilaiSensor = (int)nilaiHalus;

  // Catat ADC tertinggi (untuk kalibrasi ADC_PENUH)
  if (nilaiSensor > adcMaks) {
    adcMaks = nilaiSensor;
  }

  int persentase = hitungPersentaseAir(nilaiSensor);
  persentase = constrain(persentase, 0, 100);

  // Merah dikunci dengan histeresis: nyala saat > 80%, padam saat <= 77%
  static bool modeMerah = false;
  if (persentase > PERSEN_MERAH) {
    modeMerah = true;
  } else if (persentase <= PERSEN_MERAH - PERSEN_HISTERESIS) {
    modeMerah = false;
  }

  // Logika LED
  if (modeMerah) {
    digitalWrite(LED_HIJAU, LOW);
    digitalWrite(LED_KUNING, LOW);
    digitalWrite(LED_MERAH, HIGH);

    if (!sudahNotifAir) {
      Blynk.logEvent("air_penuh", "Peringatan! Air sudah mencapai batas penuh!");
      Serial.println(">> NOTIFIKASI AIR PENUH DIKIRIM!");
      sudahNotifAir = true;
    }
  } else {
    digitalWrite(LED_MERAH, LOW);
    sudahNotifAir = false;

    if (persentase <= 30) {
      // 0-30%: hijau saja
      digitalWrite(LED_HIJAU, HIGH);
      digitalWrite(LED_KUNING, LOW);
    } else {
      // 31-80%: kuning saja
      digitalWrite(LED_HIJAU, LOW);
      digitalWrite(LED_KUNING, HIGH);
    }
  }

  Serial.print("Nilai ADC Air: ");
  Serial.print(nilaiSensor);
  Serial.print(" | ADC Maks: ");
  Serial.print(adcMaks);
  Serial.print(" | Air: ");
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

  // Pin LED
  pinMode(LED_HIJAU, OUTPUT);
  pinMode(LED_KUNING, OUTPUT);
  pinMode(LED_MERAH, OUTPUT);
  digitalWrite(LED_HIJAU, LOW);
  digitalWrite(LED_KUNING, LOW);
  digitalWrite(LED_MERAH, LOW);

  // Pin Lampu D3 (Mati di awal)
  pinMode(LAMPU_D3_PIN, OUTPUT);
  digitalWrite(LAMPU_D3_PIN, LOW);

  // Pin Relay Kipas (Mati total di awal)
  pinMode(RELAY_KIPAS, INPUT);

  // Pin Gas & Buzzer (Mati total di awal saat VCC di 5V VU)
  pinMode(GAS_PIN, INPUT);
  pinMode(BUZZER_PIN, INPUT);

  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  timer.setInterval(1000L, cekSensorGas);      // Cek gas tiap 1 detik
  timer.setInterval(1000L, bacaKetinggianAir); // Cek air tiap 1 detik
}

void loop() {
  Blynk.run();
  timer.run();
}