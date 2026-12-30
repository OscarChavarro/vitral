#ifndef __JAVA_POSIX_PATH__
#define __JAVA_POSIX_PATH__

#include "java/util/regex/_PosixGroups.h"

namespace java {
namespace util {
namespace regex {

/**
A path of the automaton of an expression that is not tried yet: its last state,
and the groups before it.
*/
class _PosixPath final {
  private:
    int state;
    int position;
    _PosixGroups groups;

  public:
    _PosixPath() : state(0), position(0), groups() {}
    _PosixPath(int state, int position, const _PosixGroups &groups) :
        state(state), position(position), groups(groups)
    {
    }

    int getState() const { return state; }
    int getPosition() const { return position; }
    void setPosition(int newPosition) { position = newPosition; }
    const _PosixGroups &getGroups() const { return groups; }
    _PosixGroups &getGroups() { return groups; }

    bool
    equals(const _PosixPath &other) const
    {
        return state == other.state && position == other.position && groups.equals(other.groups);
    }

    int
    hashCode() const
    {
        return (int)(31 * (31 * (unsigned int)groups.hashCode() + (unsigned int)state) + (unsigned int)position);
    }
};

}
}
}

#endif
