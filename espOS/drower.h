
#pragma once
static uint8_t canvas[128 * 8];        

static inline void cvDot(int x, int y, uint8_t c) {
  if (x < 0 || x > 127 || y < 0 || y > 63) return;
  if (c) canvas[(y >> 3) * 128 + x] |= (1 << (y & 7));
  else   canvas[(y >> 3) * 128 + x] &= ~(1 << (y & 7));
}

static void drower() {
  int cx = 64, cy = 32;
  btnWaitRelease();
  uint32_t both = 0;
  while (true) {
    btn.update(); netTask();
    if (btn.longPress(B_LEFT)) return;

    if (btn.repeat(B_UP))    cy--;
    if (btn.repeat(B_DOWN))  cy++;
    if (btn.repeat(B_RIGHT)) cx++;
    if (btn.pressed(B_LEFT)) cx--;          
    cx = (cx + 128) % 128; cy = (cy + 64) % 64;
    cvDot(cx, cy, 1);                      

    if (btn.down(B_UP) && btn.down(B_DOWN)) {  
      if (both == 0) both = millis();
      else if (millis() - both > 600) { memset(canvas, 0, sizeof(canvas)); both = 0; }
    } else both = 0;

    oled.clear();
    for (int p = 0; p < 8; p++)
      for (int x = 0; x < 128; x++) {
        uint8_t byte = canvas[p * 128 + x];
        while (byte) { uint8_t b = __builtin_ctz(byte); oled.dot(x, p * 8 + b, 1); byte &= byte - 1; }
      }
    if ((millis() / 250) % 2) {
      oled.dot(cx, cy, 0);
      oled.rect(cx - 2, cy - 2, cx + 2, cy + 2, OLED_STROKE);
    }

    oled.update(); delay(15);
  }
}