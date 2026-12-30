#ifndef __MATCHER__
#define __MATCHER__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/regex/_CompiledExpression.h"
#include "java/util/regex/_PosixMatch.h"
#include "vsdk/toolkit/common/memoryManagement/SharedPointer.h"


/**
Emulation of `java.util.regex.Matcher`: finds the successive matches of a
`Pattern` over a text.
*/
class Matcher {
  private:
    SharedPointer<_CompiledExpression> expression;
    String input;
    ArrayList<_PosixMatch> match;
    int searchFrom;
    BOOLEAN matched;

  protected:
    /**
    A matcher of the text, as `Pattern.matcher` gives it.
    */
    Matcher(const SharedPointer<_CompiledExpression> &expression,
            const String &input);

  public:
    /**
    Finds the next match, after the previous one.
    @return true if one was found
    */
    BOOLEAN
    find();

    /**
    @return true if the whole text matches
    */
    BOOLEAN
    matches();

    /**
    @param group group number, 0 for the whole match
    @return the text of the group in the last match, empty if it did not
    take part in it (Java returns null)
    @throws IllegalStateException if there is no match
    */
    String
    group(int group) const;

    /**
    @return the text of the last match
    */
    String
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


#endif
