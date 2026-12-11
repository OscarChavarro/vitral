#ifndef __TEXT_PAIR_OPTION__
#define __TEXT_PAIR_OPTION__

#include "java/lang/String.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOption.h"

/**
An option with two text values (`--select NAME TYPE`), without a default
*/
class TextPairOption : public CommandLineOption {
  private:
    java::String first;
    java::String second;

  protected:
    bool parseValues(const java::String *values, CommandLineDiagnostics &diagnostics) override;

  public:
    /**
    @param valueNames the names of the two values for the help, as `NAME TYPE`
    */
    TextPairOption(const char *name, const char *valueNames, const char *description);

    const java::String &getFirst() const;
    const java::String &getSecond() const;

    bool hasValue() const override;
    void appendDefaultValue(java::StringBuilder &out) const override;
    void appendCurrentValue(java::StringBuilder &out) const override;
};

#endif
