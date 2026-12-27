#ifndef __VULKAN_LIGHT_TRANSPORT__
#define __VULKAN_LIGHT_TRANSPORT__

#include <cstdint>

#include "java/lang/String.h"
#include "java/util/ArrayList.h"

#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/QueuedLightTransport.h"
#include "vsdk/toolkit/render/vulkan14/galerkin/VulkanLinkEvaluator.h"
#include "vsdk/toolkit/render/vulkan14/pipeline/VulkanComputePipeline.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanComputeDevice.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanGrowingBuffer.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanTimedCommands.h"

/**
The links and the radiance of a Galerkin solve on the device, beside a
VulkanLinkEvaluator, whose table of elements it completes: the tables are the
ones of `globalIllumination/galerkinTransportTables.glsl`. It has the precision
of the VulkanComputeDevice; in double precision it aims at the sums of the CPU.
*/
class VulkanLightTransport final : public QueuedLightTransport {
  private:
    /** The bindings of the shaders, but for the four ones of VulkanElementTable, that go first */
    enum Table {
        RECEIVED,
        HIERARCHY_INTEGERS,
        HIERARCHY_NUMBERS,
        CLUSTER_CHILDREN,
        LEVELS,
        FILTERS,
        LINK_ELEMENTS,
        LINK_NUMBERS,
        ITEMS,
        GROUPS,
        DECISIONS,
        NEW_LINK_INTEGERS,
        NEW_LINK_NUMBERS,
        // What is not in the shaders: the copies of the host
        HOST_INTEGERS,
        HOST_NUMBERS,
        HOST_ITEMS,
        HOST_GROUPS,
        HOST_RADIANCE,
        TABLE_COUNT
    };
    static const int BOUND_TABLES = NEW_LINK_NUMBERS + 1;
    static const char *const TABLE_NAMES[TABLE_COUNT];
    static const VulkanGrowingBuffer::Place TABLE_PLACES[TABLE_COUNT];

    enum Stage {
        LINK_COPY,
        ORACLE,
        GATHER,
        HIERARCHY,
        STAGE_COUNT
    };
    static const char *const SHADERS[STAGE_COUNT];

    /** `operation` of galerkinHierarchy.comp */
    enum Operation {
        LINK_CHILDREN,
        PUSH_RADIANCE,
        PUSH_RECEIVED,
        PULL_RADIANCE
    };

    static const int CONSTANT_COUNT = 10;
    static const int GROUP_SIZE = 64;
    static const int HIERARCHY_INTEGERS_PER_ELEMENT = 4;
    static const int HIERARCHY_NUMBERS_PER_ELEMENT = 5;
    static const int INTEGERS_PER_GROUP = 5;
    static const int INTEGERS_PER_NEW_LINK = 3;
    /** A submission is short, because the device also draws the desktop */
    static const long int ITEMS_PER_SUBMISSION = 2000000;
    /** Memory of the host for the numbers of a group of new links */
    static const long int BYTES_PER_LINK_GROUP = 32L * 1024 * 1024;

    /// BORROW: device of the program; outlives this object; never deleted here.
    VulkanComputeDevice *deviceRef;
    /// BORROW: evaluator of the same solve; outlives this object; never deleted here.
    const VulkanLinkEvaluator *evaluatorRef;
    VulkanComputePipeline pipelines[STAGE_COUNT];
    VulkanGrowingBuffer tables[TABLE_COUNT];
    VulkanTimedCommands commands;
    int coefficientsPerElement;
    int linkStride;
    int firstNewElement;
    int numberOfElements;
    int numberOfRows; // Of the table of links
    int numberOfNewLinks;
    int numberOfGroups;
    long int numberOfItems;
    long int numberOfReorderedItems;
    java::ArrayList<int> levelEnds;
    java::ArrayList<int> groupsOfSubmissions; // The end of each one
    double oracleSeconds;
    double transportSeconds;
    double copySeconds;
    java::String problem;

    VkDeviceSize getNumberBytes() const;
    void reserve(Table table, long int rows, size_t rowBytes, long int keptRows);
    void writeNumber(Table table, long int index, double value) const;
    int32_t *getIntegers(Table table) const;
    void cmdCopyTable(VkCommandBuffer cmd, Table from, Table to, long int firstRow, long int rows, size_t rowBytes) const;
    void cmdBind(VkCommandBuffer cmd, Stage stage) const;
    void cmdRun(VkCommandBuffer cmd, Stage stage, long int first, long int count, int operation, long int invocations) const;
    void writeFilters(double epsilon);
    void copyListTable(const java::ArrayList<int> &values, Table table);

  public:
    /// BORROW: `inDeviceRef`: kept in attribute `deviceRef` (see its owner); never deleted here.
    /// BORROW: `inEvaluatorRef`: kept in attribute `evaluatorRef` (see its owner); never deleted
    /// here.
    VulkanLightTransport(VulkanComputeDevice *inDeviceRef, const VulkanLinkEvaluator *inEvaluatorRef);
    ~VulkanLightTransport() override;
    VulkanLightTransport(const VulkanLightTransport &) = delete;
    VulkanLightTransport &operator=(const VulkanLightTransport &) = delete;

    /**
    Called once, after the one of the evaluator.
    @return false, with `getProblem`, when the device does not accept the shaders
    */
    bool create();
    const java::String &getProblem() const;

    void start(int inCoefficientsPerElement, int coefficientsPerLink, double epsilon) override;
    void setClusterChildren(const java::ArrayList<int> &children) override;
    void addElements(int first, int end) override;
    void setElement(int number, const LightTransportElement &element) override;
    void commitElements(bool pushesRadiance) override;
    void setLevels(const java::ArrayList<int> &elements, const java::ArrayList<int> &ends) override;

    void reserveLinks(int rows) override;
    int getLinksPerGroup() const override;
    void placeLinks(int numberOfLinks) override;
    void setLink(int index, int row, const GalerkinLinkTable &links) override;
    void commitLinks() override;

    void placeLists(int inNumberOfGroups, long int inNumberOfItems, long int inNumberOfReorderedItems) override;
    void setGroup(int group, int element, long int firstItem, int itemsOfGroup, long int reorderedItem,
        int reorderedItemsOfGroup) override;
    void setItem(long int item, int linkRow) override;
    void commitLists() override;

    void evaluateLinks() override;
    InteractionEvaluationCode getDecision(long int item) const override;
    void transport(bool usesReorderedItems) override;
    void readRadiance() override;
    /// BORROW: `radianceRef`: valid during the call; never deleted here.
    void copyRadiance(int number, bool isCluster, int count, ColorRgb *radianceRef) const override;

    /**
    The radiance of the elements in the device, for a shader or a copy: the
    coefficients of the element `i` start at the number i * getRadianceStride()
    (of a cluster, at three more)
    */
    VkDescriptorBufferInfo getRadianceDescriptor() const;
    int getRadianceStride() const;
    int getNumberOfElements() const;

    /** Time of the device, 0 when it has no clock */
    double getOracleSeconds() const;
    double getTransportSeconds() const;
    /** In the copies of elements and links */
    double getCopySeconds() const;
    double getWaitingSeconds() const;
};

#endif
