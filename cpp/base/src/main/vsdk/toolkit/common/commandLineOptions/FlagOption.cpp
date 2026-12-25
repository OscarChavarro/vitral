#include "vsdk/toolkit/common/commandLineOptions/FlagOption.h"

FlagOption::FlagOption(const char *nameRef, const char *descriptionRef, bool defaultValue, bool negatable):
    CommandLineOption(nameRef, 0, "", descriptionRef),
    defaultValue(defaultValue),
    value(defaultValue),
    negatable(negatable)
{
}

bool
FlagOption::parseValues(const java::String * /*values*/, CommandLineDiagnostics & /*diagnostics*/) {
    value = true;
    return true;
}

bool
FlagOption::getValue() const {
    return value;
}

bool
FlagOption::getDefaultValue() const {
    return defaultValue;
}

bool
FlagOption::isNegatable() const {
    return negatable;
}

void
FlagOption::negate() {
    value = false;
    markGiven();
}

/**
A flag has no value text: the help says whether it is on by default
*/
void
FlagOption::appendDefaultValue(java::StringBuilder &out) const {
    out.append(defaultValue ? "on" : "off");
}

void
FlagOption::appendCurrentValue(java::StringBuilder &out) const {
    out.append(value ? "on" : "off");
}
