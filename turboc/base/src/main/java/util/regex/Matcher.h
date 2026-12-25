#ifndef __MATCHER__
#define __MATCHER__

#include <stddef.h>
#include <regex.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/memoryManagement/SharedPointer.h"


/**
Compiled POSIX expression shared by a `Pattern` and its matchers, with the
POSIX group that corresponds to each Java capturing group.
*/
class _CompiledExpression {
  private:
    _CompiledExpression(const _CompiledExpression &other);
    _CompiledExpression &operator=(const _CompiledExpression &other);

  private:
    regex_t expression;
    /// Index 0 is the whole match, then one entry per Java group
    ArrayList<int> posixGroupOfJavaGroup;

  public:
    /**
    @param javaRegexRef expression in Java syntax
    @throws IllegalArgumentException if it is not valid
    */
    /// BORROW: `javaRegexRef`: valid during the call; never deleted here.
    explicit _CompiledExpression(const char *javaRegexRef);
    ~_CompiledExpression();

    const regex_t &getExpression() const { return expression; }
    regex_t &getExpression() { return expression; }
    const ArrayList<int> &getPosixGroupOfJavaGroup() const { return posixGroupOfJavaGroup; }
    ArrayList<int> &getPosixGroupOfJavaGroup() { return posixGroupOfJavaGroup; }
};

/**
Emulation of `java.util.regex.Matcher`: finds the successive matches of a
`Pattern` over a text.
*/
class Matcher {
  private:
    SharedPointer<_CompiledExpression> expression;
    String input;
    ArrayList<regmatch_t> match;
    size_t searchFrom;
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
