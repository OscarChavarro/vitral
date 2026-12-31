#include <cstring>

#include "java/lang/StringBuilder.h"
#include "java/util/ArrayList.txx"
#include "java/util/regex/PatternSyntaxException.h"
#include "java/util/regex/_CompiledExpression.h"

namespace java {
namespace util {
namespace regex {

/**
Appends the members of the POSIX bracket expression of a Java class escape
(`\\s`, `\\d`, `\\w` and their opposites), or returns false if `escape` is not
one of them.
*/
static bool
appendClassContents(char escape, java::StringBuilder &out)
{
    switch ( escape ) {
      case 's':
        out.append("[:space:]");
        return true;
      case 'S':
        out.append("\x01-\x08\x0E-\x1F!-\xFF");
        return true;
      case 'd':
        out.append("0-9");
        return true;
      case 'D':
        out.append("\x01-/:-\xFF");
        return true;
      case 'w':
        out.append("[:alnum:]_");
        return true;
      case 'W':
        out.append("\x01-/:-@[-^`{-\xFF");
        return true;
      default:
        return false;
    }
}

/**
Appends the character of a Java escape (`\\n`, `\\t`, ...), or returns false if
`escape` is not one of them.
*/
static bool
appendControlCharacter(char escape, java::StringBuilder &out)
{
    /// BORROW: string constant; never deleted here.
    static const char *const escapesRef = "ntrfae";
    /// BORROW: string constant; never deleted here.
    static const char *const charactersRef = "\n\t\r\f\a\x1B";
    /// BORROW: place in `escapesRef`; never deleted here.
    const char *placeRef = std::strchr(escapesRef, escape);
    if ( placeRef == nullptr ) {
        return false;
    }
    out.append(charactersRef[placeRef - escapesRef]);
    return true;
}

/**
An escape without a meaning is an error in Java, or something that this layer
does not have.
*/
static void
checkLiteralEscape(char escape, const java::String &javaRegex, int index)
{
    if ( (escape >= 'a' && escape <= 'z') || (escape >= 'A' && escape <= 'Z') || escape == '0' ) {
        throw PatternSyntaxException("Illegal/unsupported escape sequence", javaRegex, index);
    }
}

/**
Appends the POSIX form of a Java escape out of a bracket expression.
@param index place of the character after the backslash
*/
static void
translateEscape(const java::String &javaRegex, int index, const java::ArrayList<int> &posixGroupOfJavaGroup,
                java::StringBuilder &out)
{
    const char escape = javaRegex.charAt(index);
    java::StringBuilder contents;
    if ( appendClassContents(escape, contents) ) {
        out.append("[").append(contents.toString()).append("]");
    }
    else if ( appendControlCharacter(escape, out) ) {
        return;
    }
    else if ( escape == 'b' || escape == 'B' ) {
        out.append('\\').append(escape);
    }
    else if ( escape == 'A' ) {
        out.append("\\`");
    }
    else if ( escape == 'z' ) {
        out.append("\\'");
    }
    else if ( escape == '<' || escape == '>' || escape == '`' || escape == '\'' ) {
        // Without a backslash, that makes an anchor of them in POSIX
        out.append(escape);
    }
    else if ( escape >= '1' && escape <= '9' && escape - '0' < posixGroupOfJavaGroup.size() ) {
        out.append('\\').append(posixGroupOfJavaGroup.get(escape - '0'));
    }
    else {
        checkLiteralEscape(escape, javaRegex, index);
        out.append('\\').append(escape);
    }
}

/**
Appends the POSIX form of a Java escape inside a bracket expression, where POSIX
takes backslashes literally.
@param index place of the character after the backslash
*/
static void
translateBracketEscape(const java::String &javaRegex, int index, java::StringBuilder &out)
{
    const char escape = javaRegex.charAt(index);
    if ( appendClassContents(escape, out) || appendControlCharacter(escape, out) ) {
        return;
    }
    checkLiteralEscape(escape, javaRegex, index);
    if ( escape == ']' || escape == '[' || escape == '^' || escape == '-' ) {
        // As a collating symbol it has no special meaning
        out.append("[.").append(escape).append(".]");
    }
    else {
        out.append(escape);
    }
}

/**
Translates a Java expression to POSIX extended syntax.
@param javaRegex expression in Java syntax
@param out POSIX expression
@param posixGroupOfJavaGroup receives the POSIX group of each Java
capturing group (index 0 is the whole match)
*/
static void
translate(const java::String &javaRegex, java::StringBuilder &out, java::ArrayList<int> &posixGroupOfJavaGroup)
{
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char *javaRegexRef = javaRegex.c_str();
    int posixGroups = 0;
    int openGroups = 0;
    posixGroupOfJavaGroup.clear();
    posixGroupOfJavaGroup.add(0);

    for ( int i = 0; javaRegexRef[i] != '\0'; i++ ) {
        char c = javaRegexRef[i];
        if ( c == '\\' && javaRegexRef[i + 1] != '\0' ) {
            i++;
            translateEscape(javaRegex, i, posixGroupOfJavaGroup, out);
        }
        else if ( c == '[' ) {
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
                if ( javaRegexRef[i] == '\\' && javaRegexRef[i + 1] != '\0' ) {
                    i++;
                    translateBracketEscape(javaRegex, i, out);
                }
                else {
                    out.append(javaRegexRef[i]);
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
            openGroups++;
            if ( javaRegexRef[i + 1] == '?' && javaRegexRef[i + 2] == ':' ) {
                i += 2;
            }
            else {
                posixGroupOfJavaGroup.add(posixGroups);
            }
            out.append('(');
        }
        else if ( c == ')' ) {
            if ( openGroups == 0 ) {
                // A normal character in POSIX
                throw PatternSyntaxException("Unmatched closing ')'", javaRegex, i - 1);
            }
            openGroups--;
            out.append(')');
        }
        else if ( c == '.' ) {
            // Not the ends of line, as in Java
            out.append("[^\n\r]");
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
    translate(javaRegex, out, posixGroupOfJavaGroup);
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
