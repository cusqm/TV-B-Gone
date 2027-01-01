#define PIN_IR     3
#define PIN_IR2    5
#define PIN_IR3    6
#define PIN_BTN    4
#define PIN_LED    8
#define IR_RES     8
#define REPEAT     0  // 1 = loop until pressed again, 0 = single pass
#define TV_GAP_MS  30
#define AC_REPS    2

#include <IRremoteESP8266.h>
#include <IRsend.h>
#include <IRac.h>
#include <IRutils.h>
#include <driver/gpio.h>
#include "codes.h"

#if ESP_ARDUINO_VERSION_MAJOR >= 3
  #define IR_SETUP()        do { ledcAttachChannel(PIN_IR,  38000, IR_RES, 0); \
                                 ledcAttachChannel(PIN_IR2, 38000, IR_RES, 0); \
                                 ledcAttachChannel(PIN_IR3, 38000, IR_RES, 0); } while (0)
  #define IR_SETFREQ(f)     ledcChangeFrequency(PIN_IR, (f), IR_RES)
  #define IR_SETDUTY(d)     ledcWrite(PIN_IR, (d))
#else
  #define IR_CH 0
  #define IR_SETUP()        do { ledcSetup(IR_CH, 38000, IR_RES); ledcAttachPin(PIN_IR, IR_CH); \
                                 ledcAttachPin(PIN_IR2, IR_CH); ledcAttachPin(PIN_IR3, IR_CH); } while (0)
  #define IR_SETFREQ(f)     ledcSetup(IR_CH, (f), IR_RES)
  #define IR_SETDUTY(d)     ledcWrite(IR_CH, (d))
#endif

#define LED_ON()  digitalWrite(PIN_LED, LOW)
#define LED_OFF() digitalWrite(PIN_LED, HIGH)

IRac ac(PIN_IR);

static uint32_t gFreq = 38000;
volatile bool stopReq = false;

void IRAM_ATTR onButton() { stopReq = true; }

void waitMs(uint32_t ms) {
  while (ms-- && !stopReq) delay(1);
}

void waitRelease() {
  uint32_t t = millis();
  while (millis() - t < 50) {
    if (digitalRead(PIN_BTN) == LOW) t = millis();
    delay(1);
  }
}

void xmitCodeElement(uint16_t ontime, uint16_t offtime, bool carrier) {
  IR_SETDUTY(carrier ? 128 : 255);
  delayMicroseconds((uint32_t)ontime * 10);
  IR_SETDUTY(0);
  delayMicroseconds((uint32_t)offtime * 10);
}

void sendTable(const int *codes, const unsigned short *codes2, int sz) {
  for (int i = 0; i < sz && !stopReq; i++) {
    const int *cc = codes + 3 * i;
    uint32_t freq = pgm_read_dword(cc + 0);
    const unsigned short *code = codes2 + pgm_read_dword(cc + 2);

    if (freq && freq != gFreq) {
      IR_SETFREQ(freq);
      gFreq = freq;
    }

    for (int k = 0; k < pgm_read_dword(cc + 1) && !stopReq; k += 2)
      xmitCodeElement(pgm_read_word(code + k),
                      pgm_read_word(code + k + 1),
                      freq != 0);

    waitMs(TV_GAP_MS);
  }
}

void sweepTv() {
  sendTable(codes_us, codes2_us, sizeof(codes_us) / sizeof(codes_us[0]) / 3);
  sendTable(codes_eu, codes2_eu, sizeof(codes_eu) / sizeof(codes_eu[0]) / 3);
}

void boostPins() {
  for (uint8_t pin : { PIN_IR, PIN_IR2, PIN_IR3 })
    gpio_set_drive_capability((gpio_num_t)pin, GPIO_DRIVE_CAP_3);
}

void releasePwm() {
  for (uint8_t pin : { PIN_IR, PIN_IR2, PIN_IR3 }) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcDetach(pin);
#else
    ledcDetachPin(pin);
#endif
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
  }
  boostPins();
}

void restorePwm() {
  IR_SETUP();
  IR_SETFREQ(gFreq);
  IR_SETDUTY(0);
  boostPins();
}

void sendAcOff(decode_type_t protocol, int16_t model) {
  ac.next.protocol = protocol;
  ac.next.model = model;
  ac.next.power = false;
  ac.next.mode = stdAc::opmode_t::kCool;
  ac.next.degrees = 24;

  for (uint8_t r = 0; r < AC_REPS && !stopReq; r++) {
    ac.sendAc();
    waitMs(60);
  }
}

void sweepFuji() {
  for (int16_t model = 1; model <= 6 && !stopReq; model++)
    sendAcOff(decode_type_t::FUJITSU_AC, model);
}

void sweepKayann() {
  const decode_type_t list[] = { decode_type_t::COOLIX, decode_type_t::MIDEA,
                                 decode_type_t::GREE, decode_type_t::TCL112AC };
  for (decode_type_t p : list) {
    if (stopReq) break;
    sendAcOff(p, -1);
  }
}

void sweepModels(decode_type_t protocol, int16_t count) {
  for (int16_t model = 1; model <= count && !stopReq; model++)
    sendAcOff(protocol, model);
}

void sweepBrandModels() {
  sweepModels(decode_type_t::GREE, 3);
  sweepModels(decode_type_t::LG2, 6);
  sweepModels(decode_type_t::PANASONIC_AC, 6);
  sweepModels(decode_type_t::SHARP_AC, 3);
  sweepModels(decode_type_t::TCL112AC, 2);
  sweepModels(decode_type_t::WHIRLPOOL_AC, 2);
}

void sweepAllAc() {
  for (int i = 0; i <= kLastDecodeType && !stopReq; i++) {
    decode_type_t p = (decode_type_t)i;
    if (!IRac::isProtocolSupported(p)) continue;
    Serial.println(typeToString(p));
    sendAcOff(p, -1);
  }
}

void sweepAc() {
  releasePwm();
  sweepKayann();
  sweepFuji();
  sweepBrandModels();
  sweepAllAc();
  restorePwm();
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED, OUTPUT);
  LED_OFF();
  pinMode(PIN_BTN, INPUT_PULLUP);
  pinMode(PIN_IR, OUTPUT);
  digitalWrite(PIN_IR, LOW);
  IR_SETUP();
  IR_SETDUTY(0);
  boostPins();
  attachInterrupt(digitalPinToInterrupt(PIN_BTN), onButton, FALLING);

  LED_ON(); delay(120); LED_OFF(); delay(120);
  LED_ON(); delay(120); LED_OFF();
  delay(250);
}

void loop() {
  if (digitalRead(PIN_BTN) != LOW) return;
  delay(30);
  if (digitalRead(PIN_BTN) != LOW) return;

  LED_ON();
  waitRelease();
  stopReq = false;

  do {
    sweepTv();
    sweepAc();
  } while (REPEAT && !stopReq);

  IR_SETDUTY(0);
  LED_OFF();
  waitRelease();
}
