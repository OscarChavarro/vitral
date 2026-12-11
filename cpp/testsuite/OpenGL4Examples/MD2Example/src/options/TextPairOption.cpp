#include "options/TextPairOption.h"

TextPairOption::TextPairOption(const char *name, const char *valueNames, const char *description):
    CommandLineOption(name, 2, valueNames, description),
    first(),
    second()
{
}

bool
TextPairOption::parseValues(const java::String *values, CommandLineDiagnostics & /*diagnostics*/) {
    first = values[0];
    second = values[1];
    return true;
}

const java::String &
TextPairOption::getFirst() const {
    return first;
}

const java::String &
TextPairOption::getSecond() const {
    return second;
}

bool
TextPairOption::hasValue() const {
    return isGiven();
}

void
TextPairOption::appendDefaultValue(java::StringBuilder & /*out*/) const {
}

void
TextPairOption::appendCurrentValue(java::StringBuilder &out) const {
    out.append(first);
    out.append(" ");
    out.append(second);
}
