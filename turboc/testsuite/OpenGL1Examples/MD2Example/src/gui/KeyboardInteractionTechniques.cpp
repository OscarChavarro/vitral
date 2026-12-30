#include <stddef.h>
#include <stdio.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/surface/Md2Mesh.h"
#include "vsdk/toolkit/environment/light/Light.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "gui/KeyboardInteractionTechniques.h"
#include "model/DebuggerModel.h"

KeyboardInteractionTechniques::KeyboardInteractionTechniques(DebuggerModel *inModel):
    model(inModel)
{
}

BOOLEAN
KeyboardInteractionTechniques::processKeyPressedEvent(const KeyEvent &keyEvent)
{
    Md2Mesh *mesh;
    short animStartEnd[2];

    if ( model == NULL ) {
        return FALSE;
    }
    mesh = model->getMd2Mesh();
    if ( keyEvent.getKeycode() == KeyEvent::KEY_1 ) {
        mesh->returnStartEndAnim(mesh->getCurrentAnimationInd(), animStartEnd);
        if ( mesh->getCurrentAnimationInd() == animStartEnd[0] ) {
            mesh->setCurrentAnimationInd(mesh->getMaxAnimationInd());
        }
        else {
            mesh->setCurrentAnimationInd((short)(mesh->getCurrentAnimationInd() - 1));
        }
        return TRUE;
    }
    if ( keyEvent.getKeycode() == KeyEvent::KEY_2 ) {
        mesh->setCurrentAnimationInd((short)(mesh->getCurrentAnimationInd() + 1));
        return TRUE;
    }
    if ( keyEvent.getKeycode() == KeyEvent::KEY_3 ) {
        cycleSelectedObject(-1);
        return TRUE;
    }
    if ( keyEvent.getKeycode() == KeyEvent::KEY_4 ) {
        cycleSelectedObject(1);
        return TRUE;
    }
    if ( keyEvent.getKeycode() == KeyEvent::KEY_I ) {
        printf("%s\n", model->qualitySelection.toString().c_str());
        return TRUE;
    }
    if ( isMovementKey(keyEvent) && model->selectedObject >= 0 ) {
        moveSelectedLight(keyEvent);
        return TRUE;
    }
    return FALSE;
}

BOOLEAN
KeyboardInteractionTechniques::processKeyReleasedEvent(const KeyEvent &/*keyEvent*/)
{
    return FALSE;
}

BOOLEAN
KeyboardInteractionTechniques::isMovementKey(const KeyEvent &keyEvent)
{
    return keyEvent.getKeycode() == KeyEvent::KEY_x || keyEvent.getKeycode() == KeyEvent::KEY_X ||
           keyEvent.getKeycode() == KeyEvent::KEY_y || keyEvent.getKeycode() == KeyEvent::KEY_Y ||
           keyEvent.getKeycode() == KeyEvent::KEY_z || keyEvent.getKeycode() == KeyEvent::KEY_Z;
}

void
KeyboardInteractionTechniques::cycleSelectedObject(int direction)
{
    // The camera and the lights
    int totalObjects = (int)model->lights.size() + 1;
    int next = (model->selectedObject + 1 + direction) % totalObjects;

    if ( next < 0 ) {
        next += totalObjects;
    }
    model->selectedObject = next - 1;
}

void
KeyboardInteractionTechniques::moveSelectedLight(const KeyEvent &keyEvent)
{
    Light *selectedLight;
    Vector3Dd p;

    if ( model->selectedObject < 0 || model->selectedObject >= model->lights.size() ) {
        return;
    }
    selectedLight = model->lights.get(model->selectedObject);
    if ( selectedLight == NULL ) {
        return;
    }
    p = selectedLight->getPosition();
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
