#pragma onse

void usb200() {
  oled.clear();
  oled.setScale(2);
  oled.setCursor(10, 5);
  oled.print("работает");
  oled.update();

}