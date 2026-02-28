/*
  41 LED Isik Soleni (Hilal 30 + Yildiz 11)
  - Ayrik LED pinleri ile calisir (NeoPixel degil)
  - Arduino Mega 2560 odakli tasarim
  - Uno/Nano pin sayisi yetmez; Mega kullanman onerilir.
*/

#include <Arduino.h>
#include <math.h>

#define HILAL_COUNT 30
#define STAR_COUNT  11
#define TOTAL_COUNT 41

#define FRAME_MS 16                 // ~62 FPS (akici)
#define MIN_BRIGHTNESS 6
#define MAX_BRIGHTNESS 255

// ---------------- Pin Haritasi (MEGA) ----------------
// Not: analogWrite PWM olmayan pinlerde de calisir ama tam PWM yerine ON/OFF davranabilir.
// Bu yuzden parlaklik gecisleri PWM pinlerinde daha yumusak olur.
const uint8_t hilalPins[HILAL_COUNT] = {
  2, 3, 4, 5, 6, 7, 8, 9, 10, 11,
  12, 13, 22, 23, 24, 25, 26, 27, 28, 29,
  30, 31, 32, 33, 34, 35, 36, 37, 38, 39
};

const uint8_t starPins[STAR_COUNT] = {
  40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50
};

uint8_t hilalBri[HILAL_COUNT];
uint8_t starBri[STAR_COUNT];

// ---------------- Sahne Motoru ----------------
struct SceneDef {
  uint16_t durationMs;
  uint8_t id;
};

enum SceneId : uint8_t {
  SCENE_GOLDEN_BREATH = 0,
  SCENE_COMET_SWEEP,
  SCENE_DUAL_WAVE,
  SCENE_GLITTER_STORM,
  SCENE_HEARTBEAT,
  SCENE_AURORA_FLOW,
  SCENE_STAR_RAIN,
  SCENE_RING_EXPLOSIONS,
  SCENE_MIRROR_CHASE,
  SCENE_FINALE
};

const SceneDef timeline[] = {
  { 90000, SCENE_GOLDEN_BREATH },
  { 85000, SCENE_COMET_SWEEP    },
  { 90000, SCENE_DUAL_WAVE      },
  { 80000, SCENE_GLITTER_STORM  },
  { 75000, SCENE_HEARTBEAT      },
  { 90000, SCENE_AURORA_FLOW    },
  { 85000, SCENE_STAR_RAIN      },
  { 80000, SCENE_RING_EXPLOSIONS},
  { 85000, SCENE_MIRROR_CHASE   },
  {120000, SCENE_FINALE         }
};

const uint8_t TIMELINE_LEN = sizeof(timeline) / sizeof(timeline[0]);

uint8_t currentSceneIndex = 0;
unsigned long sceneStartMs = 0;
unsigned long lastFrameMs  = 0;

float tGlobal = 0.0f;   // global zaman fazi
float tScene  = 0.0f;   // sahne ici faz

// ---------------- Yardimcilar ----------------
static inline uint8_t u8clamp(int v) {
  if (v < MIN_BRIGHTNESS) return MIN_BRIGHTNESS;
  if (v > MAX_BRIGHTNESS) return MAX_BRIGHTNESS;
  return (uint8_t)v;
}

static inline float f01(float x) {
  if (x < 0.0f) return 0.0f;
  if (x > 1.0f) return 1.0f;
  return x;
}

static inline float easeInOut(float x) {
  x = f01(x);
  return (x < 0.5f) ? (2.0f * x * x) : (1.0f - powf(-2.0f * x + 2.0f, 2.0f) * 0.5f);
}

static inline float tri(float x) {
  // 0..1 arasi ucgen dalga
  x = x - floorf(x);
  return 1.0f - fabsf(2.0f * x - 1.0f);
}

static inline float saw(float x) {
  x = x - floorf(x);
  return x;
}

void clearBuffers(uint8_t level = MIN_BRIGHTNESS) {
  for (uint8_t i = 0; i < HILAL_COUNT; i++) hilalBri[i] = level;
  for (uint8_t i = 0; i < STAR_COUNT;  i++) starBri[i]  = level;
}

void startupSelfTest() {
  // Baglantiyi anlik dogrulamak icin
  for (uint8_t i = 0; i < HILAL_COUNT; i++) analogWrite(hilalPins[i], 0);
  for (uint8_t i = 0; i < STAR_COUNT; i++)  analogWrite(starPins[i], 0);

  // Hilal dalga test
  for (uint8_t p = 0; p < HILAL_COUNT; p++) {
    analogWrite(hilalPins[p], 255);
    delay(20);
    analogWrite(hilalPins[p], 0);
  }

  // Yildiz flash test
  for (uint8_t r = 0; r < 2; r++) {
    for (uint8_t i = 0; i < STAR_COUNT; i++) analogWrite(starPins[i], 255);
    delay(120);
    for (uint8_t i = 0; i < STAR_COUNT; i++) analogWrite(starPins[i], 0);
    delay(100);
  }
}

// ---------------- Sahne Fonksiyonlari ----------------
void sceneGoldenBreath() {
  float breath = 0.50f + 0.50f * sinf(tGlobal * 0.55f);
  float shimmer = 0.50f + 0.50f * sinf(tGlobal * 2.4f);

  for (uint8_t i = 0; i < HILAL_COUNT; i++) {
    float pos = (float)i / (float)(HILAL_COUNT - 1);
    float w1 = sinf(tGlobal * 1.2f + pos * 7.2f);
    float w2 = cosf(tGlobal * 0.9f - pos * 4.1f);
    float v = 30.0f + breath * 120.0f + w1 * 55.0f + w2 * 30.0f + shimmer * 18.0f;
    hilalBri[i] = u8clamp((int)v);
  }

  for (uint8_t i = 0; i < STAR_COUNT; i++) {
    float p = tGlobal * (1.0f + i * 0.11f) + i * 1.13f;
    float tw = tri(p * 0.35f);
    int v = 20 + (int)(tw * tw * 210.0f);
    if (random(1000) < 9) v = 255;
    starBri[i] = u8clamp(v);
  }
}

void sceneCometSweep() {
  float cometPos = saw(tScene * 0.11f) * (HILAL_COUNT - 1);
  float breath = 0.45f + 0.55f * sinf(tGlobal * 0.6f);

  for (uint8_t i = 0; i < HILAL_COUNT; i++) {
    float d = fabsf((float)i - cometPos);
    float tail = expf(-d * 0.55f);
    float base = 14.0f + breath * 45.0f;
    float spark = (random(1000) < 18) ? random(20, 80) : 0;
    float v = base + tail * 220.0f + spark;
    hilalBri[i] = u8clamp((int)v);
  }

  for (uint8_t i = 0; i < STAR_COUNT; i++) {
    int v = 25 + (int)(tri(tGlobal * (0.25f + i * 0.03f) + i * 0.9f) * 90.0f);
    if (random(1000) < 16) v = 240 + random(16);
    starBri[i] = u8clamp(v);
  }
}

void sceneDualWave() {
  float mix = 0.5f + 0.5f * sinf(tScene * 0.25f);

  for (uint8_t i = 0; i < HILAL_COUNT; i++) {
    float pos = (float)i / (HILAL_COUNT - 1);
    float a = sinf(tGlobal * 2.0f + pos * 10.0f);
    float b = sinf(-tGlobal * 1.65f + pos * 13.5f);
    float v = 28.0f + (a * (1.0f - mix) + b * mix + 1.0f) * 95.0f;
    hilalBri[i] = u8clamp((int)v);
  }

  for (uint8_t i = 0; i < STAR_COUNT; i++) {
    float st = sinf(tGlobal * (2.2f + i * 0.17f) + i);
    int v = 25 + (int)((st * st) * 170.0f);
    starBri[i] = u8clamp(v);
  }
}

void sceneGlitterStorm() {
  float cloud = 0.5f + 0.5f * sinf(tGlobal * 0.35f);

  for (uint8_t i = 0; i < HILAL_COUNT; i++) {
    int v = 18 + (int)(cloud * 90.0f) + random(-12, 40);
    if (random(1000) < 30) v += random(80, 170);
    hilalBri[i] = u8clamp(v);
  }

  for (uint8_t i = 0; i < STAR_COUNT; i++) {
    int v = 22 + random(55);
    if (random(1000) < 180) v = 180 + random(76);
    starBri[i] = u8clamp(v);
  }
}

void sceneHeartbeat() {
  // kalp atimi: iki darbe + bosluk
  float beat = saw(tScene * 0.72f);
  float pulse = 0.0f;
  if (beat < 0.12f) pulse = 1.0f - beat / 0.12f;
  else if (beat > 0.16f && beat < 0.27f) pulse = 1.0f - (beat - 0.16f) / 0.11f;

  for (uint8_t i = 0; i < HILAL_COUNT; i++) {
    float pos = (float)i / (HILAL_COUNT - 1);
    float env = 0.35f + 0.65f * (1.0f - fabsf(pos - 0.45f));
    float texture = 0.5f + 0.5f * sinf(tGlobal * 3.0f + i * 0.7f);
    float v = 14.0f + pulse * env * 230.0f + texture * 25.0f;
    hilalBri[i] = u8clamp((int)v);
  }

  for (uint8_t i = 0; i < STAR_COUNT; i++) {
    float tw = tri(tGlobal * (0.5f + i * 0.05f) + i * 0.3f);
    int v = 18 + (int)(tw * 90.0f + pulse * 110.0f);
    starBri[i] = u8clamp(v);
  }
}

void sceneAuroraFlow() {
  float drift = tGlobal * 0.48f;
  for (uint8_t i = 0; i < HILAL_COUNT; i++) {
    float pos = i / (float)(HILAL_COUNT - 1);
    float ribbon = tri(drift + pos * 1.7f);
    float ribbon2 = tri(-drift * 0.8f + pos * 2.3f + 0.31f);
    float v = 22.0f + (0.65f * ribbon + 0.35f * ribbon2) * 220.0f;
    hilalBri[i] = u8clamp((int)v);
  }

  for (uint8_t i = 0; i < STAR_COUNT; i++) {
    int v = 20 + (int)(tri(drift * (1.2f + i * 0.08f) + i * 0.6f) * 140.0f);
    if (random(1000) < 20) v = 255;
    starBri[i] = u8clamp(v);
  }
}

void sceneStarRain() {
  float head = saw(tScene * 0.14f) * STAR_COUNT;

  for (uint8_t i = 0; i < HILAL_COUNT; i++) {
    float ambient = 0.4f + 0.6f * sinf(tGlobal * 0.7f + i * 0.3f);
    hilalBri[i] = u8clamp((int)(18 + ambient * 90));
  }

  for (uint8_t i = 0; i < STAR_COUNT; i++) {
    float d = fabsf((float)i - head);
    float v = 20.0f + expf(-d * 1.1f) * 230.0f;
    if (random(1000) < 15) v = 255;
    starBri[i] = u8clamp((int)v);
  }
}

void sceneRingExplosions() {
  float center = saw(tScene * 0.095f) * (HILAL_COUNT - 1);
  float ringPhase = saw(tScene * 0.52f);

  for (uint8_t i = 0; i < HILAL_COUNT; i++) {
    float d = fabsf((float)i - center);
    float ring = fabsf(d - (ringPhase * 8.0f));
    float pulse = expf(-ring * 0.9f);
    float glow = expf(-d * 0.25f);
    float v = 12.0f + pulse * 210.0f + glow * 55.0f;
    if (random(1200) < 12) v += random(30, 90);
    hilalBri[i] = u8clamp((int)v);
  }

  for (uint8_t i = 0; i < STAR_COUNT; i++) {
    int v = 16 + random(40);
    if (random(1000) < 90) v = 180 + random(76);
    starBri[i] = u8clamp(v);
  }
}

void sceneMirrorChase() {
  float p = saw(tScene * 0.16f);
  float leadL = p * (HILAL_COUNT / 2 - 1);
  float leadR = (HILAL_COUNT - 1) - leadL;

  for (uint8_t i = 0; i < HILAL_COUNT; i++) {
    float d1 = fabsf(i - leadL);
    float d2 = fabsf(i - leadR);
    float c1 = expf(-d1 * 0.75f);
    float c2 = expf(-d2 * 0.75f);
    float bed = 0.5f + 0.5f * sinf(tGlobal * 0.8f + i * 0.24f);
    float v = 10.0f + bed * 35.0f + (c1 + c2) * 180.0f;
    hilalBri[i] = u8clamp((int)v);
  }

  for (uint8_t i = 0; i < STAR_COUNT; i++) {
    float sync = tri(tScene * 0.35f + i * 0.13f);
    int v = 18 + (int)(sync * 220.0f);
    starBri[i] = u8clamp(v);
  }
}

void sceneFinale() {
  float x = f01(tScene / 60.0f);        // ilk 60 sn yukselis
  float ramp = easeInOut(x);

  for (uint8_t i = 0; i < HILAL_COUNT; i++) {
    float pos = i / (float)(HILAL_COUNT - 1);
    float chaos = sinf(tGlobal * (3.5f + pos * 0.8f) + i * 0.61f);
    float choir = tri(tGlobal * 0.42f + pos * 2.7f);
    float v = 18.0f + ramp * 120.0f + (chaos + 1.0f) * 45.0f + choir * 85.0f;
    if (random(1000) < 50) v += random(30, 120);
    hilalBri[i] = u8clamp((int)v);
  }

  for (uint8_t i = 0; i < STAR_COUNT; i++) {
    float tw = tri(tGlobal * (1.6f + i * 0.22f) + i * 0.33f);
    int v = 25 + (int)(tw * (150.0f + ramp * 90.0f));
    if (random(1000) < (uint16_t)(35 + ramp * 85)) v = 255;
    starBri[i] = u8clamp(v);
  }
}

void renderScene(uint8_t sceneId) {
  switch (sceneId) {
    case SCENE_GOLDEN_BREATH:  sceneGoldenBreath();  break;
    case SCENE_COMET_SWEEP:    sceneCometSweep();    break;
    case SCENE_DUAL_WAVE:      sceneDualWave();      break;
    case SCENE_GLITTER_STORM:  sceneGlitterStorm();  break;
    case SCENE_HEARTBEAT:      sceneHeartbeat();     break;
    case SCENE_AURORA_FLOW:    sceneAuroraFlow();    break;
    case SCENE_STAR_RAIN:      sceneStarRain();      break;
    case SCENE_RING_EXPLOSIONS:sceneRingExplosions();break;
    case SCENE_MIRROR_CHASE:   sceneMirrorChase();   break;
    default:                   sceneFinale();        break;
  }
}

void applyToPins() {
  for (uint8_t i = 0; i < HILAL_COUNT; i++) analogWrite(hilalPins[i], hilalBri[i]);
  for (uint8_t i = 0; i < STAR_COUNT; i++)  analogWrite(starPins[i], starBri[i]);
}

void setup() {
  Serial.begin(115200);
  Serial.println(F("=== 41 LED Buyuleyici Isik Soleni (MEGA) ==="));

  for (uint8_t i = 0; i < HILAL_COUNT; i++) pinMode(hilalPins[i], OUTPUT);
  for (uint8_t i = 0; i < STAR_COUNT; i++)  pinMode(starPins[i], OUTPUT);

  randomSeed((unsigned long)analogRead(A0) ^ micros());

  clearBuffers(0);
  applyToPins();
  startupSelfTest();

  sceneStartMs = millis();
  lastFrameMs = sceneStartMs;
}

void loop() {
  unsigned long now = millis();
  if (now - lastFrameMs < FRAME_MS) return;

  // kare adimi (dt) -> board yavaslasa da animasyon akiciligi bozulmaz
  float dt = (now - lastFrameMs) * 0.001f;
  lastFrameMs = now;

  tGlobal += dt * 1.00f;
  tScene  += dt * 1.00f;

  if (now - sceneStartMs >= timeline[currentSceneIndex].durationMs) {
    currentSceneIndex = (currentSceneIndex + 1) % TIMELINE_LEN;
    sceneStartMs = now;
    tScene = 0.0f;

    Serial.print(F("Sahne -> "));
    Serial.println(timeline[currentSceneIndex].id);
  }

  renderScene(timeline[currentSceneIndex].id);
  applyToPins();
}
