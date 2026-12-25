package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.discontinuities;

import java.util.ArrayList;
import java.util.List;
import vsdk.toolkit.common.linealAlgebra.Vector2Dd;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.PlanarFace;
import vsdk.toolkit.environment.geometry.element.Vertex2D;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonClipper.WeilerAthertonPolygonClipper;
import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.geometry.CentralProjection;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.geometry.PatchFrame;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.geometry.PlanarClipping;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.geometry.SourcePolygon;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.PatchMesh;

/**
The discontinuity location of one receiver patch, before the solve
(doc/discontinuityMeshing.md, "Discontinuity location"):

- D0: the contact lines of the patches that touch or cross the receiver;
- for every source polygon of level <= N facing the receiver: the shadow
  S_v of the occluders seen from every source vertex v (central projection
  onto the receiver plane, union with Weiler-Atherton), whose edges are the
  VE events; the umbra (intersection of the S_v) and the penumbra (their
  union minus the umbra); and the EV events, the projection of the source
  through every occluder vertex. VE and EV segments are clipped to the
  closed penumbra.

The segments are clipped to the patch, the ones on its boundary dropped,
collinear overlapping ones merged and the rest sorted in canonical order.
The occluders of a source are the patches with a part in front of both the
receiver and the source, facing the source (the shadow rays only hit front
faces), taken from the OccluderIndex candidates and inside the shaft, the
convex hull of the source and the receiver (a patch outside it cuts no
segment between them). An abandoned clip leaves
the pair unclassified and without segments, and so does a pair over one of
the budgets (decision 15): more than MAXIMUM_OCCLUDERS_PER_PAIR occluders,
or more than MAXIMUM_EVENT_SEGMENTS_PER_PAIR VE and EV segments. They bound
the work and the memory of one pair, so that the location of a large scene
grows with its pairs, not with their product by the scene size; its
unclassified pairs fall back to shadow rays.
Writes only the receiver's DiscontinuityTable; the clipper is the worker's.
Stateless.

Java adaptation: the C++ out-parameter abandoned is a one-element array.
*/
public final class DiscontinuityLocator {
    private static final double RELATIVE_TOLERANCE = 1.0e-7;
    // The Weiler-Atherton clipper merges vertices closer than 1e-4 (absolute)
    // and fails on polygons of that size: shadow pieces thinner than ten
    // times that are dropped (their shadow is negligible)
    private static final double MINIMUM_PIECE_WIDTH = 1.0e-3;
    private static final double CLIPPER_MERGE_DISTANCE = 2.0e-4;
    // Decision 15: per (receiver, source) pair budgets
    private static final int MAXIMUM_OCCLUDERS_PER_PAIR = 128;
    private static final int MAXIMUM_EVENT_SEGMENTS_PER_PAIR = 2048;

    private DiscontinuityLocator() {
    }

    private static double planeDistance(Vector3Dd normal, double constant, Vector3Dd point) {
        return normal.dotProduct(point) + constant;
    }

    private static void patchPolygon(PatchMesh mesh, ArrayList<Vector3Dd> polygon) {
        polygon.clear();
        final PlanarFace patch = mesh.getFace();
        for ( int i = 0; i < patch.getNumberOfVertices(); i++ ) {
            polygon.add(patch.getPosition(i));
        }
    }

    /** The box of the patch: box[0] minimum, box[1] maximum */
    private static void patchBox(PatchMesh mesh, Vector3Dd[] box) {
        final PlanarFace patch = mesh.getFace();
        Vector3Dd minimum = patch.getPosition(0);
        Vector3Dd maximum = minimum;
        for ( int i = 1; i < patch.getNumberOfVertices(); i++ ) {
            final Vector3Dd p = patch.getPosition(i);
            minimum = new Vector3Dd(
                Math.min(minimum.x(), p.x()), Math.min(minimum.y(), p.y()),
                Math.min(minimum.z(), p.z()));
            maximum = new Vector3Dd(
                Math.max(maximum.x(), p.x()), Math.max(maximum.y(), p.y()),
                Math.max(maximum.z(), p.z()));
        }
        box[0] = minimum;
        box[1] = maximum;
    }

    /**
    Width estimate 2 area / perimeter, against MINIMUM_PIECE_WIDTH
    */
    private static boolean isTooThin(ArrayList<Vector2Dd> polygon) {
        double perimeter = 0.0;
        final int n = polygon.size();
        for ( int i = 0; i < n; i++ ) {
            perimeter += polygon.get((i + 1) % n).subtract(polygon.get(i)).length();
        }
        return PlanarClipping.doubleSignedArea(polygon) < MINIMUM_PIECE_WIDTH * perimeter;
    }

    /**
    Clips the segment to the patch and adds it, unless nothing is left or it
    lies on the patch boundary
    */
    private static void addSegment(
        PatchMesh receiver,
        Vector2Dd a,
        Vector2Dd b,
        DiscontinuitySegment model,
        double tolerance,
        ArrayList<DiscontinuitySegment> segments) {
        final Vector2Dd start = new Vector2Dd(a);
        final Vector2Dd end = new Vector2Dd(b);
        if ( !PlanarClipping.clipSegmentToConvex(receiver.getOutline(), start, end, 0.0) ) {
            return;
        }
        if ( end.subtract(start).length() <= tolerance
          || PlanarClipping.liesOnConvexBoundary(receiver.getOutline(), start, end, tolerance) ) {
            return;
        }
        segments.add(model.withEnds(start, end));
    }

    /**
    D0: the lines where another patch touches or crosses the receiver plane, on
    the front side of the receiver ([BAUM1991])
    */
    private static void addContactSegments(
        PatchMesh receiver,
        ArrayList<PatchMesh> meshes,
        OccluderIndex index,
        double tolerance,
        ArrayList<Integer> candidates,
        ArrayList<Integer> buffer,
        ArrayList<DiscontinuitySegment> segments) {
        final PatchFrame frame = receiver.getFrame();
        final Vector3Dd normal = frame.getNormal();
        final double constant = -normal.dotProduct(frame.getOrigin());
        final ArrayList<Vector3Dd> polygon = new ArrayList<>();
        // A contact line lies on the receiver: only the patches whose box meets its box can give one
        final Vector3Dd[] box = new Vector3Dd[2];
        patchBox(receiver, box);
        index.query(box[0], box[1], tolerance, candidates, buffer);
        final double[] distance = new double[4];
        for ( int c = 0; c < candidates.size(); c++ ) {
            final PatchMesh other = meshes.get(candidates.get(c));
            if ( other == receiver || other.getFaceIndex() == receiver.getTwinFaceIndex() ) {
                continue;
            }
            patchPolygon(other, polygon);
            final int n = polygon.size();
            boolean front = false;
            boolean allOn = true;
            for ( int i = 0; i < n; i++ ) {
                distance[i] = planeDistance(normal, constant, polygon.get(i));
                front = front || distance[i] > tolerance;
                allOn = allOn && Math.abs(distance[i]) <= tolerance;
            }
            final DiscontinuitySegment model = new DiscontinuitySegment(
                new Vector2Dd(), new Vector2Dd(), DiscontinuitySegment.Type.D0, 0, -1, other.getIndex());
            // A coplanar patch continues the surface: no contact line
            if ( allOn || !front ) {
                continue;
            }
            // The points of the polygon on the plane: its vertices on it and its edge crossings
            final ArrayList<Vector3Dd> points = new ArrayList<>();
            for ( int i = 0; i < n; i++ ) {
                final int j = (i + 1) % n;
                if ( Math.abs(distance[i]) <= tolerance ) {
                    points.add(polygon.get(i));
                }
                else if ( Math.abs(distance[j]) > tolerance && (distance[i] > 0.0) != (distance[j] > 0.0) ) {
                    final double u = distance[i] / (distance[i] - distance[j]);
                    points.add(polygon.get(i).add(polygon.get(j).subtract(polygon.get(i)).multiply(u)));
                }
            }
            if ( points.size() < 2 ) {
                continue;
            }
            // The farthest pair (the polygon is convex: its section is a segment)
            int bestI = 0;
            int bestJ = 1;
            double best = -1.0;
            for ( int i = 0; i < points.size(); i++ ) {
                for ( int j = i + 1; j < points.size(); j++ ) {
                    final double d = points.get(i).distance(points.get(j));
                    if ( d > best ) {
                        best = d;
                        bestI = i;
                        bestJ = j;
                    }
                }
            }
            addSegment(receiver, frame.toPlane(points.get(bestI)), frame.toPlane(points.get(bestJ)), model, tolerance,
                segments);
        }
    }

    private static boolean isOccluder(
        PatchMesh receiver,
        SourcePolygon source,
        PatchMesh candidate,
        Vector3Dd boxMinimum,
        Vector3Dd boxMaximum,
        double tolerance) {
        final PlanarFace patch = candidate.getFace();
        if ( candidate == receiver
          || candidate.getFaceIndex() == receiver.getTwinFaceIndex()
          || candidate.getSourcePolygonIndex() == source.getIndex() ) {
            return false;
        }
        final Vector3Dd normal = receiver.getFrame().getNormal();
        final double constant = -normal.dotProduct(receiver.getFrame().getOrigin());
        boolean frontOfReceiver = false;
        boolean frontOfSource = false;
        boolean offSourcePlane = false;
        final double[] lo = {0.0, 0.0, 0.0};
        final double[] hi = {0.0, 0.0, 0.0};
        for ( int i = 0; i < patch.getNumberOfVertices(); i++ ) {
            final Vector3Dd p = patch.getPosition(i);
            frontOfReceiver = frontOfReceiver || planeDistance(normal, constant, p) > tolerance;
            final double sourceDistance = planeDistance(source.getNormal(), source.getConstant(), p);
            frontOfSource = frontOfSource || sourceDistance > tolerance;
            offSourcePlane = offSourcePlane || Math.abs(sourceDistance) > tolerance;
            for ( int k = 0; k < 3; k++ ) {
                final double c = p.component(k);
                lo[k] = i == 0 || c < lo[k] ? c : lo[k];
                hi[k] = i == 0 || c > hi[k] ? c : hi[k];
            }
        }
        if ( !frontOfReceiver || !frontOfSource || !offSourcePlane ) {
            return false;
        }
        for ( int k = 0; k < 3; k++ ) {
            if ( hi[k] < boxMinimum.component(k) - tolerance || lo[k] > boxMaximum.component(k) + tolerance ) {
                return false;
            }
        }
        // Facing some source vertex
        for ( int i = 0; i < source.getNumberOfVertices(); i++ ) {
            if ( patch.getNormal().dotProduct(source.getVertex(i)) + patch.getPlaneConstant() > tolerance ) {
                return true;
            }
        }
        return false;
    }

    /**
    The supporting planes of the convex hull of the source and the receiver
    (the shaft of [HAIN1991], exact for two convex polygons): the planes
    through an edge of one polygon and a vertex of the other that leave every
    vertex of both on their negative side (within the tolerance). A non convex
    source polygon only misses some hull planes: the shaft stays conservative.
    The planes of the two polygons themselves are tested by isOccluder
    */
    private static void shaftPlanes(
        PatchMesh receiver,
        SourcePolygon source,
        double tolerance,
        ArrayList<Vector3Dd> normals,
        ArrayList<Double> constants) {
        normals.clear();
        constants.clear();
        final ArrayList<Vector3Dd> sourcePoints = new ArrayList<>();
        final ArrayList<Vector3Dd> receiverPoints = new ArrayList<>();
        final ArrayList<Integer> sourceNext = new ArrayList<>();
        final ArrayList<Integer> receiverNext = new ArrayList<>();
        for ( int i = 0; i < source.getNumberOfVertices(); i++ ) {
            sourcePoints.add(source.getVertex(i));
            sourceNext.add(source.nextInLoop(i));
        }
        final PlanarFace patch = receiver.getFace();
        for ( int i = 0; i < patch.getNumberOfVertices(); i++ ) {
            receiverPoints.add(patch.getPosition(i));
            receiverNext.add((i + 1) % patch.getNumberOfVertices());
        }
        for ( int side = 0; side < 2; side++ ) {
            final ArrayList<Vector3Dd> edges = side == 0 ? sourcePoints : receiverPoints;
            final ArrayList<Integer> next = side == 0 ? sourceNext : receiverNext;
            final ArrayList<Vector3Dd> apexes = side == 0 ? receiverPoints : sourcePoints;
            for ( int e = 0; e < edges.size(); e++ ) {
                final Vector3Dd a = edges.get(e);
                final Vector3Dd edge = edges.get(next.get(e)).subtract(a);
                for ( int v = 0; v < apexes.size(); v++ ) {
                    Vector3Dd normal = edge.crossProduct(apexes.get(v).subtract(a));
                    final double length = normal.length();
                    if ( length <= tolerance * edge.length() ) {
                        continue;
                    }
                    normal = normal.multiply(1.0 / length);
                    final double constant = -normal.dotProduct(a);
                    boolean below = true;
                    boolean above = true;
                    for ( int k = 0; k < 2 && (below || above); k++ ) {
                        final ArrayList<Vector3Dd> points = k == 0 ? sourcePoints : receiverPoints;
                        for ( int i = 0; i < points.size(); i++ ) {
                            final double distance = planeDistance(normal, constant, points.get(i));
                            below = below && distance <= tolerance;
                            above = above && distance >= -tolerance;
                        }
                    }
                    if ( below ) {
                        normals.add(normal);
                        constants.add(constant);
                    }
                    else if ( above ) {
                        normals.add(normal.multiply(-1.0));
                        constants.add(-constant);
                    }
                }
            }
        }
    }

    /**
    False when every vertex of the candidate lies beyond one shaft plane: it
    cuts no segment from the source to the receiver
    */
    private static boolean insideShaft(
        PatchMesh candidate,
        ArrayList<Vector3Dd> normals,
        ArrayList<Double> constants,
        double tolerance) {
        final PlanarFace patch = candidate.getFace();
        for ( int p = 0; p < normals.size(); p++ ) {
            boolean beyond = true;
            for ( int i = 0; i < patch.getNumberOfVertices() && beyond; i++ ) {
                beyond = planeDistance(normals.get(p), constants.get(p), patch.getPosition(i)) > tolerance;
            }
            if ( beyond ) {
                return false;
            }
        }
        return true;
    }

    /**
    The polygon cleaned for the clipper (see PlanarClipping.sanitizePolygon);
    null when nothing is left
    */
    private static Polygon2D sanitized(Polygon2D polygon) {
        if ( polygon == null ) {
            return null;
        }
        final Polygon2D clean = new Polygon2D();
        PlanarClipping.sanitizePolygon(polygon, CLIPPER_MERGE_DISTANCE, MINIMUM_PIECE_WIDTH, clean);
        if ( !PlanarClipping.hasArea(clean) ) {
            return null;
        }
        return clean;
    }

    /**
    Union of two polygons. Either may be null
    */
    private static Polygon2D unionInto(
        Polygon2D accumulated,
        Polygon2D added,
        WeilerAthertonPolygonClipper clipper,
        boolean[] abandoned) {
        if ( accumulated == null ) {
            return added;
        }
        if ( added == null ) {
            return accumulated;
        }
        final Polygon2D result = new Polygon2D();
        clipper.unionPolygons(accumulated, added, result);
        if ( clipper.isLastClipAbandoned() ) {
            abandoned[0] = true;
        }
        return sanitized(result);
    }

    /**
    The part of the occluder between the receiver plane and the plane through
    the source vertex parallel to it, projected from the vertex onto the
    receiver, in its frame, clipped to the receiver and counter clockwise.
    False when nothing is left, or when the occluder must face the vertex and
    does not
    */
    private static boolean occluderPiece(
        PatchMesh receiver,
        Vector3Dd vertex,
        PatchMesh occluder,
        boolean requireFacing,
        double tolerance,
        ArrayList<Vector2Dd> piece) {
        piece.clear();
        final PlanarFace patch = occluder.getFace();
        if ( requireFacing && patch.getNormal().dotProduct(vertex) + patch.getPlaneConstant() <= tolerance ) {
            return false;
        }
        final PatchFrame frame = receiver.getFrame();
        final Vector3Dd normal = frame.getNormal();
        final double constant = -normal.dotProduct(frame.getOrigin());
        final double vertexDistance = planeDistance(normal, constant, vertex);
        final ArrayList<Vector3Dd> polygon = new ArrayList<>();
        final ArrayList<Vector3Dd> clipped = new ArrayList<>();
        final ArrayList<Vector3Dd> between = new ArrayList<>();
        patchPolygon(occluder, polygon);
        CentralProjection.clipByPlane(polygon, normal, constant, 0.0, clipped);
        CentralProjection.clipByPlane(clipped, normal.multiply(-1.0), -constant + vertexDistance, tolerance, between);
        if ( between.size() < 3 ) {
            return false;
        }
        final ArrayList<Vector2Dd> projected = new ArrayList<>();
        for ( int i = 0; i < between.size(); i++ ) {
            projected.add(frame.toPlane(CentralProjection.project(vertex, between.get(i), normal, constant)));
        }
        PlanarClipping.makeCounterClockwise(projected);
        PlanarClipping.clipToConvex(projected, receiver.getOutline(), piece);
        return piece.size() >= 3;
    }

    /**
    S_v: the union of the occluders projected from the source vertex onto the
    receiver plane, clipped to the receiver, or null when it is empty. Its edges
    are the VE events of the vertex
    */
    private static Polygon2D shadowFromVertex(
        PatchMesh receiver,
        Vector3Dd vertex,
        ArrayList<PatchMesh> occluders,
        WeilerAthertonPolygonClipper clipper,
        double tolerance,
        boolean[] abandoned) {
        Polygon2D shadow = null;
        final ArrayList<Vector2Dd> onReceiver = new ArrayList<>();
        for ( int o = 0; o < occluders.size(); o++ ) {
            if ( !occluderPiece(receiver, vertex, occluders.get(o), true, tolerance, onReceiver)
              || isTooThin(onReceiver) ) {
                continue;
            }
            final Polygon2D piece = new Polygon2D();
            PlanarClipping.setPolygon(onReceiver, piece);
            shadow = unionInto(shadow, sanitized(piece), clipper, abandoned);
        }
        if ( shadow != null && !PlanarClipping.hasArea(shadow) ) {
            shadow = null;
        }
        return shadow;
    }

    /**
    A region that contains the penumbra and the umbra of the source on the
    receiver (doc/discontinuityMeshing.md, decision 15): the union, over the
    occluder patches (convex), of the convex hull of the occluder projected from
    every source vertex in front of the receiver, whatever the side the occluder
    faces. The shadow of a convex occluder from any point of the convex hull of
    the source lies in that hull. The union of the vertex shadows S_v alone
    misses the part of a penumbra between them when the source is large or the
    occluder near. A point outside it sees the whole source. Null when empty
    */
    private static Polygon2D penumbraOuterBound(
        PatchMesh receiver,
        SourcePolygon source,
        ArrayList<PatchMesh> occluders,
        WeilerAthertonPolygonClipper clipper,
        double tolerance,
        boolean[] abandoned) {
        final PatchFrame frame = receiver.getFrame();
        final Vector3Dd normal = frame.getNormal();
        final double constant = -normal.dotProduct(frame.getOrigin());
        Polygon2D bound = null;
        final ArrayList<Vector2Dd> piece = new ArrayList<>();
        final ArrayList<Vector2Dd> points = new ArrayList<>();
        final ArrayList<Vector2Dd> hull = new ArrayList<>();
        final ArrayList<Vector2Dd> onReceiver = new ArrayList<>();
        for ( int o = 0; o < occluders.size() && !abandoned[0]; o++ ) {
            points.clear();
            for ( int i = 0; i < source.getNumberOfVertices(); i++ ) {
                final Vector3Dd vertex = source.getVertex(i);
                if ( planeDistance(normal, constant, vertex) > tolerance
                  && occluderPiece(receiver, vertex, occluders.get(o), false, tolerance, piece) ) {
                    points.addAll(piece);
                }
            }
            PlanarClipping.convexHull(points, hull);
            if ( hull.size() < 3 ) {
                continue;
            }
            PlanarClipping.clipToConvex(hull, receiver.getOutline(), onReceiver);
            if ( onReceiver.size() >= 3 ) {
                final Polygon2D region = new Polygon2D();
                PlanarClipping.setPolygon(onReceiver, region);
                bound = unionInto(bound, sanitized(region), clipper, abandoned);
            }
        }
        return bound;
    }

    /**
    The edges of the polygon, clipped to the closed penumbra
    */
    private static void addEdgeSegments(
        Polygon2D polygon,
        Polygon2D penumbra,
        DiscontinuitySegment model,
        double tolerance,
        ArrayList<DiscontinuitySegment> segments) {
        final ArrayList<Vector2Dd> pieces = new ArrayList<>();
        for ( int l = 0; l < polygon.getLoops().size(); l++ ) {
            final List<Vertex2D> loop = polygon.getLoops().get(l).getVertices();
            final int n = loop.size();
            if ( n < 3 ) {
                continue;
            }
            for ( int i = 0; i < n; i++ ) {
                pieces.clear();
                PlanarClipping.clipSegmentToClosedPolygon(
                    penumbra,
                    new Vector2Dd(loop.get(i).getX(), loop.get(i).getY()),
                    new Vector2Dd(loop.get((i + 1) % n).getX(), loop.get((i + 1) % n).getY()),
                    tolerance,
                    pieces);
                for ( int k = 0; k + 1 < pieces.size(); k += 2 ) {
                    segments.add(model.withEnds(pieces.get(k), pieces.get(k + 1)));
                }
            }
        }
    }

    /**
    Rolls the segments of an abandoned pair back and leaves it unclassified
    */
    private static void abandonPair(
        PatchMesh receiver,
        SourcePolygon source,
        int firstSegment,
        DiscontinuityTable.UnclassifiedCause cause,
        ArrayList<DiscontinuitySegment> segments) {
        while ( segments.size() > firstSegment ) {
            segments.remove(segments.size() - 1);
        }
        receiver.getDiscontinuities().setUnclassified(source.getIndex(), cause);
    }

    private static void locateSource(
        PatchMesh receiver,
        SourcePolygon source,
        ArrayList<PatchMesh> meshes,
        OccluderIndex index,
        WeilerAthertonPolygonClipper clipper,
        double tolerance,
        ArrayList<Integer> candidates,
        ArrayList<Integer> buffer,
        ArrayList<DiscontinuitySegment> segments) {
        final PatchFrame frame = receiver.getFrame();
        final Vector3Dd normal = frame.getNormal();
        final double constant = -normal.dotProduct(frame.getOrigin());
        final PlanarFace receiverPatch = receiver.getFace();
        if ( receiver.getSourcePolygonIndex() == source.getIndex() ) {
            return;
        }

        // Facing each other
        boolean sourceInFront = false;
        for ( int i = 0; i < source.getNumberOfVertices(); i++ ) {
            sourceInFront = sourceInFront || planeDistance(normal, constant, source.getVertex(i)) > tolerance;
        }
        boolean receiverInFront = false;
        Vector3Dd boxMinimum = source.getMinimum();
        Vector3Dd boxMaximum = source.getMaximum();
        for ( int i = 0; i < receiverPatch.getNumberOfVertices(); i++ ) {
            final Vector3Dd p = receiverPatch.getPosition(i);
            receiverInFront = receiverInFront
                || planeDistance(source.getNormal(), source.getConstant(), p) > tolerance;
            boxMinimum = new Vector3Dd(
                Math.min(boxMinimum.x(), p.x()), Math.min(boxMinimum.y(), p.y()),
                Math.min(boxMinimum.z(), p.z()));
            boxMaximum = new Vector3Dd(
                Math.max(boxMaximum.x(), p.x()), Math.max(boxMaximum.y(), p.y()),
                Math.max(boxMaximum.z(), p.z()));
        }
        if ( !sourceInFront || !receiverInFront ) {
            return;
        }

        // The candidates are the patches whose box meets the box of the source
        // and the receiver (isOccluder rejects the others anyway), in patch order
        index.query(boxMinimum, boxMaximum, tolerance, candidates, buffer);
        final ArrayList<Vector3Dd> shaftNormals = new ArrayList<>();
        final ArrayList<Double> shaftConstants = new ArrayList<>();
        shaftPlanes(receiver, source, tolerance, shaftNormals, shaftConstants);
        final ArrayList<PatchMesh> occluders = new ArrayList<>();
        for ( int c = 0; c < candidates.size(); c++ ) {
            final PatchMesh candidate = meshes.get(candidates.get(c));
            if ( isOccluder(receiver, source, candidate, boxMinimum, boxMaximum, tolerance)
              && insideShaft(candidate, shaftNormals, shaftConstants, tolerance) ) {
                occluders.add(candidate);
            }
        }
        if ( occluders.size() == 0 ) {
            return;
        }
        // Budget: the clipping work grows with the occluders; beyond it the pair is left to the shadow rays
        final int firstSegment = segments.size();
        if ( occluders.size() > MAXIMUM_OCCLUDERS_PER_PAIR ) {
            abandonPair(receiver, source, firstSegment, DiscontinuityTable.UnclassifiedCause.TOO_MANY_OCCLUDERS,
                segments);
            return;
        }

        // S_v of every source vertex in front of the receiver
        final boolean[] abandoned = {false};
        final ArrayList<Polygon2D> shadows = new ArrayList<>(); // Null where the vertex sees the whole receiver
        final ArrayList<Integer> shadowVertices = new ArrayList<>();
        for ( int i = 0; i < source.getNumberOfVertices() && !abandoned[0]; i++ ) {
            if ( planeDistance(normal, constant, source.getVertex(i)) <= tolerance ) {
                continue;
            }
            final Polygon2D shadow = shadowFromVertex(receiver, source.getVertex(i), occluders, clipper, tolerance,
                abandoned);
            shadows.add(shadow);
            shadowVertices.add(i);
        }

        // Umbra: hidden from every source vertex. Its boundary is made of edges of
        // the S_v, which are VE segments
        boolean someVertexSeesAll = false;
        for ( int k = 0; k < shadows.size(); k++ ) {
            someVertexSeesAll = someVertexSeesAll || shadows.get(k) == null;
        }
        Polygon2D umbra = new Polygon2D();
        if ( !abandoned[0] && !someVertexSeesAll && shadows.size() > 0 ) {
            PlanarClipping.copyPolygon(shadows.get(0), umbra);
            for ( int k = 1; k < shadows.size() && PlanarClipping.hasArea(umbra) && !abandoned[0]; k++ ) {
                final Polygon2D inner = new Polygon2D();
                final Polygon2D outer = new Polygon2D();
                clipper.clipPolygons(shadows.get(k), umbra, inner, outer);
                abandoned[0] = abandoned[0] || clipper.isLastClipAbandoned();
                umbra = sanitized(inner);
                if ( umbra == null ) {
                    umbra = new Polygon2D();
                }
            }
        }
        // The outer boundary of the penumbra, on the safe side
        Polygon2D all = null;
        if ( !abandoned[0] ) {
            all = penumbraOuterBound(receiver, source, occluders, clipper, tolerance, abandoned);
        }

        if ( abandoned[0] ) {
            receiver.getDiscontinuities().setUnclassified(
                source.getIndex(), DiscontinuityTable.UnclassifiedCause.CLIP_ABANDONED);
            return;
        }
        if ( all == null ) {
            // The occluders cast no shadow on the receiver
            return;
        }

        final Polygon2D penumbra = new Polygon2D();
        if ( PlanarClipping.hasArea(umbra) ) {
            final Polygon2D inner = new Polygon2D();
            final Polygon2D outer = new Polygon2D();
            clipper.clipPolygons(umbra, all, inner, outer);
            abandoned[0] = clipper.isLastClipAbandoned();
            final Polygon2D clean = sanitized(outer);
            if ( clean != null ) {
                PlanarClipping.copyPolygon(clean, penumbra);
            }
        }
        else {
            PlanarClipping.copyPolygon(all, penumbra);
        }
        if ( abandoned[0] ) {
            receiver.getDiscontinuities().setUnclassified(
                source.getIndex(), DiscontinuityTable.UnclassifiedCause.CLIP_ABANDONED);
            return;
        }

        // VE events: the edges of every S_v in the closed penumbra
        for ( int k = 0; k < shadows.size(); k++ ) {
            if ( shadows.get(k) != null ) {
                final DiscontinuitySegment model = new DiscontinuitySegment(new Vector2Dd(), new Vector2Dd(),
                    DiscontinuitySegment.Type.VE, source.getLevel(), source.getIndex(), shadowVertices.get(k));
                addEdgeSegments(shadows.get(k), penumbra, model, tolerance, segments);
            }
        }

        // EV events: the source projected through every occluder vertex between it and the receiver
        final ArrayList<Vector2Dd> pieces = new ArrayList<>();
        for ( int o = 0; o < occluders.size(); o++ ) {
            final PlanarFace patch = occluders.get(o).getFace();
            final DiscontinuitySegment model = new DiscontinuitySegment(new Vector2Dd(), new Vector2Dd(),
                DiscontinuitySegment.Type.EV, source.getLevel(), source.getIndex(), occluders.get(o).getIndex());
            for ( int j = 0; j < patch.getNumberOfVertices(); j++ ) {
                final Vector3Dd w = patch.getPosition(j);
                final double wDistance = planeDistance(normal, constant, w);
                if ( wDistance <= tolerance
                  || planeDistance(source.getNormal(), source.getConstant(), w) <= tolerance ) {
                    continue;
                }
                boolean sourceBeyond = true;
                for ( int i = 0; i < source.getNumberOfVertices(); i++ ) {
                    sourceBeyond = sourceBeyond
                        && planeDistance(normal, constant, source.getVertex(i)) > wDistance + tolerance;
                }
                if ( !sourceBeyond ) {
                    continue;
                }
                for ( int i = 0; i < source.getNumberOfVertices(); i++ ) {
                    final Vector2Dd a = frame.toPlane(CentralProjection.project(source.getVertex(i), w, normal, constant));
                    final Vector2Dd b = frame.toPlane(
                        CentralProjection.project(source.getVertex(source.nextInLoop(i)), w, normal, constant));
                    if ( !PlanarClipping.clipSegmentToConvex(receiver.getOutline(), a, b, 0.0) ) {
                        continue;
                    }
                    pieces.clear();
                    PlanarClipping.clipSegmentToClosedPolygon(penumbra, a, b, tolerance, pieces);
                    for ( int k = 0; k + 1 < pieces.size(); k += 2 ) {
                        segments.add(model.withEnds(pieces.get(k), pieces.get(k + 1)));
                    }
                }
            }
            // Budget: the segments of the pair
            if ( segments.size() - firstSegment > MAXIMUM_EVENT_SEGMENTS_PER_PAIR ) {
                abandonPair(receiver, source, firstSegment, DiscontinuityTable.UnclassifiedCause.TOO_MANY_SEGMENTS,
                    segments);
                return;
            }
        }

        receiver.getDiscontinuities().setRegions(source.getIndex(), new ShadowRegions(umbra, penumbra));
    }

    /**
    Drops the degenerate segments and the ones on the patch boundary, merges the
    collinear overlapping ones (keeping the data of the first in canonical
    order) and sorts them in canonical order
    */
    private static void finish(
        PatchMesh receiver,
        double tolerance,
        ArrayList<DiscontinuitySegment> segments) {
        final ArrayList<DiscontinuitySegment> kept = new ArrayList<>();
        for ( int i = 0; i < segments.size(); i++ ) {
            final DiscontinuitySegment s = segments.get(i);
            Vector2Dd a = s.getStart();
            Vector2Dd b = s.getEnd();
            if ( b.x() < a.x() || (b.x() == a.x() && b.y() < a.y()) ) {
                final Vector2Dd t = a;
                a = b;
                b = t;
            }
            if ( b.subtract(a).length() <= tolerance
              || PlanarClipping.liesOnConvexBoundary(receiver.getOutline(), a, b, tolerance) ) {
                continue;
            }
            kept.add(s.withEnds(a, b));
        }

        // Sweep in the order of the smaller x: a segment absorbs the later ones on its line that overlap it
        // (they start before its end), until none is left; the absorbed ones are marked, not removed
        sortSegments(kept, true);
        final boolean[] removed = new boolean[kept.size()];
        for ( int i = 0; i < kept.size(); i++ ) {
            if ( removed[i] ) {
                continue;
            }
            boolean merged = true;
            while ( merged ) {
                merged = false;
                final Vector2Dd a = kept.get(i).getStart();
                final Vector2Dd d = kept.get(i).getEnd().subtract(a);
                final double length = d.length();
                final Vector2Dd u = d.multiply(1.0 / length);
                final double reach = kept.get(i).getEnd().x() + tolerance;
                for ( int j = i + 1; j < kept.size() && kept.get(j).getStart().x() <= reach; j++ ) {
                    if ( removed[j] ) {
                        continue;
                    }
                    final Vector2Dd p = kept.get(j).getStart().subtract(a);
                    final Vector2Dd q = kept.get(j).getEnd().subtract(a);
                    if ( Math.abs(u.x() * p.y() - u.y() * p.x()) > tolerance
                      || Math.abs(u.x() * q.y() - u.y() * q.x()) > tolerance ) {
                        continue;
                    }
                    final double tp = u.x() * p.x() + u.y() * p.y();
                    final double tq = u.x() * q.x() + u.y() * q.y();
                    final double lo = Math.min(tp, tq);
                    final double hi = Math.max(tp, tq);
                    if ( lo > length + tolerance || hi < -tolerance ) {
                        continue;
                    }
                    final double startParameter = Math.min(0.0, lo);
                    final double endParameter = Math.max(length, hi);
                    final DiscontinuitySegment first =
                        kept.get(i).compareTo(kept.get(j)) <= 0 ? kept.get(i) : kept.get(j);
                    final DiscontinuitySegment joined =
                        first.withEnds(a.add(u.multiply(startParameter)), a.add(u.multiply(endParameter)));
                    kept.set(i, joined);
                    removed[j] = true;
                    merged = true;
                    break;
                }
            }
        }
        final ArrayList<DiscontinuitySegment> compact = new ArrayList<>();
        for ( int i = 0; i < kept.size(); i++ ) {
            if ( !removed[i] ) {
                compact.add(kept.get(i));
            }
        }

        // Canonical order
        sortSegments(compact, false);
        segments.clear();
        segments.addAll(compact);
    }

    private static boolean precedes(DiscontinuitySegment a, DiscontinuitySegment b, boolean byStartX) {
        if ( byStartX && a.getStart().x() != b.getStart().x() ) {
            return a.getStart().x() < b.getStart().x();
        }
        return a.compareTo(b) < 0;
    }

    /**
    Stable merge sort, by the x of the start then the canonical order, or by
    the canonical order only
    */
    private static void sortSegments(ArrayList<DiscontinuitySegment> segments, boolean byStartX) {
        final int n = segments.size();
        final ArrayList<DiscontinuitySegment> buffer = new ArrayList<>(segments);
        ArrayList<DiscontinuitySegment> from = segments;
        ArrayList<DiscontinuitySegment> to = buffer;
        for ( int width = 1; width < n; width *= 2 ) {
            for ( int low = 0; low < n; low += 2 * width ) {
                final int middle = low + width < n ? low + width : n;
                final int high = low + 2 * width < n ? low + 2 * width : n;
                int i = low;
                int j = middle;
                for ( int k = low; k < high; k++ ) {
                    if ( i < middle && (j >= high || !precedes(from.get(j), from.get(i), byStartX)) ) {
                        to.set(k, from.get(i++));
                    }
                    else {
                        to.set(k, from.get(j++));
                    }
                }
            }
            final ArrayList<DiscontinuitySegment> swap = from;
            from = to;
            to = swap;
        }
        if ( from != segments ) {
            for ( int i = 0; i < n; i++ ) {
                segments.set(i, from.get(i));
            }
        }
    }

    /**
    @param index the boxes of the meshes, in their order
    @param withEvents false: the contact lines only
    */
    public static void locate(
        PatchMesh receiver,
        ArrayList<PatchMesh> meshes,
        ArrayList<SourcePolygon> sources,
        OccluderIndex index,
        boolean withEvents,
        WeilerAthertonPolygonClipper clipper) {
        final double tolerance = RELATIVE_TOLERANCE * receiver.getSize();
        final ArrayList<DiscontinuitySegment> segments = new ArrayList<>();
        final ArrayList<Integer> candidates = new ArrayList<>();
        final ArrayList<Integer> buffer = new ArrayList<>();
        addContactSegments(receiver, meshes, index, tolerance, candidates, buffer, segments);
        if ( withEvents ) {
            for ( int s = 0; s < sources.size(); s++ ) {
                locateSource(receiver, sources.get(s), meshes, index, clipper, tolerance, candidates, buffer,
                    segments);
            }
        }
        finish(receiver, tolerance, segments);
        receiver.getDiscontinuities().setSegments(segments);
    }
}
