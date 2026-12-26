#include <cstdio>

#include "java/io/File.h"
#include "java/io/FileInputStream.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/vulkan14/shader/VulkanShaders.h"
#include "vsdk/toolkit/render/vulkan14/shader/VulkanSpirvReader.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"

void
VulkanSpirvReader::addSearchPath(const java::String &directory)
{
    searchPaths.add(directory);
}

void
VulkanSpirvReader::clearSearchPaths()
{
    searchPaths.clear();
}

bool
VulkanSpirvReader::readBinaryFile(
    const java::String &path, java::ArrayList<uint8_t> &outContent)
{
    outContent.clear();
    const java::File file(path);
    if (file.isDirectory() || !file.canRead()) {
        return false;
    }
    java::FileInputStream input(path.c_str());
    const int CHUNK = 64 * 1024;
    unsigned char buffer[CHUNK];
    int count = input.read(buffer, 0, CHUNK);
    if (count < 0) {
        input.close();
        return false;
    }
    while (count > 0) {
        for (int i = 0; i < count; i++) {
            outContent.add(buffer[i]);
        }
        count = input.read(buffer, 0, CHUNK);
    }
    input.close();
    return true;
}

bool
VulkanSpirvReader::readFile(
    const java::String &fileName, java::ArrayList<uint8_t> &outCode) const
{
    if (readBinaryFile(fileName, outCode)) {
        return true;
    }
    for (long int i = 0; i < searchPaths.size(); i++) {
        if (readBinaryFile(searchPaths.get(i) + "/" + fileName, outCode)) {
            return true;
        }
    }
    outCode.clear();
    return false;
}

VkShaderModule
VulkanSpirvReader::createShaderModule(
    VkDevice device, const java::String &fileName) const
{
    java::ArrayList<uint8_t> code;
    if (!readFile(fileName, code)) {
        fprintf(stderr, "SPIR-V file not found: %s\n", fileName.c_str());
        return VK_NULL_HANDLE;
    }
    if (code.size() == 0 || code.size() % 4 != 0) {
        fprintf(stderr, "Not a SPIR-V binary: %s\n", fileName.c_str());
        return VK_NULL_HANDLE;
    }
    return VulkanShaders::createShaderModule(device, ArrayListStorage::data(code),
        static_cast<size_t>(code.size()));
}
