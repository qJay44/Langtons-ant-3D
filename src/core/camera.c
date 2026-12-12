#include "camera.h"

#include "cglm/struct/cam.h"
#include "cglm/struct/mat4.h"
#include "cglm/struct/vec2.h"
#include "cglm/struct/vec3.h"
#include "cglm/util.h"
#include "utils.h"

Camera cameraCreateDefault() {
  Camera camera = {0};
  camera.position = (vec3s){{10.f, 10.f, 10.f}};
  camera.up = (vec3s){{0.f, 1.f, 0.f}};
  camera.sensitivity = (vec2s){{2.f, 2.f}};
  camera.yaw = glm_rad(-120.f);
  camera.pitch = glm_rad(-30.f);
  camera.speed = 10.f;
  camera.speedMult = 2.f;

  camera.orientation = getDirectionYawPitchRad(camera.yaw, camera.pitch);

  return camera;
}

void cameraMoveCallback(Camera* self, vec2s mousePos, vec2s windowSize) {
  static bool firstMove = true;

  if (firstMove) {
    mousePos.x = windowSize.x * 0.5f;
    mousePos.y = windowSize.y * 0.5f;
    firstMove = false;
  }

  vec2s windowCenter = (vec2s){{windowSize.x * 0.5f, windowSize.y * 0.5f}};
  vec2s distFromCenter = glms_vec2_sub(mousePos, windowCenter);

  vec2s delta = glms_vec2_mul(self->sensitivity, glms_vec2_div(distFromCenter, windowCenter));
  self->yaw += delta.x;
  self->pitch += -delta.y;

  self->yaw = fmod(self->yaw, 2.f * PI);
  self->pitch = glm_clamp(self->pitch, -PI_2 + 0.1f, PI_2 - 0.1f);

  self->orientation = getDirectionYawPitchRad(self->yaw, self->pitch);
}

void cameraSetPerspectiveProjection(Camera* self, float fov, float aspectRatio, float near, float far) {
  self->proj = glms_perspective(fov, aspectRatio, near, far);
}

void cameraUpdate(Camera* self) {
  vec3s lookPos = glms_vec3_add(self->position, self->orientation);

  self->view = glms_lookat(self->position, lookPos, self->up);
  self->pv = glms_mat4_mul(self->proj, self->view);
  self->pvInv = glms_mat4_inv(self->pv);
}

