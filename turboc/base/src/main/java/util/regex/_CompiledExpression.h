#ifndef __JAVA_COMPILED_EXPRESSION__
#define __JAVA_COMPILED_EXPRESSION__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/regex/_PosixExpression.h"

/**
Compiled POSIX expression shared by a `Pattern` and its matchers, with the
POSIX group that corresponds to each Java capturing group.
*/
class _CompiledExpression {
  private:
    _CompiledExpression(const _CompiledExpression &other);
    _CompiledExpression &operator=(const _CompiledExpression &other);

    _PosixExpression expression;
    /// Index 0 is the whole match, then one entry per Java group
    ArrayList<int> posixGroupOfJavaGroup;

  public:
    /**
    @param javaRegex expression in Java syntax
    @throws PatternSyntaxException if it is not valid
    */
    explicit _CompiledExpression(const String &javaRegex);

    const _PosixExpression &getExpression() const { return expression; }
    const ArrayList<int> &getPosixGroupOfJavaGroup() const { return posixGroupOfJavaGroup; }
};

#endif
