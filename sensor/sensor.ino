#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>

#include <DHT_U.h>
#include <DHT.h>

#define DEBUG
#define PRINT_BUF_LEN 64U

#define PIN_CE 7
#define PIN_CSN 8
// Pipe name/address is 5 characters long
#define PIPE_NAME_LEN sizeof("12345")
// Sensor to display
#define PIPE_ID_STOD 0U
#define PIPE_NAME_STOD "PSTOD"
// Display to sensor
#define PIPE_ID_DTOS 1U
#define PIPE_NAME_DTOS "PDTOS"
#define RADIO_MSG_LEN 32U

// Temp sensor wiring :
// - data : 2
#define DHTPIN 2
#define DHTTYPE DHT11

#ifdef DEBUG
char print_buf[PRINT_BUF_LEN] = "";
#endif

const byte PIPE_ADDR_LIST[][PIPE_NAME_LEN] = {PIPE_NAME_STOD, PIPE_NAME_DTOS};
char radio_msg[RADIO_MSG_LEN] = "";
RF24 radio(PIN_CE, PIN_CSN);

DHT dht(DHTPIN, DHTTYPE);

void setup() {
#ifdef DEBUG
  Serial.begin(9600);
#endif

  radio.begin();
  radio.openWritingPipe(PIPE_ADDR_LIST[PIPE_ID_STOD]);
  radio.openReadingPipe(PIPE_ID_DTOS, PIPE_ADDR_LIST[PIPE_ID_DTOS]);
  // RF24_PA_MIN, RF24_PA_LOW, RF24_PA_HIGH, RF24_PA_MAX
  radio.setPALevel(RF24_PA_MIN);
  radio.startListening();

  dht.begin();
}

#define FLOAT_BUF_LEN 6U
#define FLOAT_DEC_NB 2U

#define MS_PER_S 1000U
#define RADIO_MSG_DELAY_MS 100U
#define TX_DELAY_MS 15U * MS_PER_S

void loop() {
  static bool b_request_to_send = false;
  static unsigned long time_tx_last = 0LU;
  static char float_buf[FLOAT_BUF_LEN] = "";
  float temp = 0.0;
  float hum = 0.0;

  if (millis() - time_tx_last >= TX_DELAY_MS || b_request_to_send) {
    if (b_request_to_send) {
      delay(RADIO_MSG_DELAY_MS);
    }

    temp = dht.readTemperature();
    hum = dht.readHumidity();
#ifdef DEBUG
    Serial.print("temp == " + String(temp) + "\n");
    Serial.print("hum == " + String(hum) + "\n");
#endif

    radio.stopListening();

    dtostrf(temp, FLOAT_BUF_LEN - 1U, FLOAT_DEC_NB, float_buf);
    snprintf(radio_msg, sizeof(radio_msg), "T%s", float_buf);
    radio.write(&radio_msg, sizeof(radio_msg));
#ifdef DEBUG
    snprintf(print_buf, PRINT_BUF_LEN, "RF24 TX : \"%s\"\n", radio_msg);
    Serial.print(print_buf);
#endif
    delay(RADIO_MSG_DELAY_MS);

    dtostrf(hum, FLOAT_BUF_LEN - 1U, FLOAT_DEC_NB, float_buf);
    snprintf(radio_msg, sizeof(radio_msg), "H%s", float_buf);
    radio.write(&radio_msg, sizeof(radio_msg));
#ifdef DEBUG
    snprintf(print_buf, PRINT_BUF_LEN, "RF24 TX : \"%s\"\n", radio_msg);
    Serial.print(print_buf);
#endif
    delay(RADIO_MSG_DELAY_MS);

    radio.startListening();
    time_tx_last = millis();
    b_request_to_send = false;
  }

  if (radio.available()) {
    radio.read(&radio_msg, sizeof(radio_msg));
#ifdef DEBUG
    snprintf(print_buf, PRINT_BUF_LEN, "RF24 RX : \"%s\"\n", radio_msg);
    Serial.print(print_buf);
#endif
    if (strcmp(radio_msg, "RTS") == 0) {
      b_request_to_send = true;
    }
  }

  delay(5);
}
