#ifndef __COMPUTE_VERTEX__
#define __COMPUTE_VERTEX__

/**
Vertex record of the gpu-compute backend, GLSL `std430` struct
`ComputeVertex` of `raytraceCompute.comp` (`vec4 pos; vec4 nrm;`).
*/
class ComputeVertex {
  public:
    float pos[4];
    float nrm[4];
};

#endif
