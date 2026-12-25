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
    /// BORROW: `valuesRef`: valid during the call; never deleted here.
    BOOLEAN parseValues(const String *valuesRef, CommandLineDiagnostics &diagnostics);

  public:
    /// BORROW: `nameRef`, `descriptionRef`: valid during the call; never deleted here.
    WindowGeometryOption(const char *nameRef, const char *descriptionRef, const WindowGeometry &defaultValue);

    const WindowGeometry &getValue() const;
    const WindowGeometry &getDefaultValue() const;

    BOOLEAN hasValue() const;
    void appendDefaultValue(StringBuilder &out) const;
    void appendCurrentValue(StringBuilder &out) const;
};

#endif
