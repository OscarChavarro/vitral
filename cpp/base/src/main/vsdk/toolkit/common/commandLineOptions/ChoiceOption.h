#ifndef __CHOICE_OPTION__
#define __CHOICE_OPTION__

#include "vsdk/toolkit/common/commandLineOptions/CommandLineChoice.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOption.h"

/**
An option whose value is one of a table of choices, matched exactly. The
value is the `value` of the chosen `CommandLineChoice`.
*/
class ChoiceOption : public CommandLineOption {
  private:
    /// BORROW: static table of the program; must outlive this option; never deleted here.
    const CommandLineChoice *choicesRef;
    int choiceCount;
    int defaultValue;
    int value;

  protected:
    /// BORROW: `valuesRef`: valid during the call; never deleted here.
    bool parseValues(const java::String *valuesRef, CommandLineDiagnostics &diagnostics) override;

  public:
    /**
    @param choicesRef table of `choiceCount` choices, which must outlive the
    option (a static table)
    @param defaultValue the `value` of one of the choices
    */
    /// BORROW: `nameRef`, `valueNameRef`, `descriptionRef`: valid during the call; never deleted
    /// here.
    /// BORROW: `choicesRef`: kept in attribute `choicesRef` (see its owner); never deleted here.
    ChoiceOption(
        const char *nameRef,
        const char *valueNameRef,
        const char *descriptionRef,
        const CommandLineChoice *choicesRef,
        int choiceCount,
        int defaultValue);

    int getValue() const;
    int getDefaultValue() const;
    int getChoiceCount() const;
    const CommandLineChoice &getChoice(int index) const;

    /**
    @return the name of the choice with the given value, or nullptr
    */
    /// BORROW (return): string constant of the table of choices, or null; never deleted by the
    /// caller.
    const char *getChoiceName(int choiceValue) const;

    /**
    @return the index of the choice called `name`, or -1
    */
    int findChoice(const java::String &name) const;

    /**
    Appends the names of the choices separated by ", "
    */
    void appendChoiceNames(java::StringBuilder &out) const;

    void appendDefaultValue(java::StringBuilder &out) const override;
    void appendCurrentValue(java::StringBuilder &out) const override;
    void appendHelpDetails(java::StringBuilder &out, const java::String &indent, bool markdown) const override;
    java::String checkDeclaration() const override;
};

#endif
