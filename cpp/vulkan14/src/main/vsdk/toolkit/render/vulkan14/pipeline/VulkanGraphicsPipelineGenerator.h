#ifndef __VULKAN_GRAPHICS_PIPELINE_GENERATOR__
#define __VULKAN_GRAPHICS_PIPELINE_GENERATOR__

#include <cstring>
#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include <vulkan/vulkan_core.h>

#include "vsdk/toolkit/render/vulkan14/pipeline/VulkanGraphicsPipelineState.h"
#include "vsdk/toolkit/render/vulkan14/shader/VulkanShaders.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"

class VulkanGraphicsPipelineGenerator {
  public:
    VulkanGraphicsPipelineGenerator(VulkanGraphicsPipelineState &pipelineState_)
        : pipelineState(pipelineState_)
    {
        init();
    }
    VulkanGraphicsPipelineGenerator(const VulkanGraphicsPipelineGenerator &src)
        : createInfo(src.createInfo), device(src.device),
          pipelineCache(src.pipelineCache), pipelineState(src.pipelineState),
          pipelineRenderingCreateInfo(src.pipelineRenderingCreateInfo)
    {
        copyArrayList(
            src.arrayListVkFormatColorAttachment, arrayListVkFormatColorAttachment);
        init();
    }
    VulkanGraphicsPipelineGenerator(
        VkDevice device_, const VkPipelineLayout &layout,
        VulkanGraphicsPipelineState &pipelineState_)
        : device(device_), pipelineState(pipelineState_)
    {
        createInfo.layout = layout;
        init();
    }

    const VulkanGraphicsPipelineGenerator &
    operator=(const VulkanGraphicsPipelineGenerator &src)
    {
        device = src.device;
        createInfo = src.createInfo;
        pipelineCache = src.pipelineCache;
        copyArrayList(
            src.arrayListVkFormatColorAttachment, arrayListVkFormatColorAttachment);
        pipelineRenderingCreateInfo = src.pipelineRenderingCreateInfo;
        init();
        return *this;
    }

    void
    setDevice(VkDevice device_)
    {
        device = device_;
    }
    void
    setRenderingInfo(
        const java::ArrayList<VkFormat> &colorFormats, VkFormat depthFormat,
        VkFormat stencilFormat = VK_FORMAT_UNDEFINED)
    {
        copyArrayList(colorFormats, arrayListVkFormatColorAttachment);
        pipelineRenderingCreateInfo = {
            VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
        pipelineRenderingCreateInfo.colorAttachmentCount =
            static_cast<uint32_t>(arrayListVkFormatColorAttachment.size());
        pipelineRenderingCreateInfo.pColorAttachmentFormats =
            ArrayListStorage::data(arrayListVkFormatColorAttachment);
        pipelineRenderingCreateInfo.depthAttachmentFormat = depthFormat;
        pipelineRenderingCreateInfo.stencilAttachmentFormat = stencilFormat;

        createInfo.renderPass = VK_NULL_HANDLE;
        createInfo.subpass = 0;
        createInfo.pNext = &pipelineRenderingCreateInfo;
    }
    void
    setRenderingInfo(
        VkFormat colorFormat, VkFormat depthFormat,
        VkFormat stencilFormat = VK_FORMAT_UNDEFINED)
    {
        java::ArrayList<VkFormat> colorFormats;
        colorFormats.add(colorFormat);
        setRenderingInfo(colorFormats, depthFormat, stencilFormat);
    }
    void
    setLayout(VkPipelineLayout layout)
    {
        createInfo.layout = layout;
    }
    ~VulkanGraphicsPipelineGenerator() { destroyShaderModules(); }

    VkPipelineShaderStageCreateInfo &
    addShader(const java::String &code, VkShaderStageFlagBits stage,
        const char *entryPoint = "main")
    {
        if (!(code.length() % 4 == 0)) {
            fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
        }
        java::ArrayList<uint32_t> words;
        const size_t numWords = code.length() / 4;
        for (size_t i = 0; i < numWords; i++) {
            words.add(0);
        }
        if (numWords > 0) {
            memcpy(ArrayListStorage::data(words), code.c_str(), numWords * 4);
        }
        VkShaderModule shaderModule =
            VulkanShaders::createShaderModule(device, ArrayListStorage::data(words), numWords * 4);
        temporaryModules.add(shaderModule);
        return addShader(shaderModule, stage, entryPoint);
    }

    template <typename T>
    VkPipelineShaderStageCreateInfo &
    addShader(const java::ArrayList<T> &code, VkShaderStageFlagBits stage,
        const char *entryPoint = "main")
    {
        VkShaderModule shaderModule =
            VulkanShaders::createShaderModule(device,
                const_cast<java::ArrayList<T> &>(code).data(),
                sizeof(T) * code.size());
        temporaryModules.add(shaderModule);
        return addShader(shaderModule, stage, entryPoint);
    }

    VkPipelineShaderStageCreateInfo &
    addShader(VkShaderModule shaderModule, VkShaderStageFlagBits stage,
        const char *entryPoint = "main")
    {
        VkPipelineShaderStageCreateInfo shaderStage{
            VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO};
        shaderStage.stage = (VkShaderStageFlagBits)stage;
        shaderStage.module = shaderModule;
        shaderStage.pName = entryPoint;
        shaderStages.add(shaderStage);
        return shaderStages.get(shaderStages.size() - 1);
    }

    void
    clearShaders()
    {
        shaderStages.clear();
        destroyShaderModules();
    }
    VkShaderModule
    getShaderModule(size_t index) const
    {
        return index < static_cast<size_t>(shaderStages.size())
                   ? const_cast<java::ArrayList<VkPipelineShaderStageCreateInfo> &>(
                         shaderStages)
                         .get(static_cast<long int>(index))
                             .module
                   : VK_NULL_HANDLE;
    }
    VkPipeline
    createPipeline(const VkPipelineCache &cache)
    {
        update();
        VkPipeline pipeline;
        vkCreateGraphicsPipelines(device, cache, 1,
            (VkGraphicsPipelineCreateInfo *)&createInfo, nullptr, &pipeline);
        return pipeline;
    }
    VkPipeline
    createPipeline()
    {
        return createPipeline(pipelineCache);
    }
    void
    destroyShaderModules()
    {
        for (long int i = 0; i < temporaryModules.size(); i++) {
            vkDestroyShaderModule(device, temporaryModules.get(i), nullptr);
        }
        temporaryModules.clear();
    }
    void
    update()
    {
        createInfo.stageCount = static_cast<uint32_t>(shaderStages.size());
        createInfo.pStages = ArrayListStorage::data(shaderStages);
        pipelineState.update();
    }

    VkGraphicsPipelineCreateInfo createInfo{
        VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};

  private:
    VkDevice device;
    VkPipelineCache pipelineCache{};
    java::ArrayList<VkPipelineShaderStageCreateInfo> shaderStages;
    java::ArrayList<VkShaderModule> temporaryModules;
    VulkanGraphicsPipelineState &pipelineState;
    java::ArrayList<VkFormat> arrayListVkFormatColorAttachment;
    VkPipelineRenderingCreateInfo pipelineRenderingCreateInfo{
        VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};

    void
    init()
    {
        createInfo.pRasterizationState = &pipelineState.rasterizationState;
        createInfo.pInputAssemblyState = &pipelineState.inputAssemblyState;
        createInfo.pColorBlendState = &pipelineState.colorBlendState;
        createInfo.pMultisampleState = &pipelineState.multisampleState;
        createInfo.pViewportState = &pipelineState.viewportState;
        createInfo.pDepthStencilState = &pipelineState.depthStencilState;
        createInfo.pDynamicState = &pipelineState.dynamicState;
        createInfo.pVertexInputState = &pipelineState.vertexInputState;
    }
    template <class T>
    static void
    copyArrayList(const java::ArrayList<T> &src, java::ArrayList<T> &dst)
    {
        dst.clear();
        for (long int i = 0; i < src.size(); i++) {
            dst.add(src.get(i));
        }
    }
};

#endif
