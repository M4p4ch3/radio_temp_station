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
// Pipe name/address is 5 characters long
#define PIPE_NAME_LEN sizeof("12345")
// Sensor to display
#define PIPE_ID_STOD 1U
#define PIPE_NAME_STOD "PSTOD"
// Display to sensor
#define PIPE_ID_DTOS 0U
#define PIPE_NAME_DTOS "PDTOS"
#define RADIO_MSG_LEN 32U

#define BUTTON_PIN 2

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

const byte PIPE_ADDR_LIST[][PIPE_NAME_LEN] = {PIPE_NAME_DTOS, PIPE_NAME_STOD};
char radio_msg[RADIO_MSG_LEN] = "";
RF24 radio(PIN_CE, PIN_CSN);

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

void setup() {
#ifdef DEBUG
  Serial.begin(9600);
#endif

  radio.begin();
  radio.openWritingPipe(PIPE_ADDR_LIST[PIPE_ID_DTOS]);
  radio.openReadingPipe(PIPE_ID_STOD, PIPE_ADDR_LIST[PIPE_ID_STOD]);
  // RF24_PA_MIN, RF24_PA_LOW, RF24_PA_HIGH, RF24_PA_MAX
  radio.setPALevel(RF24_PA_MIN);
  radio.startListening();

  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_I2C_ADDR)) {
#ifdef DEBUG
    Serial.println("Start display FAILED");
#endif
    for (;;);
  }

  pinMode(BUTTON_PIN, INPUT);

  display.setTextSize(TEXT_SIZE);
  display.setTextColor(SSD1306_WHITE);
}

#define RX_DISP_TIME_MS 250U

void loop() {
  static bool b_data_rx = false;
  static bool b_data_tx = false;
  static bool b_display = false;
  static unsigned long display_refresh_time = 0U;
  static char s_temp[6U] = "";
  static char s_hum[6U] = "";

  b_data_rx = false;
  b_data_tx = false;
  b_display = false;

  if (radio.available()) {
    radio.read(&radio_msg, sizeof(radio_msg));
#ifdef DEBUG
    snprintf(print_buf, PRINT_BUF_LEN, "RF24 RX : \"%s\"\n", radio_msg);
    Serial.print(print_buf);
#endif

    b_data_rx = true;
    if (radio_msg[0U] == 'T') {
      snprintf(&s_temp[0U], 6U, &radio_msg[1U]);
#ifdef DEBUG
      Serial.print("s_temp == " + String(s_temp) + "\n");
#endif
    } else if (radio_msg[0U] == 'H') {
      snprintf(&s_hum[0U], 6U, &radio_msg[1U]);
#ifdef DEBUG
      Serial.print("hum == " + String(s_hum) + "\n");
#endif
    } else {
      b_data_rx = false;
    }
  }

  static int button_state_prev = LOW;
  int button_state = digitalRead(BUTTON_PIN);
  bool b_request_to_send = false;
  if (button_state != button_state_prev) {
    if (button_state == HIGH) {
      b_request_to_send = true;
    }

    button_state_prev = button_state;
  }

  if (b_request_to_send) {
    radio.stopListening();
    snprintf(radio_msg, RADIO_MSG_LEN, "RTS");
    radio.write(radio_msg, sizeof(radio_msg));
#ifdef DEBUG
    snprintf(print_buf, PRINT_BUF_LEN, "TX message : \"%s\"\n", radio_msg);
    Serial.print(print_buf);
#endif
    b_data_tx = true;
    delay(5);
    radio.startListening();
  }

  if (b_data_rx || b_data_tx || millis() - display_refresh_time >= RX_DISP_TIME_MS) {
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
    display.print("T: " + String(s_temp) + " C\n");
    display.print("H: " + String(s_hum) + " %\n");
    if (b_data_tx) {
      display.print("TX");
      b_data_tx = false;
    } else {
      display.print("  ");
    }
    if (b_data_rx) {
      display.print("      RX\n");
      b_data_rx = false;
    } else {
      display.print("        \n");
    }
#endif
    display.display();
    display_refresh_time = millis();
    b_display = false;
  }

  delay(5);
}
