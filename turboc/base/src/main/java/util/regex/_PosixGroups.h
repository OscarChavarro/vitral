#ifndef __JAVA_POSIX_GROUPS__
#define __JAVA_POSIX_GROUPS__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "java/util/regex/_PosixMatch.h"
#include "java/util/regex/_PosixState.h"

/**
The groups found up to a state of the automaton of an expression.
*/
class _PosixGroups {
  private:
    /// The first one is not used: it is the whole match
    ArrayList<_PosixMatch> places;
    /// The ones after the last group that was not empty
    ArrayList<_PosixMatch> accepted;

  public:
    _PosixGroups() : places(), accepted() {}
    explicit _PosixGroups(int numberOfGroups);

    /**
    Changes them for a state at a position.
    */
    void update(const _PosixState &state, int position);
    const ArrayList<_PosixMatch> &getPlaces() const { return places; }
    BOOLEAN equals(const _PosixGroups &other) const;
    long hashCode() const;
};

#endif
