#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/vrml/WrlExportConfiguration.h"

WrlExportConfiguration::WrlExportConfiguration():
    significantDigits(0),
    zUpToYUp(TRUE),
    omittingDefaults(TRUE),
    title(),
    info(),
    navigationTypes(),
    headlight(TRUE)
{
}

int
WrlExportConfiguration::getSignificantDigits() const
{
    return significantDigits;
}

void
WrlExportConfiguration::setSignificantDigits(int digits)
{
    significantDigits = digits;
}

BOOLEAN
WrlExportConfiguration::isZUpToYUp() const
{
    return zUpToYUp;
}

void
WrlExportConfiguration::setZUpToYUp(BOOLEAN convert)
{
    zUpToYUp = convert;
}

BOOLEAN
WrlExportConfiguration::isOmittingDefaults() const
{
    return omittingDefaults;
}

void
WrlExportConfiguration::setOmittingDefaults(BOOLEAN omitting)
{
    omittingDefaults = omitting;
}

const String &
WrlExportConfiguration::getTitle() const
{
    return title;
}

void
WrlExportConfiguration::setTitle(const String &text)
{
    title = text;
}

const ArrayList<String> &
WrlExportConfiguration::getInfo() const
{
    return info;
}

void
WrlExportConfiguration::setInfo(const ArrayList<String> &lines)
{
    info = lines;
}

const ArrayList<String> &
WrlExportConfiguration::getNavigationTypes() const
{
    return navigationTypes;
}

void
WrlExportConfiguration::setNavigationTypes(const ArrayList<String> &types)
{
    navigationTypes = types;
}

BOOLEAN
WrlExportConfiguration::isHeadlight() const
{
    return headlight;
}

void
WrlExportConfiguration::setHeadlight(BOOLEAN on)
{
    headlight = on;
}
