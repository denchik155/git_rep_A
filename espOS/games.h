#pragma once

void games() {
  oled.clear();
  oled.setScale(2);
  oled.setCursor(10,5);
  oled.print("игры работают");
  oled.update();

}