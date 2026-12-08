#ifndef __RNDRR_CNFGRTN_CNTRLLR__
#define __RNDRR_CNFGRTN_CNTRLLR__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/gui/Controller.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
class RendererConfiguration;

/**
Changes a `RendererConfiguration` from the function keys: F1 to F6 toggle
the points, wires, surfaces, bounding volume, normals and triangle normals,
F7 goes to the next shading type, and F8 to F10 toggle the texture, the
bump map and the shadows. T (or t) also toggles the texture.
*/
class RendererConfigurationController : public Controller {
private:
    RendererConfiguration* qualitySelection;

public:
    static const Class CLASS;
    virtual const Class *getClass() const;

    RendererConfigurationController();
    explicit RendererConfigurationController(RendererConfiguration* qualitySelection);
    virtual ~RendererConfigurationController() {}

    void setRendererConfiguration(RendererConfiguration* q);

    BOOLEAN processKeyPressedEvent(const KeyEvent& keyEvent);
    BOOLEAN processKeyReleasedEvent(const KeyEvent& keyEvent);
};


#endif
