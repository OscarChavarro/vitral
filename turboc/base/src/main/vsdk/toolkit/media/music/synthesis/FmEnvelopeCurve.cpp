#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/media/music/synthesis/FmEnvelopeCurve.h"
#include "vsdk/toolkit/media/music/synthesis/FmOperator.h"
#include "vsdk/toolkit/media/music/synthesis/FmSynthesizerOperator.h"

/// The steps of a second: the envelopes of the chips change in milliseconds
static const int STEPS_PER_SECOND = 1000;

FmEnvelopeCurve::FmEnvelopeCurve(const FmOperator &data, double frequency, double pressed, double released, int points)
{
    int i;

    FmSynthesizerOperator monitored;
    monitored.start(data, STEPS_PER_SECOND, frequency);
    const int release = (int)Math::round(pressed * STEPS_PER_SECOND);
    const int steps = (int)Math::round((pressed + released) * STEPS_PER_SECOND);
    for (i = 0; i <= steps && losses.size() < points; i++)
    {
        if (i == release)
        {
            monitored.release();
        }
        while (losses.size() < points && (long)losses.size() * steps <= (long)i * (points - 1))
        {
            losses.add(monitored.getLoss());
        }
        monitored.startBlock(1, 0.0);
    }
}

int FmEnvelopeCurve::getPointCount() const
{
    return (int)losses.size();
}

double FmEnvelopeCurve::getLoss(int point) const
{
    return losses.get(point);
}
