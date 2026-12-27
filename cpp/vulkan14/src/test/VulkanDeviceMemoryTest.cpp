#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanPlanarFaceAccelerationStructure.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanTableBuffers.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanSession.h"

static const VkDeviceSize MEGABYTE = 1024 * 1024;

TEST(VulkanDeviceMemoryUsageTest, given_someAllocations_when_theyAreFreed_then_thePeaksStay)
{
    VulkanDeviceMemoryUsage usage;
    usage.addCommitted(8 * MEGABYTE);
    usage.addRequested(3 * MEGABYTE);
    usage.addRequested(2 * MEGABYTE);
    usage.removeRequested(5 * MEGABYTE);
    usage.removeCommitted(8 * MEGABYTE);

    EXPECT_EQ(0u, usage.getRequestedBytes());
    EXPECT_EQ(5 * MEGABYTE, usage.getPeakRequestedBytes());
    EXPECT_EQ(0u, usage.getCommittedBytes());
    EXPECT_EQ(8 * MEGABYTE, usage.getPeakCommittedBytes());
    EXPECT_STREQ("5.0 MB", VulkanDeviceMemoryUsage::toMegabytes(usage.getPeakRequestedBytes()).c_str());
}

TEST(VulkanDeviceMemoryTest, given_someTables_when_theyAreUploaded_then_theyTakeTheBytesThatWereAnnounced)
{
    VulkanSession session;
    if (!session.init(false)) {
        GTEST_SKIP() << session.getProblem().c_str();
    }
    java::ArrayList<double> numbers;
    java::ArrayList<int32_t> integers;
    const java::ArrayList<uint32_t> noWords;
    for (int i = 0; i < 100001; i++) {
        numbers.add(i);
        integers.add(i);
    }
    VulkanTableBuffers buffers;
    buffers.init(session.getAllocator());
    for (int isDouble = 0; isDouble < 2; isDouble++) {
        const VkDeviceSize required =
            VulkanTableBuffers::getRequiredBytes(numbers, integers, noWords, isDouble != 0);
        const VkDeviceSize before = session.getMemoryUsage().getRequestedBytes();
        VkCommandBuffer cmd = session.getCommandPool().createCommandBuffer();
        buffers.upload(cmd, numbers, integers, noWords, isDouble != 0);
        session.submitAndWait(cmd);
        EXPECT_EQ(required, session.getMemoryUsage().getRequestedBytes() - before);
        EXPECT_GE(session.getMemoryUsage().getCommittedBytes(), session.getMemoryUsage().getRequestedBytes());
        buffers.destroy();
        EXPECT_EQ(before, session.getMemoryUsage().getRequestedBytes());
    }
    EXPECT_EQ(0u, session.getMemoryUsage().getDowngradedBytes());
}

TEST(VulkanDeviceMemoryTest, given_aLimit_when_moreIsAsked_then_theProblemHasBothSizes)
{
    VulkanSession session;
    session.setMemoryLimit(10 * MEGABYTE);
    if (!session.init(false)) {
        GTEST_SKIP() << session.getProblem().c_str();
    }
    EXPECT_EQ(10 * MEGABYTE, session.getMemoryCapacity());
    EXPECT_TRUE(session.hasMemoryFor(10 * MEGABYTE));
    EXPECT_FALSE(session.hasMemoryFor(11 * MEGABYTE));
    EXPECT_STREQ("it needs 11.0 MB of device memory and there are 10.0 MB available below the limit of 10.0 MB",
        session.getProblem().c_str());
}

TEST(VulkanDeviceMemoryTest, given_noLimit_when_moreThanTheDeviceHasIsAsked_then_itIsRefused)
{
    VulkanSession session;
    if (!session.init(false)) {
        GTEST_SKIP() << session.getProblem().c_str();
    }
    EXPECT_GT(session.getMemoryCapacity(), 0u);
    EXPECT_FALSE(session.hasMemoryFor(session.getMemoryCapacity() + 1024 * 1024 * MEGABYTE));
}

TEST(VulkanDeviceMemoryTest, given_someFaces_when_theirStructureIsBuilt_then_itTakesNoMoreThanAnnounced)
{
    VulkanSession session;
    if (!session.init(true) || !session.isRayQueryEnabled()) {
        GTEST_SKIP() << "no device with ray queries";
    }
    java::ArrayList<double> bounds;
    const int faces = 20000;
    for (int i = 0; i < faces; i++) {
        for (int k = 0; k < 6; k++) {
            bounds.add(i % 100 + (k < 3 ? 0.0 : 0.9) + (k % 3 == 1 ? i / 100 : 0));
        }
    }
    const VkDeviceSize required = VulkanPlanarFaceAccelerationStructure::getRequiredBytes(session, faces);
    VulkanPlanarFaceAccelerationStructure structure;
    structure.build(session, bounds);
    const VkDeviceSize peak = session.getMemoryUsage().getPeakRequestedBytes();
    structure.destroy(session);
    // Each buffer is rounded up to units of the allocator
    EXPECT_LE(peak, required + MEGABYTE);
    EXPECT_GT(peak, required / 4);
}

TEST(VulkanSessionTest, given_aNameOfNoDevice_when_itIsOpened_then_theProblemListsTheDevices)
{
    VulkanSession session;
    if (!session.init(false)) {
        GTEST_SKIP() << session.getProblem().c_str();
    }
    const java::String name = session.getDeviceName();
    session.setDeviceSelector("no such device");
    EXPECT_FALSE(session.init(false));
    EXPECT_TRUE(session.getProblem().contains("'no such device'"));
    EXPECT_TRUE(session.getProblem().contains(name));
    session.setDeviceSelector(name.toLowerCase());
    ASSERT_TRUE(session.init(false));
    EXPECT_STREQ(name.c_str(), session.getDeviceName().c_str());
}
