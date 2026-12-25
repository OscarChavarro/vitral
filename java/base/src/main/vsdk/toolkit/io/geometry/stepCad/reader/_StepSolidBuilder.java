package vsdk.toolkit.io.geometry.stepCad.reader;

import java.util.ArrayList;
import java.util.HashMap;
import java.util.LinkedHashMap;
import java.util.LinkedHashSet;
import java.util.List;
import java.util.Map;
import java.util.Set;

import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidLoop;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidVertex;

/**
Traverses the flat entity map produced by `_StepTokenizer` and
reconstructs a `PolyhedralBoundedSolid` by direct half-edge
construction.

Traversal root is the single MANIFOLD_SOLID_BREP entity, from which
the reconstruction descends:

  MANIFOLD_SOLID_BREP
    -> CLOSED_SHELL -> [ADVANCED_FACE]
       -> [FACE_OUTER_BOUND | FACE_BOUND] -> EDGE_LOOP
          -> [ORIENTED_EDGE] -> EDGE_CURVE
             -> VERTEX_POINT -> CARTESIAN_POINT

The reconstruction proceeds in four passes to avoid forward-reference
issues inherent in the circular half-edge data structure:

  Pass 1 — Vertex positions: collect every reachable VERTEX_POINT
            and create one `_PolyhedralBoundedSolidVertex` per point.
  Pass 2 — Face / loop / half-edge topology: for each ADVANCED_FACE,
            create its face, loops, and half-edges in loop traversal
            order; record which EDGE_CURVE each half-edge belongs to
            and whether the oriented edge was .T. or .F.
  Pass 3 — Edge wiring: group half-edges by EDGE_CURVE id; for each
            pair create one `_PolyhedralBoundedSolidEdge`, assign the
            .T. half as rightHalf and the .F. half as leftHalf, and
            write parentEdge on both.
  Pass 4 — Emanating half-edge: for each vertex, set
            `emanatingHalfEdge` to the first half-edge built from it.

Everything is numbered in the order the faces reach it: the faces in the
order of the CLOSED_SHELL, the vertices in the order their EDGE_CURVEs are
first reached (start vertices, then end vertices), and the edges in that
same EDGE_CURVE order.

Orientation assumptions (same as in the writer):
  - ORIENTED_EDGE .T. → the contributing vertex for the loop position
    is the EDGE_CURVE start vertex (= rightHalf in Mantyla terms).
  - ORIENTED_EDGE .F. → the contributing vertex is the EDGE_CURVE end
    vertex.

Edge geometry tolerance:
  Vertex positions are always taken from the VERTEX_POINT references
  in EDGE_CURVE params[1] and params[2], never from the geometry
  entity in params[3].  Consequently the geometry type in params[3]
  is irrelevant to topological reconstruction and is accepted without
  validation.  Supported geometry types include:
    - LINE               — straight edge (produced by StepWriter)
    - SURFACE_CURVE      — parametric wrapper around a 3D curve;
                           topology is unaffected.
    - B_SPLINE_CURVE_WITH_KNOTS (degree 1, two control points) —
                           treated as a straight-line segment.  This is
                           valid for faces that have been planarised
                           before export (tangent directions coincide
                           with the chord between the two VERTEX_POINTs).
  Any other geometry type is tolerated silently; its edge contributes
  only the two VERTEX_POINT endpoints to the B-rep topology.

This is an internal collaborator of `StepReader`.
*/
public class _StepSolidBuilder {

    private final Map<Integer, _StepEntity> entities;

    /**
    Scale factor applied to every vertex coordinate to convert the file's
    length unit to metres.  Detected from the SI_UNIT length entity; defaults
    to 1.0 (metres) when the unit cannot be determined.
    */
    private final double unitToMetre;

    /** Start and end VERTEX_POINT of each EDGE_CURVE, in reaching order. */
    private final Map<Integer, Integer> ecStartVpId = new LinkedHashMap<>();
    private final Map<Integer, Integer> ecEndVpId = new LinkedHashMap<>();

    private final Map<Integer, _PolyhedralBoundedSolidVertex> vertexByVpId =
        new HashMap<>();

    /** Per EDGE_CURVE: its half-edge of orientation .T. and of .F. */
    private final Map<Integer, _PolyhedralBoundedSolidHalfEdge> forwardHalfEdge =
        new HashMap<>();
    private final Map<Integer, _PolyhedralBoundedSolidHalfEdge> reverseHalfEdge =
        new HashMap<>();

    /** Every half-edge, in the order they are built. */
    private final List<_PolyhedralBoundedSolidHalfEdge> halfEdges =
        new ArrayList<>();

    private _StepSolidBuilder(Map<Integer, _StepEntity> entities)
    {
        this.entities = entities;
        this.unitToMetre = detectLengthUnitScale();
    }

    public static PolyhedralBoundedSolid build(Map<Integer, _StepEntity> entities)
    {
        return new _StepSolidBuilder(entities).buildInternal();
    }

    //=================================================================

    private PolyhedralBoundedSolid buildInternal()
    {
        _StepEntity shell = require(findClosedShellId(), "CLOSED_SHELL");
        List<_StepEntity> faces =
            referenced(shell.getParams().get(1), "ADVANCED_FACE");

        collectEdgeCurveEndpoints(faces);

        PolyhedralBoundedSolid solid = new PolyhedralBoundedSolid();

        pass1CreateVertices(solid);
        pass2CreateFacesAndHalfEdges(solid, faces);
        pass3WireEdges(solid);
        pass4SetEmanatingHalfEdges();

        solid.setMaxVertexId(vertexByVpId.size());
        solid.setMaxFaceId(faces.size());
        return solid;
    }

    //=================================================================
    //= TRAVERSAL =====================================================

    private int findClosedShellId()
    {
        for ( _StepEntity e : entities.values() ) {
            if ( "MANIFOLD_SOLID_BREP".equals(e.getName()) ) {
                return _StepTokenizer.parseRef(e.getParams().get(1));
            }
        }
        throw new IllegalStateException(
            "STEP file contains no MANIFOLD_SOLID_BREP entity.");
    }

    /** The entities of an aggregate of references, of the expected type. */
    private List<_StepEntity> referenced(String aggregate, String expectedName)
    {
        List<String> tokens = _StepTokenizer.parseAggregate(aggregate);
        List<_StepEntity> referenced = new ArrayList<>(tokens.size());
        for ( String token : tokens ) {
            referenced.add(require(_StepTokenizer.parseRef(token), expectedName));
        }
        return referenced;
    }

    /**
    The EDGE_LOOPs of the FACE_OUTER_BOUNDs and FACE_BOUNDs of the face;
    bounds that are not in the file are skipped.
    */
    private List<_StepEntity> loopsOf(_StepEntity face)
    {
        List<_StepEntity> loops = new ArrayList<>();
        for ( String boundToken :
                  _StepTokenizer.parseAggregate(face.getParams().get(1)) ) {
            _StepEntity bound =
                entities.get(_StepTokenizer.parseRef(boundToken));
            if ( bound != null ) {
                loops.add(require(_StepTokenizer.parseRef(bound.getParams().get(1)),
                    "EDGE_LOOP"));
            }
        }
        return loops;
    }

    private List<_StepEntity> orientedEdgesOf(_StepEntity loop)
    {
        return referenced(loop.getParams().get(1), "ORIENTED_EDGE");
    }

    private static int edgeCurveId(_StepEntity orientedEdge)
    {
        return _StepTokenizer.parseRef(orientedEdge.getParams().get(3));
    }

    /**
    Collects the start and end VERTEX_POINT of every EDGE_CURVE of the faces,
    so that Pass 2 can resolve vertex references without re-traversal.
    Vertex positions come only from EDGE_CURVE params[1] and params[2]; the
    geometry entity in params[3] does not affect the topology.
    */
    private void collectEdgeCurveEndpoints(List<_StepEntity> faces)
    {
        for ( _StepEntity face : faces ) {
            for ( _StepEntity loop : loopsOf(face) ) {
                for ( _StepEntity orientedEdge : orientedEdgesOf(loop) ) {
                    int ecId = edgeCurveId(orientedEdge);
                    if ( ecStartVpId.containsKey(ecId) ) {
                        continue;
                    }
                    _StepEntity ec = require(ecId, "EDGE_CURVE");
                    ecStartVpId.put(ecId,
                        _StepTokenizer.parseRef(ec.getParams().get(1)));
                    ecEndVpId.put(ecId,
                        _StepTokenizer.parseRef(ec.getParams().get(2)));
                }
            }
        }
    }

    //=================================================================
    //= PASS 1: VERTICES ==============================================

    private void pass1CreateVertices(PolyhedralBoundedSolid solid)
    {
        Set<Integer> vpIds = new LinkedHashSet<>(ecStartVpId.values());
        vpIds.addAll(ecEndVpId.values());

        int pbsId = 1;
        for ( int vpId : vpIds ) {
            vertexByVpId.put(vpId, new _PolyhedralBoundedSolidVertex(
                solid, resolveVertexPosition(vpId), pbsId));
            pbsId++;
        }
    }

    private Vector3Dd resolveVertexPosition(int vpId)
    {
        _StepEntity vp = require(vpId, "VERTEX_POINT");
        int cpId = _StepTokenizer.parseRef(vp.getParams().get(1));
        _StepEntity cp = require(cpId, "CARTESIAN_POINT");
        List<String> coords =
            _StepTokenizer.parseAggregate(cp.getParams().get(1));
        double x = _StepTokenizer.parseDouble(coords.get(0)) * unitToMetre;
        double y = _StepTokenizer.parseDouble(coords.get(1)) * unitToMetre;
        double z = _StepTokenizer.parseDouble(coords.get(2)) * unitToMetre;
        return new Vector3Dd(x, y, z);
    }

    /**
    Scans the entity map for a compound entity that declares both
    LENGTH_UNIT and SI_UNIT, and returns the scale factor of its SI prefix
    to convert to metres: 1.0 (metres) when there is no such entity or the
    prefix is `$` or unrecognised.
    */
    private double detectLengthUnitScale()
    {
        for ( _StepEntity e : entities.values() ) {
            if ( !_StepEntity.COMPLEX_NAME.equals(e.getName()) ) {
                continue;
            }
            String body = e.getParams().get(0);
            int siPos = body.indexOf("SI_UNIT(");
            if ( !body.contains("LENGTH_UNIT") || siPos < 0 ) {
                continue;
            }
            // SI_UNIT(prefix,name), where prefix is $ or an enum like .MILLI.
            int open = siPos + "SI_UNIT(".length();
            int close = body.indexOf(')', open);
            if ( close < 0 ) {
                continue;
            }
            String siParams = body.substring(open, close);
            int comma = siParams.indexOf(',');
            String prefix = comma >= 0 ? siParams.substring(0, comma) : siParams;
            return siPrefixToScale(prefix.strip());
        }
        return 1.0;
    }

    private static double siPrefixToScale(String prefix)
    {
        switch ( prefix ) {
            case ".ATTO.":   return 1e-18;
            case ".FEMTO.":  return 1e-15;
            case ".PICO.":   return 1e-12;
            case ".NANO.":   return 1e-9;
            case ".MICRO.":  return 1e-6;
            case ".MILLI.":  return 1e-3;
            case ".CENTI.":  return 1e-2;
            case ".DECI.":   return 1e-1;
            case ".DECA.":   return 1e1;
            case ".HECTO.":  return 1e2;
            case ".KILO.":   return 1e3;
            case ".MEGA.":   return 1e6;
            case ".GIGA.":   return 1e9;
            case ".TERA.":   return 1e12;
            default:         return 1.0;   // $ or unrecognised = metres
        }
    }

    //=================================================================
    //= PASS 2: FACES, LOOPS, HALF-EDGES ==============================

    private void pass2CreateFacesAndHalfEdges(PolyhedralBoundedSolid solid,
                                              List<_StepEntity> faces)
    {
        int faceSeqId = 1;
        for ( _StepEntity faceEntity : faces ) {
            _PolyhedralBoundedSolidFace face =
                new _PolyhedralBoundedSolidFace(solid, faceSeqId);
            faceSeqId++;
            boolean faceSameSense = parseFaceSameSense(faceEntity);
            for ( _StepEntity loop : loopsOf(faceEntity) ) {
                buildLoop(face, loop, faceSameSense);
            }
        }
    }

    /**
    Reads ADVANCED_FACE param[3] (same_sense flag).
    Returns true when the face normal agrees with the underlying surface
    normal (.T.), false when it is reversed (.F.).  Any parse failure
    defaults to true (no flip).
    */
    private static boolean parseFaceSameSense(_StepEntity faceEntity)
    {
        if ( faceEntity.getParams().size() < 4 ) {
            return true;
        }
        return !".F.".equals(faceEntity.getParams().get(3).strip());
    }

    private void buildLoop(_PolyhedralBoundedSolidFace face,
                           _StepEntity loopEntity,
                           boolean faceSameSense)
    {
        _PolyhedralBoundedSolidLoop loop =
            new _PolyhedralBoundedSolidLoop(face);

        for ( _StepEntity oe : orientedEdgesOf(loopEntity) ) {
            int ecId = edgeCurveId(oe);
            // When same_sense = .F. the face normal is flipped, which means
            // the loop traversal direction is also reversed.  XOR-flipping
            // isForward restores the canonical half-edge direction so that
            // pass3 always sees exactly one .T. (rightHalf) and one .F.
            // (leftHalf) per EDGE_CURVE.
            boolean isForward =
                ".T.".equals(oe.getParams().get(4).strip()) == faceSameSense;

            int vpId = isForward
                ? ecStartVpId.get(ecId)
                : ecEndVpId.get(ecId);
            _PolyhedralBoundedSolidVertex v = vertexByVpId.get(vpId);

            _PolyhedralBoundedSolidHalfEdge he =
                new _PolyhedralBoundedSolidHalfEdge(
                    v, loop, face.getParentSolid());
            loop.getHalfEdgesList().add(he);
            (isForward ? forwardHalfEdge : reverseHalfEdge).put(ecId, he);
            halfEdges.add(he);
        }

        if ( loop.getHalfEdgesList().size() == 0 ) {
            return;
        }

        // When same_sense = .F., the STEP loop is wound in the opposite
        // direction (CW from outside).  The isForward flip above corrects
        // the rightHalf/leftHalf assignment for pass3, but the list order
        // still reflects the CW traversal.  Reversing the list here restores
        // CCW winding for rendering without affecting the per-edge
        // orientations already recorded.
        if ( !faceSameSense ) {
            loop.getHalfEdgesList().reverse();
        }

        loop.setBoundaryStartHalfEdge(loop.getHalfEdgesList().get(0));
    }

    //=================================================================
    //= PASS 3: EDGE WIRING ===========================================

    private void pass3WireEdges(PolyhedralBoundedSolid solid)
    {
        for ( int ecId : ecStartVpId.keySet() ) {
            _PolyhedralBoundedSolidHalfEdge right = forwardHalfEdge.get(ecId);
            _PolyhedralBoundedSolidHalfEdge left = reverseHalfEdge.get(ecId);
            if ( right == null || left == null ) {
                throw new IllegalStateException(
                    "EDGE_CURVE #" + ecId
                    + " is not referenced by exactly two ORIENTED_EDGEs "
                    + "with opposite orientations.");
            }
            _PolyhedralBoundedSolidEdge edge =
                new _PolyhedralBoundedSolidEdge(solid);
            edge.setRightHalf(right);
            edge.setLeftHalf(left);
            right.setParentEdge(edge);
            left.setParentEdge(edge);
        }
    }

    //=================================================================
    //= PASS 4: EMANATING HALF-EDGE ===================================

    private void pass4SetEmanatingHalfEdges()
    {
        for ( _PolyhedralBoundedSolidHalfEdge he : halfEdges ) {
            _PolyhedralBoundedSolidVertex v = he.getStartingVertex();
            if ( v.getEmanatingHalfEdge() == null ) {
                v.setEmanatingHalfEdge(he);
            }
        }
    }

    //=================================================================
    //= UTILITIES =====================================================

    private _StepEntity require(int id, String expectedName)
    {
        _StepEntity e = entities.get(id);
        if ( e == null ) {
            throw new IllegalStateException(
                "Expected entity #" + id
                + " (" + expectedName + ") but it was not found.");
        }
        if ( !expectedName.equals(e.getName()) ) {
            throw new IllegalStateException(
                "Entity #" + id + " expected to be " + expectedName
                + " but is " + e.getName() + ".");
        }
        return e;
    }
}
