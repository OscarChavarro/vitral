#include <cstddef>
#include <cstdlib>
#include <xcb/shm.h>

#include "vsdk/toolkit/gui/window/xlib/XcbWindowImage.h"
#include "vsdk/toolkit/gui/window/xlib/XcbWindowSurface.h"

XcbWindowSurface::XcbWindowSurface(unsigned long inWindow)
    : connection(NULL), window(static_cast<xcb_window_t>(inWindow)), context(0), depth(0), scanlinePad(0),
      canShare(false), format(), drawn(NULL), shown(NULL) {
    init();
}

XcbWindowSurface::~XcbWindowSurface() {
    if (connection != NULL) {
        freeImages();
        if (context != 0) {
            xcb_free_gc(connection, context);
        }
        xcb_disconnect(connection);
    }
}

/**
The connection, the format of the pixels of the window (its depth and its visual) and the graphics context, as
X11_CreateWindowFramebuffer.
*/
void
XcbWindowSurface::init() {
    connection = xcb_connect(NULL, NULL);
    if (xcb_connection_has_error(connection) != 0) {
        xcb_disconnect(connection);
        connection = NULL;
        return;
    }

    xcb_get_geometry_reply_t *geometry = xcb_get_geometry_reply(connection, xcb_get_geometry(connection, window), NULL);
    xcb_get_window_attributes_reply_t *attributes =
        xcb_get_window_attributes_reply(connection, xcb_get_window_attributes(connection, window), NULL);
    if (geometry == NULL || attributes == NULL) {
        free(geometry);
        free(attributes);
        return;
    }
    depth = geometry->depth;
    const xcb_visualid_t visualId = attributes->visual;
    free(geometry);
    free(attributes);

    const xcb_setup_t *setup = xcb_get_setup(connection);
    const xcb_visualtype_t *visual = NULL;
    for (xcb_screen_iterator_t screens = xcb_setup_roots_iterator(setup); screens.rem != 0 && visual == NULL;
         xcb_screen_next(&screens)) {
        for (xcb_depth_iterator_t depths = xcb_screen_allowed_depths_iterator(screens.data);
             depths.rem != 0 && visual == NULL; xcb_depth_next(&depths)) {
            for (xcb_visualtype_iterator_t visuals = xcb_depth_visuals_iterator(depths.data); visuals.rem != 0;
                 xcb_visualtype_next(&visuals)) {
                if (visuals.data->visual_id == visualId) {
                    visual = visuals.data;
                    break;
                }
            }
        }
    }
    if (visual == NULL ||
        (visual->_class != XCB_VISUAL_CLASS_TRUE_COLOR && visual->_class != XCB_VISUAL_CLASS_DIRECT_COLOR)) {
        return;
    }

    int bytesPerPixel = 0;
    for (xcb_format_iterator_t formats = xcb_setup_pixmap_formats_iterator(setup); formats.rem != 0;
         xcb_format_next(&formats)) {
        if (formats.data->depth == depth) {
            bytesPerPixel = formats.data->bits_per_pixel / 8;
            scanlinePad = formats.data->scanline_pad;
        }
    }
    if ((bytesPerPixel != 2 && bytesPerPixel != 4) || scanlinePad == 0) {
        return;
    }

    // The pixels are written in the byte order of the server
    const unsigned int one = 1;
    const bool hostLsbFirst = *reinterpret_cast<const unsigned char *>(&one) == 1;
    const bool swapBytes = hostLsbFirst != (setup->image_byte_order == XCB_IMAGE_ORDER_LSB_FIRST);

    context = xcb_generate_id(connection);
    const unsigned int values[] = {0};
    xcb_create_gc(connection, context, window, XCB_GC_GRAPHICS_EXPOSURES, values);

    const xcb_query_extension_reply_t *extension = xcb_get_extension_data(connection, &xcb_shm_id);
    canShare = extension != NULL && extension->present != 0;
    format = PixelFormat(bytesPerPixel, swapBytes, visual->red_mask, visual->green_mask, visual->blue_mask);
}

/**
X11_DestroyWindowFramebuffer for the two images, after the server is done with them.
*/
void
XcbWindowSurface::freeImages() {
    delete drawn;
    delete shown;
    drawn = NULL;
    shown = NULL;
}

/**
The image where the next frame is drawn, once the server is done with its last copy: X11_CreateWindowFramebuffer for
the two images when the window changes its size.
*/
unsigned char *
XcbWindowSurface::beginFrame(int width, int height) {
    if (format.isEmpty() || xcb_connection_has_error(connection) != 0) {
        return NULL;
    }
    if (drawn == NULL || drawn->getWidth() != width || drawn->getHeight() != height) {
        freeImages();
        const int bitsPerPixel = format.getBytesPerPixel() * 8;
        const int pitch = (width * bitsPerPixel + scanlinePad - 1) / scanlinePad * scanlinePad / 8;
        drawn = new XcbWindowImage(connection, canShare, width, height, pitch);
        shown = new XcbWindowImage(connection, canShare, width, height, pitch);
    }
    drawn->waitCopied();
    return drawn->getPixels();
}

int
XcbWindowSurface::getPitch() const {
    return drawn != NULL ? drawn->getPitch() : 0;
}

/**
The frame drawn to the window, without waiting for the server, and the other image for the next frame.  The errors
(a window that is gone) are thrown away.
*/
void
XcbWindowSurface::endFrame() {
    drawn->send(window, context, depth);
    XcbWindowImage *sent = drawn;
    drawn = shown;
    shown = sent;
    for (xcb_generic_event_t *event = xcb_poll_for_event(connection); event != NULL;
         event = xcb_poll_for_event(connection)) {
        free(event);
    }
}
