#ifndef __LONG_OPTION__
#define __LONG_OPTION__

#include "vsdk/toolkit/common/commandLineOptions/CommandLineOption.h"

/**
An option with one `long` value, optionally inside an inclusive range
*/
class LongOption : public CommandLineOption {
  private:
    long defaultValue;
    long value;
    bool ranged;
    long minimum;
    long maximum;
    bool bounded;

  protected:
    /// BORROW: `valuesRef`: valid during the call; never deleted here.
    bool parseValues(const java::String *valuesRef, CommandLineDiagnostics &diagnostics) override;

  public:
    /// BORROW: `nameRef`, `valueNameRef`, `descriptionRef`: valid during the call; never deleted
    /// here.
    LongOption(const char *nameRef, const char *valueNameRef, const char *descriptionRef, long defaultValue);

    /**
    Values outside [minimum, maximum] are errors
    */
    void setRange(long minimum, long maximum);

    /**
    Values below the minimum are errors (no maximum)
    */
    void setMinimum(long minimum);

    long getValue() const;
    long getDefaultValue() const;

    void appendDefaultValue(java::StringBuilder &out) const override;
    void appendCurrentValue(java::StringBuilder &out) const override;
    void appendHelpDetails(java::StringBuilder &out, const java::String &indent, bool markdown) const override;
    java::String checkDeclaration() const override;
};

#endif
