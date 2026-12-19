#include <cstddef>
#include <cstdlib>
#include <sys/ipc.h>
#include <sys/shm.h>

#include "vsdk/toolkit/gui/window/xlib/XcbWindowImage.h"

XcbWindowImage::XcbWindowImage(xcb_connection_t *inConnection, bool canShare, int inWidth, int inHeight, int inPitch)
    : connection(inConnection), width(inWidth), height(inHeight), pitch(inPitch), pixels(NULL), shared(false),
      segment(0), copied(), copying(false) {
    const size_t size = static_cast<size_t>(height) * pitch;
    if (canShare) {
        const int id = shmget(IPC_PRIVATE, size, IPC_CREAT | 0777);
        if (id >= 0) {
            void *address = shmat(id, NULL, 0);
            if (address != reinterpret_cast<void *>(-1)) {
                segment = xcb_generate_id(connection);
                xcb_generic_error_t *error =
                    xcb_request_check(connection, xcb_shm_attach_checked(connection, segment, id, 0));
                if (error == NULL) {
                    pixels = static_cast<unsigned char *>(address);
                    shared = true;
                } else {
                    free(error);
                    shmdt(address);
                }
            }
            shmctl(id, IPC_RMID, NULL);
        }
    }
    if (!shared) {
        pixels = new unsigned char[size];
    }
}

/**
X11_DestroyWindowFramebuffer, after the server is done with the last copy.
*/
XcbWindowImage::~XcbWindowImage() {
    waitCopied();
    if (shared) {
        xcb_shm_detach(connection, segment);
        free(xcb_get_input_focus_reply(connection, xcb_get_input_focus(connection), NULL));
        shmdt(pixels);
    } else {
        delete[] pixels;
    }
}

/**
X11_UpdateWindowFramebuffer for the whole window, without the wait for the server (XSync) of SDL: the request that
follows the copy is sent, and waitCopied waits for its answer.  Without shared memory, the image is sent in bands that
fit in one request.
*/
void
XcbWindowImage::send(xcb_window_t window, xcb_gcontext_t context, unsigned char depth) {
    if (shared) {
        xcb_shm_put_image(connection, window, context, width, height, 0, 0, width, height, 0, 0, depth,
                          XCB_IMAGE_FORMAT_Z_PIXMAP, 0, segment, 0);
    } else {
        const unsigned int maxBytes = xcb_get_maximum_request_length(connection) * 4U;
        int rows = static_cast<int>((maxBytes - 32U) / static_cast<unsigned int>(pitch));
        if (rows < 1) {
            rows = 1;
        }
        for (int y = 0; y < height; y += rows) {
            const int count = height - y < rows ? height - y : rows;
            xcb_put_image(connection, XCB_IMAGE_FORMAT_Z_PIXMAP, window, context, width, count, 0, y, 0, depth,
                          count * pitch, pixels + y * pitch);
        }
    }
    copied = xcb_get_input_focus(connection);
    copying = true;
    xcb_flush(connection);
}

/**
Waits until the server is done with the last copy of the image, if it is not yet.
*/
void
XcbWindowImage::waitCopied() {
    if (copying) {
        free(xcb_get_input_focus_reply(connection, copied, NULL));
        copying = false;
    }
}
