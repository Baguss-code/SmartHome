#include <Keypad.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>
#include <Wire.h>
#include <EEPROM.h>

// =====================================
// KONFIGURASI KOMPONEN
// =====================================
Servo myservo;
LiquidCrystal_I2C lcd(0x27, 16, 2);

const int servoPin = 11;
const int buzzerPin = 10;

// Sudut aman & stabil
const int LOCK_POSITION = 135;
const int UNLOCK_POSITION = 45;

// PIN terdiri dari 6 digit + null terminator
#define Password_Length 7
char Master[Password_Length];
char Data[Password_Length];
char NewPIN[Password_Length];
byte data_count = 0;

// =====================================
// KONFIGURASI EEPROM
// =====================================
const byte EEPROM_MAGIC_1 = 0xA5;
const byte EEPROM_MAGIC_2 = 0x5A;
const int EEPROM_PIN_START = 2;
const char DEFAULT_PIN[] = "123456";

// =====================================
// KONFIGURASI KEYPAD 4x4 (PIN 2 - 9)
// =====================================
const byte ROWS = 4;
const byte COLS = 4;

char keys[ROWS][COLS] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};

// Angka 1-4 di keypad ke Pin 2-5, Angka 5-8 di keypad ke Pin 6-9
byte rowPins[ROWS] = {2, 3, 4, 5};
byte colPins[COLS] = {6, 7, 8, 9};

Keypad customKeypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

// =====================================
// STATUS SISTEM
// =====================================
enum SystemState {
  ENTER_OLD_PIN,
  WAIT_ACTION,
  ENTER_NEW_PIN,
  CONFIRM_NEW_PIN,
  DOOR_OPEN
};

SystemState currentState = ENTER_OLD_PIN;
bool doorLocked = true;

// =====================================
// FUNGSI BUZZER (NADA MANUAL BEBAS TIMER)
// =====================================
void playBeep(int frekuensiHz, int durasiMs) {
  long jedaMicros = 1000000L / frekuensiHz / 2;
  long jumlahSiklus = (long)frekuensiHz * durasiMs / 1000;
  for (long i = 0; i < jumlahSiklus; i++) {
    digitalWrite(buzzerPin, HIGH);
    delayMicroseconds(jedaMicros);
    digitalWrite(buzzerPin, LOW);
    delayMicroseconds(jedaMicros);
  }
}

void buttonSound() { playBeep(1000, 50); }

void successSound() {
  playBeep(1500, 120);
  delay(60);
  playBeep(2000, 220);
}

void errorSound() {
  for (int i = 0; i < 3; i++) {
    playBeep(1200, 180);
    delay(120);
  }
}

void lockSound() { playBeep(1200, 180); }
void clearSound() { playBeep(800, 90); }

// =====================================
// FUNGSI EEPROM
// =====================================
void savePIN() {
  EEPROM.update(0, EEPROM_MAGIC_1);
  EEPROM.update(1, EEPROM_MAGIC_2);
  for (int i = 0; i < 6; i++) {
    EEPROM.update(EEPROM_PIN_START + i, Master[i]);
  }
}

void loadPIN() {
  bool validEEPROM = EEPROM.read(0) == EEPROM_MAGIC_1 && EEPROM.read(1) == EEPROM_MAGIC_2;
  if (validEEPROM) {
    for (int i = 0; i < 6; i++) {
      Master[i] = EEPROM.read(EEPROM_PIN_START + i);
    }
    Master[6] = '\0';
    for (int i = 0; i < 6; i++) {
      if (Master[i] < '0' || Master[i] > '9') {
        validEEPROM = false;
        break;
      }
    }
  }
  if (!validEEPROM) {
    strcpy(Master, DEFAULT_PIN);
    savePIN();
  }
}

// =====================================
// FUNGSI PENGOLAHAN INPUT
// =====================================
void clearData() {
  data_count = 0;
  for (int i = 0; i < Password_Length; i++) {
    Data[i] = '\0';
  }
}

void clearNewPIN() {
  for (int i = 0; i < Password_Length; i++) {
    NewPIN[i] = '\0';
  }
}

void addDigit(char key) {
  if (data_count < 6) {
    Data[data_count] = key;
    lcd.setCursor(data_count, 1);
    lcd.print('*');
    data_count++;
  }
}

// =====================================
// TAMPILAN LCD
// =====================================
void showOldPINScreen() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Masukkan PIN:");
  lcd.setCursor(0, 1);
}

void showActionScreen() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("*:Ganti PIN");
  lcd.setCursor(0, 1);
  lcd.print("#:Buka Pintu");
}

void showNewPINScreen() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Masukkan PIN Baru");
  lcd.setCursor(0, 1);
}

void showConfirmPINScreen() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Ulangi PIN Baru");
  lcd.setCursor(0, 1);
}

// =====================================
// FUNGSI SERVO
// =====================================
void ServoOpen() {
  for (int pos = LOCK_POSITION; pos >= UNLOCK_POSITION; pos -= 5) {
    myservo.write(pos);
    delay(20);
  }
  myservo.write(UNLOCK_POSITION);
}

void ServoClose() {
  for (int pos = UNLOCK_POSITION; pos <= LOCK_POSITION; pos += 5) {
    myservo.write(pos);
    delay(20);
  }
  myservo.write(LOCK_POSITION);
}

// =====================================
// PROSES PEMBUKAAN PINTU
// =====================================
void unlockDoor() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Password Benar");
  successSound();
  lcd.setCursor(0, 1);
  lcd.print("Pintu Terbuka");
  ServoOpen();
  doorLocked = false;
  currentState = DOOR_OPEN;
  clearData();
  delay(1000);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Pintu Terbuka");
  lcd.setCursor(0, 1);
  lcd.print("Tekan * utk kunci");
}

// =====================================
// PROSES VERIFIKASI PIN LAMA
// =====================================
void verifyOldPIN() {
  Data[6] = '\0';
  if (strcmp(Data, Master) == 0) {
    successSound();
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("PIN Terverifikasi");
    delay(1000);
    currentState = WAIT_ACTION;
    showActionScreen();
  } else {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("PIN Tidak Sesuai");
    errorSound();
    delay(1000);
    currentState = ENTER_OLD_PIN;
    showOldPINScreen();
  }
  clearData();
}

// =====================================
// PROSES PENYIMPANAN PIN BARU
// =====================================
void changePIN() {
  strcpy(Master, NewPIN);
  savePIN();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("PIN Berhasil");
  lcd.setCursor(0, 1);
  lcd.print("Diperbarui!");
  successSound();
  delay(2000);
  clearData();
  clearNewPIN();
  currentState = ENTER_OLD_PIN;
  showOldPINScreen();
}

// =====================================
// SETUP
// =====================================
void setup() {
  pinMode(buzzerPin, OUTPUT);
  digitalWrite(buzzerPin, LOW);
  lcd.init();
  lcd.backlight();
  loadPIN();

  myservo.attach(servoPin);
  myservo.write(LOCK_POSITION);

  lcd.setCursor(2, 0);
  lcd.print("KELOMPOK");
  lcd.setCursor(2, 1);
  lcd.print("SMART HOME");
  delay(2000);

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("SMART DOOR LOCK");
  lcd.setCursor(0, 1);
  lcd.print("System Starting");
  delay(2000);

  clearData();
  clearNewPIN();
  showOldPINScreen();
}

// =====================================
// LOOP UTAMA
// =====================================
void loop() {
  char customKey = customKeypad.getKey();
  if (!customKey) {
    return;
  }

  // 1. PINTU TERBUKA
  if (currentState == DOOR_OPEN) {
    if (customKey == '*') {
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Mengunci Pintu");
      ServoClose();
      lockSound();
      doorLocked = true;
      clearData();
      currentState = ENTER_OLD_PIN;
      delay(500);
      showOldPINScreen();
    }
    return;
  }

  // 2. MENUNGGU PILIHAN SETELAH PIN BENAR
  if (currentState == WAIT_ACTION) {
    if (customKey == '*') {
      buttonSound();
      clearNewPIN();
      currentState = ENTER_NEW_PIN;
      showNewPINScreen();
    } else if (customKey == '#') {
      buttonSound();
      unlockDoor();
    }
    return;
  }

  // 3. INPUT PIN LAMA
  if (currentState == ENTER_OLD_PIN) {
    if (customKey >= '0' && customKey <= '9') {
      buttonSound();
      addDigit(customKey);
      if (data_count == 6) {
        delay(200);
        verifyOldPIN();
      }
    } else if (customKey == '*') {
      clearSound();
      clearData();
      showOldPINScreen();
    }
    return;
  }

  // 4. INPUT PIN BARU
  if (currentState == ENTER_NEW_PIN) {
    if (customKey >= '0' && customKey <= '9') {
      buttonSound();
      addDigit(customKey);
      if (data_count == 6) {
        Data[6] = '\0';
        strcpy(NewPIN, Data);
        clearData();
        delay(200);
        currentState = CONFIRM_NEW_PIN;
        showConfirmPINScreen();
      }
    } else if (customKey == '*') {
      clearSound();
      clearData();
      showNewPINScreen();
    }
    return;
  }

  // 5. KONFIRMASI PIN BARU
  if (currentState == CONFIRM_NEW_PIN) {
    if (customKey >= '0' && customKey <= '9') {
      buttonSound();
      addDigit(customKey);
      if (data_count == 6) {
        Data[6] = '\0';
        delay(200);
        if (strcmp(Data, NewPIN) == 0) {
          changePIN();
        } else {
          lcd.clear();
          lcd.setCursor(0, 0);
          lcd.print("PIN Tidak Cocok!");
          errorSound();
          delay(1500);
          clearData();
          clearNewPIN();
          currentState = ENTER_OLD_PIN;
          showOldPINScreen();
        }
      }
    } else if (customKey == '*') {
      clearSound();
      clearData();
      showConfirmPINScreen();
    }
    return;
  }
}
