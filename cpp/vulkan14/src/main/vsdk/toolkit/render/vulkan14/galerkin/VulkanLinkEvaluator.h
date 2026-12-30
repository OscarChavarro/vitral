#ifndef __VULKAN_LINK_EVALUATOR__
#define __VULKAN_LINK_EVALUATOR__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"

#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahHierarchy.h"
#include "vsdk/toolkit/environment/geometry/element/PlanarFaceTable.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/QueuedLinkEvaluator.h"
#include "vsdk/toolkit/render/vulkan14/galerkin/VulkanElementTable.h"
#include "vsdk/toolkit/render/vulkan14/galerkin/VulkanLinkEvaluatorSlot.h"
#include "vsdk/toolkit/render/vulkan14/pipeline/VulkanComputePipeline.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanPlanarFaceAccelerationStructure.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanSceneBuffers.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanComputeDevice.h"

/**
The queued link evaluator on the device, with the shadow rays over the faces of
a PlanarFaceTable, and the precision and the method of a VulkanComputeDevice.
In double precision it aims at the links of the CPU (RefinementWorker).

A group of pairs is several submissions of about `SUBMISSION_TIME`, because
the device also draws the desktop. All of them are given to the queue at once,
so it never waits for the host between them.
*/
class VulkanLinkEvaluator final : public QueuedLinkEvaluator {
  private:
    static const char *const SHADER;
    static const uint32_t STRUCTURE_BINDING = 15;
    static const int CONSTANT_COUNT = 10;
    /** `options` of the shader */
    static const uint32_t OPTION_OCCLUDERS = 1u;
    static const uint32_t OPTION_EXACT = 2u;
    static const uint32_t OPTION_POWER = 4u;
    /** In seconds */
    static constexpr double SUBMISSION_TIME = 0.03;
    /** Of the first submissions, and of all of them without timestamps */
    static constexpr double INITIAL_PAIRS_PER_SECOND = 5.0e4;
    static const long int MINIMUM_PAIRS = 256;

    /// BORROW: device of the program; outlives this evaluator; never deleted here.
    VulkanComputeDevice *deviceRef;
    VulkanSceneBuffers sceneBuffers;
    VulkanPlanarFaceAccelerationStructure structure;
    VulkanComputePipeline pipeline;
    VulkanElementTable elements;
    VulkanLinkEvaluatorSlot slots[NUMBER_OF_SLOTS];
    int numberOfFaces;
    int coefficientsPerLink;
    uint32_t options;
    uint64_t minimumArea; // The bits of its number
    double pairsPerSecond;
    long long numberOfPairs;
    double deviceSeconds;
    java::String problem;

    long int getPairsPerSubmission(long int numberOfPairs) const;

  public:
    /// BORROW: `inDeviceRef`: kept in attribute `deviceRef` (see its owner); never deleted here.
    explicit VulkanLinkEvaluator(VulkanComputeDevice *inDeviceRef);
    ~VulkanLinkEvaluator() override;
    VulkanLinkEvaluator(const VulkanLinkEvaluator &) = delete;
    VulkanLinkEvaluator &operator=(const VulkanLinkEvaluator &) = delete;

    /**
    Copies the faces to the device. Called once.
    @param faces closed, in the order of the leaves of the hierarchy
    @param faceIndices the index of each face in the GalerkinFaceTable, in the
    order of the table
    @param faceBounds padded minimum x, y, z and maximum x, y, z of each face,
    in the order of the table
    @return false, with `getProblem`, when they do not fit or the device does
    not accept the shader
    */
    bool create(const PlanarFaceTable &faces, const java::ArrayList<int> &faceIndices,
        const BinnedSahHierarchy &hierarchy, const java::ArrayList<double> &faceBounds);
    const java::String &getProblem() const;

    void start(const LinkEvaluatorSettings &settings, bool isRadianceGiven) override;
    void addElements(int numberOfElements) override;
    int getNumberOfElements() const override;
    void setElement(int number, const LinkEvaluatorElement &element) override;
    /// BORROW: `radianceRef`: valid during the call; never deleted here.
    void setRadiance(int number, int count, const ColorRgb *radianceRef) override;
    void commitElements() override;

    void place(int slot, int numberOfPairs) override;
    void setPair(int slot, int pair, int receiver, int source, bool unoccluded) override;
    void submit(int slot) override;
    void wait(int slot) override;
    LinkEvaluation getEvaluation(int slot, int pair) const override;
    /// BORROW: `coefficientsRef`: valid during the call; never deleted here.
    void copyCoefficients(int slot, int pair, int count, double *coefficientsRef) const override;

    /** The elements, for a VulkanLightTransport of the same solve */
    const VulkanElementTable &getElements() const;
    /** The settings of the iteration for `globalIllumination/galerkinOracle.glsl` */
    uint32_t getOptions() const;
    uint64_t getMinimumArea() const;

    long long getNumberOfPairs() const;
    /** Time of the device in the shader and the copies, or 0 when it has no clock */
    double getDeviceSeconds() const;
    /** Time that `wait` waited */
    double getWaitingSeconds() const;
};

#endif
