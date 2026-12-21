#include "window.h"

#include <GLFW/glfw3.h>
#include "app.h"
#include "cglm/struct/vec2.h"

void windowErrorCallback(int code, const char* desc) {
  LOG_ERRORf("GLFW Error (%d): %s", code, desc);
}

void windowKeyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
  App* app = (App*)glfwGetWindowUserPointer(window);
  appWindowKeyCallback(app, key, scancode, action, mods);
}

void windowCursorPosCallback(GLFWwindow* window, double x, double y) {
  App* app = (App*)glfwGetWindowUserPointer(window);
  appWindowCursorPosCallback(app, x, y);
}

void windowFramebufferSizeCallback(GLFWwindow* window, int width, int height) {
  App* app = (App*)glfwGetWindowUserPointer(window);
  appWindowFramebufferSizeCallback(app, width, height);
}

ivec2s windowGetSize(GLFWwindow* window) {
  assert(window);
  ivec2s res;
  glfwGetWindowSize(window, &res.x, &res.y);
  return res;
}

vec2s windowGetSizef(GLFWwindow* window) {
  assert(window);
  ivec2s ws = windowGetSize(window);
  vec2s res = {0};
  res.x = (float)ws.x;
  res.y = (float)ws.y;

  return res;
}

vec2s windowGetCenter(GLFWwindow* window) {
  return glms_vec2_scale(windowGetSizef(window), 0.5f);
}

vec2s windowGetMousePos(GLFWwindow* window) {
  assert(window);
  double x, y;
  vec2s res;

  glfwGetCursorPos(window, &x, &y);
  res.x = (float)x;
  res.y = (float)y;

  return res;
}

float windowGetAspectRatio(GLFWwindow* window) {
  vec2s winSize = windowGetSizef(window);
  return winSize.x / winSize.y;
}

