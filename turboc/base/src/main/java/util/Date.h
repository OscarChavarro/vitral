#ifndef __JAVA_DATE__
#define __JAVA_DATE__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/Objects.h"

/**
Emulation of `java.util.Date`: an instant, in milliseconds since the start of
1970 (UTC).

C++ port note: in Turbo C++ 3.0 `long long` has 32 bits, where only the first
days of 1970 fit.
*/
class Date {
  private:
    long long time;

  public:
    /**
    The present instant.
    */
    Date();
    explicit Date(long long time) : time(time) {}

    long long getTime() const { return time; }
    void setTime(long long time) { this->time = time; }

    BOOLEAN before(const Date &other) const { return time < other.time; }
    BOOLEAN after(const Date &other) const { return time > other.time; }

    /**
    @return -1, 0 or 1 when this instant is before, equal to or after the other
    */
    int compareTo(const Date &other) const { return time < other.time ? -1 : (time > other.time ? 1 : 0); }

    BOOLEAN equals(const Date &other) const { return time == other.time; }

    /// @return a number of 32 bits (see `Objects`)
    long
    hashCode() const
    {
        return vsdkHashCode(time);
    }
};

#endif
