#ifndef __TIME_STATISTICS__
#define __TIME_STATISTICS__

#include "jackson/databind/JsonNode.h"
#include "java/util/ArrayList.txx"

/**
What several measures of the same time say of it, in nanoseconds
*/
class TimeStatistics
{
  private:
    java::ArrayList<double> values;

  public:
    TimeStatistics();
    void add(double nanoseconds);

    /**
    An object with the smallest, the median, the mean, the largest and the
    standard deviation; only the count when there are none
    */
    jackson::databind::JsonNode toJson() const;
};

#endif
