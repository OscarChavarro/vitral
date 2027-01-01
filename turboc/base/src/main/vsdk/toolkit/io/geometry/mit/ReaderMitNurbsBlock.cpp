#include <stdio.h>
#include <stdlib.h>
#include "vsdk/toolkit/common/VSDK.h"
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
    : open(FALSE), surface(FALSE), uDegree(0), vDegree(0)
{
}

BOOLEAN ReaderMitNurbsBlock::begin(const String& line)
{
    char kind[256] = {0};
    char extra[2];
    surface = FALSE;
    vDegree = 0;
    if (sscanf(line.c_str(), "%*s %255s", kind) != 1) return FALSE;
    if (String(kind).equals("surface")) {
        surface = TRUE;
        if (sscanf(line.c_str(), "%*s %*s %d %d %1s", &uDegree, &vDegree, extra) != 2) return FALSE;
    }
    else if (!String(kind).equals("curve") ||
        sscanf(line.c_str(), "%*s %*s %d %1s", &uDegree, extra) != 1) return FALSE;
    const int maximumDegree = NurbsCurve::getMaximumDegree();
    if (uDegree < 1 || uDegree > maximumDegree || (surface && (vDegree < 1 || vDegree > maximumDegree))) return FALSE;
    uKnots.clear();
    vKnots.clear();
    poles.clear();
    weights.clear();
    open = TRUE;
    return TRUE;
}

BOOLEAN ReaderMitNurbsBlock::isCommand(const String& command)
{
    return command.equals("knots") || command.equals("uknots") || command.equals("vknots") ||
        command.equals("control");
}

BOOLEAN ReaderMitNurbsBlock::addLine(const String& command, const String& line)
{
    /// BORROW: text of `line`, after the command; never deleted here.
    const char* numbersRef = line.c_str();
    while (*numbersRef == ' ' || *numbersRef == '\t') numbersRef++;
    numbersRef += command.length();
    if (command.equals("control")) return addControl(numbersRef);
    if (command.equals("knots")) return !surface && addKnots(numbersRef, uKnots);
    return surface && addKnots(numbersRef, command.equals("uknots") ? uKnots : vKnots);
}

BOOLEAN ReaderMitNurbsBlock::addKnots(const char* numbersRef, ArrayList<double>& outKnots)
{
    BOOLEAN found = FALSE;
    while (TRUE) {
        /// BORROW: position in the text of the caller; never deleted here.
        char* endRef = NULL;
        const double knot = strtod(numbersRef, &endRef);
        if (endRef == numbersRef) break;
        if (!Double::isFinite(knot) || outKnots.size() >= MAXIMUM_KNOTS ||
            (outKnots.size() > 0 && knot < outKnots.get(outKnots.size() - 1))) return FALSE;
        outKnots.add(knot);
        found = TRUE;
        numbersRef = endRef;
    }
    while (*numbersRef == ' ' || *numbersRef == '\t' || *numbersRef == '\r' || *numbersRef == '\n') numbersRef++;
    return found && *numbersRef == '\0';
}

BOOLEAN ReaderMitNurbsBlock::addControl(const char* numbersRef)
{
    double x, y, z;
    double weight = 1.0;
    char extra[2];
    const int fields = sscanf(numbersRef, "%lf %lf %lf %lf %1s", &x, &y, &z, &weight, extra);
    if ((fields != 3 && fields != 4) || !Double::isFinite(x) || !Double::isFinite(y) ||
        !Double::isFinite(z) || !Double::isFinite(weight) || !(weight > 0.0) ||
        poles.size() >= MAXIMUM_CONTROL_POINTS) return FALSE;
    poles.add(Vector3Dd(x, y, z));
    weights.add(weight);
    return TRUE;
}

// The different knots and their multiplicities; two knots at least.
static BOOLEAN separateKnots(const ArrayList<double>& sequence, ArrayList<double>& outKnots,
    ArrayList<int>& outMultiplicities)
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

// C++ port note: overloads instead of the function template of the cpp port, whose type the legacy
// compilers do not deduce from the one of another template
#define TO_RANGED_ARRAY(T) \
static RangedArray<T> toRangedArray(const ArrayList<T>& values) \
{ \
    RangedArray<T> result(1, (int)values.size()); \
    for (long i = 0; i < values.size(); i++) result.setValue((int)i + 1, values.get(i)); \
    return result; \
}

TO_RANGED_ARRAY(Vector3Dd)
TO_RANGED_ARRAY(double)
TO_RANGED_ARRAY(int)

Geometry* ReaderMitNurbsBlock::end()
{
    open = FALSE;
    const long uCount = uKnots.size() - uDegree - 1;
    const long vCount = surface ? vKnots.size() - vDegree - 1 : 1;
    ArrayList<double> uDistinct;
    ArrayList<double> vDistinct;
    ArrayList<int> uMultiplicities;
    ArrayList<int> vMultiplicities;
    if (uCount < 2 || (surface && vCount < 2) || poles.size() != uCount * vCount ||
        !separateKnots(uKnots, uDistinct, uMultiplicities) ||
        (surface && !separateKnots(vKnots, vDistinct, vMultiplicities))) return NULL;
    const RangedArray<double> uKnotArray = toRangedArray(uDistinct);
    const RangedArray<int> uMultiplicityArray = toRangedArray(uMultiplicities);
    /// OWN: returned to the caller.
    Geometry* result = NULL;
    try {
        if (!surface) {
            result = new NurbsCurve(toRangedArray(poles), toRangedArray(weights), uKnotArray, uMultiplicityArray,
                uDegree);
        }
        else {
            RangedArray2D<Vector3Dd> surfacePoles(1, (int)uCount, 1, (int)vCount);
            RangedArray2D<double> surfaceWeights(1, (int)uCount, 1, (int)vCount);
            for (long i = 0; i < poles.size(); i++) {
                const int row = (int)(i / vCount) + 1;
                const int column = (int)(i % vCount) + 1;
                surfacePoles.setValue(row, column, poles.get(i));
                surfaceWeights.setValue(row, column, weights.get(i));
            }
            result = new NurbsSurface(surfacePoles, surfaceWeights, uKnotArray, toRangedArray(vDistinct),
                uMultiplicityArray, toRangedArray(vMultiplicities), uDegree, vDegree);
        }
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch (const Exception&) {
        // The multiplicities of the knots are not the ones of a B-spline
        result = NULL;
    }
#endif
    return result;
}
