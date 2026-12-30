#ifndef __JAVA_POSIX_MATCH__
#define __JAVA_POSIX_MATCH__

#include "vsdk/toolkit/common/VSDK.h"

/**
The place of a group in a text, or -1 when it did not take part in the match:
the `regmatch_t` of C.
*/
class _PosixMatch {
  private:
    int begin;
    int end;

  public:
    _PosixMatch() : begin(-1), end(-1) {}
    _PosixMatch(int begin, int end) : begin(begin), end(end) {}

    int getBegin() const { return begin; }

    /**
    @return the place after the last character
    */
    int getEnd() const { return end; }
    void setEnd(int position) { end = position; }
    BOOLEAN equals(const _PosixMatch &other) const { return begin == other.begin && end == other.end; }
};

/** Equality of two values (see vsdkEquals in Objects.h) */
inline BOOLEAN
vsdkEquals(const _PosixMatch &a, const _PosixMatch &b)
{
    return a.equals(b);
}

#endif
