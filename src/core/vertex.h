#ifndef VERTEX_H
#define VERTEX_H

typedef enum VertexAttributeType {
  VertexAttributeType_Float,
} VertexAttributeType;

typedef struct {
  u32 size;
  VertexAttributeType type;
} VertexAttribute;

typedef struct {
  const VertexAttribute* attribs;
  size_t count;
  size_t stride;
} VertexLayout;

// ----- PT -------------------------------------------------------------------------------- //

typedef struct {
  vec3s pos;
  vec2s tex;
} VertexPT;

static const VertexAttribute PT_ATTRIBS[] = {
  {3, VertexAttributeType_Float},
  {2, VertexAttributeType_Float},
};

static const VertexLayout PT_LAYOUT = {PT_ATTRIBS, 2, sizeof(VertexPT)};

// ----- PN -------------------------------------------------------------------------------- //

typedef struct {
  vec3s pos;
  vec3s normal;
} VertexPN;

static const VertexAttribute PN_ATTRIBS[] = {
  {3, VertexAttributeType_Float},
  {3, VertexAttributeType_Float},
};

static const VertexLayout PN_LAYOUT = {PN_ATTRIBS, 2, sizeof(VertexPN)};

// ----- PTN ------------------------------------------------------------------------------- //

typedef struct {
  vec3s pos;
  vec2s tex;
  vec3s normal;
} VertexPTN;

static const VertexAttribute PTN_ATTRIBS[] = {
  {3, VertexAttributeType_Float},
  {2, VertexAttributeType_Float},
  {3, VertexAttributeType_Float},
};

static const VertexLayout PTN_LAYOUT = {PTN_ATTRIBS, 3, sizeof(VertexPTN)};

// ----------------------------------------------------------------------------------------- //

#endif

