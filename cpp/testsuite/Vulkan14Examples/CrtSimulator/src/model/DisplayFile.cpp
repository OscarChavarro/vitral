#include "java/util/ArrayList.txx"

#include "model/DisplayFile.h"

long DisplayFile::nextId = 1;

DisplayFile::DisplayFile()
    : id(nextId++), duration(0.0), moveCount(0), traceLength(0.0)
{
}

long
DisplayFile::getId() const
{
    return id;
}

java::ArrayList<BeamSegment> &
DisplayFile::getSegments()
{
    return segments;
}

const java::ArrayList<BeamSegment> &
DisplayFile::getSegments() const
{
    return segments;
}

double
DisplayFile::getDuration() const
{
    return duration;
}

void
DisplayFile::setDuration(double inDuration)
{
    duration = inDuration;
}

int
DisplayFile::getMoveCount() const
{
    return moveCount;
}

void
DisplayFile::setMoveCount(int count)
{
    moveCount = count;
}

double
DisplayFile::getTraceLength() const
{
    return traceLength;
}

void
DisplayFile::setTraceLength(double length)
{
    traceLength = length;
}

bool
DisplayFile::findRange(double windowStart, double windowEnd,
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
