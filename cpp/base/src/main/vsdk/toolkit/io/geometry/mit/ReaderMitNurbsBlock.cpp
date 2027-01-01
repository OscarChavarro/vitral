#include <cstdio>
#include <cstdlib>
#include "java/lang/Double.h"
#include "java/lang/Exception.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray2D.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/NurbsCurve.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/NurbsSurface.h"
#include "vsdk/toolkit/io/geometry/mit/ReaderMitNurbsBlock.h"

static const long MAXIMUM_KNOTS = 4096;
static const long MAXIMUM_CONTROL_POINTS = 1000000;

ReaderMitNurbsBlock::ReaderMitNurbsBlock()
    : open(false), surface(false), uDegree(0), vDegree(0)
{
}

bool ReaderMitNurbsBlock::begin(const java::String& line)
{
    char kind[256] = {0};
    char extra[2];
    surface = false;
    vDegree = 0;
    if (sscanf(line.c_str(), "%*s %255s", kind) != 1) return false;
    if (java::String(kind).equals("surface")) {
        surface = true;
        if (sscanf(line.c_str(), "%*s %*s %d %d %1s", &uDegree, &vDegree, extra) != 2) return false;
    }
    else if (!java::String(kind).equals("curve") ||
        sscanf(line.c_str(), "%*s %*s %d %1s", &uDegree, extra) != 1) return false;
    const int maximumDegree = NurbsCurve::getMaximumDegree();
    if (uDegree < 1 || uDegree > maximumDegree || (surface && (vDegree < 1 || vDegree > maximumDegree))) return false;
    uKnots.clear();
    vKnots.clear();
    poles.clear();
    weights.clear();
    open = true;
    return true;
}

bool ReaderMitNurbsBlock::isCommand(const java::String& command)
{
    return command.equals("knots") || command.equals("uknots") || command.equals("vknots") ||
        command.equals("control");
}

bool ReaderMitNurbsBlock::addLine(const java::String& command, const java::String& line)
{
    /// BORROW: text of `line`, after the command; never deleted here.
    const char* numbersRef = line.c_str();
    while (*numbersRef == ' ' || *numbersRef == '\t') numbersRef++;
    numbersRef += command.length();
    if (command.equals("control")) return addControl(numbersRef);
    if (command.equals("knots")) return !surface && addKnots(numbersRef, uKnots);
    return surface && addKnots(numbersRef, command.equals("uknots") ? uKnots : vKnots);
}

bool ReaderMitNurbsBlock::addKnots(const char* numbersRef, java::ArrayList<double>& outKnots)
{
    bool found = false;
    while (true) {
        /// BORROW: position in the text of the caller; never deleted here.
        char* endRef = nullptr;
        const double knot = strtod(numbersRef, &endRef);
        if (endRef == numbersRef) break;
        if (!java::Double::isFinite(knot) || outKnots.size() >= MAXIMUM_KNOTS ||
            (outKnots.size() > 0 && knot < outKnots.get(outKnots.size() - 1))) return false;
        outKnots.add(knot);
        found = true;
        numbersRef = endRef;
    }
    while (*numbersRef == ' ' || *numbersRef == '\t' || *numbersRef == '\r' || *numbersRef == '\n') numbersRef++;
    return found && *numbersRef == '\0';
}

bool ReaderMitNurbsBlock::addControl(const char* numbersRef)
{
    double x, y, z;
    double weight = 1.0;
    char extra[2];
    const int fields = sscanf(numbersRef, "%lf %lf %lf %lf %1s", &x, &y, &z, &weight, extra);
    if ((fields != 3 && fields != 4) || !java::Double::isFinite(x) || !java::Double::isFinite(y) ||
        !java::Double::isFinite(z) || !java::Double::isFinite(weight) || !(weight > 0.0) ||
        poles.size() >= MAXIMUM_CONTROL_POINTS) return false;
    poles.add(Vector3Dd(x, y, z));
    weights.add(weight);
    return true;
}

// The different knots and their multiplicities; two knots at least.
static bool separateKnots(const java::ArrayList<double>& sequence, java::ArrayList<double>& outKnots,
    java::ArrayList<int>& outMultiplicities)
{
    for (long i = 0; i < sequence.size(); i++) {
        const long last = outKnots.size() - 1;
        if (last >= 0 && outKnots.get(last) == sequence.get(i)) {
            outMultiplicities.set(last, outMultiplicities.get(last) + 1);
        }
        else {
            outKnots.add(sequence.get(i));
            outMultiplicities.add(1);
        }
    }
    return outKnots.size() >= 2;
}

template <class T>
static RangedArray<T> toRangedArray(const java::ArrayList<T>& values)
{
    RangedArray<T> result(1, (int)values.size());
    for (long i = 0; i < values.size(); i++) result.setValue((int)i + 1, values.get(i));
    return result;
}

Geometry* ReaderMitNurbsBlock::end()
{
    open = false;
    const long uCount = uKnots.size() - uDegree - 1;
    const long vCount = surface ? vKnots.size() - vDegree - 1 : 1;
    java::ArrayList<double> uDistinct;
    java::ArrayList<double> vDistinct;
    java::ArrayList<int> uMultiplicities;
    java::ArrayList<int> vMultiplicities;
    if (uCount < 2 || (surface && vCount < 2) || poles.size() != uCount * vCount ||
        !separateKnots(uKnots, uDistinct, uMultiplicities) ||
        (surface && !separateKnots(vKnots, vDistinct, vMultiplicities))) return nullptr;
    try {
        if (!surface) {
            return new NurbsCurve(toRangedArray(poles), toRangedArray(weights), toRangedArray(uDistinct),
                toRangedArray(uMultiplicities), uDegree);
        }
        RangedArray2D<Vector3Dd> surfacePoles(1, (int)uCount, 1, (int)vCount);
        RangedArray2D<double> surfaceWeights(1, (int)uCount, 1, (int)vCount);
        for (long i = 0; i < poles.size(); i++) {
            const int row = (int)(i / vCount) + 1;
            const int column = (int)(i % vCount) + 1;
            surfacePoles.setValue(row, column, poles.get(i));
            surfaceWeights.setValue(row, column, weights.get(i));
        }
        return new NurbsSurface(surfacePoles, surfaceWeights, toRangedArray(uDistinct), toRangedArray(vDistinct),
            toRangedArray(uMultiplicities), toRangedArray(vMultiplicities), uDegree, vDegree);
    }
    catch (const java::Exception&) {
        // The multiplicities of the knots are not the ones of a B-spline
        return nullptr;
    }
}
