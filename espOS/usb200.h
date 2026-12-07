
#pragma once

static void usb200() {
  btnWaitRelease();
  uint32_t t0 = millis();
  while (true) {
    btn.update(); netTask();
    if (btn.longPress(B_LEFT)) return;
    oled.clear(); oled.setScale(1); uiHeader("USB200");
    char b[24];
    snprintf(b, sizeof(b), "heap %u B", (unsigned)ESP.getFreeHeap());
    oled.setCursor(0, 3); oled.print(b);
    snprintf(b, sizeof(b), "up   %lus", (unsigned long)((millis() - t0) / 1000));
    oled.update(); delay(50);
  }
}