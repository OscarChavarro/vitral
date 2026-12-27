#ifndef __VULKAN_LINK_EVALUATOR_SLOT__
#define __VULKAN_LINK_EVALUATOR_SLOT__

#include <cstdint>

#include "java/util/ArrayList.h"
#include <vulkan/vulkan_core.h>

#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/LinkEvaluation.h"
#include "vsdk/toolkit/render/vulkan14/resource/VulkanBufferResource.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanReadbackBuffer.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanSession.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanTimedCommands.h"

/**
The buffers of one group of pairs of a VulkanLinkEvaluator, as
`computeShaders/galerkinLinks.comp` reads and writes them: the pairs, with
their copy on the device, and their evaluations. They grow with the groups and
are kept between them. It also has the commands of the group.
*/
class VulkanLinkEvaluatorSlot final {
  public:
    /** Pairs, summaries and evaluations: the bindings 9 to 11 of the shader */
    static const int BINDING_COUNT = 3;

  private:
    static const uint32_t UNOCCLUDED = 0x80000000u;

    /// BORROW: session of the evaluator; outlives this slot; never deleted here.
    VulkanSession *sessionRef;
    bool doublePrecision;
    VulkanTimedCommands commands;
    VulkanBufferResource hostPairs;
    VulkanBufferResource devicePairs;
    VulkanReadbackBuffer summaries;
    VulkanReadbackBuffer evaluations;
    uint32_t *pairWords;           // Mapped memory of `hostPairs`
    const uint32_t *summaryWords;  // Mapped memory of `summaries`
    const void *evaluationNumbers; // Mapped memory of `evaluations`
    int capacity;
    int capacityStride;
    int numberOfPairs;
    int evaluationStride;

    void releaseBuffers();

  public:
    VulkanLinkEvaluatorSlot();
    ~VulkanLinkEvaluatorSlot();
    VulkanLinkEvaluatorSlot(const VulkanLinkEvaluatorSlot &) = delete;
    VulkanLinkEvaluatorSlot &operator=(const VulkanLinkEvaluatorSlot &) = delete;

    /// BORROW: `inSessionRef`: kept in attribute `sessionRef` (see its owner); never deleted here.
    void init(VulkanSession *inSessionRef, bool isDoublePrecision);
    /** Before the session is closed, when the device does not use the slot */
    void destroy();

    /**
    A group that does not fit in the device is a fatal error, with the bytes
    that it needs
    @param inEvaluationStride numbers of each evaluation: its error and its
    coefficients
    */
    void place(int inNumberOfPairs, int inEvaluationStride);
    void setPair(int pair, int receiver, int source, bool unoccluded);
    LinkEvaluation getEvaluation(int pair) const;
    /// BORROW: `coefficientsRef`: valid during the call; never deleted here.
    void copyCoefficients(int pair, int count, double *coefficientsRef) const;

    int getNumberOfPairs() const;
    int getEvaluationStride() const;

    /// BORROW (return): address of `commands`; never deleted by the caller.
    VulkanTimedCommands *getCommands();
    const VulkanTimedCommands *getCommands() const;
    /** Records the copy of the pairs to the device, for the shader */
    void cmdCopy(VkCommandBuffer cmd) const;
    void addDescriptors(java::ArrayList<VkDescriptorBufferInfo> &outBuffers) const;
};

#endif
