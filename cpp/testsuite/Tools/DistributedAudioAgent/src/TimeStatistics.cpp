#include "TimeStatistics.h"

#include "java/lang/Math.h"

using jackson::databind::JsonNode;

TimeStatistics::TimeStatistics() : values()
{
}

// They are kept in order
void TimeStatistics::add(double nanoseconds)
{
    long place = values.size();
    values.add(nanoseconds);
    while (place > 0 && values.get(place - 1) > nanoseconds)
    {
        values.set(place, values.get(place - 1));
        place--;
    }
    values.set(place, nanoseconds);
}

JsonNode TimeStatistics::toJson() const
{
    const long size = values.size();
    JsonNode result = JsonNode::newObject();
    result.put("count", JsonNode::newIntegralNumber(size));
    if (size == 0)
    {
        return result;
    }
    double sum = 0.0;
    for (long i = 0; i < size; i++)
    {
        sum += values.get(i);
    }
    const double mean = sum / static_cast<double>(size);
    double squares = 0.0;
    for (long i = 0; i < size; i++)
    {
        squares += (values.get(i) - mean) * (values.get(i) - mean);
    }
    const double median = (values.get((size - 1) / 2) + values.get(size / 2)) / 2.0;
    const double deviation = size > 1 ? java::Math::sqrt(squares / static_cast<double>(size - 1)) : 0.0;
    result.put("minimum", JsonNode::newIntegralNumber(java::Math::round(values.get(0))));
    result.put("median", JsonNode::newIntegralNumber(java::Math::round(median)));
    result.put("mean", JsonNode::newIntegralNumber(java::Math::round(mean)));
    result.put("maximum", JsonNode::newIntegralNumber(java::Math::round(values.get(size - 1))));
    result.put("deviation", JsonNode::newIntegralNumber(java::Math::round(deviation)));
    return result;
}
