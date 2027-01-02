#include "vsdk/toolkit/gui/widget/WidgetCommand.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBAPixel.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"

WidgetCommand::WidgetCommand()
    : id(""), name(""), briefDescription(""), help(""), icon(nullptr),
      iconTransparency(nullptr), secondaryIcon(nullptr),
      secondaryIconTransparency(nullptr), iconOutline(""), shortcut(""),
      active(false), disabledReason("")
{
}

WidgetCommand::~WidgetCommand()
{
    delete icon;
    delete iconTransparency;
    delete secondaryIcon;
    delete secondaryIconTransparency;
}

const java::String& WidgetCommand::getId() const
{
    return id;
}

const java::String& WidgetCommand::getName() const
{
    return name;
}

const java::String& WidgetCommand::getBriefDescription() const
{
    return briefDescription;
}

const java::String& WidgetCommand::getHelp() const
{
    return help;
}

const java::String& WidgetCommand::getIconOutline() const
{
    return iconOutline;
}

void WidgetCommand::setIconOutline(const java::String& outline)
{
    iconOutline = outline;
}

const java::String& WidgetCommand::getShortcut() const
{
    return shortcut;
}

void WidgetCommand::setShortcut(const java::String& keys)
{
    shortcut = keys;
}

bool WidgetCommand::isActive() const
{
    return active;
}

void WidgetCommand::setActive(bool flag)
{
    active = flag;
}

bool WidgetCommand::isEnabled() const
{
    return disabledReason.isEmpty();
}

const java::String& WidgetCommand::getDisabledReason() const
{
    return disabledReason;
}

void WidgetCommand::setDisabledReason(const java::String& reason)
{
    disabledReason = reason;
}

RGBAImageUncompressed* WidgetCommand::getIcon() const
{
    return icon;
}

RGBImageUncompressed* WidgetCommand::getIconTransparency() const
{
    return iconTransparency;
}

void WidgetCommand::applyTransparency(RGBAImageUncompressed* targetRef,
                                      RGBImageUncompressed* maskRef)
{
    if ( targetRef == nullptr || maskRef == nullptr ) {
        return;
    }

    int xlimit;
    int ylimit;
    int x;
    int y;

    xlimit = targetRef->getXSize() < maskRef->getXSize() ?
        targetRef->getXSize() : maskRef->getXSize();
    ylimit = targetRef->getYSize() < maskRef->getYSize() ?
        targetRef->getYSize() : maskRef->getYSize();

    RGBPixel in;
    RGBAPixel out;
    int r;
    int g;
    int b;
    int a;

    for ( y = 0; y < ylimit; y++ ) {
        for ( x = 0; x < xlimit; x++ ) {
            maskRef->getPixelRgb(x, y, &in);
            r = (unsigned char)in.getR();
            g = (unsigned char)in.getG();
            b = (unsigned char)in.getB();
            a = (r + g + b) / 3;
            targetRef->getPixelRgba(x, y, &out);
            out.setA((char)a);
            targetRef->putPixel(x, y, &out);
        }
    }
}

void WidgetCommand::applyTransparency()
{
    applyTransparency(icon, iconTransparency);
}

void WidgetCommand::applySecondTransparency()
{
    applyTransparency(secondaryIcon, secondaryIconTransparency);
}

void WidgetCommand::setId(const java::String& i)
{
    id = i;
}

void WidgetCommand::setName(const java::String& n)
{
    name = n;
}

void WidgetCommand::setBrief(const java::String& b)
{
    briefDescription = b;
}

void WidgetCommand::setHelp(const java::String& h)
{
    help = h;
}

void WidgetCommand::appendToHelp(const java::String& h)
{
    help = help + h;
}

void WidgetCommand::setIcon(RGBAImageUncompressed* i)
{
    if ( icon != i ) {
        delete icon;
    }
    icon = i;
}

void WidgetCommand::setIconTransparency(RGBImageUncompressed* i)
{
    if ( iconTransparency != i ) {
        delete iconTransparency;
    }
    iconTransparency = i;
}

java::String WidgetCommand::toString() const
{
    java::String msg = java::String("  - Command [") + id + "]:\n";
    msg = msg + "    . Name: " + name + "\n";
    msg = msg + "    . Brief description: " + briefDescription + "\n";
    if ( icon == nullptr ) {
        msg = msg + "    . No icon image\n";
    }
    else {
        msg = msg + "    . Icon image of size (" +
            java::String::valueOf(icon->getXSize()) + ", " +
            java::String::valueOf(icon->getYSize()) + ")\n";
    }
    return msg;
}

RGBAImageUncompressed* WidgetCommand::getSecondaryIcon() const
{
    return secondaryIcon;
}

void WidgetCommand::setSecondaryIcon(RGBAImageUncompressed* secondaryIcon)
{
    if ( this->secondaryIcon != secondaryIcon ) {
        delete this->secondaryIcon;
    }
    this->secondaryIcon = secondaryIcon;
}

RGBImageUncompressed* WidgetCommand::getSecondaryIconTransparency() const
{
    return secondaryIconTransparency;
}

void WidgetCommand::setSecondaryIconTransparency(
    RGBImageUncompressed* secondaryIconTransparency)
{
    if ( this->secondaryIconTransparency != secondaryIconTransparency ) {
        delete this->secondaryIconTransparency;
    }
    this->secondaryIconTransparency = secondaryIconTransparency;
}
