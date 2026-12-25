#ifndef __INTEGER_OPTION__
#define __INTEGER_OPTION__

#include "vsdk/toolkit/common/commandLineOptions/CommandLineOption.h"

/**
An option with one `int` value, optionally inside an inclusive range
*/
class IntegerOption : public CommandLineOption {
  private:
    int defaultValue;
    int value;
    bool ranged;
    int minimum;
    int maximum;
    bool bounded;

  protected:
    /// BORROW: `valuesRef`: valid during the call; never deleted here.
    bool parseValues(const java::String *valuesRef, CommandLineDiagnostics &diagnostics) override;

  public:
    /// BORROW: `nameRef`, `valueNameRef`, `descriptionRef`: valid during the call; never deleted
    /// here.
    IntegerOption(const char *nameRef, const char *valueNameRef, const char *descriptionRef, int defaultValue);

    /**
    Values outside [minimum, maximum] are errors
    */
    void setRange(int minimum, int maximum);

    /**
    Values below the minimum are errors (no maximum)
    */
    void setMinimum(int minimum);

    int getValue() const;
    int getDefaultValue() const;

    void appendDefaultValue(java::StringBuilder &out) const override;
    void appendCurrentValue(java::StringBuilder &out) const override;
    void appendHelpDetails(java::StringBuilder &out, const java::String &indent, bool markdown) const override;
    java::String checkDeclaration() const override;
};

#endif
