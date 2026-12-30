#ifndef __MATCHER__
#define __MATCHER__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/regex/_PosixMatch.h"

namespace java {
namespace util {
namespace regex {

class _CompiledExpression;

/**
Emulation of `java.util.regex.Matcher`: finds the successive matches of a
`Pattern` over a text.
*/
class Matcher {
  private:
    /// SHARED: counted by its references: the one of this matcher is released in its destructor;
    /// the last one deletes it.
    _CompiledExpression *expressionRef;
    java::String input;
    java::ArrayList<_PosixMatch> match;
    int searchFrom;
    bool matched;

  protected:
    /**
    A matcher of the text, as `Pattern.matcher` gives it.
    @param expressionRef compiled expression; the matcher retains it
    */
    /// SHARED: `expressionRef`: expression counted by its references; this matcher takes one and
    /// releases it in the destructor.
    Matcher(_CompiledExpression *expressionRef, const java::String &input);

  public:
    Matcher(const Matcher &other);
    Matcher &operator=(const Matcher &other);
    ~Matcher();

    /**
    Finds the next match, after the previous one.
    @return true if one was found
    */
    bool
    find();

    /**
    @return true if the whole text matches
    */
    bool
    matches();

    /**
    @param group group number, 0 for the whole match
    @return the text of the group in the last match, empty if it did not
    take part in it (Java returns null)
    @throws java::IllegalStateException if there is no match (Java throws
    IllegalStateException)
    */
    java::String
    group(int group) const;

    /**
    @return the text of the last match
    */
    java::String
    group() const;

    /**
    @return the number of capturing groups of the pattern
    */
    int
    groupCount() const;

    /**
    @return the index of the start of the last match
    */
    int
    start() const;

    /**
    @return the index after the end of the last match
    */
    int
    end() const;
};

}
}
}

#endif
