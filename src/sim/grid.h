#ifndef GRID_H
#define GRID_H

typedef struct RendererBase RendererBase;

typedef struct Grid {
  u8* buffer;
  size_t dimSize; // Size for each dimension
  size_t totalVoxels;
  size_t activeVoxels;
} Grid;

Grid grid_allocate(size_t dimenstionsSize);
u32 grid_coordToIndex(Grid* self, ivec3s coord);
u8 grid_getVoxelState(Grid* self, u32 idx);
void grid_setVoxelState(Grid* self, u32 idx, u8 state);
void grid_clearStates(Grid* self);
void grid_free(Grid* self);

#endif

