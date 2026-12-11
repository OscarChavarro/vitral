#include "vsdk/toolkit/common/commandLineOptions/CommandLineValueParser.h"
#include "options/HostPortOption.h"

HostPortOption::HostPortOption(const char *name, const char *description):
    CommandLineOption(name, 1, "HOST:PORT", description),
    host(),
    port(0)
{
}

bool
HostPortOption::parseValues(const java::String *values, CommandLineDiagnostics &diagnostics) {
    const java::String &address = values[0];
    const int colon = address.lastIndexOf(':');
    if ( colon <= 0 ) {
        reportValueError(diagnostics, java::String("needs HOST:PORT, not '") + address + "'");
        return false;
    }
    int parsedPort = 0;
    if ( !CommandLineValueParser::parseInteger(address.substring(colon + 1), &parsedPort) ) {
        reportValueError(diagnostics, java::String("needs a numeric port, not '") + address + "'");
        return false;
    }
    host = address.substring(0, colon);
    port = parsedPort;
    return true;
}

const java::String &
HostPortOption::getHost() const {
    return host;
}

int
HostPortOption::getPort() const {
    return port;
}

bool
HostPortOption::hasValue() const {
    return isGiven();
}

void
HostPortOption::appendDefaultValue(java::StringBuilder & /*out*/) const {
}

void
HostPortOption::appendCurrentValue(java::StringBuilder &out) const {
    out.append(host);
    out.append(":");
    out.append(java::String::valueOf(port));
}
