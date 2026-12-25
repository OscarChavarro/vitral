#ifndef __VULKAN_ERROR__
#define __VULKAN_ERROR__

#include <cstdint>
#include <vulkan/vulkan_core.h>

/**
Handler of `VkResult` codes. By default a negative result (an error) ends the
program; an application can install its own handler with `setCheckResultHook`
(for example to report and continue in a test).
*/
class VulkanError {
  public:
    typedef void (*CheckResultCallback)(
        VkResult result, const char *file, int32_t line, const char *message);

    static void checkResult(VkResult result, const char *message = nullptr);
    static void checkResult(VkResult result, const char *file, int32_t line);
    static void setCheckResultHook(CheckResultCallback callback);

  private:
    static CheckResultCallback checkResultCallback;
};

#ifndef VULKAN14_CHECK
#define VULKAN14_CHECK(result) VulkanError::checkResult(result, __FILE__, __LINE__)
#endif

#endif
