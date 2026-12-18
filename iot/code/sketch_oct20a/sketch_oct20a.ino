#include <Keypad.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>
#include <SoftwareSerial.h>

Servo myservo;

LiquidCrystal_I2C lcd(0x27, 16, 2);
SoftwareSerial espSerial(10, 12); // RX = Pin 10, TX = Pin 12 (Ke NodeMCU)

#define Password_Lenght 7 
const int buzzerPin = 8;  // Pin D8 untuk Buzzer 3-pin
const int mq5Pin = A0;    // Pin A0 (Analog 0) untuk Sensor Gas MQ-5

int pos = 0;    
unsigned long lastSendTime = 0; 

char Data[Password_Lenght]; 
char Master[Password_Lenght] = "111111";

byte data_count = 0, master_count = 0;
bool Pass_is_good;

char customKey;

const byte ROWS = 4;
const byte COLS = 3;

char keys[ROWS][COLS] = {
  {'1', '2', '3'},
  {'4', '5', '6'},
  {'7', '8', '9'},
  {'*', '0', '#'}
};

bool door = true;

byte rowPins[ROWS] = {1, 2, 3, 4}; 
byte colPins[COLS] = {5, 6, 7}; 

Keypad customKeypad( makeKeymap(keys), rowPins, colPins, ROWS, COLS); 

void setup()
{
  espSerial.begin(9600);
  myservo.attach(9);
  
  pinMode(buzzerPin, OUTPUT); 
  noTone(buzzerPin); 
  
  ServoClose();
  lcd.init();
  lcd.backlight();
  lcd.setCursor(2, 0);
  lcd.print("Kelompok");
  lcd.setCursor(2, 1);
  lcd.print("SMART HOME");
  delay(3000);
  lcd.setCursor(1, 0);
  lcd.print("*Arduino Door*");
  lcd.setCursor(0, 1);
  lcd.print("--Look project--");
  delay(3000);
  lcd.clear();
}

void loop()
{
  // Mengirim nilai gas ke NodeMCU setiap 1 detik
  if (millis() - lastSendTime >= 1000) {
    int nilaiGas = analogRead(mq5Pin);
    espSerial.println(nilaiGas); 
    lastSendTime = millis();
  }

  if (customKey == '#')
  {
    lcd.clear();
    clearData();
    tone(buzzerPin, 800, 100); 
  }
  if (door == 0)
  {
    customKey = customKeypad.getKey();
    if (customKey == '*')
    {
      lcd.clear();
      ServoClose();
      lcd.print("  Pintu Tertutup");
      tone(buzzerPin, 1200, 200); 
      delay(3000);
      door = 1;
    }
  }
  else Open();
}

void clearData()
{
  while (data_count != 0)
  { 
    Data[data_count--] = 0; 
  }
  return;
}

void ServoOpen()
{
  for (pos = 180; pos >= 0; pos -= 5) { 
    myservo.write(pos);              
    delay(15);                       
  }
}

void ServoClose()
{
  for (pos = 0; pos <= 180; pos += 5) { 
    myservo.write(pos);              
    delay(15);                       
  }
}

void Open()
{
  lcd.setCursor(0, 0);
  lcd.print(" Enter Password ");
  customKey = customKeypad.getKey();
  if (customKey) 
  {
    tone(buzzerPin, 1000, 50); // Suara ketukan tombol keypad
    Data[data_count] = customKey; 
    lcd.setCursor(data_count, 1); 
    lcd.print(Data[data_count]); 
    data_count++; 
  }
  if (data_count == Password_Lenght - 1) 
  {
    if (!strcmp(Data, Master)) 
    {
      lcd.clear();
      ServoOpen();
      lcd.print("  Pintu Terbuka");
      
      // Nada sukses
      tone(buzzerPin, 1500, 150);
      delay(150);
      tone(buzzerPin, 2000, 300);
      
      door = 0;
      clearData();
    }else{
      lcd.clear();
      lcd.print("  Password Salah");
      
      // Nada alarm nyaring 1500Hz dengan durasi panjang
      for(int i = 0; i < 3; i++){
        tone(buzzerPin, 1500); 
        delay(300);            
        noTone(buzzerPin);    
        delay(200);            
      }
      
      door = 1;
      clearData();
    }
  }
}
