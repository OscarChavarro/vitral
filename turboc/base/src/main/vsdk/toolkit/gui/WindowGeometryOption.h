#ifndef __WINDOW_GEOMETRY_OPTION__
#define __WINDOW_GEOMETRY_OPTION__

#include "vsdk/toolkit/common/VSDK.h"

#include "vsdk/toolkit/common/commandLineOptions/CommandLineOption.h"
#include "vsdk/toolkit/gui/WindowGeometry.h"

/**
An option whose value is a `WindowGeometry` in X11 syntax (`-geometry`)
*/
class WindowGeometryOption : public CommandLineOption {
  private:
    WindowGeometry defaultValue;
    WindowGeometry value;

  protected:
    BOOLEAN parseValues(const String *values, CommandLineDiagnostics &diagnostics);

  public:
    WindowGeometryOption(const char *name, const char *description, const WindowGeometry &defaultValue);

    const WindowGeometry &getValue() const;
    const WindowGeometry &getDefaultValue() const;

    BOOLEAN hasValue() const;
    void appendDefaultValue(StringBuilder &out) const;
    void appendCurrentValue(StringBuilder &out) const;
};

#endif
