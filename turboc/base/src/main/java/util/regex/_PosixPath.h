#ifndef __JAVA_POSIX_PATH__
#define __JAVA_POSIX_PATH__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/regex/_PosixGroups.h"

/**
A path of the automaton of an expression that is not tried yet: its last state,
and the groups before it.
*/
class _PosixPath {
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

    BOOLEAN
    equals(const _PosixPath &other) const
    {
        return state == other.state && position == other.position && groups.equals(other.groups);
    }

    long
    hashCode() const
    {
        const unsigned long hash = 31 * (unsigned long)groups.hashCode() + (unsigned long)state;
        return vsdkJavaInt(31 * hash + (unsigned long)position);
    }
};

/** Equality of two values (see vsdkEquals in Objects.h) */
inline BOOLEAN
vsdkEquals(const _PosixPath &a, const _PosixPath &b)
{
    return a.equals(b);
}

/** Hash of a key (see vsdkHashCode in Objects.h) */
inline long
vsdkHashCode(const _PosixPath &value)
{
    return value.hashCode();
}

#endif
