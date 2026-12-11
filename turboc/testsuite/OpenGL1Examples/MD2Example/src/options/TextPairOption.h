#ifndef __TEXT_PAIR_OPTION__
#define __TEXT_PAIR_OPTION__

#include "vsdk/toolkit/common/VSDK.h"

#include "java/lang/String.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOption.h"

/**
An option with two text values (`--select NAME TYPE`), without a default
*/
class TextPairOption : public CommandLineOption {
  private:
    String first;
    String second;

  protected:
    BOOLEAN parseValues(const String *values, CommandLineDiagnostics &diagnostics);

  public:
    /**
    @param valueNames the names of the two values for the help, as `NAME TYPE`
    */
    TextPairOption(const char *name, const char *valueNames, const char *description);

    const String &getFirst() const;
    const String &getSecond() const;

    BOOLEAN hasValue() const;
    void appendDefaultValue(StringBuilder &out) const;
    void appendCurrentValue(StringBuilder &out) const;
};

#endif
