#ifndef __VULKAN_PORTABILITY_SUBSET__
#define __VULKAN_PORTABILITY_SUBSET__

class VulkanContext;
class VulkanContextCreateInfo;

/**
Support of `VK_KHR_portability_subset`, the device extension of
non-conformant implementations layered on another API (MoltenVK over Metal).
The specification requires an application to enable it whenever the device
lists it; conformant drivers (NVIDIA, Mesa on Linux) never do, so for them
this class changes nothing.

The extension and its feature struct
(`VkPhysicalDevicePortabilitySubsetFeaturesKHR`) live in `vulkan_beta.h`;
only `VulkanPortabilitySubset.cpp` enables the beta headers, so callers do
not need `VK_ENABLE_BETA_EXTENSIONS`.

Usage: `requestOptional(info)` before `VulkanContext::initDevice` (the
context fills the feature struct with `vkGetPhysicalDeviceFeatures2` and
enables every supported feature), then `printUnsupportedFeatures(context)`.
The object must outlive `initDevice`, since the context keeps a pointer to
its feature struct.
*/
class VulkanPortabilitySubset {
  public:
    /** "VK_KHR_portability_subset" */
    static const char *EXTENSION_NAME;

    VulkanPortabilitySubset();
    ~VulkanPortabilitySubset();
    VulkanPortabilitySubset(const VulkanPortabilitySubset &) = delete;
    VulkanPortabilitySubset &operator=(const VulkanPortabilitySubset &) = delete;

    /** Registers the extension as optional, with its feature struct */
    void requestOptional(VulkanContextCreateInfo &info);
    /** True when the logical device of `context` enabled the extension */
    static bool isEnabled(const VulkanContext &context);
    /**
    When the extension is enabled, prints the portability features the
    device reports as VK_FALSE (diagnosis on MoltenVK); prints nothing
    otherwise.
    */
    void printUnsupportedFeatures(const VulkanContext &context) const;

  private:
    /** VkPhysicalDevicePortabilitySubsetFeaturesKHR, hidden from the header */
    void *features;
};

#endif
