#include "app.h"

int main() {
  LOG_INFO("Main start");

  App* app = appCreate(1600, 900, RendererBackend_OpenGL);
  appRender(app);
  appDestroy(app);

  free(app);

  LOG_INFO("Main exit");

  return EXIT_SUCCESS;
}

