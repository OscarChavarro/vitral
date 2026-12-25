#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/RendererConfigurationController.h"

RendererConfigurationController::RendererConfigurationController()
    : qualitySelectionRef(NULL)
{
}

RendererConfigurationController::RendererConfigurationController(RendererConfiguration* qualitySelectionRef)
    : qualitySelectionRef(qualitySelectionRef)
{
}

void RendererConfigurationController::setRendererConfiguration(RendererConfiguration* qRef)
{
    qualitySelectionRef = qRef;
}

/**
@return the shading type after the given one: no light, flat, Gouraud,
Phong, Cook-Torrance, and no light again (also after an unknown type)
*/
static int nextShadingType(int shadingType)
{
    switch ( shadingType ) {
      case RendererConfiguration::SHADING_TYPE_NOLIGHT:
        return RendererConfiguration::SHADING_TYPE_FLAT;
      case RendererConfiguration::SHADING_TYPE_FLAT:
        return RendererConfiguration::SHADING_TYPE_GOURAUD;
      case RendererConfiguration::SHADING_TYPE_GOURAUD:
        return RendererConfiguration::SHADING_TYPE_PHONG;
      case RendererConfiguration::SHADING_TYPE_PHONG:
        return RendererConfiguration::SHADING_TYPE_COOK_TERRANCE;
      default:
        return RendererConfiguration::SHADING_TYPE_NOLIGHT;
    }
}

/**
@return true if the key changed the configuration; false for the other
keys, or without a configuration
*/
BOOLEAN RendererConfigurationController::processKeyPressedEvent(const KeyEvent& keyEvent)
{
    if ( qualitySelectionRef == NULL ) {
        return FALSE;
    }

    switch ( keyEvent.getKeycode() ) {
      case KeyEvent::KEY_F1:
        qualitySelectionRef->changePoints();
        return TRUE;
      case KeyEvent::KEY_F2:
        qualitySelectionRef->changeWires();
        return TRUE;
      case KeyEvent::KEY_F3:
        qualitySelectionRef->changeSurfaces();
        return TRUE;
      case KeyEvent::KEY_F4:
        qualitySelectionRef->changeBoundingVolume();
        return TRUE;
      case KeyEvent::KEY_F5:
        qualitySelectionRef->changeNormals();
        return TRUE;
      case KeyEvent::KEY_F6:
        qualitySelectionRef->changeTrianglesNormals();
        return TRUE;
      case KeyEvent::KEY_F7:
        qualitySelectionRef->setShadingType(
            nextShadingType(qualitySelectionRef->getShadingType()));
        return TRUE;
      case KeyEvent::KEY_F8:
      case KeyEvent::KEY_t:
      case KeyEvent::KEY_T:
        qualitySelectionRef->changeTexture();
        return TRUE;
      case KeyEvent::KEY_F9:
        qualitySelectionRef->changeBumpMap();
        return TRUE;
      case KeyEvent::KEY_F10:
        qualitySelectionRef->changeWithShadows();
        return TRUE;
      default:
        return FALSE;
    }
}

/**
@return false: releasing a key changes nothing
*/
BOOLEAN RendererConfigurationController::processKeyReleasedEvent(const KeyEvent&)
{
    return FALSE;
}

const Class RendererConfigurationController::CLASS = { "RendererConfigurationController", &Controller::CLASS };

const Class *
RendererConfigurationController::getClass() const
{
    return &CLASS;
}
