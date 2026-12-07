#pragma once
#include <vector>

#define CS_PIN   9
#define MOSI_PIN 11
#define CLK_PIN  10
#define MISO_PIN 12

static bool sdReady = false;
static String sdPath = "/";

static bool sdMount() {
  if (sdReady) return true;
  SPI.begin(CLK_PIN, MISO_PIN, MOSI_PIN, CS_PIN);
  sdReady = SD.begin(CS_PIN, SPI, 4000000);
  return sdReady;
}

static void sdReader() {
  btnWaitRelease();
  if (!sdMount()) {
    while (true) {
      btn.update(); netTask();
      if (btn.longPress(B_LEFT)) return;
      oled.clear(); oled.setScale(1); uiHeader("ФАЙЛЫ");
      oled.setCursor(0, 2); oled.print("SD надо вставить");
      oled.update(); delay(30);
    }
  }
  std::vector<String> names; std::vector<bool> dirs;
  int sel = 0, top = 0; bool reload = true;
  const int VIS = 6;

  while (true) {
    btn.update(); netTask();
    if (btn.longPress(B_LEFT)) return;

    if (reload) {
      names.clear(); dirs.clear(); sel = top = 0;
      File d = SD.open(sdPath);
      if (d && d.isDirectory()) {
        while (File f = d.openNextFile()) {
          names.push_back(String(f.name()));
          dirs.push_back(f.isDirectory());
          f.close();
          if (names.size() >= 64) break;
        }
        d.close();
      }
      reload = false;
    }

    if (names.size()) {
      if (btn.repeat(B_UP))   sel = (sel - 1 + (int)names.size()) % (int)names.size();
      if (btn.repeat(B_DOWN)) sel = (sel + 1) % (int)names.size();
      if (btn.pressed(B_RIGHT)) {
        String full = sdPath + names[sel];
        if (dirs[sel]) { sdPath = full + "/"; reload = true; btnWaitRelease(); }
        else {
          File f = SD.open(full, FILE_READ);
          String content; 
          while (f && f.available() && content.length() < TEXT_MAX) content += (char)f.read();
          if (f) f.close();
          showScrollText(names[sel].c_str(), content);
          btnWaitRelease();
        }
      }
    }
    if (btn.pressed(B_LEFT) && sdPath != "/") {
      int p = sdPath.lastIndexOf('/', sdPath.length() - 2);
      sdPath = (p <= 0) ? "/" : sdPath.substring(0, p + 1);
      reload = true;
    }

    oled.clear(); oled.setScale(1);
    uiHeader(sdPath.c_str());
    if (sel < top) top = sel;
    if (sel >= top + VIS) top = sel - VIS + 1;
    for (int i = 0; i < VIS; i++) {
      int idx = top + i;
      if (idx >= (int)names.size()) break;
      oled.setCursor(0, i + 1);
      oled.print(idx == sel ? '>' : ' ');
      oled.print(dirs[idx] ? "[" : " ");
      String n = names[idx];
      if (n.length() > 18) n = n.substring(0, 18);
      oled.print(n);
    }
    if (names.empty()) { oled.setCursor(0, 3); oled.print("пусто"); }
    oled.update(); delay(20);
  }
}