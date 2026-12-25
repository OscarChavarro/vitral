#ifndef __VITRAL_FRAMEBUFFER_SNAPSHOT__
#define __VITRAL_FRAMEBUFFER_SNAPSHOT__

#include <stdint.h>

class Framebuffer;

// Saves exact native pixel values, including palette indexes, for one clipped rectangle.
class FramebufferSnapshot {
public:
    FramebufferSnapshot();
    ~FramebufferSnapshot();
    FramebufferSnapshot(const FramebufferSnapshot &) = delete;
    FramebufferSnapshot &operator=(const FramebufferSnapshot &) = delete;
    bool capture(Framebuffer &surface, int x, int y, int width, int height);
    void restore();
    void discard();

private:
    /// BORROW: surface given to `capture`, null without a capture; must live until `restore` or
    /// `discard`; never deleted here.
    Framebuffer *surfaceRef;
    /// OWN: deleted in `FramebufferSnapshot::discard`.
    uint32_t *pixels;
    int left;
    int top;
    int width;
    int height;
};

#endif
