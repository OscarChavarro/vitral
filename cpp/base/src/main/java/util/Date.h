#ifndef __JAVA_DATE__
#define __JAVA_DATE__

namespace java {

/**
Emulation of `java.util.Date`: an instant, in milliseconds since the start of
1970 (UTC).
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

    bool before(const Date &other) const { return time < other.time; }
    bool after(const Date &other) const { return time > other.time; }

    /**
    @return -1, 0 or 1 when this instant is before, equal to or after the other
    */
    int compareTo(const Date &other) const { return time < other.time ? -1 : (time > other.time ? 1 : 0); }

    bool equals(const Date &other) const { return time == other.time; }

    int
    hashCode() const
    {
        const unsigned long long bits = static_cast<unsigned long long>(time);
        return static_cast<int>(static_cast<unsigned int>(bits ^ (bits >> 32)));
    }
};

}

#endif
