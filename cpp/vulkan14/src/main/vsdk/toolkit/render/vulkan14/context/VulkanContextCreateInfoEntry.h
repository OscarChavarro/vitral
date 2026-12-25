#ifndef __VULKAN_CONTEXT_CREATE_INFO_ENTRY__
#define __VULKAN_CONTEXT_CREATE_INFO_ENTRY__

#include <cstdint>
#include "java/lang/String.h"

class VulkanContextCreateInfoEntry {
  public:
    VulkanContextCreateInfoEntry() = default;
    VulkanContextCreateInfoEntry(const char *entryName, bool isOptional = false,
        void *pointerFeatureStruct = nullptr, uint32_t checkVersion = 0)
        : name(entryName), optional(isOptional),
          pFeatureStruct(pointerFeatureStruct), version(checkVersion)
    {
    }

    java::String name;
    bool optional{false};
    void *pFeatureStruct{nullptr};
    uint32_t version{0};
};

#endif
