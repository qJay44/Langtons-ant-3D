#ifndef LIGHT_H
#define LIGHT_H

#include "cglm/types-struct.h"
#include "utils.h"

typedef struct Light {
  float yaw, pitch; // Radians
  float focus;
  float intensity;
  vec3s color;
  vec3s dir; // Towards source
} Light;

static inline void lightUpdateDir(Light* self) {
  self->dir = getDirectionYawPitchRad(self->yaw, self->pitch);
}

static inline Light lightCreateDefault() {
  Light light;
  light.yaw = 0.f;
  light.pitch = PI_4;
  light.focus = 800.f;
  light.intensity = 2.f;
  light.color = (vec3s){{1.f, 1.f, 1.f}};

  lightUpdateDir(&light);

  return light;
}

#endif

