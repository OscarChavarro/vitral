#include <stdio.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceEvent.h"

TangibleInterfaceEvent::TangibleInterfaceEvent()
    : id(""), position(0, 0, 0), rotation()
{
}

TangibleInterfaceEvent::TangibleInterfaceEvent(
    const String& id, const Vector3Dd& position, const Quaterniond& rotation)
    : id(id), position(position), rotation(rotation)
{
}

const String& TangibleInterfaceEvent::getId() const
{
    return id;
}

const Vector3Dd& TangibleInterfaceEvent::getPosition() const
{
    return position;
}

const Quaterniond& TangibleInterfaceEvent::getRotation() const
{
    return rotation;
}

String TangibleInterfaceEvent::toString() const
{
    /// OWN: deleted in this function.
    String* positionText = position.toString();
    /// OWN: deleted in this function.
    String* rotationText = rotation.toString();
    String text = String("TangibleInterfaceEvent{id=") + id + ", position=" +
        *positionText + ", rotation=" + *rotationText + "}";
    delete positionText;
    delete rotationText;
    return text;
}

const Class TangibleInterfaceEvent::CLASS = { "TangibleInterfaceEvent", &PresentationElement::CLASS };

const Class *
TangibleInterfaceEvent::getClass() const
{
    return &CLASS;
}
