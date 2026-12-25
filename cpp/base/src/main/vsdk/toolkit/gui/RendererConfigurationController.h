#ifndef __RENDERER_CONFIGURATION_CONTROLLER__
#define __RENDERER_CONFIGURATION_CONTROLLER__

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
    /// BORROW: configuration of the caller, may be null; must outlive this controller; never
    /// deleted here.
    RendererConfiguration* qualitySelectionRef;

public:
    RendererConfigurationController();
    /// BORROW: `qualitySelectionRef`: kept in attribute `qualitySelectionRef` (see its owner);
    /// never deleted here.
    explicit RendererConfigurationController(RendererConfiguration* qualitySelectionRef);
    virtual ~RendererConfigurationController() {}

    /// BORROW: `qRef`: kept in attribute `qualitySelectionRef` (see its owner); never deleted here.
    void setRendererConfiguration(RendererConfiguration* qRef);

    bool processKeyPressedEvent(const KeyEvent& keyEvent);
    bool processKeyReleasedEvent(const KeyEvent& keyEvent);
};


#endif
