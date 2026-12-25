#include "vsdk/toolkit/common/commandLineOptions/StringOption.h"

StringOption::StringOption(const char *nameRef, const char *valueNameRef, const char *descriptionRef, const char *defaultValueRef):
    CommandLineOption(nameRef, 1, valueNameRef, descriptionRef),
    withDefault(defaultValueRef != nullptr),
    defaultValue(defaultValueRef == nullptr ? "" : defaultValueRef),
    value(defaultValueRef == nullptr ? "" : defaultValueRef)
{
}

bool
StringOption::parseValues(const java::String *valuesRef, CommandLineDiagnostics & /*diagnostics*/) {
    value = valuesRef[0];
    return true;
}

const java::String &
StringOption::getValue() const {
    return value;
}

bool
StringOption::hasDefaultValue() const {
    return withDefault;
}

bool
StringOption::hasValue() const {
    return withDefault || isGiven();
}

void
StringOption::appendDefaultValue(java::StringBuilder &out) const {
    if ( withDefault ) {
        out.append(defaultValue);
    }
}

void
StringOption::appendCurrentValue(java::StringBuilder &out) const {
    out.append(value);
}
