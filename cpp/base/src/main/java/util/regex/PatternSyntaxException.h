#ifndef __JAVA_PATTERN_SYNTAX_EXCEPTION__
#define __JAVA_PATTERN_SYNTAX_EXCEPTION__

#include "java/lang/IllegalArgumentException.h"

namespace java {
namespace util {
namespace regex {

/**
Emulation of `java.util.regex.PatternSyntaxException`: an error in a regular
expression.
*/
class PatternSyntaxException : public java::IllegalArgumentException {
  private:
    java::String description;
    java::String pattern;
    int index;

    static java::String
    makeMessage(const java::String &description, const java::String &regex, int index)
    {
        java::String message(description);
        if ( index >= 0 ) {
            message += " near index ";
            message += java::String::valueOf(index);
        }
        message += "\n";
        message += regex;
        if ( index >= 0 && index < regex.length() ) {
            message += "\n";
            for ( int i = 0; i < index; i++ ) {
                message += regex.charAt(i) == '\t' ? "\t" : " ";
            }
            message += "^";
        }
        return message;
    }

  public:
    /**
    @param description description of the error
    @param regex the expression
    @param index place of the error in the expression, or -1 when it is not
    known
    */
    PatternSyntaxException(const java::String &description, const java::String &regex, int index) :
        java::IllegalArgumentException(makeMessage(description, regex, index)),
        description(description),
        pattern(regex),
        index(index)
    {
    }

    virtual ~PatternSyntaxException() {}

    int getIndex() const { return index; }
    const java::String &getDescription() const { return description; }
    const java::String &getPattern() const { return pattern; }
};

}
}
}

#endif
