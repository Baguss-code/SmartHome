
#include <ESP8266WiFi.h>
#include <SoftwareSerial.h>

// TAMBAHAN: Komunikasi dengan Arduino Uno
SoftwareSerial arduinoSerial(D5, D6);
// RX = D5, TX = D6

const char* ssid = "harus";
const char* password = "12345678";

unsigned long waktuSebelumnya = 0;

void setup() {
  Serial.begin(115200);

  // TAMBAHAN
  arduinoSerial.begin(115200);

  delay(1000);

  Serial.println();
  Serial.println("=== ESP8266 WIFI CONNECT ===");

  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(ssid, password);

  Serial.println("Mencoba menghubungkan ke WiFi...");
}

void loop() {

  // TAMBAHAN: Membaca pesan dari Arduino
  if (arduinoSerial.available()) {
    String pesan = arduinoSerial.readStringUntil('\n');

    Serial.print("Pesan dari Arduino: ");
    Serial.println(pesan);

    // Membalas Arduino
    arduinoSerial.println("Pesan diterima ESP8266");
  }

  if (WiFi.status() == WL_CONNECTED) {
    if (millis() - waktuSebelumnya >= 5000) {
      waktuSebelumnya = millis();

      Serial.println("WiFi berhasil terhubung!");
      Serial.print("Nama WiFi: ");
      Serial.println(WiFi.SSID());

      Serial.print("Alamat IP: ");
      Serial.println(WiFi.localIP());

      Serial.print("Sinyal: ");
      Serial.print(WiFi.RSSI());
      Serial.println(" dBm");
    }
  } else {
    if (millis() - waktuSebelumnya >= 3000) {
      waktuSebelumnya = millis();

      Serial.print("Belum terhubung. Status: ");
      Serial.println(WiFi.status());
    }
  }

  delay(10);
}
