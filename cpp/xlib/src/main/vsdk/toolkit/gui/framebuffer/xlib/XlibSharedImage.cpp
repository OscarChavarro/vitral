#include <stdlib.h>
#include <string.h>
#include "vsdk/toolkit/gui/framebuffer/xlib/XlibSharedImage.h"

#ifdef VITRAL_XLIB_WITH_MIT_SHM
#include <sys/ipc.h>
#include <sys/shm.h>
#include <X11/extensions/XShm.h>
#endif

#ifdef VITRAL_XLIB_WITH_MIT_SHM
struct XlibSharedImage::Segment {
    XShmSegmentInfo info;
};

namespace {
// XShmAttach() fails asynchronously, with an X error, when the server cannot attach the segment: the errors of the
// MIT-SHM requests are counted while a segment is attached instead of ending the program.
int attachErrors = 0;
int sharedMemoryOpcode = 0;
XErrorHandler previousHandler = nullptr;

int
countAttachError(Display *display, XErrorEvent *event) {
    if (event->request_code == sharedMemoryOpcode) {
        attachErrors++;
        return 0;
    }
    return previousHandler ? previousHandler(display, event) : 0;
}
}
#endif

XlibSharedImage::XlibSharedImage() : display(nullptr), image(nullptr), segment(nullptr), putPending(false) {}

XlibSharedImage::~XlibSharedImage() {
    destroy();
}

bool
XlibSharedImage::isExtensionUsable(Display *display) {
    XlibSharedImage probe;
    return probe.create(display, DefaultVisual(display, DefaultScreen(display)),
                        DefaultDepth(display, DefaultScreen(display)), 1, 1, true) &&
           probe.isShared();
}

bool
XlibSharedImage::create(Display *targetDisplay, Visual *visual, int depth, int width, int height, bool shared) {
    destroy();
    if (!targetDisplay || width <= 0 || height <= 0) {
        return false;
    }
    display = targetDisplay;
    if (shared && createShared(visual, depth, width, height)) {
        return true;
    }
    image = XCreateImage(display, visual, (unsigned)depth, ZPixmap, 0, nullptr, (unsigned)width, (unsigned)height, 32,
                         0);
    if (!image) {
        return false;
    }
    image->data = (char *)malloc((size_t)image->bytes_per_line * (size_t)height);
    if (!image->data) {
        XDestroyImage(image);
        image = nullptr;
        return false;
    }
    return true;
}

#ifdef VITRAL_XLIB_WITH_MIT_SHM
bool
XlibSharedImage::createShared(Visual *visual, int depth, int width, int height) {
    int firstEvent;
    int firstError;
    if (!XShmQueryExtension(display) ||
        !XQueryExtension(display, "MIT-SHM", &sharedMemoryOpcode, &firstEvent, &firstError)) {
        return false;
    }
    Segment *created = new Segment;
    memset(&created->info, 0, sizeof(created->info));
    XImage *sharedImage = XShmCreateImage(display, visual, (unsigned)depth, ZPixmap, nullptr, &created->info,
                                          (unsigned)width, (unsigned)height);
    if (!sharedImage) {
        delete created;
        return false;
    }
    created->info.shmid = shmget(IPC_PRIVATE, (size_t)sharedImage->bytes_per_line * (size_t)height, IPC_CREAT | 0600);
    if (created->info.shmid < 0) {
        XDestroyImage(sharedImage);
        delete created;
        return false;
    }
    created->info.shmaddr = (char *)shmat(created->info.shmid, nullptr, 0);
    if (created->info.shmaddr == (char *)-1) {
        shmctl(created->info.shmid, IPC_RMID, nullptr);
        XDestroyImage(sharedImage);
        delete created;
        return false;
    }
    sharedImage->data = created->info.shmaddr;
    created->info.readOnly = False;

    XSync(display, False);
    attachErrors = 0;
    previousHandler = XSetErrorHandler(countAttachError);
    Status attached = XShmAttach(display, &created->info);
    XSync(display, False);
    XSetErrorHandler(previousHandler);
    previousHandler = nullptr;
    // Once both sides are attached, the segment is freed when the last one detaches, even if the program dies.
    shmctl(created->info.shmid, IPC_RMID, nullptr);
    if (!attached || attachErrors > 0) {
        // XShmCreateImage() images own neither their data nor the segment: XDestroyImage() only frees the structure.
        XDestroyImage(sharedImage);
        shmdt(created->info.shmaddr);
        delete created;
        return false;
    }
    image = sharedImage;
    segment = created;
    return true;
}
#else
bool
XlibSharedImage::createShared(Visual *, int, int, int) {
    return false;
}
#endif

void
XlibSharedImage::destroy() {
    if (!image) {
        return;
    }
#ifdef VITRAL_XLIB_WITH_MIT_SHM
    if (segment) {
        XShmDetach(display, &segment->info);
        XSync(display, False);
        XDestroyImage(image);
        shmdt(segment->info.shmaddr);
        delete segment;
        segment = nullptr;
        image = nullptr;
        putPending = false;
        return;
    }
#endif
    XDestroyImage(image);
    image = nullptr;
    putPending = false;
}

void
XlibSharedImage::waitForServer() {
    if (putPending) {
        XSync(display, False);
        putPending = false;
    }
}

void
XlibSharedImage::put(Drawable drawable, GC graphicsContext, int sourceX, int sourceY, int targetX, int targetY,
                     int width, int height) {
    if (!image || width <= 0 || height <= 0) {
        return;
    }
#ifdef VITRAL_XLIB_WITH_MIT_SHM
    if (segment) {
        XShmPutImage(display, drawable, graphicsContext, image, sourceX, sourceY, targetX, targetY, (unsigned)width,
                     (unsigned)height, False);
        putPending = true;
        return;
    }
#endif
    XPutImage(display, drawable, graphicsContext, image, sourceX, sourceY, targetX, targetY, (unsigned)width,
              (unsigned)height);
}

bool
XlibSharedImage::fetch(Drawable drawable, int x, int y) {
    if (!image) {
        return false;
    }
#ifdef VITRAL_XLIB_WITH_MIT_SHM
    if (segment) {
        // A round trip: the server has also finished the puts sent before.
        putPending = false;
        return XShmGetImage(display, drawable, image, x, y, AllPlanes) != False;
    }
#endif
    return XGetSubImage(display, drawable, x, y, (unsigned)image->width, (unsigned)image->height, AllPlanes, ZPixmap,
                        image, 0, 0) != nullptr;
}
