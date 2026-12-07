#pragma once
#define SCR_W 128
#define SCR_H 64
#define TEXT_COLS 21          


#define TEXT_TRANSLIT 0

static inline void uiHeader(const char* title) {
  oled.setCursor(0, 0);
  oled.print(title);
  oled.line(0, 7, 127, 7);
}
static inline void uiCenter(uint8_t row, const char* s) {
  int w = (int)strlen(s) * 6;
  oled.setCursor(w < 128 ? (128 - w) / 2 : 0, row);
  oled.print(s);
}
static inline void uiBox(int x0, int y0, int x1, int y1) {
  oled.rect(x0, y0, x1, y1, OLED_CLEAR);
  oled.rect(x0, y0, x1, y1, OLED_STROKE);
}


static inline void drawArt(int x, int y, const char* const* rows, int h, uint8_t color = 1) {
  for (int r = 0; r < h; r++) {
    const char* row = rows[r];
    for (int c = 0; row[c]; c++) {
      if (row[c] == '#' || row[c] == 'X' || row[c] == '1') {
        int px = x + c, py = y + r;
        if (px >= 0 && px < SCR_W && py >= 0 && py < SCR_H) oled.dot(px, py, color);
      }
    }
  }
}

static const char* const RU_TR[32] = {
  "A","B","V","G","D","E","Zh","Z","I","I","K","L","M","N","O","P",
  "R","S","T","U","F","Kh","Ts","Ch","Sh","Shch","","Y","","E","Yu","Ya"
};

static String translitUtf8(const String& in) {
#if !TEXT_TRANSLIT
  return in;
#else
  String out; out.reserve(in.length() + 16);
  for (size_t i = 0; i < in.length(); i++) {
    uint8_t c = (uint8_t)in[i];
    if (c < 128) { out += (char)c; continue; }
    if ((c == 0xD0 || c == 0xD1) && i + 1 < in.length()) {
      uint8_t d = (uint8_t)in[++i];
      uint16_t cp = ((c & 0x1F) << 6) | (d & 0x3F);
      if (cp == 0x401) { out += "Yo"; continue; }
      if (cp == 0x451) { out += "yo"; continue; }
      if (cp >= 0x410 && cp <= 0x44F) {
        int idx = cp - 0x410; bool low = false;
        if (idx >= 32) { idx -= 32; low = true; }
        String s(RU_TR[idx]);
        if (low) s.toLowerCase();
        out += s;
      } else out += '?';
    }
  }
  return out;
#endif
}