#ifndef __JAVA_COMPILED_EXPRESSION__
#define __JAVA_COMPILED_EXPRESSION__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/concurrent/atomic/AtomicLong.h"
#include "java/util/regex/_PosixExpression.h"

namespace java {
namespace util {
namespace regex {

/**
Compiled POSIX expression shared by a `Pattern` and its matchers, with the
POSIX group that corresponds to each Java capturing group. It counts its
references (patterns and matchers) and is deleted by the last one released.
*/
class _CompiledExpression final {
  private:
    java::AtomicLong references;
    _PosixExpression expression;
    /// Index 0 is the whole match, then one entry per Java group
    java::ArrayList<int> posixGroupOfJavaGroup;

    ~_CompiledExpression();

  public:

    /**
    @param javaRegex expression in Java syntax
    @throws PatternSyntaxException if it is not valid
    */
    explicit _CompiledExpression(const java::String &javaRegex);
    _CompiledExpression(const _CompiledExpression &) = delete;
    _CompiledExpression &operator=(const _CompiledExpression &) = delete;

    void
    retain();

    /**
    Drops one reference; the last one deletes the expression.
    */
    void
    release();

    const _PosixExpression &getExpression() const { return expression; }
    const java::ArrayList<int> &getPosixGroupOfJavaGroup() const { return posixGroupOfJavaGroup; }
};

}
}
}

#endif
