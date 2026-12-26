#include <cmath>

#include "java/lang/Math.h"

#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadEdgeVisibility.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadPolyhedron.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadRobertsOracle.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidProjection.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadVisibilityComparison.h"

typedef SketchpadVisibilityDifference D;
typedef SketchpadSolidLineClass L;

/** @return the length of a part of an edge in the view, 0 if it is out of it */
static double
getViewLength(const SketchpadSolidProjection &projection, const Vector3Dd &start, const Vector3Dd &end, double from,
    double to)
{
    double u0;
    double v0;
    double u1;
    double v1;
    double depth;
    if ( !projection.clip(start, end, from, to) ||
        !projection.getView().project(start.add(end.subtract(start).multiply(from)), u0, v0, depth) ||
        !projection.getView().project(start.add(end.subtract(start).multiply(to)), u1, v1, depth) ) {
        return 0.0;
    }
    return std::sqrt((u1 - u0) * (u1 - u0) + (v1 - v0) * (v1 - v0));
}

/**
Near one of its corners, a ray that leaves the solid of its own edge at a small
angle can go out through the plane of a third face while it is still nearer
than the tolerance to the faces of the edge.
*/
static bool
isLeavingByThirdFace(const SketchpadPolyhedron &solid, const SketchpadSolidEdge &edge,
    const SketchpadSolidProjection &projection, const Vector3Dd &point, double tolerance)
{
    const Vector3Dd direction = projection.isPerspective() ?
        projection.getEye().subtract(point).normalized() : projection.getDirectionToEye();
    double slope = 0.0;
    slope = java::Math::max(slope, solid.getNormal(edge.getFace()).dotProduct(direction));
    slope = java::Math::max(slope, solid.getNormal(edge.getOtherFace()).dotProduct(direction));
    for ( int i = 0; i < solid.getFaces().size(); i++ ) {
        if ( i == edge.getFace() || i == edge.getOtherFace() ) {
            continue;
        }
        const double otherSlope = solid.getNormal(i).dotProduct(direction);
        if ( otherSlope > 0.0 && -solid.getDistance(i, point) * slope <= tolerance * otherSlope ) {
            return true;
        }
    }
    return false;
}

void
SketchpadVisibilityComparison::explain(const java::ArrayList<SketchpadPolyhedron> &solids,
    const SketchpadSolidProjection &projection, SketchpadVisibilityDifference &inOutDifference) const
{
    const SketchpadPolyhedron &own = solids.get(inOutDifference.getSolid());
    const SketchpadSolidEdge &edge = own.getEdges().get(inOutDifference.getEdge());
    const Vector3Dd start = own.getStart(edge);
    const Vector3Dd along = own.getEnd(edge).subtract(start);
    const Vector3Dd middle = start.add(along.multiply(
        0.5 * (inOutDifference.getStart() + inOutDifference.getEnd())));
    if ( projection.getLineClass(own, edge) == L::HIDDEN && inOutDifference.isVisibleForAppel() &&
        (projection.getSide(own, edge.getFace()) == 0 || projection.getSide(own, edge.getOtherFace()) == 0) ) {
        inOutDifference.setReason(D::FACE_ON_EDGE);
        return;
    }
    if ( !inOutDifference.isVisibleForAppel() && isLeavingByThirdFace(own, edge, projection, middle,
        RENDERER_TOLERANCE * own.getScale()) ) {
        inOutDifference.setReason(D::GRAZING);
        inOutDifference.setOtherSolid(inOutDifference.getSolid());
    }
    for ( long i = 0; i < solids.size(); i++ ) {
        if ( i == inOutDifference.getSolid() ) {
            continue;
        }
        // The parameter where the renderer cuts the edge has an error of
        // 1e-6 of its length
        const double tolerance = java::Math::max(RENDERER_TOLERANCE *
            java::Math::max(solids.get(i).getScale(), own.getScale()), 4e-6 * along.length());
        const bool less = SketchpadRobertsOracle::isHiding(solids.get(i), projection, middle, -tolerance);
        const bool more = SketchpadRobertsOracle::isHiding(solids.get(i), projection, middle, tolerance);
        if ( less ) {
            // It hides without any doubt
            inOutDifference.setReason(D::BUG);
            inOutDifference.setOtherSolid(static_cast<int>(i));
            return;
        }
        if ( more ) {
            inOutDifference.setReason(D::GRAZING);
            inOutDifference.setOtherSolid(static_cast<int>(i));
        }
    }
}

void
SketchpadVisibilityComparison::compare(const java::ArrayList<SketchpadPolyhedron> &solids,
    const SketchpadView3 &view, const java::ArrayList<SketchpadEdgeVisibility> &roberts,
    const java::ArrayList<SketchpadEdgeVisibility> &appel)
{
    differences.clear();
    edgeCount = 0;
    comparedLength = 0.0;
    const SketchpadSolidProjection projection(view);
    for ( long i = 0; i < roberts.size() && i < appel.size(); i++ ) {
        const SketchpadEdgeVisibility &reference = roberts.get(i);
        const SketchpadEdgeVisibility &other = appel.get(i);
        const SketchpadPolyhedron &solid = solids.get(reference.getSolid());
        const SketchpadSolidEdge &edge = solid.getEdges().get(reference.getEdge());
        const Vector3Dd &start = solid.getStart(edge);
        const Vector3Dd &end = solid.getEnd(edge);
        const double length = getViewLength(projection, start, end, 0.0, 1.0);
        if ( edge.isSeam() || length <= VIEW_EPSILON ) {
            continue;
        }
        edgeCount++;
        comparedLength += length;
        for ( int side = 0; side < 2; side++ ) {
            const SketchpadIntervalSet only = side == 0 ? reference.getHidden().subtract(other.getHidden()) :
                other.getHidden().subtract(reference.getHidden());
            for ( long j = 0; j < only.getIntervals().size(); j++ ) {
                const SketchpadInterval &part = only.getIntervals().get(j);
                SketchpadVisibilityDifference difference(reference.getSolid(), reference.getEdge(), part.getStart(),
                    part.getEnd(), side == 0);
                difference.setViewLength(getViewLength(projection, start, end, part.getStart(), part.getEnd()));
                if ( difference.getViewLength() > VIEW_EPSILON ) {
                    explain(solids, projection, difference);
                    differences.add(difference);
                }
            }
        }
        const SketchpadIntervalSet visible = reference.getVisible();
        if ( reference.getLineClass() != other.getLineClass() && reference.getLineClass() != L::HIDDEN &&
            !visible.isEmpty() && !other.getVisible().isEmpty() ) {
            SketchpadVisibilityDifference difference(reference.getSolid(), reference.getEdge(), 0.0, 1.0, true);
            difference.setViewLength(length);
            const bool onEdge = projection.getSide(solid, edge.getFace()) == 0 ||
                projection.getSide(solid, edge.getOtherFace()) == 0;
            difference.setReason(onEdge ? D::CONTOUR_CLASS : D::BUG);
            differences.add(difference);
        }
    }
}

int
SketchpadVisibilityComparison::getCount(SketchpadVisibilityDifference::Reason reason) const
{
    int count = 0;
    for ( long i = 0; i < differences.size(); i++ ) {
        count += differences.get(i).getReason() == reason ? 1 : 0;
    }
    return count;
}

java::String
SketchpadVisibilityComparison::getText(const java::ArrayList<SketchpadPolyhedron> &solids) const
{
    java::String text;
    for ( long i = 0; i < differences.size(); i++ ) {
        const SketchpadVisibilityDifference &d = differences.get(i);
        const SketchpadPolyhedron &solid = solids.get(d.getSolid());
        const SketchpadSolidEdge &edge = solid.getEdges().get(d.getEdge());
        text = text + java::String::format("%s: solid %d, points %d-%d, from %.9f to %.9f, %g in the view, %s",
            D::getReasonName(d.getReason()), solid.getSolidId(), solid.getPointIds().get(edge.getStart()),
            solid.getPointIds().get(edge.getEnd()), d.getStart(), d.getEnd(), d.getViewLength(),
            d.isVisibleForAppel() ? "seen by Appel" : "seen by Roberts");
        if ( d.getOtherSolid() >= 0 ) {
            text = text + java::String::format(", by the solid %d", solids.get(d.getOtherSolid()).getSolidId());
        }
        text = text + "\n";
    }
    return text;
}
