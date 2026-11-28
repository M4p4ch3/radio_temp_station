#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>

#include <DHT_U.h>
#include <DHT.h>

#define DEBUG
#define PRINT_BUF_LEN 64U

#define PIN_CE 7
#define PIN_CSN 8
#define PIPE_ID 0U
#define PIPE_NAME "PIPE1"
#define RADIO_MSG_LEN 32U

// Temp sensor wiring :
// - data : 2
#define DHTPIN 2
#define DHTTYPE DHT11

#ifdef DEBUG
char print_buf[PRINT_BUF_LEN] = "";
#endif

const byte PIPE_ADDR[6] = PIPE_NAME;
char radio_msg[RADIO_MSG_LEN] = "";
RF24 radio(PIN_CE, PIN_CSN);

DHT dht(DHTPIN, DHTTYPE);

void setup() {
#ifdef DEBUG
  Serial.begin(9600);
#endif

  radio.begin();
  radio.openWritingPipe(PIPE_ADDR);
  // RF24_PA_MIN, RF24_PA_LOW, RF24_PA_HIGH, RF24_PA_MAX
  radio.setPALevel(RF24_PA_HIGH);
  radio.stopListening();

  dht.begin();
}

#define FLOAT_BUF_LEN 6U
#define FLOAT_DEC_NB 2U

#define MS_PER_S 1000U
#define RADIO_MSG_DELAY_MS 1U * MS_PER_S
#define LOOP_DELAY_MS 10U * MS_PER_S

void loop() {
  static uint8_t radio_msg_cnt = 0U;
  static char float_buf[FLOAT_BUF_LEN] = "";

  float temp = dht.readTemperature();
  float hum = dht.readHumidity();
#ifdef DEBUG
  Serial.print("temp == " + String(temp) + "\n");
  Serial.print("hum == " + String(hum) + "\n");
#endif

  dtostrf(temp, FLOAT_BUF_LEN - 1U, FLOAT_DEC_NB, float_buf);
  snprintf(radio_msg, sizeof(radio_msg), "T%s", float_buf);
#ifdef DEBUG
  snprintf(print_buf, PRINT_BUF_LEN, "radio_msg %u == %s\n", radio_msg_cnt, radio_msg);
  Serial.print(print_buf);
#endif
  radio.write(&radio_msg, sizeof(radio_msg));
  radio_msg_cnt += 1U;
  delay(RADIO_MSG_DELAY_MS);

  dtostrf(hum, FLOAT_BUF_LEN - 1U, FLOAT_DEC_NB, float_buf);
  snprintf(radio_msg, sizeof(radio_msg), "H%s", float_buf);
#ifdef DEBUG
  snprintf(print_buf, PRINT_BUF_LEN, "radio_msg %u == %s\n", radio_msg_cnt, radio_msg);
  Serial.print(print_buf);
#endif
  radio.write(&radio_msg, sizeof(radio_msg));
  radio_msg_cnt += 1U;
  delay(RADIO_MSG_DELAY_MS);

  delay(LOOP_DELAY_MS);
}
