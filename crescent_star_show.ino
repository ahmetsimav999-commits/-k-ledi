#include <Adafruit_NeoPixel.h>

// -------------------- Donanim Ayarlari --------------------
#define LED_PIN       6
#define TOTAL_LEDS    41
#define CRESCENT_CNT  30
#define STAR_CNT      11
#define STAR_START    30
#define BRIGHTNESS    180
#define FPS_DELAY_MS  25

Adafruit_NeoPixel strip(TOTAL_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);

uint8_t currentScene = 0;
unsigned long sceneStartMs = 0;
uint16_t frame = 0;

uint32_t wheel(uint8_t p);
void setAll(uint8_t r, uint8_t g, uint8_t b);
void startupTest();
void drawSceneMoonAndStars();
void drawSceneComet();
void drawSceneAurora();
void drawSceneFireworks();

void setup() {
  strip.begin();
  strip.setBrightness(BRIGHTNESS);
  strip.show();

  randomSeed((unsigned long)analogRead(A0) ^ micros());

  // Tinkercad'de baglantiyi aninda dogrulamak icin kisa test
  startupTest();

  sceneStartMs = millis();
}

void loop() {
  const unsigned long SCENE_MS = 7000;
  unsigned long now = millis();

  if (now - sceneStartMs > SCENE_MS) {
    currentScene = (currentScene + 1) % 4;
    sceneStartMs = now;
  }

  switch (currentScene) {
    case 0: drawSceneMoonAndStars(); break;
    case 1: drawSceneComet(); break;
    case 2: drawSceneAurora(); break;
    default: drawSceneFireworks(); break;
  }

  strip.show();
  frame++;
  delay(FPS_DELAY_MS);
}

void startupTest() {
  setAll(255, 0, 0); strip.show(); delay(250);
  setAll(0, 255, 0); strip.show(); delay(250);
  setAll(0, 0, 255); strip.show(); delay(250);
  setAll(0, 0, 0);   strip.show(); delay(100);
}

void setAll(uint8_t r, uint8_t g, uint8_t b) {
  for (uint8_t i = 0; i < TOTAL_LEDS; i++) {
    strip.setPixelColor(i, r, g, b);
  }
}

uint32_t wheel(uint8_t p) {
  p = 255 - p;
  if (p < 85) {
    return strip.Color(255 - p * 3, 0, p * 3);
  }
  if (p < 170) {
    p -= 85;
    return strip.Color(0, p * 3, 255 - p * 3);
  }
  p -= 170;
  return strip.Color(p * 3, 255 - p * 3, 0);
}

void drawSceneMoonAndStars() {
  // Her kareyi bastan ciziyoruz -> eski veri kalmiyor
  setAll(0, 0, 0);

  // Hilal: altin nefes efekti
  uint8_t breath = 60 + (sin((frame % 360) * 0.05) + 1.0) * 97;
  for (uint8_t i = 0; i < CRESCENT_CNT; i++) {
    uint8_t wave = 80 + (sin((frame * 0.08) + (i * 0.35)) + 1.0) * 87;
    uint8_t v = (uint16_t)wave * breath / 255;
    strip.setPixelColor(i, v, (uint8_t)(v * 0.65), 0);
  }

  // Yildizlar: random pirlama
  for (uint8_t i = STAR_START; i < TOTAL_LEDS; i++) {
    uint8_t tw = random(0, 100);
    if (tw < 14) {
      strip.setPixelColor(i, 180, 180, 255);
    } else {
      uint8_t d = random(8, 40);
      strip.setPixelColor(i, d, d, d + 10);
    }
  }
}

void drawSceneComet() {
  setAll(0, 0, 0);

  // Yildizlar hafif sabit
  for (uint8_t i = STAR_START; i < TOTAL_LEDS; i++) {
    uint8_t d = 20 + random(0, 35);
    strip.setPixelColor(i, d, d, d + 8);
  }

  // Hilal ustunde gezen kuyruklu yildiz
  uint8_t head = (frame / 2) % CRESCENT_CNT;
  for (uint8_t i = 0; i < CRESCENT_CNT; i++) {
    int16_t dist = head - i;
    if (dist < 0) dist = -dist;

    if (dist == 0) strip.setPixelColor(i, 255, 220, 120);
    else if (dist == 1) strip.setPixelColor(i, 180, 110, 40);
    else if (dist == 2) strip.setPixelColor(i, 90, 45, 15);
    else strip.setPixelColor(i, 5, 2, 0);
  }
}

void drawSceneAurora() {
  setAll(0, 0, 0);

  for (uint8_t i = 0; i < CRESCENT_CNT; i++) {
    uint8_t w = (uint8_t)(frame * 2 + i * 10);
    uint32_t c = wheel(w);
    // Parlakligi kis
    uint8_t r = ((uint8_t)(c >> 16)) / 3;
    uint8_t g = ((uint8_t)(c >> 8)) / 2;
    uint8_t b = ((uint8_t)c) / 2;
    strip.setPixelColor(i, r, g, b);
  }

  for (uint8_t i = STAR_START; i < TOTAL_LEDS; i++) {
    uint8_t d = random(5, 45);
    strip.setPixelColor(i, d, d, d + 12);
  }
}

void drawSceneFireworks() {
  setAll(0, 0, 0);

  // Hilalde dolasan sicak patlama merkezi
  uint8_t center = (frame / 3) % CRESCENT_CNT;
  for (uint8_t i = 0; i < CRESCENT_CNT; i++) {
    int16_t d = i - center;
    if (d < 0) d = -d;

    if (d <= 1) strip.setPixelColor(i, 255, 120, 20);
    else if (d <= 3) strip.setPixelColor(i, 130, 45, 8);
    else strip.setPixelColor(i, 8, 2, 0);
  }

  // Yildizlarda beyaz cakma
  for (uint8_t i = STAR_START; i < TOTAL_LEDS; i++) {
    if (random(0, 100) < 18) strip.setPixelColor(i, 255, 255, 255);
    else strip.setPixelColor(i, 12, 12, 20);
  }
}
