#ifndef __STRING_OPTION__
#define __STRING_OPTION__

#include "vsdk/toolkit/common/commandLineOptions/CommandLineOption.h"

/**
An option with one text value. Without a default (`nullptr`), the option
has no value until it is given.
*/
class StringOption : public CommandLineOption {
  private:
    bool withDefault;
    java::String defaultValue;
    java::String value;

  protected:
    /// BORROW: `valuesRef`: valid during the call; never deleted here.
    bool parseValues(const java::String *valuesRef, CommandLineDiagnostics &diagnostics) override;

  public:
    /// BORROW: `nameRef`, `valueNameRef`, `descriptionRef`, `defaultValueRef`: valid during the
    /// call; never deleted here.
    StringOption(const char *nameRef, const char *valueNameRef, const char *descriptionRef, const char *defaultValueRef);

    const java::String &getValue() const;
    bool hasDefaultValue() const;

    bool hasValue() const override;
    void appendDefaultValue(java::StringBuilder &out) const override;
    void appendCurrentValue(java::StringBuilder &out) const override;
};

#endif
