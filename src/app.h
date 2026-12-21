#ifndef APP_H
#define APP_H

#include "renderer/renderer.h"
#include "sim/ant.h"
#include "sim/grid.h"
#include "core/camera.h"
#include "core/light.h"

typedef struct {
  RendererBase* renderer;
  GLFWwindow* window;

  Grid grid;
  Ant ant;
  Camera camera;
  Light light;

  bool enabledShadows;
  bool resetGrid;
} App;

App* appCreate(int width, int height, RendererBackend rendererBackend);
void appWindowKeyCallback(App* self, int key, int scancode, int action, int mods);
void appWindowCursorPosCallback(App* self, double x, double y);
void appWindowFramebufferSizeCallback(App* self, int width, int height);
void appRender(App* self);
void appDestroy(App* self);

#endif // APP_H

