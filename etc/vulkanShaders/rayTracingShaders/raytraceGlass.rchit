#version 460
#extension GL_EXT_ray_tracing : require
#extension GL_EXT_nonuniform_qualifier : enable
#extension GL_EXT_scalar_block_layout : enable
#extension GL_GOOGLE_include_directive : enable

#extension GL_EXT_shader_explicit_arithmetic_types_int64 : require
#extension GL_EXT_buffer_reference2 : require

#include "raycommon.glsl"
#include "wavefront.glsl"

// [WHIT1980] Eq. (2) oriented implementation:
// local illumination at hit point + transmitted secondary ray.
// We intentionally keep this model simple (no Fresnel fit, no Beer-Lambert).

hitAttributeEXT vec2 attribs;

// clang-format off
layout(location = 0) rayPayloadInEXT hitPayload prd;
layout(location = 1) rayPayloadEXT bool isShadowed;

layout(buffer_reference, scalar) buffer Vertices {Vertex v[]; };
layout(buffer_reference, scalar) buffer Indices {ivec3 i[]; };
layout(buffer_reference, scalar) buffer Materials {WaveFrontMaterial m[]; };
layout(buffer_reference, scalar) buffer MatIndices {int i[]; };
layout(set = 0, binding = eTlas) uniform accelerationStructureEXT topLevelAS;
layout(set = 1, binding = eObjDescs, scalar) buffer ObjDesc_ { ObjDesc i[]; } objDesc;
layout(set = 1, binding = eTextures) uniform sampler2D textureSamplers[];

layout(push_constant) uniform _PushConstantRay { PushConstantRay pcRay; };
// clang-format on


void main()
{
  ObjDesc    objResource = objDesc.i[gl_InstanceCustomIndexEXT];
  MatIndices matIndices  = MatIndices(objResource.materialIndexAddress);
  Materials  materials   = Materials(objResource.materialAddress);
  Indices    indices     = Indices(objResource.indexAddress);
  Vertices   vertices    = Vertices(objResource.vertexAddress);

  ivec3 ind = indices.i[gl_PrimitiveID];
  Vertex v0 = vertices.v[ind.x];
  Vertex v1 = vertices.v[ind.y];
  Vertex v2 = vertices.v[ind.z];

  const vec3 barycentrics = vec3(1.0 - attribs.x - attribs.y, attribs.x, attribs.y);
  const vec3 pos          = v0.pos * barycentrics.x + v1.pos * barycentrics.y + v2.pos * barycentrics.z;
  const vec3 worldPos     = vec3(gl_ObjectToWorldEXT * vec4(pos, 1.0));

  const vec3 nrm      = v0.nrm * barycentrics.x + v1.nrm * barycentrics.y + v2.nrm * barycentrics.z;
  const vec3 worldNrm = normalize(vec3(nrm * gl_WorldToObjectEXT));
  const vec3 I        = normalize(gl_WorldRayDirectionEXT);

  int               matIdx = matIndices.i[gl_PrimitiveID];
  WaveFrontMaterial mat    = materials.m[matIdx];

  vec3  L;
  float lightIntensity = pcRay.lightIntensity;
  float lightDistance  = 100000.0;
  if(pcRay.lightType == 0)
  {
    vec3 lDir      = pcRay.lightPosition - worldPos;
    lightDistance  = length(lDir);
    lightIntensity = pcRay.lightIntensity / (lightDistance * lightDistance);
    L              = normalize(lDir);
  }
  else
  {
    L = normalize(pcRay.lightPosition);
  }

  vec3 diffuse = computeDiffuse(mat, L, worldNrm);
  if(mat.textureId >= 0)
  {
    uint txtId    = mat.textureId + objDesc.i[gl_InstanceCustomIndexEXT].txtOffset;
    vec2 texCoord = v0.texCoord * barycentrics.x + v1.texCoord * barycentrics.y + v2.texCoord * barycentrics.z;
    diffuse *= texture(textureSamplers[nonuniformEXT(txtId)], texCoord).xyz;
  }

  vec3  specular    = vec3(0.0);
  float attenuation = 1.0;
  if(dot(worldNrm, L) > 0.0)
  {
    const float tMinShadow = 0.001;
    isShadowed = true;
    traceRayEXT(topLevelAS, gl_RayFlagsTerminateOnFirstHitEXT | gl_RayFlagsOpaqueEXT | gl_RayFlagsSkipClosestHitShaderEXT, 0xFF, 0, 0,
                1, worldPos + worldNrm * tMinShadow, tMinShadow, L, lightDistance, 1);
    if(isShadowed)
    {
      attenuation = 0.3;
    }
    else
    {
      specular = computeSpecular(mat, gl_WorldRayDirectionEXT, L, worldNrm);
    }
  }

  // [WHIT1980] Eq. (2): first add local surface term at current node.
  const vec3 localColor = mat.ambient + lightIntensity * attenuation * (diffuse + specular);
  // This is the "local" contribution accumulated at this node before following T.
  prd.radiance += prd.attenuation * localColor;

  // [WHIT1980] transmitted branch T: direction from Snell's law.
  const bool outside = dot(I, worldNrm) < 0.0;
  const vec3 N       = outside ? worldNrm : -worldNrm;
  const float safeIor = max(mat.ior, 1.0001);
  const float etaI    = outside ? 1.0 : safeIor;
  const float etaT    = outside ? safeIor : 1.0;
  const float eta     = etaI / etaT;

  vec3 nextDir = refract(I, N, eta);
  if(length(nextDir) < 1e-6)
  {
    // Total internal reflection fallback (no transmitted branch possible).
    nextDir = reflect(I, N);
  }
  nextDir = normalize(nextDir);

  vec3 transmissionTint = clamp(mat.transmittance, vec3(0.0), vec3(1.0));
  if(length(transmissionTint) < 1e-5)
  {
    transmissionTint = vec3(1.0);
  }

  const float transWeight = clamp(1.0 - mat.dissolve, 0.0, 1.0);
  prd.attenuation *= transmissionTint * transWeight;

  if(max(max(prd.attenuation.x, prd.attenuation.y), prd.attenuation.z) < 0.001 || transWeight <= 0.0)
  {
    prd.done = 1;
    return;
  }

  const float tMin = max(0.0005, 0.0005 * gl_HitTEXT);
  prd.rayOrigin    = worldPos + nextDir * tMin;
  prd.rayDir       = nextDir;
  prd.done         = 0;
}
