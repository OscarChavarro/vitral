#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinBasis.h"
#include "vsdk/toolkit/render/vulkan14/galerkin/VulkanLightTransport.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanTableBuffers.h"

const long int VulkanLightTransport::ITEMS_PER_SUBMISSION;
const long int VulkanLightTransport::BYTES_PER_LINK_GROUP;

const char *const VulkanLightTransport::SHADERS[STAGE_COUNT] = {
    "galerkinLinkCopy.comp", "galerkinOracle.comp", "galerkinGather.comp", "galerkinHierarchy.comp"};

const char *const VulkanLightTransport::TABLE_NAMES[TABLE_COUNT] = {"The light that the elements receive",
    "The elements of the hierarchy", "The numbers of the hierarchy", "The children of the clusters",
    "The levels of the hierarchy", "The filters of the basis", "The elements of the links",
    "The coefficients of the links", "The lists of links", "The elements with links", "The decisions of the oracle",
    "The new links", "The coefficients of the new links", "The copies of the hierarchy",
    "The copies of the numbers of the hierarchy", "The copies of the lists of links",
    "The copies of the elements with links", "The copies of the radiance"};

// The host reads its copy of the groups too, to cut them into submissions
const VulkanGrowingBuffer::Place VulkanLightTransport::TABLE_PLACES[TABLE_COUNT] = {VulkanGrowingBuffer::DEVICE,
    VulkanGrowingBuffer::DEVICE, VulkanGrowingBuffer::DEVICE, VulkanGrowingBuffer::DEVICE,
    VulkanGrowingBuffer::DEVICE, VulkanGrowingBuffer::DEVICE, VulkanGrowingBuffer::DEVICE,
    VulkanGrowingBuffer::DEVICE, VulkanGrowingBuffer::DEVICE, VulkanGrowingBuffer::DEVICE,
    VulkanGrowingBuffer::HOST_FOR_READING, VulkanGrowingBuffer::HOST_FOR_WRITING,
    VulkanGrowingBuffer::HOST_FOR_WRITING, VulkanGrowingBuffer::HOST_FOR_WRITING,
    VulkanGrowingBuffer::HOST_FOR_WRITING, VulkanGrowingBuffer::HOST_FOR_WRITING,
    VulkanGrowingBuffer::HOST_FOR_READING, VulkanGrowingBuffer::HOST_FOR_READING};

VulkanLightTransport::VulkanLightTransport(VulkanComputeDevice *inDeviceRef, const VulkanLinkEvaluator *inEvaluatorRef)
    : deviceRef(inDeviceRef), evaluatorRef(inEvaluatorRef), coefficientsPerElement(0), linkStride(0),
      firstNewElement(0), numberOfElements(0), numberOfRows(0), numberOfNewLinks(0), numberOfGroups(0),
      numberOfItems(0), numberOfReorderedItems(0), oracleSeconds(0), transportSeconds(0), copySeconds(0)
{
}

VulkanLightTransport::~VulkanLightTransport()
{
    if (!deviceRef->isOpen()) {
        return;
    }
    vkDeviceWaitIdle(deviceRef->getSession().getDevice());
    commands.destroy();
    for (int i = 0; i < TABLE_COUNT; i++) {
        tables[i].destroy();
    }
    for (int i = 0; i < STAGE_COUNT; i++) {
        pipelines[i].destroy();
    }
}

bool
VulkanLightTransport::create()
{
    for (int i = 0; i < STAGE_COUNT; i++) {
        if (!deviceRef->createPipelineWithoutRays(pipelines[i], SHADERS[i],
                VulkanElementTable::BINDING_COUNT + BOUND_TABLES, CONSTANT_COUNT * sizeof(int32_t))) {
            problem = deviceRef->getProblem();
            return false;
        }
    }
    for (int i = 0; i < TABLE_COUNT; i++) {
        tables[i].init(&deviceRef->getSession(), TABLE_PLACES[i], TABLE_NAMES[i]);
        tables[i].reserve(sizeof(double), 0); // A descriptor cannot be empty
    }
    commands.init(&deviceRef->getSession());
    return true;
}

const java::String &
VulkanLightTransport::getProblem() const
{
    return problem;
}

VkDeviceSize
VulkanLightTransport::getNumberBytes() const
{
    return deviceRef->isDoublePrecision() ? sizeof(double) : sizeof(float);
}

void
VulkanLightTransport::reserve(Table table, long int rows, size_t rowBytes, long int keptRows)
{
    tables[table].reserve(static_cast<VkDeviceSize>(rows) * rowBytes, static_cast<VkDeviceSize>(keptRows) * rowBytes);
}

void
VulkanLightTransport::writeNumber(Table table, long int index, double value) const
{
    VulkanTableBuffers::writeNumber(tables[table].getMemory(), index, value, deviceRef->isDoublePrecision());
}

int32_t *
VulkanLightTransport::getIntegers(Table table) const
{
    return static_cast<int32_t *>(tables[table].getMemory());
}

/** @param firstRow in the table of the device; the rows are at the beginning of the one of the host */
void
VulkanLightTransport::cmdCopyTable(
    VkCommandBuffer cmd, Table from, Table to, long int firstRow, long int rows, size_t rowBytes) const
{
    if (rows <= 0) {
        return;
    }
    VkBufferCopy region{};
    region.dstOffset = static_cast<VkDeviceSize>(firstRow) * rowBytes;
    region.size = static_cast<VkDeviceSize>(rows) * rowBytes;
    vkCmdCopyBuffer(cmd, tables[from].getBuffer(), tables[to].getBuffer(), 1, &region);
}

void
VulkanLightTransport::cmdBind(VkCommandBuffer cmd, Stage stage) const
{
    java::ArrayList<VkDescriptorBufferInfo> buffers;
    evaluatorRef->getElements().addDescriptors(buffers);
    for (int i = 0; i < BOUND_TABLES; i++) {
        buffers.add(tables[i].getDescriptor());
    }
    pipelines[stage].cmdBind(cmd, buffers);
}

/** Runs the stage of the last `cmdBind` for the rows [first, first + count) */
void
VulkanLightTransport::cmdRun(
    VkCommandBuffer cmd, Stage stage, long int first, long int count, int operation, long int invocations) const
{
    const uint64_t minimumArea = evaluatorRef->getMinimumArea();
    const long int limit = static_cast<long int>(GROUP_SIZE) *
        deviceRef->getSession().getDeviceInfo().properties10.limits.maxComputeWorkGroupCount[0];
    const long int rowsPerInvocation = stage == ORACLE ? 8 : 1;
    for (long int done = 0; done < invocations; done += limit) {
        const int32_t constants[CONSTANT_COUNT] = {static_cast<int32_t>(first + done * rowsPerInvocation),
            static_cast<int32_t>(count - done * rowsPerInvocation), coefficientsPerElement,
            evaluatorRef->getElements().getRadianceStride(), evaluatorRef->getElements().getElementStride(), linkStride,
            operation, static_cast<int32_t>(evaluatorRef->getOptions()),
            static_cast<int32_t>(static_cast<uint32_t>(minimumArea >> 32)),
            static_cast<int32_t>(static_cast<uint32_t>(minimumArea))};
        pipelines[stage].cmdPushConstants(cmd, constants);
        const long int inDispatch = java::Math::min(limit, invocations - done);
        vkCmdDispatch(cmd, static_cast<uint32_t>((inDispatch + GROUP_SIZE - 1) / GROUP_SIZE), 1, 1);
    }
}

/** The filters of GalerkinBasis; push and pull do not use the ones that epsilon hides */
void
VulkanLightTransport::writeFilters(double epsilon)
{
    java::ArrayList<double> filters;
    for (int vertices = 3; vertices <= 4; vertices++) {
        const GalerkinBasis *basisRef = GalerkinBasis::basisForVertexCount(vertices);
        for (int sigma = 0; sigma < 4; sigma++) {
            for (int alpha = 0; alpha < coefficientsPerElement; alpha++) {
                for (int beta = 0; beta < coefficientsPerElement; beta++) {
                    const double filter = basisRef->getRegularFilter(sigma, alpha, beta);
                    filters.add(filter < -epsilon || filter > epsilon ? filter : 0.0);
                }
            }
        }
    }
    reserve(FILTERS, filters.size(), getNumberBytes(), 0);
    reserve(HOST_NUMBERS, filters.size(), getNumberBytes(), 0);
    for (long int i = 0; i < filters.size(); i++) {
        writeNumber(HOST_NUMBERS, i, filters.get(i));
    }
    commands.start();
    const VkCommandBuffer cmd = commands.begin();
    cmdCopyTable(cmd, HOST_NUMBERS, FILTERS, 0, filters.size(), getNumberBytes());
    commands.submit(cmd, true);
    copySeconds += commands.wait();
}

void
VulkanLightTransport::start(int inCoefficientsPerElement, int coefficientsPerLink, double epsilon)
{
    coefficientsPerElement = inCoefficientsPerElement;
    linkStride = 1 + coefficientsPerLink;
    writeFilters(epsilon);
}

void
VulkanLightTransport::copyListTable(const java::ArrayList<int> &values, Table table)
{
    if (values.isEmpty()) {
        return;
    }
    reserve(table, values.size(), sizeof(int32_t), 0);
    reserve(HOST_INTEGERS, values.size(), sizeof(int32_t), 0);
    int32_t *integers = getIntegers(HOST_INTEGERS);
    for (long int i = 0; i < values.size(); i++) {
        integers[i] = values.get(i);
    }
    commands.start();
    const VkCommandBuffer cmd = commands.begin();
    cmdCopyTable(cmd, HOST_INTEGERS, table, 0, values.size(), sizeof(int32_t));
    commands.submit(cmd, true);
    copySeconds += commands.wait();
}

void
VulkanLightTransport::setClusterChildren(const java::ArrayList<int> &children)
{
    copyListTable(children, CLUSTER_CHILDREN);
}

void
VulkanLightTransport::setLevels(const java::ArrayList<int> &elements, const java::ArrayList<int> &ends)
{
    copyListTable(elements, LEVELS);
    levelEnds.clear();
    levelEnds.addAll(ends);
}

void
VulkanLightTransport::addElements(int first, int end)
{
    reserve(HIERARCHY_INTEGERS, end, HIERARCHY_INTEGERS_PER_ELEMENT * sizeof(int32_t), first);
    reserve(HIERARCHY_NUMBERS, end, HIERARCHY_NUMBERS_PER_ELEMENT * getNumberBytes(), first);
    reserve(HOST_INTEGERS, end - first, HIERARCHY_INTEGERS_PER_ELEMENT * sizeof(int32_t), 0);
    reserve(HOST_NUMBERS, end - first, HIERARCHY_NUMBERS_PER_ELEMENT * getNumberBytes(), 0);
    firstNewElement = first;
    numberOfElements = end;
}

void
VulkanLightTransport::setElement(int number, const LightTransportElement &element)
{
    const long int row = number - firstNewElement;
    int32_t *integers = getIntegers(HOST_INTEGERS) + HIERARCHY_INTEGERS_PER_ELEMENT * row;
    integers[0] = element.getParent();
    integers[1] = element.getChildNumber();
    integers[2] = element.getFirstChild();
    integers[3] = element.getNumberOfChildren();
    const double numbers[HIERARCHY_NUMBERS_PER_ELEMENT] = {element.getInverseArea(), element.getAreaRatio(),
        element.getSelfEmittedRadiance().getR(), element.getSelfEmittedRadiance().getG(),
        element.getSelfEmittedRadiance().getB()};
    for (int i = 0; i < HIERARCHY_NUMBERS_PER_ELEMENT; i++) {
        writeNumber(HOST_NUMBERS, HIERARCHY_NUMBERS_PER_ELEMENT * row + i, numbers[i]);
    }
}

void
VulkanLightTransport::commitElements(bool pushesRadiance)
{
    const long int count = numberOfElements - firstNewElement;
    commands.start();
    const VkCommandBuffer cmd = commands.begin();
    cmdCopyTable(cmd, HOST_INTEGERS, HIERARCHY_INTEGERS, firstNewElement, count,
        HIERARCHY_INTEGERS_PER_ELEMENT * sizeof(int32_t));
    cmdCopyTable(cmd, HOST_NUMBERS, HIERARCHY_NUMBERS, firstNewElement, count,
        HIERARCHY_NUMBERS_PER_ELEMENT * getNumberBytes());
    VulkanTimedCommands::cmdBarrier(cmd);
    cmdBind(cmd, HIERARCHY);
    cmdRun(cmd, HIERARCHY, firstNewElement, count, pushesRadiance ? PUSH_RADIANCE : LINK_CHILDREN, count);
    commands.submit(cmd, true);
    copySeconds += commands.wait();
}

void
VulkanLightTransport::reserveLinks(int rows)
{
    reserve(LINK_ELEMENTS, rows, 2 * sizeof(int32_t), numberOfRows);
    reserve(LINK_NUMBERS, rows, static_cast<size_t>(linkStride) * getNumberBytes(), numberOfRows);
    numberOfRows = java::Math::max(numberOfRows, rows);
}

int
VulkanLightTransport::getLinksPerGroup() const
{
    return static_cast<int>(BYTES_PER_LINK_GROUP / static_cast<long int>(linkStride * getNumberBytes()));
}

void
VulkanLightTransport::placeLinks(int numberOfLinks)
{
    numberOfNewLinks = numberOfLinks;
    reserve(NEW_LINK_INTEGERS, numberOfLinks, INTEGERS_PER_NEW_LINK * sizeof(int32_t), 0);
    reserve(NEW_LINK_NUMBERS, numberOfLinks, static_cast<size_t>(linkStride) * getNumberBytes(), 0);
}

void
VulkanLightTransport::setLink(int index, int row, const GalerkinLinkTable &links)
{
    int32_t *integers = getIntegers(NEW_LINK_INTEGERS) + static_cast<long int>(INTEGERS_PER_NEW_LINK) * index;
    integers[0] = row;
    integers[1] = links.getReceiver(row);
    integers[2] = links.getSource(row);
    const long int first = static_cast<long int>(linkStride) * index;
    const int used = links.getReceiverBasisSize(row) * links.getSourceBasisSize(row);
    const double *coefficientsRef = links.getCoefficients(row);
    writeNumber(NEW_LINK_NUMBERS, first, links.getDeltaK(row));
    for (int i = 0; i < linkStride - 1; i++) {
        writeNumber(NEW_LINK_NUMBERS, first + 1 + i, i < used ? coefficientsRef[i] : 0.0);
    }
}

void
VulkanLightTransport::commitLinks()
{
    commands.start();
    const VkCommandBuffer cmd = commands.begin();
    cmdBind(cmd, LINK_COPY);
    cmdRun(cmd, LINK_COPY, 0, numberOfNewLinks, 0, numberOfNewLinks);
    commands.submit(cmd, true);
    copySeconds += commands.wait();
}

void
VulkanLightTransport::placeLists(int inNumberOfGroups, long int inNumberOfItems, long int inNumberOfReorderedItems)
{
    numberOfGroups = inNumberOfGroups;
    numberOfItems = inNumberOfItems;
    numberOfReorderedItems = inNumberOfReorderedItems;
    const long int items = numberOfItems + numberOfReorderedItems;
    reserve(ITEMS, items, sizeof(int32_t), 0);
    reserve(HOST_ITEMS, items, sizeof(int32_t), 0);
    reserve(GROUPS, numberOfGroups, INTEGERS_PER_GROUP * sizeof(int32_t), 0);
    reserve(HOST_GROUPS, numberOfGroups, INTEGERS_PER_GROUP * sizeof(int32_t), 0);
    reserve(DECISIONS, (numberOfItems + 7) / 8, sizeof(uint32_t), 0);
}

void
VulkanLightTransport::setGroup(int group, int element, long int firstItem, int itemsOfGroup, long int reorderedItem,
    int reorderedItemsOfGroup)
{
    int32_t *integers = getIntegers(HOST_GROUPS) + static_cast<long int>(INTEGERS_PER_GROUP) * group;
    integers[0] = element;
    integers[1] = static_cast<int32_t>(firstItem);
    integers[2] = itemsOfGroup;
    integers[3] = static_cast<int32_t>(reorderedItem);
    integers[4] = reorderedItemsOfGroup;
}

void
VulkanLightTransport::setItem(long int item, int linkRow)
{
    getIntegers(HOST_ITEMS)[item] = linkRow;
}

void
VulkanLightTransport::commitLists()
{
    // The groups of each submission, with about the same items
    const int32_t *integers = getIntegers(HOST_GROUPS);
    const long int itemsPerSubmission = VulkanTimedCommands::getRowsPerSubmission(numberOfItems, ITEMS_PER_SUBMISSION);
    groupsOfSubmissions.clear();
    long int items = 0;
    for (int g = 0; g < numberOfGroups; g++) {
        items += integers[INTEGERS_PER_GROUP * static_cast<long int>(g) + 2];
        if (items >= itemsPerSubmission || g == numberOfGroups - 1) {
            groupsOfSubmissions.add(g + 1);
            items = 0;
        }
    }
    commands.start();
    const VkCommandBuffer cmd = commands.begin();
    cmdCopyTable(cmd, HOST_ITEMS, ITEMS, 0, numberOfItems + numberOfReorderedItems, sizeof(int32_t));
    cmdCopyTable(cmd, HOST_GROUPS, GROUPS, 0, numberOfGroups, INTEGERS_PER_GROUP * sizeof(int32_t));
    commands.submit(cmd, true);
    copySeconds += commands.wait();
}

void
VulkanLightTransport::evaluateLinks()
{
    // Whole words of decisions in each submission
    const long int itemsPerSubmission =
        (VulkanTimedCommands::getRowsPerSubmission(numberOfItems, ITEMS_PER_SUBMISSION) + 7) / 8 * 8;
    commands.start();
    for (long int first = 0; first < numberOfItems; first += itemsPerSubmission) {
        const long int count = java::Math::min(itemsPerSubmission, numberOfItems - first);
        const VkCommandBuffer cmd = commands.begin();
        cmdBind(cmd, ORACLE);
        cmdRun(cmd, ORACLE, first, count, 0, (count + 7) / 8);
        commands.submit(cmd, first + count >= numberOfItems);
    }
    oracleSeconds += commands.wait();
}

InteractionEvaluationCode
VulkanLightTransport::getDecision(long int item) const
{
    const uint32_t word = static_cast<const uint32_t *>(tables[DECISIONS].getMemory())[item >> 3];
    return static_cast<InteractionEvaluationCode>(word >> (4 * (item & 7)) & 15u);
}

void
VulkanLightTransport::transport(bool usesReorderedItems)
{
    const int stride = evaluatorRef->getElements().getRadianceStride();
    reserve(RECEIVED, numberOfElements, static_cast<size_t>(stride) * getNumberBytes(), 0);
    commands.start();
    VkCommandBuffer cmd = commands.begin();
    vkCmdFillBuffer(cmd, tables[RECEIVED].getBuffer(), 0, VK_WHOLE_SIZE, 0);
    VulkanTimedCommands::cmdBarrier(cmd);
    int first = 0;
    for (long int i = 0; i < groupsOfSubmissions.size(); i++) {
        const int count = groupsOfSubmissions.get(i) - first;
        cmdBind(cmd, GATHER);
        cmdRun(cmd, GATHER, first, count, usesReorderedItems ? 1 : 0, count);
        first += count;
        if (i + 1 < groupsOfSubmissions.size()) {
            commands.submit(cmd, false);
            cmd = commands.begin();
        }
    }
    VulkanTimedCommands::cmdBarrier(cmd);
    cmdBind(cmd, HIERARCHY);
    const int levels = static_cast<int>(levelEnds.size());
    for (int i = 0; i < 2 * levels; i++) {
        // Down and then up
        const int level = i < levels ? i : 2 * levels - 1 - i;
        const int firstOfLevel = level == 0 ? 0 : levelEnds.get(level - 1);
        const int count = levelEnds.get(level) - firstOfLevel;
        cmdRun(cmd, HIERARCHY, firstOfLevel, count, i < levels ? PUSH_RECEIVED : PULL_RADIANCE, count);
        VulkanTimedCommands::cmdBarrier(cmd);
    }
    commands.submit(cmd, true);
    transportSeconds += commands.wait();
}

void
VulkanLightTransport::readRadiance()
{
    const VkDeviceSize bytes = static_cast<VkDeviceSize>(numberOfElements) * getRadianceStride() * getNumberBytes();
    tables[HOST_RADIANCE].reserve(bytes, 0);
    commands.start();
    const VkCommandBuffer cmd = commands.begin();
    VkBufferCopy region{};
    region.size = bytes;
    vkCmdCopyBuffer(cmd, getRadianceDescriptor().buffer, tables[HOST_RADIANCE].getBuffer(), 1, &region);
    commands.submit(cmd, true);
    copySeconds += commands.wait();
}

void
VulkanLightTransport::copyRadiance(int number, bool isCluster, int count, ColorRgb *radianceRef) const
{
    const long int first = static_cast<long int>(getRadianceStride()) * number + (isCluster ? 3 : 0);
    const void *memory = tables[HOST_RADIANCE].getMemory();
    const bool isDouble = deviceRef->isDoublePrecision();
    for (int i = 0; i < count; i++) {
        radianceRef[i] = ColorRgb(VulkanTableBuffers::readNumber(memory, first + 3 * i, isDouble),
            VulkanTableBuffers::readNumber(memory, first + 3 * i + 1, isDouble),
            VulkanTableBuffers::readNumber(memory, first + 3 * i + 2, isDouble));
    }
}

VkDescriptorBufferInfo
VulkanLightTransport::getRadianceDescriptor() const
{
    return evaluatorRef->getElements().getRadianceDescriptor();
}

int
VulkanLightTransport::getRadianceStride() const
{
    return evaluatorRef->getElements().getRadianceStride();
}

int
VulkanLightTransport::getNumberOfElements() const
{
    return numberOfElements;
}

double
VulkanLightTransport::getOracleSeconds() const
{
    return oracleSeconds;
}

double
VulkanLightTransport::getTransportSeconds() const
{
    return transportSeconds;
}

double
VulkanLightTransport::getCopySeconds() const
{
    return copySeconds;
}

double
VulkanLightTransport::getWaitingSeconds() const
{
    return commands.getWaitingSeconds();
}
