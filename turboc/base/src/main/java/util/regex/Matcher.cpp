#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/IllegalStateException.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/util/regex/Matcher.h"
#include "java/util/regex/_CompiledExpression.h"

Matcher::Matcher(const SharedPointer<_CompiledExpression> &expression,
                 const String &input) :
    expression(expression), input(input), match(), searchFrom(0),
    matched(FALSE)
{
    for ( int i = 0; i <= this->expression->getExpression().getNumberOfGroups(); i++ ) {
        match.add(_PosixMatch());
    }
}

BOOLEAN
Matcher::find()
{
    if ( searchFrom > input.length() ) {
        matched = FALSE;
        return FALSE;
    }
    matched = expression->getExpression().execute(input.c_str() + searchFrom, input.length() - searchFrom,
                                                  searchFrom == 0, match);
    if ( !matched ) {
        searchFrom = input.length() + 1;
        return FALSE;
    }
    // Offsets are relative to the start of the search
    for ( long i = 0; i < match.size(); i++ ) {
        const _PosixMatch part = match.get(i);
        if ( part.getBegin() >= 0 ) {
            match.set(i, _PosixMatch(part.getBegin() + searchFrom, part.getEnd() + searchFrom));
        }
    }
    const _PosixMatch &whole = match.get(0);
    // An empty match advances one character, as Java does
    searchFrom = whole.getEnd() > whole.getBegin() ? whole.getEnd() : whole.getEnd() + 1;
    return TRUE;
}

BOOLEAN
Matcher::matches()
{
    searchFrom = input.length() + 1;
    matched = expression->getExpression().execute(input.c_str(), input.length(), TRUE, match) &&
        match.get(0).getBegin() == 0 && match.get(0).getEnd() == input.length();
    return matched;
}

String
Matcher::group(int group) const
{
    if ( !matched ) {
        throw IllegalStateException("No match found");
    }
    if ( group < 0 || group > groupCount() ) {
        throw IndexOutOfBoundsException(String("No group ") + String::valueOf(group));
    }
    const _PosixMatch &part = match.get(expression->getPosixGroupOfJavaGroup().get(group));
    if ( part.getBegin() < 0 ) {
        return String("");
    }
    return input.substring(part.getBegin(), part.getEnd());
}

String
Matcher::group() const
{
    return group(0);
}

int
Matcher::groupCount() const
{
    return ((int)(expression->getPosixGroupOfJavaGroup().size())) - 1;
}

int
Matcher::start() const
{
    if ( !matched ) {
        throw IllegalStateException("No match found");
    }
    return match.get(0).getBegin();
}

int
Matcher::end() const
{
    if ( !matched ) {
        throw IllegalStateException("No match found");
    }
    return match.get(0).getEnd();
}

