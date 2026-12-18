#define BLYNK_TEMPLATE_ID "TMPL6nWYATule"
#define BLYNK_TEMPLATE_NAME "smart home iot"
#define BLYNK_AUTH_TOKEN "Xj8KJEcNkYMYELIO_kAmC7IhMsKpBxx7"

#include <ESP8266WiFi.h>
#include <BlynkSimpleEsp8266.h>
#include <SoftwareSerial.h> 

char ssid[] = "harus";
char pass[] = "12345678";

const int LedPin = 4;   // GPIO4 = D2 pada NodeMCU
const int KipasPin = 5; // GPIO5 = D1 pada NodeMCU

SoftwareSerial arduinoSerial(13, 15); // GPIO13 = D7 (RX), GPIO15 = D8 (TX)

BLYNK_WRITE(V0) {
  int statusLampu = param.asInt();
  digitalWrite(LedPin, statusLampu ? HIGH : LOW);
  Serial.println(statusLampu ? "Lampu ON" : "Lampu OFF");
}

BLYNK_WRITE(V1) {
  int statusKipas = param.asInt();
  digitalWrite(KipasPin, statusKipas ? HIGH : LOW);
  Serial.println(statusKipas ? "Kipas ON" : "Kipas OFF");
}

BLYNK_CONNECTED() {
  Blynk.syncVirtual(V0);
  Blynk.syncVirtual(V1); 
}

void setup() {
  Serial.begin(115200);
  arduinoSerial.begin(9600); 
  
  pinMode(LedPin, OUTPUT);
  digitalWrite(LedPin, LOW);
  
  pinMode(KipasPin, OUTPUT);
  digitalWrite(KipasPin, LOW);
  
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
}

void loop() {
  Blynk.run();

  if (arduinoSerial.available() > 0) {
    String dataMasuk = arduinoSerial.readStringUntil('\n');
    int nilaiGas = dataMasuk.toInt();
    
    Blynk.virtualWrite(V2, nilaiGas);
    
    Serial.print("Nilai Sensor Gas MQ-5: ");
    Serial.println(nilaiGas);
  }
}
