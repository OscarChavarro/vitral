#ifndef __VIEWPORT_WINDOW__
#define __VIEWPORT_WINDOW__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/gui/PresentationElement.h"

/**
A `ViewportWindow` represents an specific 2D area, to be used as the viewport
inside a canvas or any GUI element / frame / dialog. Any specific GUI
technology used by a VitralSDK program may contain one or more
`ViewportWindow`s, arranged geometrically in 2D, usually forming a partition
(or at least a set of non overlapping 2D rectangles).

The ViewportWindow covers an area defined in terms of fractions of the
containing canvas: a window covering all of it starts at (0, 0) with size
(1, 1). When the canvas resizes, the windows keep their fractions.

A ViewportWindow has a border in pixels (which can be zero), left out of the
projection area and drawn to mark the limits between windows. An active
window is visible and should be rendered; a selected one is usually drawn
with a highlighted border and receives the interaction events.
*/
class ViewportWindow : public PresentationElement {
protected:
    // Occupancy specification with respect to containing canvas
    double viewportStartXPercent;
    double viewportStartYPercent;
    double viewportSizeXPercent;
    double viewportSizeYPercent;

    int border; // In pixels

    BOOLEAN selected;
    BOOLEAN active;

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    ViewportWindow();
    virtual ~ViewportWindow() {}

    int getBorder() const;
    void setBorder(int b);
    double getViewportStartXPercent() const;
    double getViewportStartYPercent() const;
    double getViewportSizeXPercent() const;
    double getViewportSizeYPercent() const;
    void setViewportStartXPercent(double viewportStartXPercent);
    void setViewportStartYPercent(double viewportStartYPercent);
    void setViewportSizeXPercent(double viewportSizeXPercent);
    void setViewportSizeYPercent(double viewportSizeYPercent);
    void setSelected(BOOLEAN val);
    BOOLEAN getSelected() const;
    BOOLEAN isActive() const;
    void setActive(BOOLEAN val);

    /**
    Given a point (x, y) on viewport's percent space, this method determines
    if the point is inside the viewport window.
    */
    BOOLEAN inside(double x, double y) const;
};

#endif
