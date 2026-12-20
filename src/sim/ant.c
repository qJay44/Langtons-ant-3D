#include "ant.h"
#include "grid.h"
#include "utils.h"

#include <assert.h>
#include <cglm/struct/vec3.h>
#include <cglm/util.h>
#include <cglm/vec3.h>

Ant antCreateDefault(Grid* grid) {
  Ant ant = {.stepsPerFrame = 1};
  antRandomizeRules(&ant, grid);

  return ant;
}

static void antMove(Ant* self, Grid* grid) {
  assert(self && grid->dimSize);

  self->pos = ivec3s_add(self->pos, self->dir);
  self->steps++;
  int edgeCoord = grid->dimSize - 1;

  if (self->pos.x < 0) self->pos.x = edgeCoord;
  if (self->pos.y < 0) self->pos.y = edgeCoord;
  if (self->pos.z < 0) self->pos.z = edgeCoord;

  if (self->pos.x > edgeCoord) self->pos.x = 0;
  if (self->pos.y > edgeCoord) self->pos.y = 0;
  if (self->pos.z > edgeCoord) self->pos.z = 0;
}

static void antTurn(Ant* self, AntTurn turn) {
  ivec3s oldDir = self->dir;
  ivec3s right = ivec3s_cross(self->dir, self->up);

  switch (turn) {
    case TURN_LEFT:
      self->dir = (ivec3s){{-right.x, -right.y, -right.z}};
      break;
    case TURN_RIGHT:
      self->dir = right;
      break;
    case TURN_UP:
      self->dir = self->up;
      self->up = (ivec3s){{-oldDir.x, -oldDir.y, -oldDir.z}};
      break;
    case TURN_DOWN:
      self->dir = (ivec3s){{-self->up.x, -self->up.y, -self->up.z}};
      self->up = oldDir;
      break;
  }
}

AntRange antUpdate(Ant* self, Grid* grid) {
  assert(grid->dimSize);
  ivec3s minCoord = ivec3s_from_zu(grid->dimSize - 1);
  ivec3s maxCoord = {0};

  for (size_t i = 0; i < self->stepsPerFrame; i++) {
    u32 gridIdx = grid_coordToIndex(grid, self->pos);
    u32 currState = grid_getVoxelState(grid, gridIdx);
    u32 nextState = (currState + 1) % self->activeStates;
    nextState += nextState == 0;

    grid_setVoxelState(grid, gridIdx, nextState);
    antTurn(self, self->rules[currState]);
    antMove(self, grid);

    minCoord = ivec3s_min(minCoord, self->pos);
    maxCoord = ivec3s_max(maxCoord, self->pos);
  }

  return (AntRange){minCoord, maxCoord};
}

void antRandomizeRules(Ant* self, Grid* grid) {
  static const ivec3s initDir = (ivec3s){{0, 0, -1}};
  static const ivec3s initUp  = (ivec3s){{0, 1,  0}};

  grid_clearStates(grid);

  self->activeStates = rand() % ANT_MAX_STATES + 1;
  for (u8 i = 0; i < self->activeStates; i++)
    self->rules[i] = (AntTurn)(rand() & 3);

  ivec3s pos = {0};
  pos.x = grid->dimSize >> 1;
  pos.y = grid->dimSize >> 1;
  pos.z = grid->dimSize >> 1;

  self->pos = pos;
  self->dir = initDir;
  self->up = initUp;
  self->steps = 0;
}

