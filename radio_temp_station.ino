#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#include <DHT_U.h>
#include <DHT.h>

// Screen wiring :
// - SDA : A4
// - SCL : A5
#define SCREEN_I2C_ADDR 0x3C
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
// {1, 2}
#define TEXT_SIZE 2

// Temp sensor wiring :
// - data : 2
#define DHTPIN 2
#define DHTTYPE DHT11

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

DHT dht(DHTPIN, DHTTYPE);

void setup() {
  Serial.begin(9600);

  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_I2C_ADDR)) {
    Serial.println("Start display FAILED");
    for (;;);
  }

  display.setTextSize(TEXT_SIZE);
  display.setTextColor(SSD1306_WHITE);

  dht.begin();
}

#define MS_PER_S 1000
#define REFRESH_DELAY_MS (10 * MS_PER_S)

void loop() {
  float temp = dht.readTemperature();
  float hum = dht.readHumidity();

  Serial.println("Temperature = " + String(temp)+" C");
  Serial.println("Humidity    = " + String(hum)+" /100");

  display.clearDisplay();
  display.setCursor(0, 0);
#if TEXT_SIZE == 1
  display.print("\n");
  display.print("\n");
  display.print("  Temperature :\n");
  display.print("    " + String(temp) + " C\n");
  display.print("\n");
  display.print("  Humidite :\n");
  display.print("    " + String(hum) + " /100\n");
#elif TEXT_SIZE == 2
  display.print("\n");
  display.print("T: " + String(temp) + " C\n");
  display.print("H: " + String(hum) + " %\n");
#endif
  display.display();


  delay(REFRESH_DELAY_MS);
}
