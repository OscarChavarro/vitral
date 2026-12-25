#include <cstring>

#include "vsdk/toolkit/common/commandLineOptions/ChoiceOption.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineChoiceTable.h"

ChoiceOption::ChoiceOption(
    const char *nameRef,
    const char *valueNameRef,
    const char *descriptionRef,
    const CommandLineChoice *choicesRef,
    int choiceCount,
    int defaultValue):
    CommandLineOption(nameRef, 1, valueNameRef, descriptionRef),
    choicesRef(choicesRef),
    choiceCount(choiceCount),
    defaultValue(defaultValue),
    value(defaultValue)
{
}

int
ChoiceOption::findChoice(const java::String &name) const {
    for ( int i = 0; i < choiceCount; i++ ) {
        if ( name.equals(choicesRef[i].getName()) ) {
            return i;
        }
    }
    return -1;
}

void
ChoiceOption::appendChoiceNames(java::StringBuilder &out) const {
    for ( int i = 0; i < choiceCount; i++ ) {
        if ( i > 0 ) {
            out.append(", ");
        }
        out.append(choicesRef[i].getName());
    }
}

bool
ChoiceOption::parseValues(const java::String *valuesRef, CommandLineDiagnostics &diagnostics) {
    const int index = findChoice(valuesRef[0]);
    if ( index < 0 ) {
        java::StringBuilder problem;
        problem.append("'");
        problem.append(valuesRef[0]);
        problem.append("' is not one of ");
        appendChoiceNames(problem);
        reportValueError(diagnostics, problem.toString());
        return false;
    }
    value = choicesRef[index].getValue();
    return true;
}

int
ChoiceOption::getValue() const {
    return value;
}

int
ChoiceOption::getDefaultValue() const {
    return defaultValue;
}

int
ChoiceOption::getChoiceCount() const {
    return choiceCount;
}

const CommandLineChoice &
ChoiceOption::getChoice(int index) const {
    return choicesRef[index];
}

const char *
ChoiceOption::getChoiceName(int choiceValue) const {
    for ( int i = 0; i < choiceCount; i++ ) {
        if ( choicesRef[i].getValue() == choiceValue ) {
            return choicesRef[i].getName();
        }
    }
    return nullptr;
}

void
ChoiceOption::appendDefaultValue(java::StringBuilder &out) const {
    /// BORROW: result of `ChoiceOption::getChoiceName`; valid in this function; never deleted here.
    const char *nameRef = getChoiceName(defaultValue);
    if ( nameRef != nullptr ) {
        out.append(nameRef);
    }
}

void
ChoiceOption::appendCurrentValue(java::StringBuilder &out) const {
    /// BORROW: result of `ChoiceOption::getChoiceName`; valid in this function; never deleted here.
    const char *nameRef = getChoiceName(value);
    if ( nameRef != nullptr ) {
        out.append(nameRef);
    }
}

/**
One line per choice: its name, padded to the longest name, and its
description
*/
void
ChoiceOption::appendHelpDetails(java::StringBuilder &out, const java::String &indent, bool markdown) const {
    CommandLineChoiceTable::append(out, indent, markdown, choicesRef, choiceCount);
}

java::String
ChoiceOption::checkDeclaration() const {
    if ( getChoiceName(defaultValue) == nullptr ) {
        return java::String("default value is not one of the choices");
    }
    for ( int i = 0; i < choiceCount; i++ ) {
        for ( int j = i + 1; j < choiceCount; j++ ) {
            if ( strcmp(choicesRef[i].getName(), choicesRef[j].getName()) == 0 ) {
                return java::String("choice '") + choicesRef[i].getName() + "' declared twice";
            }
        }
    }
    return java::String("");
}
