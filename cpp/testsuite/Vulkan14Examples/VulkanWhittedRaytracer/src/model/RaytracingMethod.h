#ifndef __RAYTRACING_METHOD__
#define __RAYTRACING_METHOD__

#include "java/lang/String.h"

/**
GPU ray tracing backend, chosen with `--method` and resolved at run time from
the capabilities of the devices (never from the GPU model):

- `RTX`: `VK_KHR_ray_tracing_pipeline` + `VK_KHR_acceleration_structure`,
  hardware BVH, `raytrace.rgen` / `.rchit` / `.rmiss`.
- `GPU_COMPUTE`: Vulkan 1.4 compute shader (`raytraceCompute.comp`) over
  the software BVH of `VulkanComputeAccelerationStructure`; for GPUs without
  ray tracing extensions (NVIDIA Pascal, MoltenVK), and forced on RTX GPUs to
  validate it.
- `AUTO`: `RTX` when a device qualifies, `GPU_COMPUTE` otherwise. A CPU
  device (Mesa lavapipe) only gets `RTX` when no hardware device can run
  `GPU_COMPUTE`.
*/
class RaytracingMethod {
  public:
    enum Value { AUTO, RTX, GPU_COMPUTE };

    static const char *
    name(Value method)
    {
        switch (method) {
        case RTX:
            return "rtx";
        case GPU_COMPUTE:
            return "gpu-compute";
        case AUTO:
        default:
            return "auto";
        }
    }

    /** @return false when `text` is not rtx, gpu-compute or auto */
    static bool
    parse(const java::String &text, Value &outMethod)
    {
        if (text.equals("rtx")) {
            outMethod = RTX;
            return true;
        }
        if (text.equals("gpu-compute")) {
            outMethod = GPU_COMPUTE;
            return true;
        }
        if (text.equals("auto")) {
            outMethod = AUTO;
            return true;
        }
        return false;
    }
};

#endif
