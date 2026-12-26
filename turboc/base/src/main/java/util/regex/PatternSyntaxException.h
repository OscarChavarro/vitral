#ifndef __PATTERN_SYNTAX_EXCEPTION__
#define __PATTERN_SYNTAX_EXCEPTION__

#include "java/lang/IllegalArgumentException.h"

/**
Emulation of `java.util.regex.PatternSyntaxException`: an error in a regular
expression.
*/
class PatternSyntaxException : public IllegalArgumentException {
  private:
    String description;
    String pattern;
    int index;

    static String
    makeMessage(const String &description, const String &regex, int index)
    {
        String message(description);
        if ( index >= 0 ) {
            message += " near index ";
            message += String::valueOf(index);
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
    PatternSyntaxException(const String &description, const String &regex, int index) :
        IllegalArgumentException(makeMessage(description, regex, index)),
        description(description),
        pattern(regex),
        index(index)
    {
    }

    virtual ~PatternSyntaxException() {}

    int getIndex() const { return index; }
    const String &getDescription() const { return description; }
    const String &getPattern() const { return pattern; }
};

#endif
