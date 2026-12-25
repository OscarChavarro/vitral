#ifndef __CHOICE_LIST_OPTION__
#define __CHOICE_LIST_OPTION__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineChoice.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOption.h"

/**
An option whose value is a comma separated list of choices
(`--with lights,shadows`). The default is the empty list; a choice may not
appear twice. The values are the `value`s of the chosen choices, in the
order given.
*/
class ChoiceListOption : public CommandLineOption {
  private:
    /// BORROW: static table of the program; must outlive this option; never deleted here.
    const CommandLineChoice *choicesRef;
    int choiceCount;
    java::ArrayList<int> values;

    int findChoice(const java::String &name) const;

  protected:
    /// BORROW: `valuesRef`: valid during the call; never deleted here.
    bool parseValues(const java::String *valuesRef, CommandLineDiagnostics &diagnostics) override;

  public:
    /// BORROW: `nameRef`, `valueNameRef`, `descriptionRef`: valid during the call; never deleted
    /// here.
    /// BORROW: `choicesRef`: kept in attribute `choicesRef` (see its owner); never deleted here.
    ChoiceListOption(
        const char *nameRef,
        const char *valueNameRef,
        const char *descriptionRef,
        const CommandLineChoice *choicesRef,
        int choiceCount);
    // Out of line: the `ArrayList` member is instantiated in the .cpp
    ~ChoiceListOption() override;

    int getValueListSize() const;
    int getValueAt(int index) const;
    bool containsValue(int choiceValue) const;

    bool hasValue() const override;
    void appendDefaultValue(java::StringBuilder &out) const override;
    void appendCurrentValue(java::StringBuilder &out) const override;
    void appendHelpDetails(java::StringBuilder &out, const java::String &indent, bool markdown) const override;
};

#endif
