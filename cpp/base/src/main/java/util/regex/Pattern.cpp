#include "java/lang/StringBuilder.h"
#include "java/util/regex/Matcher.h"
#include "java/util/regex/Pattern.h"
#include "java/util/regex/_CompiledExpression.h"

namespace java {
namespace util {
namespace regex {

Pattern::Pattern(const java::String &regex) :
    patternText(regex),
    expressionRef(new _CompiledExpression(regex))
{
}

Pattern::Pattern(const Pattern &other) :
    patternText(other.patternText), expressionRef(other.expressionRef)
{
    expressionRef->retain();
}

Pattern &
Pattern::operator=(const Pattern &other)
{
    if ( expressionRef != other.expressionRef ) {
        other.expressionRef->retain();
        expressionRef->release();
        expressionRef = other.expressionRef;
    }
    patternText = other.patternText;
    return *this;
}

Pattern::~Pattern()
{
    expressionRef->release();
}

Pattern
Pattern::compile(const java::String &regex)
{
    return Pattern(regex);
}

java::String
Pattern::quote(const java::String &text)
{
    /// BORROW: string constant; valid in this function; never deleted here.
    static const char *specialRef = "\\^$.|?*+()[]{}";
    java::StringBuilder quoted;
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

Matcher
Pattern::matcher(const java::String &input) const
{
    // A matcher over the compiled expression of this pattern
    class PatternMatcher : public Matcher {
      public:
        /// SHARED: `compiledRef`: expression counted by its references; the matcher takes one and
        /// releases it in the destructor.
        PatternMatcher(_CompiledExpression *compiledRef, const java::String &text) :
            Matcher(compiledRef, text)
        {
        }
    };
    return PatternMatcher(expressionRef, input);
}

const java::String &
Pattern::pattern() const
{
    return patternText;
}

}
}
}
