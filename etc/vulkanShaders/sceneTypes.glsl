// Scene records shared by every backend. Portable GLSL: no 64 bit types,
// no buffer references, so it can be used by the compute backend
// (raytraceCompute.comp) on devices without ray tracing extensions.
#ifndef SCENE_TYPES_GLSL
#define SCENE_TYPES_GLSL

struct PushConstantRay
{
  vec4  clearColor;
  vec3  lightPosition;
  float lightIntensity;
  int   lightType;
  int   maxBounces;
  vec4  absorptionAndBeer;
  // Camera (PushConstantRay::setCamera): 192 bytes in total, within the 256
  // bytes of push constants guaranteed by Vulkan 1.4
  mat4  viewInverse;
  mat4  projInverse;
};

struct Vertex
{
  vec3 pos;
  vec3 nrm;
  vec3 color;
  vec2 texCoord;
};

struct WaveFrontMaterial
{
  vec3  ambient;
  vec3  diffuse;
  vec3  specular;
  vec3  transmittance;
  vec3  emission;
  float shininess;
  float ior;
  float dissolve;
  int   illum;
  int   textureId;
};

#endif
