#include <cstdio>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/surface/Md2Mesh.h"
#include "vsdk/toolkit/environment/light/Light.h"
#include "gui/KeyboardInteractionTechniques.h"
#include "model/DebuggerModel.h"

const double KeyboardInteractionTechniques::DELTA_MOVEMENT = 10.0;

KeyboardInteractionTechniques::KeyboardInteractionTechniques(DebuggerModel* model)
    : model(model)
{
}

bool KeyboardInteractionTechniques::processKeyPressedEvent(const KeyEvent& keyEvent)
{
    if ( model == nullptr || model->md2Mesh == nullptr ) {
        return false;
    }

    short animStartEnd[2] = {0, 0};
    if ( keyEvent.getKeycode() == KeyEvent::KEY_1 ) {
        model->md2Mesh->returnStartEndAnim(model->md2Mesh->getCurrentAnimationInd(), animStartEnd);
        if ( model->md2Mesh->getCurrentAnimationInd() == animStartEnd[0] ) {
            model->md2Mesh->setCurrentAnimationInd(model->md2Mesh->getMaxAnimationInd());
        }
        else {
            model->md2Mesh->setCurrentAnimationInd((short)(model->md2Mesh->getCurrentAnimationInd() - 1));
        }
        return true;
    }
    if ( keyEvent.getKeycode() == KeyEvent::KEY_2 ) {
        model->md2Mesh->setCurrentAnimationInd((short)(model->md2Mesh->getCurrentAnimationInd() + 1));
        return true;
    }
    if ( keyEvent.getKeycode() == KeyEvent::KEY_3 ) {
        cycleSelectedObject(-1);
        return true;
    }
    if ( keyEvent.getKeycode() == KeyEvent::KEY_4 ) {
        cycleSelectedObject(1);
        return true;
    }
    if ( keyEvent.getKeycode() == KeyEvent::KEY_I ) {
        std::printf("%s\n", model->qualitySelection.toString().c_str());
        return true;
    }
    if ( isMovementKey(keyEvent) && model->selectedObject >= 0 ) {
        moveSelectedLight(keyEvent);
        return true;
    }

    return false;
}

bool KeyboardInteractionTechniques::processKeyReleasedEvent(const KeyEvent& /*keyEvent*/)
{
    return false;
}

bool KeyboardInteractionTechniques::isMovementKey(const KeyEvent& keyEvent)
{
    return keyEvent.getKeycode() == KeyEvent::KEY_x ||
           keyEvent.getKeycode() == KeyEvent::KEY_X ||
           keyEvent.getKeycode() == KeyEvent::KEY_y ||
           keyEvent.getKeycode() == KeyEvent::KEY_Y ||
           keyEvent.getKeycode() == KeyEvent::KEY_z ||
           keyEvent.getKeycode() == KeyEvent::KEY_Z;
}

void KeyboardInteractionTechniques::cycleSelectedObject(int direction)
{
    int lightCount = (int)model->lights.size();
    int totalObjects = lightCount + 1; // camera + lights
    if ( totalObjects <= 0 ) {
        model->selectedObject = -1;
        return;
    }

    int currentIndex = model->selectedObject + 1;
    int next = (currentIndex + direction) % totalObjects;
    if ( next < 0 ) {
        next += totalObjects;
    }
    model->selectedObject = next - 1;
}

void KeyboardInteractionTechniques::moveSelectedLight(const KeyEvent& keyEvent)
{
    if ( model->selectedObject < 0 ||
         model->selectedObject >= (int)model->lights.size() ) {
        return;
    }
    Light* selectedLight = model->lights.get(model->selectedObject);
    if ( selectedLight == nullptr ) {
        return;
    }

    Vector3Dd p = selectedLight->getPosition();
    switch ( keyEvent.getKeycode() ) {
      case KeyEvent::KEY_x:
        p = p.withX(p.x() - DELTA_MOVEMENT);
        break;
      case KeyEvent::KEY_X:
        p = p.withX(p.x() + DELTA_MOVEMENT);
        break;
      case KeyEvent::KEY_y:
        p = p.withY(p.y() - DELTA_MOVEMENT);
        break;
      case KeyEvent::KEY_Y:
        p = p.withY(p.y() + DELTA_MOVEMENT);
        break;
      case KeyEvent::KEY_z:
        p = p.withZ(p.z() - DELTA_MOVEMENT);
        break;
      case KeyEvent::KEY_Z:
        p = p.withZ(p.z() + DELTA_MOVEMENT);
        break;
      default:
        return;
    }
    selectedLight->setPosition(p);
}
