#define BLYNK_TEMPLATE_ID "TMPL6nWYATule"
#define BLYNK_TEMPLATE_NAME "smart home iot"
#define BLYNK_AUTH_TOKEN    "Xj8KJEcNkYMYELIO_kAmC7IhMsKpBxx7"

#define BLYNK_PRINT Serial
#include <ESP8266WiFi.h>
#include <BlynkSimpleEsp8266.h>
#include <SoftwareSerial.h>

char ssid[] = "harus";
char pass[] = "12345678";

const int pinRelay = D2; // GPIO4 untuk relay kipas (Active Low)

// D6 (GPIO12) = RX (terhubung ke TX/pin 12 Arduino via pembagi tegangan)
// D5 (GPIO14) = TX (terhubung ke RX/pin 10 Arduino)
SoftwareSerial arduinoSerial(D6, D5);

String rxBuffer = "";

BLYNK_WRITE(V1) {
  int statusTombol = param.asInt();

  if (statusTombol == 1) {
    digitalWrite(pinRelay, LOW);
    arduinoSerial.println("FAN:1");
    Serial.println("Kipas: NYALA (Sinyal LOW dikirim)");
  } else {
    digitalWrite(pinRelay, HIGH);
    arduinoSerial.println("FAN:0");
    Serial.println("Kipas: MATI (Sinyal HIGH dikirim)");
  }
}

void setup() {
  Serial.begin(115200);
  arduinoSerial.begin(9600);

  pinMode(pinRelay, OUTPUT);
  digitalWrite(pinRelay, HIGH); // Paksa MATI saat booting

  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
}

void loop() {
  Blynk.run();

  while (arduinoSerial.available() > 0) {
    char c = arduinoSerial.read();
    if (c == '\n') {
      rxBuffer.trim();
      if (rxBuffer.startsWith("GAS:")) {
        int nilaiGas = rxBuffer.substring(4).toInt();
        Serial.print("Nilai Gas MQ-5: ");
        Serial.println(nilaiGas);
        Blynk.virtualWrite(V2, nilaiGas); // Kirim ke Virtual Pin V2 di Blynk
      }
      rxBuffer = "";
    } else if (c != '\r') {
      rxBuffer += c;
    }
  }
}