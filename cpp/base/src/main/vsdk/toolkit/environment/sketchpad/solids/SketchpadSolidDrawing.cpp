#include <cmath>

#include "java/lang/Math.h"
#include "java/util/HashMap.h"

#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadAppelBackend.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidDrawing.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidProjection.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidScene.h"

typedef SketchpadSolidLineClass L;

void
SketchpadSolidDrawing::addPart(const SketchpadSolidSegment &tags, const SketchpadSolidScene &scene,
    const SketchpadEdgeVisibility &edge, const SketchpadView3 &view, const SketchpadIntervalSet &parts,
    SketchpadSolidLineClass::Value lineClass)
{
    const SketchpadPolyhedron &solid = scene.getSolids().get(edge.getSolid());
    const Vector3Dd &start = solid.getStart(solid.getEdges().get(edge.getEdge()));
    const Vector3Dd &end = solid.getEnd(solid.getEdges().get(edge.getEdge()));
    const SketchpadSolidProjection projection(view);
    for ( long i = 0; i < parts.getIntervals().size(); i++ ) {
        double from = parts.getIntervals().get(i).getStart();
        double to = parts.getIntervals().get(i).getEnd();
        double u0;
        double v0;
        double u1;
        double v1;
        double depth;
        if ( !projection.clip(start, end, from, to) ||
            !view.project(start.add(end.subtract(start).multiply(from)), u0, v0, depth) ||
            !view.project(start.add(end.subtract(start).multiply(to)), u1, v1, depth) ) {
            continue;
        }
        // An edge that goes along the line of sight is not a line
        if ( std::fabs(u1 - u0) < SketchpadIntervalSet::EPSILON &&
            std::fabs(v1 - v0) < SketchpadIntervalSet::EPSILON ) {
            continue;
        }
        SketchpadSolidSegment segment = tags;
        segment.setEnds(u0, v0, u1, v1);
        segment.setRange(from, to);
        segment.setPositions(start.add(end.subtract(start).multiply(from)), start.add(end.subtract(start).multiply(to)));
        segment.setInstancePath(solid.getInstancePath());
        segment.setLineClass(lineClass);
        segments.add(segment);
    }
}

void
SketchpadSolidDrawing::build(const SketchpadSolidScene &scene, const SketchpadView3 &view,
    const java::ArrayList<SketchpadEdgeVisibility> &edges, bool hiddenIncluded)
{
    segments.clear();
    problem = java::String();

    // The edges of modules that share their points, as one
    java::ArrayList<SketchpadEdgeVisibility> merged;
    java::HashMap<long long, int> places;
    for ( long i = 0; i < edges.size(); i++ ) {
        const SketchpadEdgeVisibility &edge = edges.get(i);
        const SketchpadPolyhedron &solid = scene.getSolids().get(edge.getSolid());
        const SketchpadSolidEdge &source = solid.getEdges().get(edge.getEdge());
        if ( source.isSeam() ) {
            continue;
        }
        // 22 bits for each id: with more than 4 million of them the key could
        // be that of other edge, so then nothing is joined
        const long startId = solid.getPointIds().get(source.getStart());
        const long endId = solid.getPointIds().get(source.getEnd());
        const long limit = 1L << 22;
        if ( startId < limit && endId < limit && solid.getPlacement() < (1 << 18) ) {
            const long long key = ((static_cast<long long>(solid.getPlacement()) << 22 |
                java::Math::min(startId, endId)) << 22) | java::Math::max(startId, endId);
            const int *placeRef = places.get(key);
            if ( placeRef != nullptr ) {
                // It is seen where it is seen as part of any of them
                SketchpadEdgeVisibility &known = merged.get(*placeRef);
                SketchpadIntervalSet visible = known.getVisible();
                visible.add(edge.getVisible());
                known.getHidden() = visible.getComplement();
                if ( edge.getLineClass() < known.getLineClass() ) {
                    known.setLineClass(edge.getLineClass());
                }
                continue;
            }
            places.put(key, static_cast<int>(merged.size()));
        }
        merged.add(edge);
    }

    for ( int pass = 0; pass < (hiddenIncluded ? 2 : 1); pass++ ) {
        for ( long i = 0; i < merged.size(); i++ ) {
            const SketchpadEdgeVisibility &edge = merged.get(i);
            const SketchpadPolyhedron &solid = scene.getSolids().get(edge.getSolid());
            const SketchpadSolidEdge &source = solid.getEdges().get(edge.getEdge());
            SketchpadSolidSegment tags;
            tags.setEntities(source.getLineId(), solid.getSolidId(), solid.getInstanceId(),
                solid.getPointIds().get(source.getStart()), solid.getPointIds().get(source.getEnd()));
            if ( pass == 0 ) {
                addPart(tags, scene, edge, view, edge.getVisible(), edge.getLineClass());
            }
            else {
                addPart(tags, scene, edge, view, edge.getHidden(), L::HIDDEN);
            }
        }
    }
}

void
SketchpadSolidDrawing::build(const SketchpadSolidScene &scene, const SketchpadView3 &view,
    SketchpadAppelBackend &backend, bool hiddenIncluded)
{
    java::ArrayList<SketchpadEdgeVisibility> edges;
    const SketchpadResult result = backend.compute(scene.getSolids(), view, edges);
    build(scene, view, edges, hiddenIncluded);
    milliseconds = backend.getMilliseconds();
    problem = result.getMessage();
}
