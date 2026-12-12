#ifndef ANT_H
#define ANT_H

#include "cglm/types-struct.h"
#include "grid.h"

// More states - more colors,
// right now colors are hardcoded inside FS
#define ANT_MAX_STATES 10u

typedef enum {
  TURN_LEFT,
  TURN_RIGHT,
  TURN_UP,
  TURN_DOWN,
} AntTurn;

typedef struct Ant {
  ivec3s pos;
  ivec3s dir;
  ivec3s up;

  AntTurn rules[ANT_MAX_STATES];
  u8 activeStates;

  size_t steps;
  size_t stepsPerFrame;
} Ant;

typedef struct AntRange {
  ivec3s min, max;
} AntRange;

[[nodiscard]] Ant antCreateDefault(Grid* grid);

[[nodiscard]] AntRange antUpdate(Ant* self, Grid* grid);
void antRandomizeRules(Ant* self, Grid* grid);

#endif

