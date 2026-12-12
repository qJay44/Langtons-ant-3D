#include "grid.h"

#include "cglm/types-struct.h"
#include "renderer/renderer.h"

Grid grid_allocate(size_t dimentionsSize) {
  Grid grid = {
    .dimSize = dimentionsSize,
    .totalVoxels = dimentionsSize * dimentionsSize * dimentionsSize,
  };

  grid.buffer = calloc(grid.totalVoxels, sizeof(u8));
  if (!grid.buffer)
    LOG_ERRORf("Failed to allocate grid buffer, element count: [%zu]", grid.totalVoxels);

  LOG_DEBUGf("Allocated grid buffer, element count: [%zu]", grid.totalVoxels);

  return grid;
}

u32 grid_coordToIndex(Grid* self, ivec3s coord) {
  assert(coord.x >= 0 && coord.y >= 0 && coord.z >= 0);
  u32 idx = coord.x + (coord.y + coord.z * self->dimSize) * self->dimSize;
  assert(idx < self->totalVoxels);

  return idx;
}

u8 grid_getVoxelState(Grid* self, u32 idx) {
  assert(self->buffer && idx < self->totalVoxels);
  return self->buffer[idx];
}

void grid_setVoxelState(Grid* self, u32 idx, u8 state) {
  assert(self->buffer && idx < self->totalVoxels);
  u8 prevState = self->buffer[idx];

  self->buffer[idx] = state;

  if (prevState == 0)
    self->activeVoxels++;
}

void grid_clearStates(Grid* self) {
  assert(self->buffer);
  self->activeVoxels = 0;
  memset(self->buffer, 0, sizeof(u8) * self->totalVoxels);
}

void grid_free(Grid* self) {
  assert(self->buffer);
  free(self->buffer);
  LOG_DEBUG("Freed grid buffer");
}

