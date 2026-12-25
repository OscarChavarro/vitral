#include <cstdio>
#include <cstdlib>

#include <vulkan/vk_enum_string_helper.h>

#include "vsdk/toolkit/render/vulkan14/debug/VulkanError.h"

VulkanError::CheckResultCallback VulkanError::checkResultCallback = nullptr;

void
VulkanError::setCheckResultHook(CheckResultCallback callback)
{
    checkResultCallback = callback;
}

void
VulkanError::checkResult(VkResult result, const char *message)
{
    if (checkResultCallback != nullptr) {
        checkResultCallback(result, nullptr, -1, message);
        return;
    }

    if (result < 0) {
        fprintf(stderr, "Critical Vulkan error %s%s%s\n", string_VkResult(result),
            message != nullptr ? ": " : "", message != nullptr ? message : "");
        exit(1);
    }
}

void
VulkanError::checkResult(VkResult result, const char *file, int32_t line)
{
    if (checkResultCallback != nullptr) {
        checkResultCallback(result, file, line, nullptr);
        return;
    }

    if (result < 0) {
        fprintf(stderr, "Critical Vulkan error %s (%s:%d)\n",
            string_VkResult(result), file, line);
        exit(1);
    }
}
