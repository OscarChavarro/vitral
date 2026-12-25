#ifndef __VULKAN_SPIRV_READER__
#define __VULKAN_SPIRV_READER__

#include <cstdint>
#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include <vulkan/vulkan_core.h>

/**
Reads SPIR-V binaries (`glslc` output) from disk and turns them into shader
modules. A file name is tried as given first, then relative to each search
directory, in the order they were added.
*/
class VulkanSpirvReader {
  public:
    void addSearchPath(const java::String &directory);
    void clearSearchPaths();

    /** @return true when `fileName` was found; its bytes are in `outCode` */
    bool readFile(
        const java::String &fileName, java::ArrayList<uint8_t> &outCode) const;

    /**
    @return a new shader module (owned by the caller) or VK_NULL_HANDLE when
    the file is missing or is not a SPIR-V binary
    */
    VkShaderModule createShaderModule(
        VkDevice device, const java::String &fileName) const;

    static bool readBinaryFile(
        const java::String &path, java::ArrayList<uint8_t> &outContent);

  private:
    java::ArrayList<java::String> searchPaths;
};

#endif
