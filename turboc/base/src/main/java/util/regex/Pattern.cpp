#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/StringBuilder.h"
#include "java/util/regex/Matcher.h"
#include "java/util/regex/Pattern.h"
#include "java/util/regex/_CompiledExpression.h"

Pattern::Pattern(const String &regex) :
    patternText(regex),
    expression(new _CompiledExpression(regex))
{
}

Pattern
Pattern::compile(const String &regex)
{
    return Pattern(regex);
}

String
Pattern::quote(const String &text)
{
    /// BORROW: string constant; valid in this function; never deleted here.
    static const char *specialRef = "\\^$.|?*+()[]{}";
    StringBuilder quoted;
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char *sourceRef = text.c_str();

    for ( int i = 0; sourceRef[i] != '\0'; i++ ) {
        /// BORROW: `specialRef`; valid in this function; never deleted here.
        for ( const char *sRef = specialRef; *sRef != '\0'; sRef++ ) {
            if ( *sRef == sourceRef[i] ) {
                quoted.append('\\');
                break;
            }
        }
        quoted.append(sourceRef[i]);
    }
    return quoted.toString();
}

// A matcher over the compiled expression of a pattern
class PatternMatcher : public Matcher {
  public:
    PatternMatcher(const SharedPointer<_CompiledExpression> &compiled,
                   const String &text) :
        Matcher(compiled, text)
    {
    }
};

Matcher
Pattern::matcher(const String &input) const
{
    return PatternMatcher(expression, input);
}

const String &
Pattern::pattern() const
{
    return patternText;
}
