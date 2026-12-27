#ifndef __VULKAN_COMPUTE_DEVICE__
#define __VULKAN_COMPUTE_DEVICE__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include <vulkan/vulkan_core.h>

#include "vsdk/toolkit/render/vulkan14/session/VulkanSession.h"

class VulkanComputePipeline;

/**
A session for a program that computes images without a window, with its
compute shaders in the precision and the method that its user chose, and with
the compiled shaders kept in a cache of the user between runs.

The shaders are the variants that `cmake/vulkanShaders.cmake` compiles:
`<stage>.spv`, `<stage>.double.spv` (DOUBLE_PRECISION), `<stage>.rtx.spv` and
`<stage>.rtx.double.spv` (HARDWARE_RAYS: ray queries over an acceleration
structure). Nothing falls back to other device nor to the CPU: `open` says
what is missing, and the program reports it with the names of its options.
*/
class VulkanComputeDevice {
  private:
    VulkanSession session;
    bool doublePrecision;
    bool hardwareRays;
    java::String cacheName;
    java::String problem;

    /** Creates the directory. @return empty without one */
    java::String getCacheDirectory() const;
    java::String getCachePath(const java::String &shaderFile,
        const java::ArrayList<uint32_t> &specializationValues) const;
    static void addStorageBuffers(VulkanComputePipeline &pipeline, uint32_t count);
    bool completePipeline(VulkanComputePipeline &pipeline, const java::String &shaderFile,
        uint32_t pushConstantSize, const java::ArrayList<uint32_t> &specializationValues);

  public:
    VulkanComputeDevice();

    /**
    The device to use and its memory limit are those of `getSession()`, given
    before (`setDeviceSelector`, `setMemoryLimit`).
    @param isDoublePrecision use the `double` variant of the shaders
    @param isHardwareRays use the `rtx` variant of the shaders
    @param shaderDirectory the compiled shaders of the program
    @param inCacheName directory of the program in $XDG_CACHE_HOME or
    ~/.cache, or empty to compile the shaders in every run
    @return false, with `getProblem`, when there is no device with all of it
    */
    bool open(bool isDoublePrecision, bool isHardwareRays, const java::String &shaderDirectory,
        const java::String &inCacheName);
    const java::String &getProblem() const;
    bool isOpen() const;
    bool isDoublePrecision() const;
    bool isHardwareRays() const;
    VulkanSession &getSession();
    const VulkanSession &getSession() const;

    /** @return the file of a variant of a stage, such as "x.comp.rtx.double.spv" */
    static java::String getShaderFile(
        const java::String &stage, bool isDoublePrecision, bool isHardwareRays);

    /**
    A compute pipeline whose bindings 0, 1, ... are storage buffers.
    @param stage file of the shader without `.spv` nor suffix, "x.comp"
    @param structureBinding binding of the acceleration structure, only used
    with hardware rays
    @param specializationValues those of the constants with constant_id 0, 1...
    @return false, with `getProblem`, when the device does not accept it
    */
    bool createPipeline(VulkanComputePipeline &pipeline, const java::String &stage,
        uint32_t storageBuffers, uint32_t structureBinding, uint32_t pushConstantSize,
        const java::ArrayList<uint32_t> &specializationValues);
    /**
    The same for a stage without rays nor constants, that has no `rtx` variants
    */
    bool createPipelineWithoutRays(VulkanComputePipeline &pipeline, const java::String &stage,
        uint32_t storageBuffers, uint32_t pushConstantSize);
};

#endif
