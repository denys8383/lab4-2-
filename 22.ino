#include <Wire.h>
#include <SPIFFS.h>
#include <Adafruit_BMP280.h>
#include <OneWire.h>
#include <DallasTemperature.h>

// Піни для підключення
#define ONE_WIRE_BUS 4    // DS18B20 на GPIO4
#define LDR_PIN 34        // Фоторезистор на ADC GPIO34

// Налаштування сенсорів
Adafruit_BMP280 bmp; 
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

unsigned long lastLogTime = 0;
const unsigned long logInterval = 5000; // Інтервал 5 секунд

/**
 * ПОЯСНЕННЯ ФОРМАТУ ДАНИХ:
 * Обрано текстовий формат CSV з чітким маркуванням колонок.
 * Структура: Час(с), Темп_DS(C), Темп_BMP(C), Тиск(hPa), Світло(ADC)
 */

void setup() {
  Serial.begin(115200);
  
  // Ініціалізація SPIFFS
  if (!SPIFFS.begin(true)) {
    Serial.println("Помилка монтування SPIFFS");
    return;
  }

  // Очищення або створення файлу з коректними заголовками
  File file = SPIFFS.open("/sensors_data.csv", FILE_WRITE);
  if (file) {
    file.println("=== ЗВІТ ДАНИХ СЕНСОРІВ (ФОРМАТ CSV) ===");
    file.println("Time(s),Temp_DS(C),Temp_BMP(C),Pressure(hPa),Light_ADC");
    file.close();
    Serial.println("Файл створено з підписаними заголовками.");
  }

  // Ініціалізація BMP280
  if (!bmp.begin(0x76)) {
    Serial.println("Не знайдено BMP280");
  }

  sensors.begin();
  
  Serial.println("--- Система готова. Починаємо моніторинг ---");
}

void writeToFile(String data) {
  File file = SPIFFS.open("/sensors_data.csv", FILE_APPEND);
  if (!file) {
    Serial.println("Помилка відкриття файлу");
    return;
  }
  file.println(data);
  file.close();
}

void readFromFile() {
  Serial.println("\n==================================================");
  Serial.println("   ПОТОЧНИЙ ВМІСТ ФАЙЛУ /sensors_data.csv");
  Serial.println("==================================================");
  
  File file = SPIFFS.open("/sensors_data.csv", FILE_READ);
  if (!file) {
    Serial.println("Файл не знайдено");
    return;
  }

  while (file.available()) {
    String line = file.readStringUntil('\n');
    Serial.println(line);
  }
  file.close();
  
  Serial.println("==================================================");
  Serial.println("Легенда: Час | DS18B20 | BMP280 | Тиск | Освітленість");
  Serial.println("==================================================\n");
}

void loop() {
  if (millis() - lastLogTime >= logInterval) {
    lastLogTime = millis();

    // Збір даних із сенсорів
    sensors.requestTemperatures();
    float tempDS = sensors.getTempCByIndex(0);
    float tempBMP = bmp.readTemperature();
    float pressure = bmp.readPressure() / 100.0F;
    int light = analogRead(LDR_PIN);

    // Формування рядка для файлу (CSV)
    String dataRow = String(millis()/1000) + "," + 
                     String(tempDS, 2) + "," + 
                     String(tempBMP, 2) + "," + 
                     String(pressure, 2) + "," + 
                     String(light);

    // Вивід у консоль реального часу
    Serial.print("Новий запис: "); 
    Serial.println(dataRow);

    // Збереження у файл
    writeToFile(dataRow);
    
    // Вивід повного змісту файлу кожні 30 секунд (згідно завдання)
    if ((millis() / 1000) % 30 == 0) {
      readFromFile();
    }
  }
}