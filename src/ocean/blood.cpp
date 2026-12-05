#include "blood.h"
#include "../base/util.h"

#define GRAVITY 260.0f // px a second a second, on drops in the air

// What's left of a drop's speed when it falls into the water, and how quickly a cloud stops.
#define SPLASH 0.25f
#define DRAG 2.5f       // of its speed, per second
#define SINK_SPEED 3.0f // px a second that a cloud sinks once it has stopped

#define MIN_CLOUD_MS 2500 // until a cloud has faded into the water
#define MAX_CLOUD_MS 6000
#define MIN_CLOUD_RADIUS 3 // px, that it grows to
#define MAX_CLOUD_RADIUS 6

// A cloud is drawn as rings, from its edge, mostly water, to its middle, all blood; every cloud's edge first, then
// every cloud's next ring, and so on, so that clouds that overlap run together instead of showing their circles.
#define CLOUD_RINGS 3
#define CLOUD_EDGE 0.7f // how much of the water there is in a cloud's edge, 0 to 1

#define DROP_COLOR RGB565(235, 45, 45)   // flying
#define DROP_COLOR_2 RGB565(190, 25, 30) // every other one, darker
#define CLOUD_COLOR RGB565(205, 35, 40)  // a cloud as it starts, before it fades
#define SPLASH_COLOR RGB565(250, 90, 85) // the first moment of a cloud, where a drop hit the water

typedef struct {
  float x; // px
  float y;
  float vx; // px a second
  float vy;
  uint16_t age_ms;  // since it spread out in the water
  uint16_t life_ms; // until it has faded; 0 for a drop in the air, or none
  uint8_t radius;   // px that it grows to as a cloud; its size in the air
  bool is_alive;
  bool is_cloud; // in the water
} Drop;

struct Blood {
  BloodOptions options;
  uint16_t next; // where the next drop goes: the oldest, or one that's gone
  Drop drops[BLOOD_MAX_DROPS];
};

static float prv_random(float from, float to) {
  return from + (to - from) * random(1001) / 1000.0f;
}

// a to b, by t of 0 to 32, in RGB565.
static uint16_t prv_mix(uint16_t a, uint16_t b, int t) {
  int r = ((a >> 11) * (32 - t) + (b >> 11) * t) / 32;
  int g = (((a >> 5) & 0x3f) * (32 - t) + ((b >> 5) & 0x3f) * t) / 32;
  int bl = ((a & 0x1f) * (32 - t) + (b & 0x1f) * t) / 32;
  return (r << 11) | (g << 5) | bl;
}

static void prv_spread(Drop *drop) {
  drop->is_cloud = true;
  drop->vx *= SPLASH;
  drop->vy *= SPLASH;
  drop->age_ms = 0;
  drop->life_ms = random(MIN_CLOUD_MS, MAX_CLOUD_MS);
  drop->radius = random(MIN_CLOUD_RADIUS, MAX_CLOUD_RADIUS + 1);
}

BloodRef blood_init(BloodOptions options) {
  GUARD_OPTIONS(options.surface && options.left < options.right, "Blood needs a surface and left < right");

  ALLOC_REF(BloodRef, blood);
  blood->options = options;
  return blood;
}

void blood_spurt(BloodRef blood, BloodSpurt spurt) {
  if (!blood) {
    return;
  }
  for (int i = 0; i < spurt.count; i++) {
    Drop *drop = &blood->drops[blood->next];
    blood->next = (blood->next + 1) % BLOOD_MAX_DROPS;
    // Up: from up and a little to the sides to straight up, else any way; faster ones fewer.
    float angle = spurt.is_up ? prv_random(-PI * 0.85f, -PI * 0.15f) : prv_random(0, 2 * PI);
    float speed = spurt.speed * sqrtf(prv_random(0.05f, 1));
    *drop = Drop{.x = spurt.x,
                 .y = spurt.y,
                 .vx = spurt.vx + cosf(angle) * speed,
                 .vy = spurt.vy + sinf(angle) * speed,
                 .radius = (uint8_t)(random(3) == 0 ? 2 : 1),
                 .is_alive = true};
  }
}

void blood_update(BloodRef blood, uint32_t now, float seconds) {
  if (!blood) {
    return;
  }
  BloodOptions *options = &blood->options;
  uint16_t elapsed_ms = seconds * 1000;
  float drag = max(0.0f, 1 - DRAG * seconds);
  for (int i = 0; i < BLOOD_MAX_DROPS; i++) {
    Drop *drop = &blood->drops[i];
    if (!drop->is_alive) {
      continue;
    }
    if (drop->is_cloud) {
      drop->vx *= drag;
      drop->vy = drop->vy * drag + SINK_SPEED * (1 - drag);
    } else {
      drop->vy += GRAVITY * seconds;
    }
    drop->x += drop->vx * seconds;
    drop->y += drop->vy * seconds;
    if (drop->x < options->left || drop->x >= options->right || drop->y >= options->bottom) {
      drop->is_alive = false;
      continue;
    }
    float surface_y = surface_get_y(options->surface, drop->x, now);
    if (!drop->is_cloud && drop->y >= surface_y) {
      prv_spread(drop);
    } else if (drop->is_cloud) {
      drop->y = max(drop->y, surface_y); // floats on the surface, if it's there, as it rises and falls
      drop->age_ms += elapsed_ms;
      drop->is_alive = drop->age_ms < drop->life_ms;
    }
  }
}

void blood_draw(BloodRef blood, DisplayRef display) {
  if (!blood || !display) {
    return;
  }
  for (int i = 0; i < BLOOD_MAX_DROPS; i++) {
    Drop *drop = &blood->drops[i];
    if (drop->is_alive && !drop->is_cloud) {
      display->fillRect(lroundf(drop->x), lroundf(drop->y), drop->radius, drop->radius + 1,
                        i % 2 ? DROP_COLOR_2 : DROP_COLOR);
    }
  }
  uint16_t water = blood->options.water;
  for (int ring = 0; ring < CLOUD_RINGS; ring++) {
    float size = (float)(CLOUD_RINGS - ring) / CLOUD_RINGS;                 // of the cloud's radius
    float edge = CLOUD_EDGE * (CLOUD_RINGS - 1 - ring) / (CLOUD_RINGS - 1); // of the water in it
    for (int i = 0; i < BLOOD_MAX_DROPS; i++) {
      Drop *drop = &blood->drops[i];
      if (!drop->is_alive || !drop->is_cloud) {
        continue;
      }
      // Grows quickly to its size, and fades into the water slowly, the most at the end.
      float age = (float)drop->age_ms / drop->life_ms;
      float radius = drop->radius * min(1.0f, 0.4f + age * 3) * size;
      if (radius < 0.5f && ring > 0) {
        continue;
      }
      float fade = age * age;
      float t = fade + (1 - fade) * edge;
      uint16_t color = prv_mix(drop->age_ms < 80 ? SPLASH_COLOR : CLOUD_COLOR, water, t * 32);
      display->fillCircle(lroundf(drop->x), lroundf(drop->y), lroundf(radius), color);
    }
  }
}

void blood_deinit(BloodRef blood) {
  if (!blood) {
    return;
  }
  free(blood);
}
