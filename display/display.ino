#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define DEBUG
#define PRINT_BUF_LEN 64U

#define PIN_CE 7
#define PIN_CSN 8
#define PIPE_ID 0U
#define PIPE_NAME "PIPE1"
#define RADIO_MSG_LEN 32U

// Screen wiring :
// - SDA : A4
// - SCL : A5
#define SCREEN_I2C_ADDR 0x3C
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
// {1, 2}
#define TEXT_SIZE 2

#ifdef DEBUG
char print_buf[PRINT_BUF_LEN] = "";
#endif

const byte PIPE_ADDR[6] = PIPE_NAME;
char radio_msg[RADIO_MSG_LEN] = "";
RF24 radio(PIN_CE, PIN_CSN);

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

void setup() {
#ifdef DEBUG
  Serial.begin(9600);
#endif

  radio.begin();
  radio.openReadingPipe(PIPE_ID, PIPE_ADDR);
  // RF24_PA_MIN, RF24_PA_LOW, RF24_PA_HIGH, RF24_PA_MAX
  radio.setPALevel(RF24_PA_HIGH);
  radio.startListening();

  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_I2C_ADDR)) {
#ifdef DEBUG
    Serial.println("Start display FAILED");
#endif
    for (;;);
  }

  display.setTextSize(TEXT_SIZE);
  display.setTextColor(SSD1306_WHITE);
}

#define RX_DISP_TIME_MS 250U

void loop() {
  static bool b_data_rx = false;
  static bool b_display = false;
  static uint8_t message_cnt = 0U;
  static unsigned long display_refresh_time = 0U;
  static float temp = 0.0;
  static float hum = 0.0;

  b_data_rx = false;
  b_display = false;

  if (radio.available()) {
    radio.read(&radio_msg, sizeof(radio_msg));
    message_cnt += 1U;
#ifdef DEBUG
    snprintf(print_buf, PRINT_BUF_LEN, "Message %03u : \"%s\"\n", message_cnt, radio_msg);
    Serial.print(print_buf);
#endif

    b_data_rx = true;
    if (radio_msg[0U] == 'T') {
      temp = atof(&radio_msg[1U]);
#ifdef DEBUG
      Serial.print("temp == " + String(temp) + "\n");
#endif
    } else if (radio_msg[0U] == 'H') {
      hum = atof(&radio_msg[1U]);
#ifdef DEBUG
      Serial.print("hum == " + String(hum) + "\n");
#endif
    } else {
      b_data_rx = false;
    }
  }

  if (b_data_rx || millis() - display_refresh_time >= RX_DISP_TIME_MS) {
    b_display = true;
  }

  if (b_display) {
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
    if (b_data_rx) {
      display.print("        RX\n");
    }
#endif
    display.display();
    display_refresh_time = millis();
    b_display = false;
  }
}
