#ifndef __VULKAN_CAMERA_RAY_PACKER__
#define __VULKAN_CAMERA_RAY_PACKER__

class Camera;
class VulkanGeometryTables;

/**
Writes the block of a perspective camera that `camera/cameraRays.glsl` reads:
the numbers of `CameraRaySampler::generateDirection`, whose operations the
device repeats.
*/
class VulkanCameraRayPacker {
  public:
    /** CAMERA_NUMBERS of the shader */
    static const int NUMBERS = 16;

    /**
    Appends NUMBERS numbers: the CAMERA_RAY_NUMBERS of the shader is the end of
    the table before the call.
    @param camera after its `updateVectors`
    @param epsilon tolerance of the normalization of the directions
    */
    static void pack(const Camera &camera, double epsilon, VulkanGeometryTables &outTables);
};

#endif
