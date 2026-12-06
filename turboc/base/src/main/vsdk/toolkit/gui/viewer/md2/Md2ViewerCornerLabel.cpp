#include "vsdk/toolkit/gui/viewer/md2/Md2ViewerCornerLabel.h"

Md2ViewerCornerLabel::Md2ViewerCornerLabel(): position(), text(), emphasized(FALSE)
{
}

Md2ViewerCornerLabel::Md2ViewerCornerLabel(const Vector3Dd &position, const String &text,
                                           BOOLEAN emphasized):
    position(position), text(text), emphasized(emphasized)
{
}

const Vector3Dd &
Md2ViewerCornerLabel::getPosition() const
{
    return position;
}

const String &
Md2ViewerCornerLabel::getText() const
{
    return text;
}

BOOLEAN
Md2ViewerCornerLabel::isEmphasized() const
{
    return emphasized;
}

BOOLEAN
Md2ViewerCornerLabel::equals(const Md2ViewerCornerLabel &other) const
{
    return vsdkEquals(position, other.position) && text.equals(other.text) &&
           ((emphasized && other.emphasized) || (!emphasized && !other.emphasized));
}
