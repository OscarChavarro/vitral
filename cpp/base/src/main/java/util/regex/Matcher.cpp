#include "java/lang/IllegalStateException.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/util/ArrayList.txx"
#include "java/util/regex/Matcher.h"
#include "java/util/regex/_CompiledExpression.h"

namespace java {
namespace util {
namespace regex {

Matcher::Matcher(_CompiledExpression *expressionRef,
                 const java::String &input) :
    expressionRef(expressionRef), input(input), match(), searchFrom(0),
    matched(false)
{
    expressionRef->retain();
    for ( int i = 0; i <= expressionRef->getExpression().getNumberOfGroups(); i++ ) {
        match.add(_PosixMatch());
    }
}

Matcher::Matcher(const Matcher &other) :
    expressionRef(other.expressionRef), input(other.input), match(other.match),
    searchFrom(other.searchFrom), matched(other.matched)
{
    expressionRef->retain();
}

Matcher &
Matcher::operator=(const Matcher &other)
{
    if ( expressionRef != other.expressionRef ) {
        other.expressionRef->retain();
        expressionRef->release();
        expressionRef = other.expressionRef;
    }
    input = other.input;
    match = other.match;
    searchFrom = other.searchFrom;
    matched = other.matched;
    return *this;
}

Matcher::~Matcher()
{
    expressionRef->release();
}

bool
Matcher::find()
{
    if ( searchFrom > input.length() ) {
        matched = false;
        return false;
    }
    matched = expressionRef->getExpression().execute(input.c_str() + searchFrom, input.length() - searchFrom,
                                                     searchFrom == 0, match);
    if ( !matched ) {
        searchFrom = input.length() + 1;
        return false;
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
    return true;
}

bool
Matcher::matches()
{
    searchFrom = input.length() + 1;
    matched = expressionRef->getExpression().execute(input.c_str(), input.length(), true, match) &&
        match.get(0).getBegin() == 0 && match.get(0).getEnd() == input.length();
    return matched;
}

java::String
Matcher::group(int group) const
{
    if ( !matched ) {
        throw java::IllegalStateException("No match found");
    }
    if ( group < 0 || group > groupCount() ) {
        throw java::IndexOutOfBoundsException(java::String("No group ") + java::String::valueOf(group));
    }
    const _PosixMatch &part = match.get(expressionRef->getPosixGroupOfJavaGroup().get(group));
    if ( part.getBegin() < 0 ) {
        return java::String("");
    }
    return input.substring(part.getBegin(), part.getEnd());
}

java::String
Matcher::group() const
{
    return group(0);
}

int
Matcher::groupCount() const
{
    return ((int)(expressionRef->getPosixGroupOfJavaGroup().size())) - 1;
}

int
Matcher::start() const
{
    if ( !matched ) {
        throw java::IllegalStateException("No match found");
    }
    return match.get(0).getBegin();
}

int
Matcher::end() const
{
    if ( !matched ) {
        throw java::IllegalStateException("No match found");
    }
    return match.get(0).getEnd();
}

}
}
}
