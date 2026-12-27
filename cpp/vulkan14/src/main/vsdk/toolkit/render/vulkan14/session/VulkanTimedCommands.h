#ifndef __VULKAN_TIMED_COMMANDS__
#define __VULKAN_TIMED_COMMANDS__

#include <cstdint>

#include <vulkan/vulkan_core.h>

#include "vsdk/toolkit/render/vulkan14/command/VulkanCommandPool.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanSession.h"

/**
A piece of work for the queue of a session, cut into several submissions
because the device also draws the desktop. All of them are given to the queue
at once, so it does not wait for the host between them, and the host waits
once. It measures the time of the device.
*/
class VulkanTimedCommands final {
  public:
    static const int MAXIMUM_SUBMISSIONS = 64;

  private:
    /// BORROW: session of the program; outlives this object; never deleted here.
    VulkanSession *sessionRef;
    VulkanCommandPool commandPool;
    VkFence fence;
    VkQueryPool timestamps;
    double secondsPerTick; // Of the timestamps, 0 without them
    uint64_t timestampMask;
    int numberOfSubmissions;
    double waitingSeconds;

  public:
    VulkanTimedCommands();
    ~VulkanTimedCommands();
    VulkanTimedCommands(const VulkanTimedCommands &) = delete;
    VulkanTimedCommands &operator=(const VulkanTimedCommands &) = delete;

    /// BORROW: `inSessionRef`: kept in attribute `sessionRef` (see its owner); never deleted here.
    void init(VulkanSession *inSessionRef);
    /** Before the session is closed, when the device does not use the commands */
    void destroy();

    /**
    A size for the submissions of a work of `size` rows that wishes `wished` ones
    in each: they are not too many
    */
    static long int getRowsPerSubmission(long int size, long int wished);

    /** Starts a new work: the last one was waited for */
    void start();
    /// ARENA (return): command buffer of the pool of this object.
    VkCommandBuffer begin();
    /**
    Submits the commands of `begin`. What they write is ready for the shaders and
    the copies of the next ones and, after `wait`, for the host
    */
    void submit(VkCommandBuffer cmd, bool isLast);
    /** @return the seconds of the device, or 0 when it has no clock or there was no work */
    double wait();

    bool hasClock() const;
    /** Time that the host waited, in all the works */
    double getWaitingSeconds() const;
    /** Between two commands: what the shaders and the copies wrote, for other ones */
    static void cmdBarrier(VkCommandBuffer cmd);
};

#endif
