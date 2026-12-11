#include "vsdk/toolkit/common/VSDK.h"
#include "options/TextPairOption.h"

TextPairOption::TextPairOption(const char *name, const char *valueNames, const char *description):
    CommandLineOption(name, 2, valueNames, description),
    first(),
    second()
{
}

BOOLEAN
TextPairOption::parseValues(const String *values, CommandLineDiagnostics & /*diagnostics*/) {
    first = values[0];
    second = values[1];
    return TRUE;
}

const String &
TextPairOption::getFirst() const {
    return first;
}

const String &
TextPairOption::getSecond() const {
    return second;
}

BOOLEAN
TextPairOption::hasValue() const {
    return isGiven();
}

void
TextPairOption::appendDefaultValue(StringBuilder & /*out*/) const {
}

void
TextPairOption::appendCurrentValue(StringBuilder &out) const {
    out.append(first);
    out.append(" ");
    out.append(second);
}
