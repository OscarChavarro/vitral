#ifndef __VULKAN_GRAPHICS_PIPELINE_STATE__
#define __VULKAN_GRAPHICS_PIPELINE_STATE__

#include <cstdio>
#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include <vulkan/vulkan_core.h>
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"

class VulkanGraphicsPipelineState {
  public:
    VulkanGraphicsPipelineState()
    {
        sampleMask = ~0;
        rasterizationState.flags = {};
        rasterizationState.depthClampEnable = {};
        rasterizationState.rasterizerDiscardEnable = {};
        setValue(rasterizationState.polygonMode, VK_POLYGON_MODE_FILL);
        setValue(rasterizationState.cullMode, VK_CULL_MODE_BACK_BIT);
        setValue(rasterizationState.frontFace, VK_FRONT_FACE_COUNTER_CLOCKWISE);
        rasterizationState.depthBiasEnable = {};
        rasterizationState.depthBiasConstantFactor = {};
        rasterizationState.depthBiasClamp = {};
        rasterizationState.depthBiasSlopeFactor = {};
        rasterizationState.lineWidth = 1.f;
        inputAssemblyState.flags = {};
        setValue(
            inputAssemblyState.topology, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST);
        inputAssemblyState.primitiveRestartEnable = {};
        colorBlendState.flags = {};
        colorBlendState.logicOpEnable = {};
        setValue(colorBlendState.logicOp, VK_LOGIC_OP_CLEAR);
        colorBlendState.attachmentCount = {};
        colorBlendState.pAttachments = {};
        for (int i = 0; i < 4; i++) {
            colorBlendState.blendConstants[i] = 0.f;
        }
        dynamicState.flags = {};
        dynamicState.dynamicStateCount = {};
        dynamicState.pDynamicStates = {};
        vertexInputState.flags = {};
        vertexInputState.vertexBindingDescriptionCount = {};
        vertexInputState.pVertexBindingDescriptions = {};
        vertexInputState.vertexAttributeDescriptionCount = {};
        vertexInputState.pVertexAttributeDescriptions = {};
        viewportState.flags = {};
        viewportState.viewportCount = {};
        viewportState.pViewports = {};
        viewportState.scissorCount = {};
        viewportState.pScissors = {};
        depthStencilState.flags = {};
        depthStencilState.depthTestEnable = VK_TRUE;
        depthStencilState.depthWriteEnable = VK_TRUE;
        setValue(depthStencilState.depthCompareOp, VK_COMPARE_OP_LESS_OR_EQUAL);
        depthStencilState.depthBoundsTestEnable = {};
        depthStencilState.stencilTestEnable = {};
        setValue(depthStencilState.front, VkStencilOpState());
        setValue(depthStencilState.back, VkStencilOpState());
        depthStencilState.minDepthBounds = {};
        depthStencilState.maxDepthBounds = {};
        setValue(multisampleState.rasterizationSamples, VK_SAMPLE_COUNT_1_BIT);
    }

    VulkanGraphicsPipelineState(const VulkanGraphicsPipelineState &src)
        : VulkanGraphicsPipelineState()
    {
        copyArrayList(src.blendAttachmentStates, blendAttachmentStates);
        copyArrayList(src.dynamicStateEnables, dynamicStateEnables);
        copyArrayList(src.bindingDescriptions, bindingDescriptions);
        copyArrayList(src.attributeDescriptions, attributeDescriptions);
        copyArrayList(src.viewports, viewports);
        copyArrayList(src.scissors, scissors);
        update();
    }

    void update();

    static VkPipelineColorBlendAttachmentState
    makePipelineColorBlendAttachmentState(
        VkColorComponentFlags colorWriteMask_ = VK_COLOR_COMPONENT_R_BIT |
                                                VK_COLOR_COMPONENT_G_BIT |
                                                VK_COLOR_COMPONENT_B_BIT |
                                                VK_COLOR_COMPONENT_A_BIT,
        VkBool32 blendEnable_ = 0,
        VkBlendFactor srcColorBlendFactor_ = VK_BLEND_FACTOR_ZERO,
        VkBlendFactor dstColorBlendFactor_ = VK_BLEND_FACTOR_ZERO,
        VkBlendOp colorBlendOp_ = VK_BLEND_OP_ADD,
        VkBlendFactor srcAlphaBlendFactor_ = VK_BLEND_FACTOR_ZERO,
        VkBlendFactor dstAlphaBlendFactor_ = VK_BLEND_FACTOR_ZERO,
        VkBlendOp alphaBlendOp_ = VK_BLEND_OP_ADD);

    static VkVertexInputBindingDescription makeVertexInputBinding(
        uint32_t binding, uint32_t stride,
        VkVertexInputRate rate = VK_VERTEX_INPUT_RATE_VERTEX);
    static VkVertexInputAttributeDescription makeVertexInputAttribute(
        uint32_t location, uint32_t binding, VkFormat format, uint32_t offset);

    void
    clearBlendAttachmentStates()
    {
        blendAttachmentStates.clear();
    }
    void
    setBlendAttachmentCount(uint32_t attachmentCount)
    {
        blendAttachmentStates.clear();
        for (uint32_t i = 0; i < attachmentCount; i++) {
            blendAttachmentStates.add(makePipelineColorBlendAttachmentState());
        }
    }
    void setBlendAttachmentState(uint32_t attachment,
        const VkPipelineColorBlendAttachmentState &blendState);
    void setBlendAttachmentColorMask(
        uint32_t attachment, VkColorComponentFlags mask);
    uint32_t addBlendAttachmentState(
        const VkPipelineColorBlendAttachmentState &blendState);

    void
    clearDynamicStateEnables()
    {
        dynamicStateEnables.clear();
    }
    void
    setDynamicStateEnablesCount(uint32_t dynamicStateCount)
    {
        dynamicStateEnables.clear();
        for (uint32_t i = 0; i < dynamicStateCount; i++) {
            dynamicStateEnables.add(VK_DYNAMIC_STATE_MAX_ENUM);
        }
    }
    void setDynamicStateEnable(uint32_t state, VkDynamicState dynamicState);
    uint32_t addDynamicStateEnable(VkDynamicState dynamicState);

    void
    clearBindingDescriptions()
    {
        bindingDescriptions.clear();
    }
    void
    setBindingDescriptionsCount(uint32_t bindingDescriptionCount)
    {
        bindingDescriptions.clear();
        for (uint32_t i = 0; i < bindingDescriptionCount; i++) {
            bindingDescriptions.add(VkVertexInputBindingDescription{});
        }
    }
    void setBindingDescription(
        uint32_t binding, VkVertexInputBindingDescription bindingDescription);
    uint32_t addBindingDescription(
        const VkVertexInputBindingDescription &bindingDescription);
    void addBindingDescriptions(
        const java::ArrayList<VkVertexInputBindingDescription> &bindingDescriptions_);

    void
    clearAttributeDescriptions()
    {
        attributeDescriptions.clear();
    }
    void
    setAttributeDescriptionsCount(uint32_t attributeDescriptionCount)
    {
        attributeDescriptions.clear();
        for (uint32_t i = 0; i < attributeDescriptionCount; i++) {
            attributeDescriptions.add(VkVertexInputAttributeDescription{});
        }
    }
    void setAttributeDescription(uint32_t attribute,
        const VkVertexInputAttributeDescription &attributeDescription);
    uint32_t addAttributeDescription(
        const VkVertexInputAttributeDescription &attributeDescription);
    void addAttributeDescriptions(
        const java::ArrayList<VkVertexInputAttributeDescription>
            &attributeDescriptions_);

    void
    clearViewports()
    {
        viewports.clear();
    }
    void
    setViewportsCount(uint32_t viewportCount)
    {
        viewports.clear();
        for (uint32_t i = 0; i < viewportCount; i++) {
            viewports.add(VkViewport{});
        }
    }
    void setViewport(uint32_t attribute, VkViewport viewport);
    uint32_t addViewport(VkViewport viewport);

    void
    clearScissors()
    {
        scissors.clear();
    }
    void
    setScissorsCount(uint32_t scissorCount)
    {
        scissors.clear();
        for (uint32_t i = 0; i < scissorCount; i++) {
            scissors.add(VkRect2D{});
        }
    }
    void setScissor(uint32_t attribute, VkRect2D scissor);
    uint32_t addScissor(VkRect2D scissor);

    VkSampleMask sampleMask{~0U};
    VkPipelineInputAssemblyStateCreateInfo inputAssemblyState{
        VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
    VkPipelineRasterizationStateCreateInfo rasterizationState{
        VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    VkPipelineMultisampleStateCreateInfo multisampleState{
        VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    VkPipelineDepthStencilStateCreateInfo depthStencilState{
        VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
    VkPipelineViewportStateCreateInfo viewportState{
        VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
    VkPipelineDynamicStateCreateInfo dynamicState{
        VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
    VkPipelineColorBlendStateCreateInfo colorBlendState{
        VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    VkPipelineVertexInputStateCreateInfo vertexInputState{
        VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};

  protected:
    java::ArrayList<VkPipelineColorBlendAttachmentState> blendAttachmentStates;
    java::ArrayList<VkDynamicState> dynamicStateEnables;
    java::ArrayList<VkVertexInputBindingDescription> bindingDescriptions;
    java::ArrayList<VkVertexInputAttributeDescription> attributeDescriptions;
    java::ArrayList<VkViewport> viewports;
    java::ArrayList<VkRect2D> scissors;

    template <class T, class U>
    void
    setValue(T &target, const U &val)
    {
        target = (T)(val);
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

inline void
VulkanGraphicsPipelineState::update()
{
    if (blendAttachmentStates.size() == 0) {
        blendAttachmentStates.add(makePipelineColorBlendAttachmentState());
    }
    if (dynamicStateEnables.size() == 0) {
        dynamicStateEnables.add(VK_DYNAMIC_STATE_VIEWPORT);
        dynamicStateEnables.add(VK_DYNAMIC_STATE_SCISSOR);
    }
    multisampleState.pSampleMask = &sampleMask;
    colorBlendState.attachmentCount = (uint32_t)blendAttachmentStates.size();
    colorBlendState.pAttachments = ArrayListStorage::data(blendAttachmentStates);
    dynamicState.dynamicStateCount = (uint32_t)dynamicStateEnables.size();
    dynamicState.pDynamicStates = ArrayListStorage::data(dynamicStateEnables);
    vertexInputState.vertexAttributeDescriptionCount =
        static_cast<uint32_t>(attributeDescriptions.size());
    vertexInputState.vertexBindingDescriptionCount =
        static_cast<uint32_t>(bindingDescriptions.size());
    vertexInputState.pVertexBindingDescriptions = ArrayListStorage::data(bindingDescriptions);
    vertexInputState.pVertexAttributeDescriptions =
        ArrayListStorage::data(attributeDescriptions);
    if (viewports.size() == 0) {
        viewportState.viewportCount = 1;
        viewportState.pViewports = nullptr;
    } else {
        viewportState.viewportCount = (uint32_t)viewports.size();
        viewportState.pViewports = ArrayListStorage::data(viewports);
    }
    if (scissors.size() == 0) {
        viewportState.scissorCount = 1;
        viewportState.pScissors = nullptr;
    } else {
        viewportState.scissorCount = (uint32_t)scissors.size();
        viewportState.pScissors = ArrayListStorage::data(scissors);
    }
}

inline VkPipelineColorBlendAttachmentState
VulkanGraphicsPipelineState::makePipelineColorBlendAttachmentState(
    VkColorComponentFlags colorWriteMask_, VkBool32 blendEnable_,
    VkBlendFactor srcColorBlendFactor_, VkBlendFactor dstColorBlendFactor_,
    VkBlendOp colorBlendOp_, VkBlendFactor srcAlphaBlendFactor_,
    VkBlendFactor dstAlphaBlendFactor_, VkBlendOp alphaBlendOp_)
{
    VkPipelineColorBlendAttachmentState res;
    res.blendEnable = blendEnable_;
    res.srcColorBlendFactor = srcColorBlendFactor_;
    res.dstColorBlendFactor = dstColorBlendFactor_;
    res.colorBlendOp = colorBlendOp_;
    res.srcAlphaBlendFactor = srcAlphaBlendFactor_;
    res.dstAlphaBlendFactor = dstAlphaBlendFactor_;
    res.alphaBlendOp = alphaBlendOp_;
    res.colorWriteMask = colorWriteMask_;
    return res;
}

inline VkVertexInputBindingDescription
VulkanGraphicsPipelineState::makeVertexInputBinding(
    uint32_t binding, uint32_t stride, VkVertexInputRate rate)
{
    VkVertexInputBindingDescription vertexBinding;
    vertexBinding.binding = binding;
    vertexBinding.inputRate = rate;
    vertexBinding.stride = stride;
    return vertexBinding;
}

inline VkVertexInputAttributeDescription
VulkanGraphicsPipelineState::makeVertexInputAttribute(
    uint32_t location, uint32_t binding, VkFormat format, uint32_t offset)
{
    VkVertexInputAttributeDescription attrib;
    attrib.binding = binding;
    attrib.location = location;
    attrib.format = format;
    attrib.offset = offset;
    return attrib;
}

inline void
VulkanGraphicsPipelineState::setBlendAttachmentState(
    uint32_t attachment, const VkPipelineColorBlendAttachmentState &blendState)
{
    if (!(attachment < blendAttachmentStates.size())) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }
    if (attachment <= blendAttachmentStates.size()) {
        blendAttachmentStates.get(attachment) = blendState;
    }
}
inline void
VulkanGraphicsPipelineState::setBlendAttachmentColorMask(
    uint32_t attachment, VkColorComponentFlags mask)
{
    if (!(attachment < blendAttachmentStates.size())) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }
    if (attachment <= blendAttachmentStates.size()) {
        blendAttachmentStates.get(attachment).colorWriteMask = mask;
    }
}
inline uint32_t
VulkanGraphicsPipelineState::addBlendAttachmentState(
    const VkPipelineColorBlendAttachmentState &blendState)
{
    blendAttachmentStates.add(blendState);
    return (uint32_t)(blendAttachmentStates.size() - 1);
}
inline void
VulkanGraphicsPipelineState::setDynamicStateEnable(
    uint32_t state, VkDynamicState dynamicState_)
{
    if (!(state < dynamicStateEnables.size())) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }
    if (state <= dynamicStateEnables.size()) {
        dynamicStateEnables.get(state) = dynamicState_;
    }
}
inline uint32_t
VulkanGraphicsPipelineState::addDynamicStateEnable(VkDynamicState dynamicState_)
{
    dynamicStateEnables.add(dynamicState_);
    return (uint32_t)(dynamicStateEnables.size() - 1);
}
inline void
VulkanGraphicsPipelineState::setBindingDescription(
    uint32_t binding, VkVertexInputBindingDescription bindingDescription)
{
    if (!(binding < bindingDescriptions.size())) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }
    if (binding <= bindingDescriptions.size()) {
        bindingDescriptions.get(binding) = bindingDescription;
    }
}
inline uint32_t
VulkanGraphicsPipelineState::addBindingDescription(
    const VkVertexInputBindingDescription &bindingDescription)
{
    bindingDescriptions.add(bindingDescription);
    return (uint32_t)(bindingDescriptions.size() - 1);
}
inline void
VulkanGraphicsPipelineState::addBindingDescriptions(
    const java::ArrayList<VkVertexInputBindingDescription> &bindingDescriptions_)
{
    for (long int i = 0; i < bindingDescriptions_.size(); i++) {
        bindingDescriptions.add(bindingDescriptions_.get(i));
    }
}
inline void
VulkanGraphicsPipelineState::setAttributeDescription(uint32_t attribute,
    const VkVertexInputAttributeDescription &attributeDescription)
{
    if (!(attribute < attributeDescriptions.size())) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }
    if (attribute <= attributeDescriptions.size()) {
        attributeDescriptions.get(attribute) = attributeDescription;
    }
}
inline uint32_t
VulkanGraphicsPipelineState::addAttributeDescription(
    const VkVertexInputAttributeDescription &attributeDescription)
{
    attributeDescriptions.add(attributeDescription);
    return (uint32_t)(attributeDescriptions.size() - 1);
}
inline void
VulkanGraphicsPipelineState::addAttributeDescriptions(
    const java::ArrayList<VkVertexInputAttributeDescription> &attributeDescriptions_)
{
    for (long int i = 0; i < attributeDescriptions_.size(); i++) {
        attributeDescriptions.add(attributeDescriptions_.get(i));
    }
}
inline void
VulkanGraphicsPipelineState::setViewport(uint32_t attribute, VkViewport viewport)
{
    if (!(attribute < viewports.size())) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }
    if (attribute <= viewports.size()) {
        viewports.get(attribute) = viewport;
    }
}
inline uint32_t
VulkanGraphicsPipelineState::addViewport(VkViewport viewport)
{
    viewports.add(viewport);
    return (uint32_t)(viewports.size() - 1);
}
inline void
VulkanGraphicsPipelineState::setScissor(uint32_t attribute, VkRect2D scissor)
{
    if (!(attribute < scissors.size())) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }
    if (attribute <= scissors.size()) {
        scissors.get(attribute) = scissor;
    }
}
inline uint32_t
VulkanGraphicsPipelineState::addScissor(VkRect2D scissor)
{
    scissors.add(scissor);
    return (uint32_t)(scissors.size() - 1);
}

#endif
