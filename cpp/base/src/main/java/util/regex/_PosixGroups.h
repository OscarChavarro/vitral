#ifndef __JAVA_POSIX_GROUPS__
#define __JAVA_POSIX_GROUPS__

#include "java/util/ArrayList.h"
#include "java/util/regex/_PosixMatch.h"
#include "java/util/regex/_PosixState.h"

namespace java {
namespace util {
namespace regex {

/**
The groups found up to a state of the automaton of an expression.
*/
class _PosixGroups final {
  private:
    /// The first one is not used: it is the whole match
    java::ArrayList<_PosixMatch> places;
    /// The ones after the last group that was not empty
    java::ArrayList<_PosixMatch> accepted;

  public:
    _PosixGroups() : places(), accepted() {}
    explicit _PosixGroups(int numberOfGroups);

    /**
    Changes them for a state at a position.
    */
    void update(const _PosixState &state, int position);
    const java::ArrayList<_PosixMatch> &getPlaces() const { return places; }
    bool equals(const _PosixGroups &other) const;
    int hashCode() const;
};

}
}
}

#endif
