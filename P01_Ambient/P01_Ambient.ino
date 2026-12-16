#include "Board.h"
#include "Panel.h"
#include "Page.h"

bool lampOn = true;
int level = 30, effect = 0;
uint32_t rgb = 0xffaf67;
bool changed = true;

void state() {
  char json[96];
  snprintf(json, sizeof(json), "{\"on\":%d,\"level\":%d,\"mode\":%d,\"rgb\":\"%06lx\"}",
           lampOn, level, effect, (unsigned long)rgb);
  respond(json);
}

void control() {
  int v;
  if (numberArg("on", 0, 1, v)) lampOn = v;
  else if (numberArg("level", 0, 100, v)) level = v;
  else if (numberArg("mode", 0, 2, v)) effect = v;
  else if (http.hasArg("rgb")) {
    String c = http.arg("rgb");
    if (c.length() != 6) return reject("请输入六位颜色值");
    for (int i = 0; i < 6; ++i)
      if (!isxdigit((unsigned char)c[i])) return reject("颜色值无效");
    rgb = strtoul(c.c_str(), nullptr, 16);
  } else return reject("参数超出范围");
  changed = true;
  state();
}

void animateLamp() {
  static uint32_t last = 0;
  uint32_t now = millis();
  if (!changed && (!lampOn || !effect || now - last < 35)) return;
  last = now;
  changed = false;
  if (!lampOn || !level) {
    board::color(0, 0, 0);
    return;
  }
  float gain = level / 100.0f;
  if (effect == 1) gain *= 0.55f - 0.45f * cosf((now % 3200) * 0.0019634954f);
  uint8_t r = (rgb >> 16) * gain + 0.5f;
  uint8_t g = ((rgb >> 8) & 255) * gain + 0.5f;
  uint8_t b = (rgb & 255) * gain + 0.5f;
  if (effect != 2) board::color(r, g, b);
  else {
    int head = (now / 230) % 5;
    for (int i = 0; i < 5; ++i) {
      int d = i == head ? 1 : 12;
      board::pixel(i, r/d, g/d, b/d);
    }
  }
}

void setup() {
  Serial.begin(115200);
  board::beginPixels();
  animateLamp();
  beginPanel(PAGE, state, control);
}

void loop() {
  http.handleClient();
  animateLamp();
  delay(2);
}
