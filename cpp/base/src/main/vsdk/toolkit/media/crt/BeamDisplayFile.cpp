#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/media/crt/BeamDisplayFile.h"

long BeamDisplayFile::nextId = 1;

BeamDisplayFile::BeamDisplayFile()
    : id(nextId++), duration(0.0), moveCount(0), traceLength(0.0)
{
}

long
BeamDisplayFile::getId() const
{
    return id;
}

java::ArrayList<BeamSegment> &
BeamDisplayFile::getSegments()
{
    return segments;
}

const java::ArrayList<BeamSegment> &
BeamDisplayFile::getSegments() const
{
    return segments;
}

double
BeamDisplayFile::getDuration() const
{
    return duration;
}

void
BeamDisplayFile::setDuration(double inDuration)
{
    duration = inDuration;
}

int
BeamDisplayFile::getMoveCount() const
{
    return moveCount;
}

void
BeamDisplayFile::setMoveCount(int count)
{
    moveCount = count;
}

double
BeamDisplayFile::getTraceLength() const
{
    return traceLength;
}

void
BeamDisplayFile::setTraceLength(double length)
{
    traceLength = length;
}

bool
BeamDisplayFile::findRange(double windowStart, double windowEnd,
    long int &outFirst, long int &outCount) const
{
    const long int n = segments.size();
    if (n == 0 || windowEnd < windowStart) {
        return false;
    }
    // First segment still lit at windowStart: endTime >= windowStart
    long int low = 0;
    long int high = n;
    while (low < high) {
        const long int middle = (low + high) / 2;
        if (static_cast<double>(segments.get(middle).endTime) < windowStart) {
            low = middle + 1;
        }
        else {
            high = middle;
        }
    }
    const long int first = low;
    // One past the last segment already lit at windowEnd: startTime - dwell <= windowEnd
    low = first;
    high = n;
    while (low < high) {
        const long int middle = (low + high) / 2;
        const BeamSegment &s = segments.get(middle);
        if (static_cast<double>(s.startTime) - static_cast<double>(s.dwell) <= windowEnd) {
            low = middle + 1;
        }
        else {
            high = middle;
        }
    }
    if (low <= first) {
        return false;
    }
    outFirst = first;
    outCount = low - first;
    return true;
}
