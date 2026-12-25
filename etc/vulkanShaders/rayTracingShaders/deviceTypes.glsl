// Bindings and records of the hardware ray tracing backend (rtx): object
// descriptors hold 64 bit buffer device addresses.
#ifndef DEVICE_TYPES_GLSL
#define DEVICE_TYPES_GLSL

#include "sceneTypes.glsl"

// Binding 0 held the camera uniform buffer, now in PushConstantRay
const uint eObjDescs = 1;
const uint eTextures = 2;

const uint eTlas     = 0;
const uint eOutImage = 1;

struct ObjDesc
{
  int      txtOffset;
  uint64_t vertexAddress;
  uint64_t indexAddress;
  uint64_t materialAddress;
  uint64_t materialIndexAddress;
};

#endif
