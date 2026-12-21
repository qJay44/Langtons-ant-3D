#ifndef RENDERER_H
#define RENDERER_H

typedef struct RendererBase RendererBase;
typedef struct GLFWwindow GLFWwindow;
typedef struct Camera Camera;
typedef struct Light Light;
typedef struct Ant Ant;
typedef struct Grid Grid;

typedef enum {
  RendererBackend_OpenGL,
  RendererBackend_Vulkan
} RendererBackend;

typedef struct FrameData {
  const Camera* cam;
  const Light* light;
  const Ant* ant;
  const Grid* grid;
  float dt;
  bool enabledShadows;
} FrameData;

typedef struct RendererVTable {
  void (*init)(RendererBase* renderer);
  void (*onResize)(RendererBase* renderer);
  void (*createGrid)(RendererBase* renderer, int dimSize);
  void (*updateGrid)(RendererBase* renderer, ivec3s min, ivec3s max, const u8* gridBuffer);
  void (*deleteGrid)(RendererBase* renderer);
  void (*beginFrame)(RendererBase* renderer, const FrameData* frameData);
  void (*endFrame)(RendererBase* renderer);
  void (*destroy)(RendererBase* renderer);
} RendererVTable;

struct RendererBase {
  const RendererVTable* vptr;
  GLFWwindow* window;
};

static inline void rendererInit(RendererBase* renderer)                                                       { renderer->vptr->init(renderer);}
static inline void rendererOnResize(RendererBase* renderer)                                                   { renderer->vptr->onResize(renderer);}
static inline void rendererCreateGrid(RendererBase* renderer, int dimSize)                                    { renderer->vptr->createGrid(renderer, dimSize);}
static inline void rendererUpdateGrid(RendererBase* renderer, ivec3s min, ivec3s max, const u8* gridBuffer)   { renderer->vptr->updateGrid(renderer, min, max, gridBuffer);}
static inline void rendererDeleteGrid(RendererBase* renderer)                                                 { renderer->vptr->deleteGrid(renderer);}
static inline void rendererBeginFrame(RendererBase* renderer, const FrameData* frameData)                     { renderer->vptr->beginFrame(renderer, frameData);}
static inline void rendererEndFrame(RendererBase* renderer)                                                   { renderer->vptr->endFrame(renderer);}
static inline void rendererDestroy(RendererBase* renderer)                                                    { renderer->vptr->destroy(renderer);}

#endif // RENDERER_H

