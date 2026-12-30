#include "java/lang/StringBuilder.h"
#include "java/util/ArrayList.txx"
#include "java/util/regex/PatternSyntaxException.h"
#include "java/util/regex/_CompiledExpression.h"

namespace java {
namespace util {
namespace regex {

/**
Appends the POSIX bracket expression contents for a Java class escape
(`\\s`, `\\d`, `\\w`), or returns false if `escape` is not one of them.
*/
static bool
appendClassContents(char escape, java::StringBuilder &out)
{
    switch ( escape ) {
      case 's':
        out.append("[:space:]");
        return true;
      case 'd':
        out.append("0-9");
        return true;
      case 'w':
        out.append("[:alnum:]_");
        return true;
      default:
        return false;
    }
}

/**
Translates a Java expression to POSIX extended syntax.
@param javaRegexRef expression in Java syntax
@param out POSIX expression
@param posixGroupOfJavaGroup receives the POSIX group of each Java
capturing group (index 0 is the whole match)
*/
/// BORROW: `javaRegexRef`: valid during the call; never deleted here.
static void
translate(const char *javaRegexRef, java::StringBuilder &out,
          java::ArrayList<int> &posixGroupOfJavaGroup)
{
    int posixGroups = 0;
    posixGroupOfJavaGroup.clear();
    posixGroupOfJavaGroup.add(0);

    for ( int i = 0; javaRegexRef[i] != '\0'; i++ ) {
        char c = javaRegexRef[i];
        if ( c == '\\' && javaRegexRef[i + 1] != '\0' ) {
            char next = javaRegexRef[++i];
            java::StringBuilder contents;
            if ( appendClassContents(next, contents) ) {
                out.append("[").append(contents.toString()).append("]");
            }
            else if ( next == 'S' || next == 'D' || next == 'W' ) {
                appendClassContents((char)(next - 'A' + 'a'), contents);
                out.append("[^").append(contents.toString()).append("]");
            }
            else if ( next == 'n' ) {
                out.append('\n');
            }
            else if ( next == 't' ) {
                out.append('\t');
            }
            else if ( next == 'r' ) {
                out.append('\r');
            }
            else {
                out.append('\\');
                out.append(next);
            }
        }
        else if ( c == '[' ) {
            // Bracket expression: POSIX takes backslashes literally
            out.append('[');
            i++;
            if ( javaRegexRef[i] == '^' ) {
                out.append('^');
                i++;
            }
            bool first = true;
            for ( ; javaRegexRef[i] != '\0' && (first || javaRegexRef[i] != ']');
                  i++ ) {
                first = false;
                char member = javaRegexRef[i];
                if ( member == '\\' && javaRegexRef[i + 1] != '\0' ) {
                    char next = javaRegexRef[++i];
                    if ( !appendClassContents(next, out) ) {
                        if ( next == 'n' ) {
                            out.append('\n');
                        }
                        else if ( next == 't' ) {
                            out.append('\t');
                        }
                        else if ( next == 'r' ) {
                            out.append('\r');
                        }
                        else {
                            out.append(next);
                        }
                    }
                }
                else {
                    out.append(member);
                }
            }
            if ( javaRegexRef[i] == '\0' ) {
                // Without its end: `_PosixExpression` rejects it, as Java does
                break;
            }
            out.append(']');
        }
        else if ( c == '(' ) {
            posixGroups++;
            if ( javaRegexRef[i + 1] == '?' && javaRegexRef[i + 2] == ':' ) {
                i += 2;
            }
            else {
                posixGroupOfJavaGroup.add(posixGroups);
            }
            out.append('(');
        }
        else {
            out.append(c);
        }
    }
}

_CompiledExpression::_CompiledExpression(const java::String &javaRegex) :
    references(1), expression(), posixGroupOfJavaGroup()
{
    java::StringBuilder out;
    translate(javaRegex.c_str(), out, posixGroupOfJavaGroup);
    const java::String posixRegex = out.toString();
    /// BORROW: string constant; never deleted here.
    const char *problemRef = expression.compile(posixRegex.c_str(), posixRegex.length());
    if ( problemRef != nullptr ) {
        throw PatternSyntaxException(java::String("Invalid regular expression: ") + problemRef, javaRegex, -1);
    }
}

_CompiledExpression::~_CompiledExpression()
{
}

void
_CompiledExpression::retain()
{
    references.incrementAndGet();
}

void
_CompiledExpression::release()
{
    if ( references.decrementAndGet() == 0 ) {
        delete this;
    }
}

}
}
}
