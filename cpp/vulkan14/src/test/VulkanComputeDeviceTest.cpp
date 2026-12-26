#include <cstdlib>

#include <gtest/gtest.h>

#include "java/io/File.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/render/vulkan14/pipeline/VulkanComputePipeline.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanComputeDevice.h"

/** Points XDG_CACHE_HOME to a directory of the test, and restores it */
class VulkanComputeDeviceTest : public ::testing::Test {
  protected:
    java::String directory;
    java::String previous;
    bool hadPrevious = false;

    void SetUp() override
    {
        const char *value = getenv("XDG_CACHE_HOME");
        hadPrevious = value != nullptr;
        previous = hadPrevious ? value : "";
        char name[] = "/tmp/vulkanComputeDeviceXXXXXX";
        ASSERT_NE(nullptr, mkdtemp(name));
        directory = name;
        setenv("XDG_CACHE_HOME", name, 1);
    }

    void TearDown() override
    {
        if (hadPrevious) {
            setenv("XDG_CACHE_HOME", previous.c_str(), 1);
        }
        else {
            unsetenv("XDG_CACHE_HOME");
        }
        remove(directory);
    }

    static void remove(const java::String &path)
    {
        const java::File file(path);
        if (file.isDirectory()) {
            const java::ArrayList<java::String> names = file.list();
            for (long int i = 0; i < names.size(); i++) {
                remove(path + "/" + names.get(i));
            }
        }
        ::remove(path.c_str());
    }
};

TEST_F(VulkanComputeDeviceTest, given_aStage_when_itsVariantIsAsked_then_theFileIsTheOneOfTheBuild)
{
    ASSERT_STREQ("a.comp.spv", VulkanComputeDevice::getShaderFile("a.comp", false, false).c_str());
    ASSERT_STREQ("a.comp.double.spv", VulkanComputeDevice::getShaderFile("a.comp", true, false).c_str());
    ASSERT_STREQ("a.comp.rtx.spv", VulkanComputeDevice::getShaderFile("a.comp", false, true).c_str());
    ASSERT_STREQ("a.comp.rtx.double.spv", VulkanComputeDevice::getShaderFile("a.comp", true, true).c_str());
}

TEST_F(VulkanComputeDeviceTest, given_aCacheName_when_aPipelineIsCreated_then_itsShaderIsKept)
{
    VulkanComputeDevice device;
    if (!device.open(false, false, "build/etc/spir-v", "program")) {
        GTEST_SKIP() << device.getProblem().c_str();
    }
    java::ArrayList<uint32_t> constants;
    constants.add(0xFFu);
    {
        VulkanComputePipeline pipeline;
        ASSERT_TRUE(device.createPipeline(pipeline, "transportQuery.comp", 7, 15, 16, constants))
            << device.getProblem().c_str();
    }
    const java::ArrayList<java::String> files = java::File(directory + "/program").list();
    ASSERT_EQ(1, files.size());
    ASSERT_TRUE(files.get(0).startsWith("vulkan-transportQuery.comp.spv-ff"));
}

TEST_F(VulkanComputeDeviceTest, given_noCacheName_when_aPipelineIsCreated_then_vitralWritesNothing)
{
    VulkanComputeDevice device;
    if (!device.open(false, false, "build/etc/spir-v", "")) {
        GTEST_SKIP() << device.getProblem().c_str();
    }
    VulkanComputePipeline pipeline;
    ASSERT_TRUE(device.createPipeline(pipeline, "transportQuery.comp", 7, 15, 16, java::ArrayList<uint32_t>()));
    // The driver of NVIDIA has its own directory there
    const java::ArrayList<java::String> files = java::File(directory).list();
    for (long int i = 0; i < files.size(); i++) {
        ASSERT_STREQ("nvidia", files.get(i).c_str());
    }
}

TEST_F(VulkanComputeDeviceTest, given_aMissingShader_when_aPipelineIsCreated_then_theProblemNamesIt)
{
    VulkanComputeDevice device;
    if (!device.open(true, false, "build/etc/spir-v", "")) {
        GTEST_SKIP() << device.getProblem().c_str();
    }
    VulkanComputePipeline pipeline;
    ASSERT_FALSE(device.createPipeline(pipeline, "none.comp", 1, 15, 16, java::ArrayList<uint32_t>()));
    ASSERT_STREQ("the device does not accept none.comp.double.spv", device.getProblem().c_str());
}
