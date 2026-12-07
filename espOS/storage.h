#pragma once
#include <Preferences.h>

static Preferences prefs;
static uint16_t bestSnake = 0, bestDino = 0;

static void storageBegin() {
  prefs.begin("espos", false);
  bestSnake = prefs.getUShort("bestSnake", 0);
  bestDino  = prefs.getUShort("bestDino", 0);
}
static void saveBestSnake(uint16_t v) { if (v > bestSnake) { bestSnake = v; prefs.putUShort("bestSnake", v); } }
static void saveBestDino(uint16_t v)  { if (v > bestDino)  { bestDino  = v; prefs.putUShort("bestDino",  v); } }