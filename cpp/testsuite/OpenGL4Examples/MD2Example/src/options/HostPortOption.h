#ifndef __HOST_PORT_OPTION__
#define __HOST_PORT_OPTION__

#include "java/lang/String.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOption.h"

/**
An option with one `HOST:PORT` value: the host is the text before the last
colon (not empty), the port the integer after it. Without a default.
*/
class HostPortOption : public CommandLineOption {
  private:
    java::String host;
    int port;

  protected:
    bool parseValues(const java::String *values, CommandLineDiagnostics &diagnostics) override;

  public:
    HostPortOption(const char *name, const char *description);

    const java::String &getHost() const;
    int getPort() const;

    bool hasValue() const override;
    void appendDefaultValue(java::StringBuilder &out) const override;
    void appendCurrentValue(java::StringBuilder &out) const override;
};

#endif
