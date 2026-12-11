#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/gui/WindowGeometryOption.h"

WindowGeometryOption::WindowGeometryOption(const char *name, const char *description, const WindowGeometry &defaultValue):
    CommandLineOption(name, 1, "WxH+X+Y", description),
    defaultValue(defaultValue),
    value(defaultValue)
{
}

BOOLEAN
WindowGeometryOption::parseValues(const String *values, CommandLineDiagnostics &diagnostics) {
    WindowGeometry parsed;
    if ( !WindowGeometry::parse(values[0], &parsed) ) {
        reportValueError(diagnostics, String("'") + values[0]
            + "' is not a geometry (WIDTHxHEIGHT+X+Y, any part may be missing)");
        return FALSE;
    }
    value = parsed;
    return TRUE;
}

const WindowGeometry &
WindowGeometryOption::getValue() const {
    return value;
}

const WindowGeometry &
WindowGeometryOption::getDefaultValue() const {
    return defaultValue;
}

BOOLEAN
WindowGeometryOption::hasValue() const {
    return isGiven() || !defaultValue.toString().isEmpty();
}

void
WindowGeometryOption::appendDefaultValue(StringBuilder &out) const {
    out.append(defaultValue.toString());
}

void
WindowGeometryOption::appendCurrentValue(StringBuilder &out) const {
    out.append(value.toString());
}
