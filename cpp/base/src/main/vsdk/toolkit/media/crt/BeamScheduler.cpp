#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/media/crt/BeamDisplayFile.h"
#include "vsdk/toolkit/media/crt/BeamScheduler.h"
#include "vsdk/toolkit/media/crt/CrtSettings.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/pseudoRandomNumberGeneration/SplitMix64Sequence.h"

/** End points closer than this (half heights) are the same point */
static const double SAME_POINT = 1.0e-5;
/** Direction change that makes the beam dwell at a corner */
static const double CORNER_COSINE = 0.9;

BeamScheduler::BeamScheduler()
    : aspectRatio(1.0), beamOrder(BeamOrder::GREEDY), twinkleSeed(1), writeSpeed(3000.0), moveSpeed(20000.0),
      settleTime(4.0e-6), dwellAfterMove(3.0e-6), cornerDwell(1.0e-6)
{
}

void
BeamScheduler::setAspectRatio(double inAspectRatio)
{
    aspectRatio = inAspectRatio > 0.0 ? inAspectRatio : 1.0;
}

void
BeamScheduler::setBeamOrder(BeamOrder::Value value)
{
    beamOrder = value;
}

void
BeamScheduler::configure(const CrtSettings &settings, DisplayModel::Value model)
{
    beamOrder = settings.getBeamOrder();
    twinkleSeed = settings.getTwinkleSeed();
    writeSpeed = settings.getWriteSpeed(model);
    moveSpeed = settings.getMoveSpeed();
    settleTime = settings.getSettleTime();
    dwellAfterMove = settings.getDwellAfterMove();
    cornerDwell = settings.getCornerDwell();
}

double
BeamScheduler::distance(double x0, double y0, double x1, double y1) const
{
    const double dx = (x1 - x0) * aspectRatio;
    const double dy = y1 - y0;
    return java::Math::sqrt(dx * dx + dy * dy);
}

long long
BeamScheduler::quantize(double x, double y) const
{
    const long long qx = static_cast<long long>(java::Math::floor(x / SAME_POINT + 0.5));
    const long long qy = static_cast<long long>(java::Math::floor(y / SAME_POINT + 0.5));
    return (qx << 32) ^ (qy & 0xffffffffLL);
}

void
BeamScheduler::selectVisible(const java::ArrayList<BeamLine> &lines,
    java::ArrayList<BeamLine> &outVisible) const
{
    outVisible.clear();
    for (long int i = 0; i < lines.size(); i++) {
        const BeamLine &l = lines.get(i);
        if (distance(l.startX, l.startY, l.endX, l.endY) > SAME_POINT && l.intensity > 0.0f) {
            outVisible.add(l);
        }
    }
}

void
BeamScheduler::orderInterlaced(const java::ArrayList<BeamLine> &pending,
    java::ArrayList<BeamLine> &outOrdered)
{
    outOrdered.clear();
    for (long int first = 0; first < BeamOrder::INTERLACE_STEP; first++) {
        for (long int i = first; i < pending.size(); i += BeamOrder::INTERLACE_STEP) {
            outOrdered.add(pending.get(i));
        }
    }
}

/** Shuffle of Fisher and Yates */
void
BeamScheduler::orderTwinkle(java::ArrayList<BeamLine> &lines) const
{
    SplitMix64Sequence random;
    random.startSequence(static_cast<unsigned>(twinkleSeed));
    for (long int i = lines.size() - 1; i > 0; i--) {
        const long int j =
            static_cast<long int>(random.nextUnitInterval() * static_cast<double>(i + 1));
        const BeamLine l = lines.get(i);
        lines.get(i) = lines.get(j);
        lines.get(j) = l;
    }
}

void
BeamScheduler::order(const java::ArrayList<BeamLine> &lines,
    java::ArrayList<BeamLine> &outOrdered) const
{
    java::ArrayList<BeamLine> visible;
    selectVisible(lines, visible);
    switch (beamOrder) {
    case BeamOrder::GIVEN:
        outOrdered = visible;
        break;
    case BeamOrder::INTERLACED:
        orderInterlaced(visible, outOrdered);
        break;
    case BeamOrder::TWINKLE:
        orderTwinkle(visible);
        outOrdered = visible;
        break;
    default:
        orderGreedy(visible, outOrdered);
        break;
    }
}

void
BeamScheduler::orderGreedy(const java::ArrayList<BeamLine> &pending,
    java::ArrayList<BeamLine> &outOrdered) const
{
    outOrdered.clear();
    const int n = static_cast<int>(pending.size());
    if (n == 0) {
        return;
    }

    // End points sorted by their quantized position: shared vertices are
    // found by binary search
    java::ArrayList<EndPoint> endPoints;
    endPoints.ensureCapacity(2 * n);
    for (int i = 0; i < n; i++) {
        EndPoint a;
        a.key = quantize(pending.get(i).startX, pending.get(i).startY);
        a.line = i;
        a.end = 0;
        endPoints.add(a);
        EndPoint b;
        b.key = quantize(pending.get(i).endX, pending.get(i).endY);
        b.line = i;
        b.end = 1;
        endPoints.add(b);
    }
    endPoints.sort([](const EndPoint &a, const EndPoint &b) -> bool {
        return a.key < b.key;
    });

    java::ArrayList<bool> used;
    used.ensureCapacity(n);
    for (int i = 0; i < n; i++) {
        used.add(false);
    }

    double x = -1.0;
    double y = 1.0;
    for (int done = 0; done < n; done++) {
        int chosen = -1;
        int chosenEnd = 0;

        // Continuation through a shared end point
        const long long key = quantize(x, y);
        long int low = 0;
        long int high = endPoints.size();
        while (low < high) {
            const long int middle = (low + high) / 2;
            if (endPoints.get(middle).key < key) {
                low = middle + 1;
            }
            else {
                high = middle;
            }
        }
        for (long int i = low; i < endPoints.size() && endPoints.get(i).key == key; i++) {
            if (!used.get(endPoints.get(i).line)) {
                chosen = endPoints.get(i).line;
                chosenEnd = endPoints.get(i).end;
                break;
            }
        }

        // Otherwise a blanked jump to the nearest free end point
        if (chosen < 0) {
            double best = 1.0e30;
            for (int i = 0; i < n; i++) {
                if (used.get(i)) {
                    continue;
                }
                const BeamLine &l = pending.get(i);
                const double d0 = distance(x, y, l.startX, l.startY);
                const double d1 = distance(x, y, l.endX, l.endY);
                if (d0 < best) {
                    best = d0;
                    chosen = i;
                    chosenEnd = 0;
                }
                if (d1 < best) {
                    best = d1;
                    chosen = i;
                    chosenEnd = 1;
                }
            }
        }

        used.get(chosen) = true;
        BeamLine l = pending.get(chosen);
        if (chosenEnd == 1) {
            BeamLine reversed(l.endX, l.endY, l.startX, l.startY, l.intensity);
            l = reversed;
        }
        outOrdered.add(l);
        x = l.endX;
        y = l.endY;
    }
}

BeamDisplayFile *
BeamScheduler::schedule(const java::ArrayList<BeamLine> &lines,
    bool closedPass) const
{
    java::ArrayList<BeamLine> ordered;
    order(lines, ordered);

    BeamDisplayFile *file = new BeamDisplayFile();
    java::ArrayList<BeamSegment> &segments = file->getSegments();
    segments.ensureCapacity(ordered.size());

    double t = 0.0;
    double x = 0.0;
    double y = 0.0;
    double previousDx = 0.0;
    double previousDy = 0.0;
    double traceLength = 0.0;
    int moves = 0;
    for (long int i = 0; i < ordered.size(); i++) {
        const BeamLine &l = ordered.get(i);
        const double length = distance(l.startX, l.startY, l.endX, l.endY);
        const double dx = (l.endX - l.startX) * aspectRatio / length;
        const double dy = (l.endY - l.startY) / length;

        double dwell = 0.0;
        if (i == 0) {
            // The pass starts with the beam already on its first point
            // (refresh: it came back there at the end of the previous one)
            dwell = dwellAfterMove;
        }
        else {
            const double gap = distance(x, y, l.startX, l.startY);
            if (gap > SAME_POINT) {
                t += settleTime + gap / moveSpeed;
                dwell = dwellAfterMove;
                moves++;
            }
            else if (dx * previousDx + dy * previousDy < CORNER_COSINE) {
                dwell = cornerDwell;
            }
        }
        t += dwell;

        BeamSegment s;
        s.startX = static_cast<float>(l.startX);
        s.startY = static_cast<float>(l.startY);
        s.endX = static_cast<float>(l.endX);
        s.endY = static_cast<float>(l.endY);
        s.startTime = static_cast<float>(t);
        t += length / writeSpeed;
        s.endTime = static_cast<float>(t);
        s.intensity = l.intensity;
        s.dwell = static_cast<float>(dwell);
        segments.add(s);

        x = l.endX;
        y = l.endY;
        previousDx = dx;
        previousDy = dy;
        traceLength += length;
    }
    if (closedPass && ordered.size() > 0) {
        const BeamLine &first = ordered.get(0);
        // Retrace to the first point; the dwell there is the start of the
        // next pass (the first segment dwells in [0, startTime])
        t += settleTime + distance(x, y, first.startX, first.startY) / moveSpeed;
        moves++;
    }
    file->setDuration(t);
    file->setMoveCount(moves);
    file->setTraceLength(traceLength);
    return file;
}
