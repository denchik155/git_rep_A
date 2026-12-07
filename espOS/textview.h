#pragma once
#include <vector>

static std::vector<String> wrapText(const String& src, int cols) {
  std::vector<String> lines;
  String s = translitUtf8(src);
  String line;
  size_t i = 0, n = s.length();
  while (i < n && lines.size() < 400) {
    char c = s[i];
    if (c == '\r') { i++; continue; }
    if (c == '\n') { lines.push_back(line); line = ""; i++; continue; }
    if (c == ' ' || c == '\t') {
      if (line.length() == 0) { i++; continue; }
      if ((int)line.length() < cols) line += ' ';
      else { lines.push_back(line); line = ""; }
      i++; continue;
    }
    size_t j = i;
    while (j < n && s[j] != ' ' && s[j] != '\n' && s[j] != '\r' && s[j] != '\t') j++;
    String w = s.substring(i, j); i = j;
    if ((int)w.length() > cols) {
      for (size_t k = 0; k < w.length(); k++) {
        line += w[k];
        if ((int)line.length() == cols) { lines.push_back(line); line = ""; }
      }
      continue;
    }
    if ((int)line.length() + (int)w.length() > cols) { lines.push_back(line); line = w; }
    else line += w;
  }
  if (line.length() || lines.empty()) lines.push_back(line);
  return lines;
}

static void showScrollText(const char* title, const String& text) {
  std::vector<String> lines = wrapText(text, TEXT_COLS);
  const int VIS = 6;
  int top = 0;
  btnWaitRelease();
  while (true) {
    btn.update(); netTask();
    if (btn.longPress(B_LEFT)) return;
    int maxTop = max(0, (int)lines.size() - VIS);
    if (btn.repeat(B_UP))   top = max(0, top - 1);
    if (btn.repeat(B_DOWN)) top = min(maxTop, top + 1);
    if (btn.pressed(B_RIGHT)) top = min(maxTop, top + VIS);

    oled.clear(); oled.setScale(1);
    uiHeader(title);
    for (int i = 0; i < VIS; i++) {
      int idx = top + i;
      if (idx >= (int)lines.size()) break;
      oled.setCursor(0, i + 1);
      oled.print(lines[idx]);
    }
    char b[24];
    snprintf(b, sizeof(b), "%d/%d", top + 1, (int)lines.size());
    oled.setCursor(0, 7); oled.print(b);

    oled.update();
    delay(15);
  }
}

static void textView() {
  textIsNew = false;
  if (!netText.length()) {
    btnWaitRelease();
    while (true) {
      btn.update(); netTask();
      if (btn.longPress(B_LEFT)) return;
      if (netText.length()) break;
      oled.clear(); oled.setScale(1);
      uiHeader("ТЕКСТ");
      oled.setCursor(0, 2); oled.print("Текста нетуу");

      oled.update();
      delay(30);
    }
  }
  showScrollText("TEXT", netText);
}