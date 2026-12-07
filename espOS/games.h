#pragma once
#include "dino_sprites.h"

//змейка
#define SN_CELL 4
#define SN_GW   32
#define SN_GH   13
#define SN_FY   9
#define SN_MAX  180

static void snakeGame() {
  while (true) {
    uint8_t sx[SN_MAX], sy[SN_MAX];
    int len = 3, dx = 1, dy = 0, ndx = 1, ndy = 0;
    int fx = 20, fy = 6;
    uint16_t score = 0, step = 170;
    bool over = false;
    uint32_t tStep = millis(), tDraw = 0;

    auto reset = [&]() {
      len = 3; dx = ndx = 1; dy = ndy = 0;
      sx[0] = 8; sy[0] = 6; sx[1] = 7; sy[1] = 6; sx[2] = 6; sy[2] = 6;
      score = 0; step = 170; over = false; tStep = millis();
    };
    auto spawnFood = [&]() {
      while (true) {
        fx = random(SN_GW); fy = random(SN_GH);
        bool hit = false;
        for (int i = 0; i < len; i++) if (sx[i] == fx && sy[i] == fy) { hit = true; break; }
        if (!hit) return;
      }
    };
    reset(); spawnFood();
    btnWaitRelease();

    while (true) {
      btn.update(); netTask();
      if (btn.longPress(B_LEFT)) return;

      if (over) {
        if (btn.pressed(B_RIGHT)) { reset(); spawnFood(); btnWaitRelease(); }
      } else {
        if (btn.pressed(B_UP)    && dy == 0) { ndx = 0;  ndy = -1; }
        if (btn.pressed(B_DOWN)  && dy == 0) { ndx = 0;  ndy =  1; }
        if (btn.pressed(B_LEFT)  && dx == 0) { ndx = -1; ndy =  0; }
        if (btn.pressed(B_RIGHT) && dx == 0) { ndx = 1;  ndy =  0; }  
      }

      uint32_t now = millis();
      if (!over && now - tStep >= step) {
        tStep = now;
        dx = ndx; dy = ndy;
        int nx = sx[0] + dx, ny = sy[0] + dy;
        if (nx < 0 || ny < 0 || nx >= SN_GW || ny >= SN_GH) over = true;
        for (int i = 0; i < len && !over; i++) if (sx[i] == nx && sy[i] == ny) over = true;

        if (!over) {
          bool eat = (nx == fx && ny == fy);
          if (!eat) {
            for (int i = len - 1; i > 0; i--) { sx[i] = sx[i - 1]; sy[i] = sy[i - 1]; }
          } else {
            if (len < SN_MAX) {
              for (int i = len; i > 0; i--) { sx[i] = sx[i - 1]; sy[i] = sy[i - 1]; }
              len++;
            }
            score++;
            if (step > 70) step -= 4;
            spawnFood();
          }
          sx[0] = nx; sy[0] = ny;
        } else saveBestSnake(score);
      }

      if (now - tDraw >= 30) {
        tDraw = now;
        oled.clear(); oled.setScale(1);
        char b[24];
        snprintf(b, sizeof(b), "ЗМЕЙКА %u  HI %u", score, bestSnake);
        oled.setCursor(0, 0); oled.print(b);
        oled.line(0, 7, 127, 7);
        for (int i = 0; i < len; i++) {
          int x = sx[i] * SN_CELL, y = SN_FY + sy[i] * SN_CELL;
          oled.rect(x, y, x + 2, y + 2, OLED_FILL);
        }
        int fxx = fx * SN_CELL, fyy = SN_FY + fy * SN_CELL;
        if ((now / 200) % 2) oled.rect(fxx, fyy, fxx + 2, fyy + 2, OLED_STROKE);
        else oled.rect(fxx, fyy, fxx + 2, fyy + 2, OLED_FILL);

        if (over) {
          uiBox(14, 16, 113, 50);
          uiCenter(3, "ЛОХ");
          snprintf(b, sizeof(b), "%u / HI %u", score, bestSnake);
        }
        oled.update();
      }
      delay(2);
    }
  }
}

#define DN_GROUND 58
#define DN_X      4
#define DN_FPS    50

struct DnObs { float x = 0; uint8_t type = 0; bool on = false; };

static void dnObsBox(const DnObs& o, int& x0, int& y0, int& x1, int& y1) {
  int x = (int)o.x;
  switch (o.type) {
    case 0: x0 = x + 1; x1 = x + 4;  y1 = DN_GROUND - 1; y0 = DN_GROUND - 12; break;
    case 1: x0 = x + 1; x1 = x + 8;  y1 = DN_GROUND - 1; y0 = DN_GROUND - 18; break;
    case 2: x0 = x + 1; x1 = x + 18; y1 = DN_GROUND - 1; y0 = DN_GROUND - 12; break;
    case 3: x0 = x + 1; x1 = x + 13; y0 = DN_GROUND - 12; y1 = y0 + 7; break;
    default:x0 = x + 1; x1 = x + 13; y0 = DN_GROUND - 22; y1 = y0 + 7; break;
  }
}

static void dinoGame() {
  while (true) {
    float speed = 3.0f, dist = 0, gapAcc = 0, nextGap = 70;
    float h = 0, vy = 0;
    bool ducking = false, dead = false;
    uint16_t score = 0;
    uint8_t anim = 0;
    DnObs ob[3];
    float cloudX[2] = {90, 30};
    uint32_t tFrame = millis();
    btnWaitRelease();

    while (true) {
      btn.update(); netTask();
      if (btn.longPress(B_LEFT)) return;

      uint32_t now = millis();
      if (now - tFrame < 1000 / DN_FPS) { delay(2); continue; }
      tFrame = now;
      anim++;

      if (dead) {
        if (btn.pressed(B_RIGHT)) break;
      } else {
        if ((btn.pressed(B_UP) || btn.pressed(B_RIGHT)) && h <= 0.01f) vy = 7.0f;
        ducking = btn.down(B_DOWN);
        if (h > 0 || vy > 0) {
          h += vy;
          vy -= ducking ? 1.4f : 0.6f;
          if (h <= 0) { h = 0; vy = 0; }
        }
        bool duckNow = ducking && h <= 0.01f;

        speed = min(6.5f, 3.0f + dist / 2500.0f);
        dist += speed; gapAcc += speed;
        score = (uint16_t)(dist / 10.0f);

        if (gapAcc >= nextGap) {
          for (int i = 0; i < 3; i++) if (!ob[i].on) {
            ob[i].on = true; ob[i].x = 128;
            int r = random(100);
            if (score > 150 && r < 25) ob[i].type = random(2) ? 3 : 4;
            else if (r < 45) ob[i].type = 0;
            else if (r < 75) ob[i].type = 1;
            else ob[i].type = 2;
            break;
          }
          gapAcc = 0;
          nextGap = random(55, 110) + speed * 10;
        }
        for (int i = 0; i < 3; i++) if (ob[i].on) {
          ob[i].x -= speed * ((ob[i].type >= 3) ? 1.15f : 1.0f);
          if (ob[i].x < -26) ob[i].on = false;
        }
        for (int i = 0; i < 2; i++) {
          cloudX[i] -= speed * 0.25f;
          if (cloudX[i] < -14) cloudX[i] = 128 + random(0, 60);
        }

        int dw = duckNow ? DUCK_W : DINO_W;
        int dh = duckNow ? DUCK_H : DINO_H;
        int dx0 = DN_X + (duckNow ? 2 : 4);
        int dx1 = DN_X + dw - 3;
        int dy0 = DN_GROUND - dh - (int)h + 2;
        int dy1 = DN_GROUND - (int)h - 1;
        for (int i = 0; i < 3; i++) if (ob[i].on) {
          int ox0, oy0, ox1, oy1;
          dnObsBox(ob[i], ox0, oy0, ox1, oy1);
          if (dx0 <= ox1 && dx1 >= ox0 && dy0 <= oy1 && dy1 >= oy0) {
            dead = true; saveBestDino(score); break;
          }
        }
      }

      oled.clear(); oled.setScale(1);
      char b[26];
      snprintf(b, sizeof(b), "HI %u", bestDino);
      oled.setCursor(0, 0); oled.print(b);
      snprintf(b, sizeof(b), "%04u", score);
      oled.setCursor(98, 0); oled.print(b);

      for (int i = 0; i < 2; i++) drawArt((int)cloudX[i], 12 + i * 9, CLOUD, ART_H(CLOUD));
      oled.line(0, DN_GROUND, 127, DN_GROUND);
      for (int x = -((int)dist % 8); x < 128; x += 8) oled.dot(x + 2, DN_GROUND + 2, 1);

      for (int i = 0; i < 3; i++) if (ob[i].on) {
        int x = (int)ob[i].x;
        switch (ob[i].type) {
          case 0: drawArt(x, DN_GROUND - ART_H(CACTUS_S), CACTUS_S, ART_H(CACTUS_S)); break;
          case 1: drawArt(x, DN_GROUND - ART_H(CACTUS_L), CACTUS_L, ART_H(CACTUS_L)); break;
          case 2:
            for (int k = 0; k < 3; k++) drawArt(x + k * 7, DN_GROUND - ART_H(CACTUS_S), CACTUS_S, ART_H(CACTUS_S));
            break;
          default: {
            int y = (ob[i].type == 3) ? DN_GROUND - 12 : DN_GROUND - 22;
            const char* const* art = ((anim / 6) % 2) ? BIRD1 : BIRD2;
            drawArt(x, y, art, ART_H(BIRD1));
          }
        }
      }

      bool duckNow = ducking && h <= 0.01f && !dead;
      const char* const* art;
      int artH;
      if (dead)            { art = DINO_DEAD; artH = ART_H(DINO_DEAD); }
      else if (h > 0.01f)  { art = DINO_JUMP; artH = ART_H(DINO_JUMP); }
      else if (duckNow)    { art = ((anim / 4) % 2) ? DINO_DUCK1 : DINO_DUCK2; artH = DUCK_H; }
      else                 { art = ((anim / 4) % 2) ? DINO_RUN1 : DINO_RUN2;   artH = DINO_H; }
      drawArt(DN_X, DN_GROUND - artH - (int)h, art, artH);

      if (dead) {
        uiBox(10, 14, 117, 48);
        uiCenter(2, "ЛОХ");
        snprintf(b, sizeof(b), "%u  HI %u", score, bestDino);
        uiCenter(4, b);
      }
      oled.update();
    }
  }
}

static void games() {
  const char* items[] = {"1.ЗМЕЙКА", "2.ДИНОЗАВРИК"};
  const int N = 2;
  int sel = 0;
  btnWaitRelease();
  while (true) {
    btn.update(); netTask();
    if (btn.longPress(B_LEFT)) return;
    if (btn.repeat(B_UP))   sel = (sel - 1 + N) % N;
    if (btn.repeat(B_DOWN)) sel = (sel + 1) % N;
    if (btn.pressed(B_RIGHT)) {
      btnWaitRelease();
      if (sel == 0) snakeGame(); else dinoGame();
      btnWaitRelease();
    }
    oled.clear(); oled.setScale(1);
    uiHeader("ИГРЫ");
    char b[32];
    for (int i = 0; i < N; i++) {
      oled.setCursor(2, i + 2);
      oled.print(i == sel ? '>' : ' ');
      oled.print(items[i]);
    }
    snprintf(b, sizeof(b), "HI: %u / %u", bestSnake, bestDino);
    oled.setCursor(0, 6); oled.print(b);

    oled.update();
    delay(20);
  }
}