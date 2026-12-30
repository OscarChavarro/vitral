#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryTables.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanPlanarFacePacker.h"
#include "vsdk/toolkit/render/vulkan14/galerkin/VulkanLinkEvaluator.h"

const char *const VulkanLinkEvaluator::SHADER = "galerkinLinks.comp";
constexpr double VulkanLinkEvaluator::SUBMISSION_TIME;
constexpr double VulkanLinkEvaluator::INITIAL_PAIRS_PER_SECOND;
const long int VulkanLinkEvaluator::MINIMUM_PAIRS;

VulkanLinkEvaluator::VulkanLinkEvaluator(VulkanComputeDevice *inDeviceRef)
    : deviceRef(inDeviceRef), numberOfFaces(0), coefficientsPerLink(0), options(0),
      minimumArea(0), pairsPerSecond(INITIAL_PAIRS_PER_SECOND), numberOfPairs(0), deviceSeconds(0)
{
}

VulkanLinkEvaluator::~VulkanLinkEvaluator()
{
    if (!deviceRef->isOpen()) {
        return;
    }
    VulkanSession &session = deviceRef->getSession();
    vkDeviceWaitIdle(session.getDevice());
    for (int i = 0; i < NUMBER_OF_SLOTS; i++) {
        slots[i].destroy();
    }
    elements.destroy();
    pipeline.destroy();
    structure.destroy(session);
    sceneBuffers.destroy();
}

bool
VulkanLinkEvaluator::create(const PlanarFaceTable &faces, const java::ArrayList<int> &faceIndices,
    const BinnedSahHierarchy &hierarchy, const java::ArrayList<double> &faceBounds)
{
    VulkanSession &session = deviceRef->getSession();
    numberOfFaces = faces.getNumberOfFaces();
    VulkanGeometryTables tables;
    VulkanPlanarFacePacker::pack(faces, tables);
    for (int i = 0; i < numberOfFaces; i++) {
        tables.addInteger(faceIndices.get(i));
    }
    tables.addHierarchy(hierarchy, 0);

    VkDeviceSize required = VulkanSceneBuffers::getRequiredBytes(tables, deviceRef->isDoublePrecision());
    if (deviceRef->isHardwareRays()) {
        required += VulkanPlanarFaceAccelerationStructure::getRequiredBytes(session, numberOfFaces);
    }
    if (!session.hasMemoryFor(required)) {
        problem = java::String("the faces of the scene do not fit in the device: ") + session.getProblem();
        return false;
    }
    java::ArrayList<uint32_t> constants;
    constants.add(0xFFFFFFFFu); // GEOMETRY_TYPES
    const uint32_t bindings = VulkanSceneBuffers::BINDING_COUNT + VulkanElementTable::BINDING_COUNT +
        VulkanLinkEvaluatorSlot::BINDING_COUNT;
    if (!deviceRef->createPipeline(
            pipeline, SHADER, bindings, STRUCTURE_BINDING, CONSTANT_COUNT * sizeof(int32_t), constants)) {
        problem = deviceRef->getProblem();
        return false;
    }
    sceneBuffers.init(session.getAllocator());
    VkCommandBuffer cmd = session.getCommandPool().createCommandBuffer();
    sceneBuffers.upload(cmd, tables, deviceRef->isDoublePrecision());
    session.submitAndWait(cmd);
    if (deviceRef->isHardwareRays()) {
        structure.build(session, faceBounds);
    }
    elements.init(&session, deviceRef->isDoublePrecision());
    for (int i = 0; i < NUMBER_OF_SLOTS; i++) {
        slots[i].init(&session, deviceRef->isDoublePrecision());
    }
    return true;
}

const java::String &
VulkanLinkEvaluator::getProblem() const
{
    return problem;
}

void
VulkanLinkEvaluator::start(const LinkEvaluatorSettings &settings, bool isRadianceGiven)
{
    coefficientsPerLink = settings.getCoefficientsPerLink();
    options = (settings.hasOccluders() ? OPTION_OCCLUDERS : 0u) | (settings.isVisibilityExact() ? OPTION_EXACT : 0u) |
        (settings.isPowerNorm() ? OPTION_POWER : 0u);
    minimumArea = static_cast<uint64_t>(java::Double::doubleToRawLongBits(settings.getMinimumArea()));
    elements.start(settings, isRadianceGiven);
}

void
VulkanLinkEvaluator::addElements(int numberOfElements)
{
    elements.addElements(numberOfElements);
}

int
VulkanLinkEvaluator::getNumberOfElements() const
{
    return elements.getNumberOfElements();
}

void
VulkanLinkEvaluator::setElement(int number, const LinkEvaluatorElement &element)
{
    elements.setElement(number, element);
}

void
VulkanLinkEvaluator::setRadiance(int number, int count, const ColorRgb *radianceRef)
{
    elements.setRadiance(number, count, radianceRef);
}

void
VulkanLinkEvaluator::commitElements()
{
    elements.commit();
}

void
VulkanLinkEvaluator::place(int slot, int numberOfPairs)
{
    slots[slot].place(numberOfPairs, 1 + coefficientsPerLink);
}

void
VulkanLinkEvaluator::setPair(int slot, int pair, int receiver, int source, bool unoccluded)
{
    slots[slot].setPair(pair, receiver, source, unoccluded);
}

LinkEvaluation
VulkanLinkEvaluator::getEvaluation(int slot, int pair) const
{
    return slots[slot].getEvaluation(pair);
}

void
VulkanLinkEvaluator::copyCoefficients(int slot, int pair, int count, double *coefficientsRef) const
{
    slots[slot].copyCoefficients(pair, count, coefficientsRef);
}

/** Pairs that take about SUBMISSION_TIME: each one is a work group */
long int
VulkanLinkEvaluator::getPairsPerSubmission(long int numberOfPairs) const
{
    const long int limit = static_cast<long int>(
        deviceRef->getSession().getDeviceInfo().properties10.limits.maxComputeWorkGroupCount[0]);
    const long int wished = static_cast<long int>(pairsPerSecond * SUBMISSION_TIME);
    return java::Math::min(limit,
        VulkanTimedCommands::getRowsPerSubmission(numberOfPairs, java::Math::max(MINIMUM_PAIRS, wished)));
}

void
VulkanLinkEvaluator::submit(int slot)
{
    VulkanLinkEvaluatorSlot &group = slots[slot];
    const long int size = group.getNumberOfPairs();
    if (size == 0) {
        return;
    }
    java::ArrayList<VkDescriptorBufferInfo> buffers;
    for (uint32_t i = 0; i < VulkanSceneBuffers::BINDING_COUNT; i++) {
        buffers.add(sceneBuffers.getDescriptor(i));
    }
    elements.addDescriptors(buffers);
    group.addDescriptors(buffers);
    VulkanTimedCommands *commandsRef = group.getCommands();
    commandsRef->start();
    const long int pairsPerSubmission = getPairsPerSubmission(size);
    for (long int first = 0; first < size; first += pairsPerSubmission) {
        const long int count = java::Math::min(pairsPerSubmission, size - first);
        const VkCommandBuffer cmd = commandsRef->begin();
        if (first == 0) {
            group.cmdCopy(cmd);
        }
        if (deviceRef->isHardwareRays()) {
            pipeline.cmdBind(cmd, buffers, structure.getHandle());
        }
        else {
            pipeline.cmdBind(cmd, buffers);
        }
        const int32_t constants[CONSTANT_COUNT] = {static_cast<int32_t>(first), numberOfFaces,
            elements.getElementStride(), elements.getFirstSourceNode(), elements.getRadianceStride(),
            group.getEvaluationStride(), static_cast<int32_t>(elements.getRuleNodes()), static_cast<int32_t>(options),
            static_cast<int32_t>(static_cast<uint32_t>(minimumArea >> 32)),
            static_cast<int32_t>(static_cast<uint32_t>(minimumArea))};
        pipeline.cmdPushConstants(cmd, constants);
        vkCmdDispatch(cmd, static_cast<uint32_t>(count), 1, 1);
        commandsRef->submit(cmd, first + count >= size);
    }
}

void
VulkanLinkEvaluator::wait(int slot)
{
    const int size = slots[slot].getNumberOfPairs();
    const double seconds = slots[slot].getCommands()->wait();
    numberOfPairs += size;
    deviceSeconds += seconds;
    // A small group says little about the time of a large one
    if (seconds > 0 && size >= MINIMUM_PAIRS) {
        pairsPerSecond = static_cast<double>(size) / seconds;
    }
}

const VulkanElementTable &
VulkanLinkEvaluator::getElements() const
{
    return elements;
}

uint32_t
VulkanLinkEvaluator::getOptions() const
{
    return options;
}

uint64_t
VulkanLinkEvaluator::getMinimumArea() const
{
    return minimumArea;
}

long long
VulkanLinkEvaluator::getNumberOfPairs() const
{
    return numberOfPairs;
}

double
VulkanLinkEvaluator::getDeviceSeconds() const
{
    return deviceSeconds;
}

double
VulkanLinkEvaluator::getWaitingSeconds() const
{
    double seconds = 0;
    for (int i = 0; i < NUMBER_OF_SLOTS; i++) {
        seconds += slots[i].getCommands()->getWaitingSeconds();
    }
    return seconds;
}
