#ifndef __VULKAN_SHADERS__
#define __VULKAN_SHADERS__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
#include <vulkan/vulkan_core.h>

#include "vsdk/toolkit/render/vulkan14/debug/VulkanError.h"

class VulkanShaders {
  public:

    static VkShaderModule
    createShaderModule(VkDevice device, const uint32_t *binarycode,
        size_t sizeInBytes, bool doCheck = true)
    {
        VkShaderModuleCreateInfo createInfo = {};
        createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
        createInfo.codeSize = sizeInBytes;
        createInfo.pCode = binarycode;

        VkShaderModule shaderModule = VK_NULL_HANDLE;
        VkResult result =
            vkCreateShaderModule(device, &createInfo, nullptr, &shaderModule);

        if (doCheck) {
            VULKAN14_CHECK(result);
        }

        return shaderModule;
    }

    static VkShaderModule
    createShaderModule(VkDevice device, const void *binarycode, size_t sizeInBytes)
    {
        return createShaderModule(
            device, (const uint32_t *)binarycode, sizeInBytes);
    }

    static VkShaderModule
    createShaderModule(VkDevice device, const char *binarycode, size_t numInt32)
    {
        return createShaderModule(
            device, (const uint32_t *)binarycode, numInt32 * 4);
    }

    template <typename T>
    static VkShaderModule
    createShaderModule(VkDevice device, const java::ArrayList<T> &code)
    {
        const T *rawData = ArrayListStorage::data(code);
        return createShaderModule(
            device, (const uint32_t *)rawData, code.size() * sizeof(T));
    }

    static VkShaderModule
    createShaderModule(VkDevice device, const java::String &code)
    {
        return createShaderModule(
            device, (const uint32_t *)code.c_str(), code.length());
    }

    template <typename T>
    static VkPipelineShaderStageCreateInfo
    createShaderStageInfo(VkDevice device, java::ArrayList<T> &code,
        VkShaderStageFlagBits stage, const char *entryPoint = "main")
    {
        VkPipelineShaderStageCreateInfo shaderStage{
            VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO};
        shaderStage.stage = stage;
        shaderStage.module = createShaderModule(device, code);
        shaderStage.pName = entryPoint;
        return shaderStage;
    }

    static VkPipelineShaderStageCreateInfo
    createShaderStageInfo(VkDevice device, const java::String &code,
        VkShaderStageFlagBits stage, const char *entryPoint = "main")
    {
        VkPipelineShaderStageCreateInfo shaderStage{
            VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO};
        shaderStage.stage = stage;
        shaderStage.module = createShaderModule(device, code);
        shaderStage.pName = entryPoint;
        return shaderStage;
    }

};

#endif
