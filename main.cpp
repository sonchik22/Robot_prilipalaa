#include <SoftwareSerial.h>
#include <Servo.h> 

// --- ПРОТОТИПЫ ФУНКЦИЙ ---
void handleCommand(String cmd);
void goForward();
void goBackward();
void turnLeft();
void turnRight();
void stopDCMotors();
void startBrushless();
void stopBrushless();
void setBrushlessSpeed(int speedVal);

// --- НАСТРОЙКИ ПИНОВ ---
// Bluetooth (TX модуля -> D2 Arduino, RX модуля -> D3 Arduino)
SoftwareSerial btSerial(2, 3); // RX, TX

// DC Моторы (Motor Shield Amperka L298P)
// Убедись, что джамперы на шилде стоят на D4, D5, D6, D7
#define DIR1 4
#define PWM1 5
#define PWM2 6
#define DIR2 7

// Бесщёточные моторы (ESC)
// Подключаем сигнальные провода к D9 и D10
Servo esc1;
Servo esc2;
#define ESC1_PIN 9
#define ESC2_PIN 10

// --- ПЕРЕМЕННЫЕ ---
int dcSpeed = 200;           // Скорость DC моторов (0-255)
int brushlessSpeed = 1300;   // Скорость Brushless (1000-2000 мкс)
bool isBrushlessOn = false;  // Флаг работы бесщёточных

String inputString = "";     // Буфер для приема команд

void setup() {
  // Настройка DC моторов
  pinMode(DIR1, OUTPUT);
  pinMode(PWM1, OUTPUT);
  pinMode(PWM2, OUTPUT);
  pinMode(DIR2, OUTPUT);

  // Настройка ESC
  esc1.attach(ESC1_PIN, 1000, 2000);
  esc2.attach(ESC2_PIN, 1000, 2000);
  
  // Инициализация ESC (посылаем "0" газа при старте)
  esc1.writeMicroseconds(1000);
  esc2.writeMicroseconds(1000);
  
  Serial.begin(9600);
  btSerial.begin(9600);
  
  Serial.println("System Ready. W/A/S/D + Q for DC. R/F for Brushless.");
  Serial.println("Commands: motor [0-255], changerpm [1000-2000]");
  delay(1000); 
}

void loop() {
  // Чтение данных из Bluetooth
  while (btSerial.available()) {
    char inChar = (char)btSerial.read();
    
    // Если пришел символ перевода строки - команда завершена
    if (inChar == '\n' || inChar == '\r') {
      if (inputString.length() > 0) {
        handleCommand(inputString);
        inputString = ""; // Очищаем буфер
      }
    } else {
      inputString += inChar; // Собираем строку
    }
  }
}

void handleCommand(String cmd) {
  cmd.trim();        // Убираем пробелы
  cmd.toLowerCase(); // Все в нижний регистр
  
  // --- 1. Команда: motor 100 ---
  if (cmd.startsWith("motor ")) {
    String valStr = cmd.substring(6); // Берем всё после "motor "
    int val = valStr.toInt();
    
    // Ограничиваем 0-255
    val = constrain(val, 0, 255);
    
    dcSpeed = val;
    Serial.print("DC Speed set to: "); Serial.println(dcSpeed);
    return;
  }

  // --- 2. Команда: changerpm 1500 ---
  if (cmd.startsWith("changerpm ")) {
    String valStr = cmd.substring(10); // Берем всё после "changerpm "
    int val = valStr.toInt();
    
    // Ограничиваем 1000-2000
    val = constrain(val, 1000, 2000);
    
    brushlessSpeed = val;
    
    // Если моторы включены, обновляем скорость сразу
    if (isBrushlessOn) {
       setBrushlessSpeed(brushlessSpeed);
    }
    Serial.print("Brushless RPM set to: "); Serial.println(brushlessSpeed);
    return;
  }

  // --- 3. Одиночные команды ---
  if (cmd.length() == 1) {
    char c = cmd.charAt(0);
    switch (c) {
      // DC МОТОРЫ
      case 'w': goForward();   Serial.println("DC: Fwd"); break;
      case 's': goBackward();  Serial.println("DC: Back"); break;
      case 'a': turnLeft();    Serial.println("DC: Left"); break;
      case 'd': turnRight();   Serial.println("DC: Right"); break;
      case 'q': stopDCMotors(); Serial.println("DC: Stop"); break;
      
      // БЕСЩЁТОЧНЫЕ МОТОРЫ
      case 'r': 
        startBrushless(); 
        Serial.println("BL: Start"); 
        break;
      case 'f': 
        stopBrushless(); 
        Serial.println("BL: Stop"); 
        break;
    }
  }
}

// --- ФУНКЦИИ DC МОТОРОВ ---

void goForward() {
  digitalWrite(DIR1, HIGH); analogWrite(PWM1, dcSpeed);
  digitalWrite(DIR2, HIGH); analogWrite(PWM2, dcSpeed);
}

void goBackward() {
  digitalWrite(DIR1, LOW); analogWrite(PWM1, dcSpeed);
  digitalWrite(DIR2, LOW); analogWrite(PWM2, dcSpeed);
}

void turnLeft() {
  digitalWrite(DIR1, LOW); analogWrite(PWM1, dcSpeed);
  digitalWrite(DIR2, HIGH); analogWrite(PWM2, dcSpeed);
}


void turnRight() {
  digitalWrite(DIR1, HIGH); analogWrite(PWM1, dcSpeed);
  digitalWrite(DIR2, LOW); analogWrite(PWM2, dcSpeed);
}

void stopDCMotors() {
  analogWrite(PWM1, 0);
  analogWrite(PWM2, 0);
}

// --- ФУНКЦИИ БЕСЩЁТОЧНЫХ МОТОРОВ ---

void startBrushless() {
  isBrushlessOn = true;
  setBrushlessSpeed(brushlessSpeed);
}

void stopBrushless() {
  isBrushlessOn = false;
  setBrushlessSpeed(1000); // Стоп сигнал
}

void setBrushlessSpeed(int speedVal) {
  esc1.writeMicroseconds(speedVal);
  esc2.writeMicroseconds(speedVal);
}
