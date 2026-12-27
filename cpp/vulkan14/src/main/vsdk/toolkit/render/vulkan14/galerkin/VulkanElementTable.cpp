#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/vulkan14/galerkin/VulkanElementTable.h"
#include "vsdk/toolkit/render/vulkan14/memory/VulkanResourceAllocator.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanTableBuffers.h"

const int VulkanElementTable::COLUMN_COUNT;
const int VulkanElementTable::MAXIMUM_BASIS;

VulkanElementTable::VulkanElementTable()
    : sessionRef(nullptr), doublePrecision(false), receiverNodes(0), sourceNodes(0), radianceCoefficients(0),
      ruleNodes(0), capacity(0), numberOfElements(0), hostMemory(nullptr), hostCapacity(0), firstPending(0),
      pendingElements(false), radianceGiven(true)
{
}

VulkanElementTable::~VulkanElementTable()
{
    destroy();
}

void
VulkanElementTable::init(VulkanSession *inSessionRef, bool isDoublePrecision)
{
    sessionRef = inSessionRef;
    doublePrecision = isDoublePrecision;
    settingsBuffer = sessionRef->getAllocator()->createBuffer(
        VulkanTableBuffers::getArrayBytes(SETTINGS_SIZE, getNumberBytes()), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
}

void
VulkanElementTable::destroy()
{
    if (sessionRef == nullptr) {
        return;
    }
    releaseHostBuffer();
    VulkanResourceAllocator *allocator = sessionRef->getAllocator();
    allocator->destroy(settingsBuffer);
    for (int i = 0; capacity > 0 && i < COLUMN_COUNT; i++) {
        allocator->destroy(columns[i]);
    }
    capacity = 0;
    numberOfElements = 0;
    sessionRef = nullptr;
}

VkDeviceSize
VulkanElementTable::getNumberBytes() const
{
    return doublePrecision ? sizeof(double) : sizeof(float);
}

int
VulkanElementTable::getElementStride() const
{
    return getFirstSourceNode() + 3 * sourceNodes;
}

int
VulkanElementTable::getFirstSourceNode() const
{
    return NUMBERS_BEFORE_NODES + 3 * receiverNodes;
}

int
VulkanElementTable::getRadianceStride() const
{
    return 3 * radianceCoefficients;
}

uint32_t
VulkanElementTable::getRuleNodes() const
{
    return ruleNodes;
}

int
VulkanElementTable::getNumberOfElements() const
{
    return numberOfElements;
}

VkDeviceSize
VulkanElementTable::getRowBytes(int column) const
{
    switch (column) {
        case 0:
            return static_cast<VkDeviceSize>(getElementStride()) * getNumberBytes();
        case 1:
            return INTEGERS_PER_ELEMENT * sizeof(int32_t);
        default:
            return static_cast<VkDeviceSize>(getRadianceStride()) * getNumberBytes();
    }
}

VkDeviceSize
VulkanElementTable::getHostOffset(int column) const
{
    // The radiance goes first, alone when the elements are not new
    const long int pending = numberOfElements - firstPending;
    VkDeviceSize offset = 0;
    if (column != RADIANCE_COLUMN) {
        offset += VulkanTableBuffers::getArrayBytes(pending, getRowBytes(RADIANCE_COLUMN));
    }
    if (column == 1) {
        offset += VulkanTableBuffers::getArrayBytes(pending, getRowBytes(0));
    }
    return offset;
}

void
VulkanElementTable::releaseHostBuffer()
{
    if (hostMemory != nullptr) {
        sessionRef->getAllocator()->unmap(hostBuffer);
        sessionRef->getAllocator()->destroy(hostBuffer);
        hostBuffer = VulkanBufferResource();
        hostMemory = nullptr;
        hostCapacity = 0;
    }
}

void
VulkanElementTable::prepareHostBuffer()
{
    const VkDeviceSize bytes = pendingElements
        ? getHostOffset(1) + VulkanTableBuffers::getArrayBytes(numberOfElements - firstPending, getRowBytes(1))
        : getHostOffset(0);
    if (bytes > hostCapacity) {
        releaseHostBuffer();
        hostCapacity = bytes + bytes / 4;
        hostBuffer = sessionRef->getAllocator()->createBuffer(hostCapacity, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        hostMemory = static_cast<unsigned char *>(sessionRef->getAllocator()->map(hostBuffer));
    }
}

void
VulkanElementTable::fail(const char *what) const
{
    Logger::reportMessage("VulkanElementTable", Logger::FATAL_ERROR, "",
        java::String(what) + sessionRef->getProblem());
}

/** Makes room for more elements, with the ones that there are */
void
VulkanElementTable::grow(int elements)
{
    if (elements <= capacity) {
        return;
    }
    const int newCapacity = elements + elements / 2;
    VkDeviceSize required = 0;
    for (int i = 0; i < COLUMN_COUNT; i++) {
        required += VulkanTableBuffers::getArrayBytes(newCapacity, getRowBytes(i));
    }
    if (!sessionRef->hasMemoryFor(required)) {
        fail("The elements of the solution do not fit in the device: ");
        return;
    }
    VulkanResourceAllocator *allocator = sessionRef->getAllocator();
    VulkanBufferResource larger[COLUMN_COUNT];
    for (int i = 0; i < COLUMN_COUNT; i++) {
        larger[i] = allocator->createBuffer(VulkanTableBuffers::getArrayBytes(newCapacity, getRowBytes(i)),
            VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT);
    }
    if (numberOfElements > 0) {
        VkCommandBuffer cmd = sessionRef->getCommandPool().createCommandBuffer();
        for (int i = 0; i < COLUMN_COUNT; i++) {
            VkBufferCopy region{};
            region.size = static_cast<VkDeviceSize>(numberOfElements) * getRowBytes(i);
            vkCmdCopyBuffer(cmd, columns[i].buffer, larger[i].buffer, 1, &region);
        }
        sessionRef->submitAndWait(cmd);
    }
    for (int i = 0; i < COLUMN_COUNT; i++) {
        if (capacity > 0) {
            allocator->destroy(columns[i]);
        }
        columns[i] = larger[i];
    }
    capacity = newCapacity;
}

void
VulkanElementTable::start(const LinkEvaluatorSettings &settings, bool isRadianceGiven)
{
    radianceGiven = isRadianceGiven;
    const int coefficients = java::Math::max(settings.getCoefficientsPerElement(), 2); // A cluster has two
    if (numberOfElements == 0) {
        receiverNodes = settings.getMaximumReceiverNodes();
        sourceNodes = settings.getMaximumSourceNodes();
        radianceCoefficients = coefficients;
    }
    else if (receiverNodes != settings.getMaximumReceiverNodes() || sourceNodes != settings.getMaximumSourceNodes() ||
        radianceCoefficients != coefficients) {
        Logger::reportMessage("VulkanElementTable", Logger::FATAL_ERROR, "",
            "The cubature rules and the basis cannot change during a solve");
        return;
    }

    settingsNumbers.clear();
    settingsNumbers.add(settings.getEpsilon());
    settingsNumbers.add(settings.getBlackTolerance());
    settingsNumbers.add(settings.getErrorThreshold());
    ruleNodes = 0;
    for (int rule = 0; rule < LinkEvaluatorSettings::NUMBER_OF_RULES; rule++) {
        const CubatureRule *cubatureRef = settings.getRule(rule);
        const int nodes = cubatureRef->getNumberOfNodes();
        ruleNodes |= static_cast<uint32_t>(nodes) << (5 * rule);
        for (int k = 0; k < MAXIMUM_NODES; k++) {
            settingsNumbers.add(k < nodes ? cubatureRef->getWeight(k) : 0.0);
        }
        for (int alpha = 0; alpha < MAXIMUM_BASIS; alpha++) {
            for (int k = 0; k < MAXIMUM_NODES; k++) {
                const bool used = k < nodes && alpha < settings.getCoefficientsPerElement();
                settingsNumbers.add(used ? settings.getBasisFunction(rule, alpha, k) : 0.0);
            }
        }
    }
    firstPending = radianceGiven ? 0 : numberOfElements;
    pendingElements = false;
    prepareHostBuffer();
}

void
VulkanElementTable::addElements(int newNumberOfElements)
{
    grow(newNumberOfElements);
    firstPending = numberOfElements;
    numberOfElements = newNumberOfElements;
    pendingElements = true;
    prepareHostBuffer();
}

void
VulkanElementTable::setElement(int number, const LinkEvaluatorElement &element)
{
    const long int row = number - firstPending;
    unsigned char *numbers = hostMemory + getHostOffset(0) + static_cast<VkDeviceSize>(row) * getRowBytes(0);
    const Vector3Dd vectors[4] = {
        element.getNormal(),
        Vector3Dd(element.getReflectivity().getR(), element.getReflectivity().getG(), element.getReflectivity().getB()),
        element.getBounds().getMin(),
        element.getBounds().getMax()};
    VulkanTableBuffers::writeNumber(numbers, 0, element.getArea(), doublePrecision);
    int next = 1;
    for (int i = 0; i < 4; i++) {
        for (int axis = 0; axis < 3; axis++) {
            VulkanTableBuffers::writeNumber(numbers, next++, vectors[i].component(axis), doublePrecision);
        }
    }
    for (int i = 0; i < element.getNumberOfReceiverNodes(); i++) {
        for (int axis = 0; axis < 3; axis++) {
            VulkanTableBuffers::writeNumber(numbers, next++, element.getReceiverNode(i).component(axis), doublePrecision);
        }
    }
    next = getFirstSourceNode();
    for (int i = 0; i < element.getNumberOfSourceNodes(); i++) {
        for (int axis = 0; axis < 3; axis++) {
            VulkanTableBuffers::writeNumber(numbers, next++, element.getSourceNode(i).component(axis), doublePrecision);
        }
    }

    int32_t *integers = reinterpret_cast<int32_t *>(hostMemory + getHostOffset(1)) + INTEGERS_PER_ELEMENT * row;
    integers[0] = element.getReceiverRule() | element.getSourceRule() << 3 | element.getBasisSize() << 6 |
        (element.isCluster() ? 1024 : 0) | (element.isLightSource() ? 2048 : 0);
    integers[1] = element.getFace();
    integers[2] = element.getTwin();
    integers[3] = element.getFirstFace();
    integers[4] = element.getLastFace();
    const uint64_t area = static_cast<uint64_t>(java::Double::doubleToRawLongBits(element.getArea()));
    integers[5] = static_cast<int32_t>(static_cast<uint32_t>(area >> 32));
    integers[6] = static_cast<int32_t>(static_cast<uint32_t>(area));
}

void
VulkanElementTable::setRadiance(int number, int count, const ColorRgb *radianceRef)
{
    unsigned char *numbers =
        hostMemory + static_cast<VkDeviceSize>(number - firstPending) * getRowBytes(RADIANCE_COLUMN);
    for (int i = 0; i < radianceCoefficients; i++) {
        const ColorRgb color = i < count ? radianceRef[i] : ColorRgb();
        VulkanTableBuffers::writeNumber(numbers, 3 * i, color.getR(), doublePrecision);
        VulkanTableBuffers::writeNumber(numbers, 3 * i + 1, color.getG(), doublePrecision);
        VulkanTableBuffers::writeNumber(numbers, 3 * i + 2, color.getB(), doublePrecision);
    }
}

void
VulkanElementTable::commit()
{
    VkCommandBuffer cmd = sessionRef->getCommandPool().createCommandBuffer();
    if (doublePrecision) {
        double values[SETTINGS_SIZE];
        for (int i = 0; i < SETTINGS_SIZE; i++) {
            values[i] = settingsNumbers.get(i);
        }
        vkCmdUpdateBuffer(cmd, settingsBuffer.buffer, 0, sizeof(values), values);
    }
    else {
        float values[SETTINGS_SIZE];
        for (int i = 0; i < SETTINGS_SIZE; i++) {
            values[i] = static_cast<float>(settingsNumbers.get(i));
        }
        vkCmdUpdateBuffer(cmd, settingsBuffer.buffer, 0, sizeof(values), values);
    }
    for (int i = 0; numberOfElements > firstPending && i < COLUMN_COUNT; i++) {
        if (i == RADIANCE_COLUMN ? radianceGiven : pendingElements) {
            VkBufferCopy region{};
            region.srcOffset = getHostOffset(i);
            region.dstOffset = static_cast<VkDeviceSize>(firstPending) * getRowBytes(i);
            region.size = static_cast<VkDeviceSize>(numberOfElements - firstPending) * getRowBytes(i);
            vkCmdCopyBuffer(cmd, hostBuffer.buffer, columns[i].buffer, 1, &region);
        }
    }
    sessionRef->submitAndWait(cmd);
    firstPending = numberOfElements;
    pendingElements = false;
}

VkDescriptorBufferInfo
VulkanElementTable::getRadianceDescriptor() const
{
    return {columns[RADIANCE_COLUMN].buffer, 0, VK_WHOLE_SIZE};
}

void
VulkanElementTable::addDescriptors(java::ArrayList<VkDescriptorBufferInfo> &outBuffers) const
{
    outBuffers.add({settingsBuffer.buffer, 0, VK_WHOLE_SIZE});
    for (int i = 0; i < COLUMN_COUNT; i++) {
        outBuffers.add({columns[i].buffer, 0, VK_WHOLE_SIZE});
    }
}
