#ifndef CAMERA_H
#define CAMERA_H

#include "cglm/types-struct.h"

typedef struct Camera {
  vec3s position, up;
  vec2s sensitivity;
  float yaw, pitch; // Radians
  float speed, speedMult;

  vec3s orientation;

  mat4s proj;
  mat4s view;
  mat4s pv;
  mat4s pvInv;
} Camera;

Camera cameraCreateDefault();

void cameraMoveCallback(Camera* self, vec2s mousePos, vec2s windowSize);
void cameraSetPerspectiveProjection(Camera* self, float fov, float aspectRatio, float near, float far);
void cameraUpdate(Camera* self);

#endif

