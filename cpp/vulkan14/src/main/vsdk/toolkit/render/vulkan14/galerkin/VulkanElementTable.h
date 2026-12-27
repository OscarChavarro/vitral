#ifndef __VULKAN_ELEMENT_TABLE__
#define __VULKAN_ELEMENT_TABLE__

#include <cstdint>

#include "java/util/ArrayList.h"
#include <vulkan/vulkan_core.h>

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/LinkEvaluatorElement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/LinkEvaluatorSettings.h"
#include "vsdk/toolkit/render/vulkan14/resource/VulkanBufferResource.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanSession.h"

/**
The elements of a Galerkin solve on the device, by their number, and the
constants of the iteration, as `computeShaders/galerkinLinks.comp` reads them.
The elements change through a buffer of the host that only has room for the
ones that are being given; `commit` copies them. The radiance is given by the host or written
by the shaders of VulkanLightTransport. When they outgrow the tables,
these are made again, larger, with a copy inside the device.
*/
class VulkanElementTable final {
  public:
    /** Settings, numbers, integers and radiance: the bindings 5 to 8 of the shader */
    static const int BINDING_COUNT = 4;

  private:
    static const int INTEGERS_PER_ELEMENT = 7;
    static const int NUMBERS_BEFORE_NODES = 13;
    static const int FIRST_RULE = 3;
    static const int MAXIMUM_NODES = FormFactorWorkspace::MAXIMUM_CUBATURE_NODES;
    static const int MAXIMUM_BASIS = 10;
    static const int SETTINGS_SIZE =
        FIRST_RULE + LinkEvaluatorSettings::NUMBER_OF_RULES * MAXIMUM_NODES * (1 + MAXIMUM_BASIS);
    /** The columns of the table: numbers, integers and radiance */
    static const int COLUMN_COUNT = 3;
    static const int RADIANCE_COLUMN = 2;

    /// BORROW: session of the evaluator; outlives this table; never deleted here.
    VulkanSession *sessionRef;
    bool doublePrecision;
    int receiverNodes;       // Room for them in each element
    int sourceNodes;
    int radianceCoefficients; // Room for them in each element
    uint32_t ruleNodes;
    VulkanBufferResource settingsBuffer;
    VulkanBufferResource columns[COLUMN_COUNT];
    int capacity;
    int numberOfElements;

    // The elements [firstPending, numberOfElements) are being given: their
    // radiance and, when they are new, the other columns
    VulkanBufferResource hostBuffer;
    unsigned char *hostMemory; // Mapped memory of `hostBuffer`
    VkDeviceSize hostCapacity;
    int firstPending;
    bool pendingElements;
    bool radianceGiven; // By the host in this iteration
    java::ArrayList<double> settingsNumbers;

    VkDeviceSize getNumberBytes() const;
    VkDeviceSize getRowBytes(int column) const;
    /** Where the column starts in the buffer of the host */
    VkDeviceSize getHostOffset(int column) const;
    void prepareHostBuffer();
    void releaseHostBuffer();
    void grow(int elements);
    void fail(const char *what) const;

  public:
    VulkanElementTable();
    ~VulkanElementTable();
    VulkanElementTable(const VulkanElementTable &) = delete;
    VulkanElementTable &operator=(const VulkanElementTable &) = delete;

    /// BORROW: `inSessionRef`: kept in attribute `sessionRef` (see its owner); never deleted here.
    void init(VulkanSession *inSessionRef, bool isDoublePrecision);
    /** Before the session is closed, when the device does not use the table */
    void destroy();

    /** @see QueuedLinkEvaluator for these ones */
    void start(const LinkEvaluatorSettings &settings, bool isRadianceGiven);
    void addElements(int newNumberOfElements);
    int getNumberOfElements() const;
    void setElement(int number, const LinkEvaluatorElement &element);
    /// BORROW: `radianceRef`: valid during the call; never deleted here.
    void setRadiance(int number, int count, const ColorRgb *radianceRef);
    void commit();

    /** Numbers of each element, and place of its source nodes in them */
    int getElementStride() const;
    int getFirstSourceNode() const;
    int getRadianceStride() const;
    VkDescriptorBufferInfo getRadianceDescriptor() const;
    /** The number of nodes of each rule, five bits each */
    uint32_t getRuleNodes() const;
    void addDescriptors(java::ArrayList<VkDescriptorBufferInfo> &outBuffers) const;
};

#endif
