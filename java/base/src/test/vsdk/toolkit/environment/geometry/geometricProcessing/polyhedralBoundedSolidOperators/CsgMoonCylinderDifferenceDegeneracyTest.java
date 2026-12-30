package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;

import java.util.ArrayList;
import java.util.HashMap;
import java.util.HashSet;
import java.util.List;
import java.util.Map;
import java.util.Set;
import java.util.stream.Stream;

import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.Arguments;
import org.junit.jupiter.params.provider.MethodSource;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.volume.Cone;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidValidationEngine;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidLoop;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidVertex;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.fail;

class CsgMoonCylinderDifferenceDegeneracyTest
{
    private static final double RADIUS = 0.15;
    private static final double HEIGHT = 0.5;
    private static final double TOLERANCE = 1.0e-9;
    private static final Vector3Dd MOON_OFFSET =
        new Vector3Dd(0.11, 0.0, 0.06);

    @ParameterizedTest(name = "{0}")
    @MethodSource("moonCylinderResolutionVariants")
    void given_offsetCylindersWithResolutionVariants_when_subtracting_then_moonHasNoDegenerateTopology(
        String label,
        int aRadialDivisions,
        int aHeightDivisions,
        int bRadialDivisions,
        int bHeightDivisions)
    {
        // 1. Arrange
        PolyhedralBoundedSolid moon;

        // Action / Assert
        try {
            moon = createMoon(aRadialDivisions, aHeightDivisions,
                bRadialDivisions, bHeightDivisions);
        }
        catch ( StackOverflowError error ) {
            fail(label + " should build the moon without overflowing the " +
                "boolean pipeline stack", error);
            return;
        }
        catch ( RuntimeException error ) {
            fail(label + " should build the moon without runtime failures",
                error);
            return;
        }

        // Assert
        List<String> degeneracies = auditDegenerateTopology(moon);
        assertThat(degeneracies).as(label).isEmpty();
    }

    private static Stream<Arguments> moonCylinderResolutionVariants()
    {
        return Stream.of(
            Arguments.of("same radial and height: A(16,1) - B(16,1)",
                16, 1, 16, 1),
            Arguments.of("kurlander baseline: A(30,1) - B(30,1)",
                30, 1, 30, 1),
            Arguments.of("same radial and height: A(24,8) - B(24,8)",
                24, 8, 24, 8),
            Arguments.of("same radial and height: A(30,8) - B(30,8)",
                30, 8, 30, 8),
            Arguments.of("same radial, B taller discretization: A(16,1) - B(16,8)",
                16, 1, 16, 8),
            Arguments.of("same radial, A taller discretization: A(16,8) - B(16,1)",
                16, 8, 16, 1),
            Arguments.of("same radial, B taller discretization: A(30,1) - B(30,8)",
                30, 1, 30, 8),
            Arguments.of("same radial, A taller discretization: A(30,8) - B(30,1)",
                30, 8, 30, 1),
            Arguments.of("different radial, same height: A(24,1) - B(16,1)",
                24, 1, 16, 1),
            Arguments.of("different radial, same height: A(16,1) - B(24,1)",
                16, 1, 24, 1),
            Arguments.of("different radial, same height: A(30,1) - B(24,1)",
                30, 1, 24, 1),
            Arguments.of("different radial, same height: A(24,1) - B(30,1)",
                24, 1, 30, 1),
            Arguments.of("different radial, same height: A(36,1) - B(30,1)",
                36, 1, 30, 1),
            Arguments.of("different radial, same height: A(30,1) - B(36,1)",
                30, 1, 36, 1),
            Arguments.of("different radial and height: A(12,4) - B(16,8)",
                12, 4, 16, 8),
            Arguments.of("different radial and height: A(16,8) - B(12,4)",
                16, 8, 12, 4),
            Arguments.of("different radial and height: A(30,8) - B(24,4)",
                30, 8, 24, 4),
            Arguments.of("different radial and height: A(24,4) - B(30,8)",
                24, 4, 30, 8),
            Arguments.of("different radial and height: A(8,2) - B(12,3)",
                8, 2, 12, 3),
            Arguments.of("different radial and height: A(12,3) - B(8,2)",
                12, 3, 8, 2)
        );
    }

    private static PolyhedralBoundedSolid createMoon(
        int aRadialDivisions,
        int aHeightDivisions,
        int bRadialDivisions,
        int bHeightDivisions)
    {
        PolyhedralBoundedSolid a = createCylinder(aRadialDivisions,
            aHeightDivisions);
        PolyhedralBoundedSolid b = createCylinder(bRadialDivisions,
            bHeightDivisions);
        Matrix4x4d translation = new Matrix4x4d();

        translation = translation.translation(MOON_OFFSET);
        PolyhedralBoundedSolidModeler.applyTransformation(b, translation);
        return PolyhedralBoundedSolidModeler.setOp(
            a, b, PolyhedralBoundedSolidModeler.SUBTRACT,
            false, true,
            Boolean.getBoolean("vsdk.strictValidationBenchmark"));
    }

    private static PolyhedralBoundedSolid createCylinder(
        int radialDivisions,
        int heightDivisions)
    {
        PolyhedralBoundedSolid cylinder = new Cone(RADIUS, RADIUS, HEIGHT)
            .exportToPolyhedralBoundedSolid(radialDivisions, heightDivisions);

        assertThat(PolyhedralBoundedSolidValidationEngine
            .validateIntermediate(cylinder, false)).isTrue();
        return cylinder;
    }

    private static List<String> auditDegenerateTopology(
        PolyhedralBoundedSolid solid)
    {
        List<String> failures = new ArrayList<String>();

        if ( solid == null ) {
            failures.add("moon result is null");
            return failures;
        }

        if ( solid.getVerticesList().size() <= 0 ) {
            failures.add("moon result has no vertices");
        }
        if ( solid.getEdgesList().size() <= 0 ) {
            failures.add("moon result has no edges");
        }
        if ( solid.getPolygonsList().size() <= 0 ) {
            failures.add("moon result has no faces");
        }
        if ( !PolyhedralBoundedSolidValidationEngine
                 .validateIntermediate(solid, false) ) {
            failures.add("validateIntermediate rejected the moon result");
        }
        if ( !PolyhedralBoundedSolidValidationEngine.validateStrict(solid) ) {
            failures.add("validateStrict rejected the moon result");
        }

        auditVertices(solid, failures);
        auditEdges(solid, failures);
        auditVertexValence(solid, failures);
        auditFacesAndLoops(solid, failures);
        return failures;
    }

    private static void auditVertices(PolyhedralBoundedSolid solid,
                                      List<String> failures)
    {
        Set<Integer> vertexIds = new HashSet<Integer>();
        int i;
        int j;

        for ( i = 0; i < solid.getVerticesList().size(); i++ ) {
            _PolyhedralBoundedSolidVertex vertex =
                solid.getVerticesList().get(i);

            if ( vertex == null ) {
                failures.add("vertex list contains a null vertex at index " +
                    i);
                continue;
            }
            if ( !vertexIds.add(Integer.valueOf(vertex.getId())) ) {
                failures.add("vertex id " + vertex.getId() + " is repeated");
            }
            if ( vertex.getPosition() == null ) {
                failures.add("vertex " + vertex.getId() + " has null position");
            }
            if ( vertex.getEmanatingHalfEdge() == null ) {
                failures.add("vertex " + vertex.getId() +
                    " has no emanating half-edge");
            }
            else if ( vertex.getEmanatingHalfEdge().getStartingVertex() == null ) {
                failures.add("vertex " + vertex.getId() +
                    " points to an emanating half-edge with no start vertex");
            }
            else if ( vertex.getEmanatingHalfEdge().getStartingVertex() != vertex ) {
                failures.add("vertex " + vertex.getId() +
                    " points to an emanating half-edge that starts at vertex " +
                    vertex.getEmanatingHalfEdge().getStartingVertex().getId());
            }
        }

        for ( i = 0; i < solid.getVerticesList().size(); i++ ) {
            _PolyhedralBoundedSolidVertex first =
                solid.getVerticesList().get(i);
            if ( first == null || first.getPosition() == null ) {
                continue;
            }
            for ( j = i + 1; j < solid.getVerticesList().size(); j++ ) {
                _PolyhedralBoundedSolidVertex second =
                    solid.getVerticesList().get(j);
                if ( second == null || second.getPosition() == null ) {
                    continue;
                }
                if ( samePosition(first.getPosition(), second.getPosition()) ) {
                    failures.add("vertices " + first.getId() + " and " +
                        second.getId() + " share the same position " +
                        first.getPosition());
                }
            }
        }
    }

    private static void auditEdges(PolyhedralBoundedSolid solid,
                                   List<String> failures)
    {
        Set<Integer> edgeIds = new HashSet<Integer>();
        int i;

        for ( i = 0; i < solid.getEdgesList().size(); i++ ) {
            _PolyhedralBoundedSolidEdge edge = solid.getEdgesList().get(i);

            if ( edge == null ) {
                failures.add("edge list contains a null edge at index " + i);
                continue;
            }
            if ( !edgeIds.add(Integer.valueOf(edge.getId())) ) {
                failures.add("edge id " + edge.getId() + " is repeated");
            }
            if ( edge.getRightHalf() == null ) {
                failures.add("edge " + edge.getId() + " has null right half");
            }
            if ( edge.getLeftHalf() == null ) {
                failures.add("edge " + edge.getId() + " has null left half");
            }
            if ( edge.getRightHalf() == null || edge.getLeftHalf() == null ) {
                continue;
            }
            if ( edge.getRightHalf().getParentEdge() != edge ) {
                failures.add("edge " + edge.getId() +
                    " right half does not point back to the edge");
            }
            if ( edge.getLeftHalf().getParentEdge() != edge ) {
                failures.add("edge " + edge.getId() +
                    " left half does not point back to the edge");
            }
            if ( edge.getRightHalf().getStartingVertex() == null ||
                 edge.getLeftHalf().getStartingVertex() == null ) {
                failures.add("edge " + edge.getId() +
                    " has a half-edge without starting vertex");
                continue;
            }
            if ( samePosition(edge.getRightHalf().getStartingVertex().getPosition(),
                    edge.getLeftHalf().getStartingVertex().getPosition()) ) {
                failures.add("edge " + edge.getId() +
                    " is geometrically zero-length between vertex " +
                    edge.getRightHalf().getStartingVertex().getId() + " and vertex " +
                    edge.getLeftHalf().getStartingVertex().getId());
            }
        }
    }

    private static void auditVertexValence(PolyhedralBoundedSolid solid,
                                           List<String> failures)
    {
        Map<_PolyhedralBoundedSolidVertex, Integer> edgeValence =
            new HashMap<_PolyhedralBoundedSolidVertex, Integer>();
        Map<_PolyhedralBoundedSolidVertex, Integer> outgoingHalfEdges =
            new HashMap<_PolyhedralBoundedSolidVertex, Integer>();
        int i;
        int j;

        for ( i = 0; i < solid.getVerticesList().size(); i++ ) {
            _PolyhedralBoundedSolidVertex vertex =
                solid.getVerticesList().get(i);
            if ( vertex != null ) {
                edgeValence.put(vertex, Integer.valueOf(0));
                outgoingHalfEdges.put(vertex, Integer.valueOf(0));
            }
        }

        for ( i = 0; i < solid.getEdgesList().size(); i++ ) {
            _PolyhedralBoundedSolidEdge edge = solid.getEdgesList().get(i);
            if ( edge == null ) {
                continue;
            }
            countEdgeEndpoint(edgeValence, edge.getRightHalf());
            countEdgeEndpoint(edgeValence, edge.getLeftHalf());
        }

        for ( i = 0; i < solid.getPolygonsList().size(); i++ ) {
            _PolyhedralBoundedSolidFace face = solid.getPolygonsList().get(i);
            if ( face == null || face.getBoundariesList() == null ) {
                continue;
            }
            for ( j = 0; j < face.getBoundariesList().size(); j++ ) {
                countLoopOutgoingHalfEdges(outgoingHalfEdges,
                    face.getBoundariesList().get(j));
            }
        }

        for ( i = 0; i < solid.getVerticesList().size(); i++ ) {
            _PolyhedralBoundedSolidVertex vertex =
                solid.getVerticesList().get(i);
            if ( vertex == null ) {
                continue;
            }
            if ( edgeValence.get(vertex).intValue() < 3 ) {
                failures.add("vertex " + vertex.getId() +
                    " has edge valence " + edgeValence.get(vertex));
            }
            if ( outgoingHalfEdges.get(vertex).intValue() < 3 ) {
                failures.add("vertex " + vertex.getId() +
                    " has only " + outgoingHalfEdges.get(vertex) +
                    " outgoing half-edges");
            }
            if ( !edgeValence.get(vertex).equals(outgoingHalfEdges.get(vertex)) ) {
                failures.add("vertex " + vertex.getId() +
                    " has edge valence " + edgeValence.get(vertex) +
                    " but " + outgoingHalfEdges.get(vertex) +
                    " outgoing half-edges");
            }
        }
    }

    private static void countEdgeEndpoint(
        Map<_PolyhedralBoundedSolidVertex, Integer> edgeValence,
        _PolyhedralBoundedSolidHalfEdge halfEdge)
    {
        if ( halfEdge == null || halfEdge.getStartingVertex() == null ||
             !edgeValence.containsKey(halfEdge.getStartingVertex()) ) {
            return;
        }
        edgeValence.put(halfEdge.getStartingVertex(),
            Integer.valueOf(edgeValence.get(halfEdge.getStartingVertex())
                .intValue() + 1));
    }

    private static void countLoopOutgoingHalfEdges(
        Map<_PolyhedralBoundedSolidVertex, Integer> outgoingHalfEdges,
        _PolyhedralBoundedSolidLoop loop)
    {
        int i;

        if ( loop == null || loop.getHalfEdgesList() == null ) {
            return;
        }
        for ( i = 0; i < loop.getHalfEdgesList().size(); i++ ) {
            _PolyhedralBoundedSolidHalfEdge halfEdge =
                loop.getHalfEdgesList().get(i);
            if ( halfEdge == null || halfEdge.getStartingVertex() == null ||
                 !outgoingHalfEdges.containsKey(halfEdge.getStartingVertex()) ) {
                continue;
            }
            outgoingHalfEdges.put(halfEdge.getStartingVertex(),
                Integer.valueOf(outgoingHalfEdges.get(halfEdge.getStartingVertex())
                    .intValue() + 1));
        }
    }

    private static void auditFacesAndLoops(PolyhedralBoundedSolid solid,
                                           List<String> failures)
    {
        Set<Integer> faceIds = new HashSet<Integer>();
        int i;
        int j;

        for ( i = 0; i < solid.getPolygonsList().size(); i++ ) {
            _PolyhedralBoundedSolidFace face = solid.getPolygonsList().get(i);

            if ( face == null ) {
                failures.add("face list contains a null face at index " + i);
                continue;
            }
            if ( !faceIds.add(Integer.valueOf(face.getId())) ) {
                failures.add("face id " + face.getId() + " is repeated");
            }
            if ( face.getBoundariesList() == null ||
                 face.getBoundariesList().size() <= 0 ) {
                failures.add("face " + face.getId() + " has no boundary loops");
                continue;
            }

            for ( j = 0; j < face.getBoundariesList().size(); j++ ) {
                auditLoop(face, face.getBoundariesList().get(j), j, failures);
            }
            auditRepeatedVerticesAcrossFace(face, failures);
        }
    }

    private static void auditLoop(_PolyhedralBoundedSolidFace face,
                                  _PolyhedralBoundedSolidLoop loop,
                                  int loopIndex,
                                  List<String> failures)
    {
        List<_PolyhedralBoundedSolidHalfEdge> halfEdges =
            new ArrayList<_PolyhedralBoundedSolidHalfEdge>();
        Set<Integer> vertexIds = new HashSet<Integer>();
        int i;
        int j;

        if ( loop == null ) {
            failures.add("face " + face.getId() + " has null loop " + loopIndex);
            return;
        }
        if ( loop.getParentFace() != face ) {
            failures.add("face " + face.getId() + " loop " + loopIndex +
                " does not point back to the face");
        }
        if ( loop.getBoundaryStartHalfEdge() == null ) {
            failures.add("face " + face.getId() + " loop " + loopIndex +
                " has null boundary start");
            return;
        }
        if ( loop.getHalfEdgesList() == null ) {
            failures.add("face " + face.getId() + " loop " + loopIndex +
                " has null half-edge list");
            return;
        }
        if ( loop.getHalfEdgesList().size() < 3 ) {
            failures.add("face " + face.getId() + " loop " + loopIndex +
                " has fewer than three half-edges");
        }

        for ( i = 0; i < loop.getHalfEdgesList().size(); i++ ) {
            _PolyhedralBoundedSolidHalfEdge halfEdge =
                loop.getHalfEdgesList().get(i);
            halfEdges.add(halfEdge);
            auditHalfEdge(face, loopIndex, i, loop, halfEdge, failures);
            if ( halfEdge == null || halfEdge.getStartingVertex() == null ) {
                continue;
            }
            if ( !vertexIds.add(
                    Integer.valueOf(halfEdge.getStartingVertex().getId())) ) {
                failures.add("face " + face.getId() + " loop " + loopIndex +
                    " repeats vertex " + halfEdge.getStartingVertex().getId());
            }
        }

        for ( i = 0; i < halfEdges.size(); i++ ) {
            _PolyhedralBoundedSolidHalfEdge first = halfEdges.get(i);
            if ( first == null || first.getStartingVertex() == null ||
                 first.getStartingVertex().getPosition() == null ) {
                continue;
            }
            for ( j = i + 1; j < halfEdges.size(); j++ ) {
                _PolyhedralBoundedSolidHalfEdge second = halfEdges.get(j);
                if ( second == null || second.getStartingVertex() == null ||
                     second.getStartingVertex().getPosition() == null ) {
                    continue;
                }
                if ( samePosition(first.getStartingVertex().getPosition(),
                        second.getStartingVertex().getPosition()) ) {
                    failures.add("face " + face.getId() + " loop " + loopIndex +
                        " repeats position " +
                        first.getStartingVertex().getPosition() +
                        " at vertices " + first.getStartingVertex().getId() +
                        " and " + second.getStartingVertex().getId());
                }
            }
        }

        if ( loopAreaMagnitude(loop) <= TOLERANCE ) {
            failures.add("face " + face.getId() + " loop " + loopIndex +
                " has zero area");
        }
    }

    private static void auditHalfEdge(
        _PolyhedralBoundedSolidFace face,
        int loopIndex,
        int halfEdgeIndex,
        _PolyhedralBoundedSolidLoop loop,
        _PolyhedralBoundedSolidHalfEdge halfEdge,
        List<String> failures)
    {
        _PolyhedralBoundedSolidHalfEdge next;
        _PolyhedralBoundedSolidHalfEdge previous;
        _PolyhedralBoundedSolidHalfEdge mirror;

        if ( halfEdge == null ) {
            failures.add("face " + face.getId() + " loop " + loopIndex +
                " has null half-edge at index " + halfEdgeIndex);
            return;
        }
        if ( halfEdge.getParentLoop() != loop ) {
            failures.add("half-edge " + halfEdge.getId() +
                " does not point back to face " + face.getId() + " loop " +
                loopIndex);
        }
        if ( halfEdge.getParentEdge() == null ) {
            failures.add("half-edge " + halfEdge.getId() +
                " has null parent edge");
        }
        if ( halfEdge.getStartingVertex() == null ) {
            failures.add("half-edge " + halfEdge.getId() +
                " has null starting vertex");
        }

        next = safeNext(halfEdge);
        previous = safePrevious(halfEdge);
        mirror = safeMirror(halfEdge);

        if ( next == null ) {
            failures.add("half-edge " + halfEdge.getId() + " has null next");
        }
        if ( previous == null ) {
            failures.add("half-edge " + halfEdge.getId() + " has null previous");
        }
        if ( mirror == null ) {
            failures.add("half-edge " + halfEdge.getId() + " has null mirror");
        }
        else if ( safeMirror(mirror) != halfEdge ) {
            failures.add("half-edge " + halfEdge.getId() +
                " mirror does not mirror back");
        }

        if ( next != null && next.getStartingVertex() != null &&
             halfEdge.getStartingVertex() != null &&
             samePosition(halfEdge.getStartingVertex().getPosition(),
                 next.getStartingVertex().getPosition()) ) {
            failures.add("half-edge " + halfEdge.getId() +
                " is geometrically zero-length from vertex " +
                halfEdge.getStartingVertex().getId() + " to vertex " +
                next.getStartingVertex().getId());
        }
    }

    private static void auditRepeatedVerticesAcrossFace(
        _PolyhedralBoundedSolidFace face,
        List<String> failures)
    {
        List<_PolyhedralBoundedSolidVertex> vertices =
            new ArrayList<_PolyhedralBoundedSolidVertex>();
        int i;
        int j;

        for ( i = 0; i < face.getBoundariesList().size(); i++ ) {
            _PolyhedralBoundedSolidLoop loop = face.getBoundariesList().get(i);
            if ( loop == null || loop.getHalfEdgesList() == null ) {
                continue;
            }
            for ( j = 0; j < loop.getHalfEdgesList().size(); j++ ) {
                _PolyhedralBoundedSolidHalfEdge halfEdge =
                    loop.getHalfEdgesList().get(j);
                if ( halfEdge != null ) {
                    vertices.add(halfEdge.getStartingVertex());
                }
            }
        }

        for ( i = 0; i < vertices.size(); i++ ) {
            _PolyhedralBoundedSolidVertex first = vertices.get(i);
            if ( first == null || first.getPosition() == null ) {
                continue;
            }
            for ( j = i + 1; j < vertices.size(); j++ ) {
                _PolyhedralBoundedSolidVertex second = vertices.get(j);
                if ( second == null || second.getPosition() == null ) {
                    continue;
                }
                if ( first == second ) {
                    failures.add("face " + face.getId() +
                        " references vertex " + first.getId() +
                        " more than once");
                }
                else if ( samePosition(first.getPosition(), second.getPosition()) ) {
                    failures.add("face " + face.getId() +
                        " references coincident vertices " + first.getId() +
                        " and " + second.getId());
                }
            }
        }
    }

    private static _PolyhedralBoundedSolidHalfEdge safeNext(
        _PolyhedralBoundedSolidHalfEdge halfEdge)
    {
        try {
            return halfEdge.next();
        }
        catch ( RuntimeException error ) {
            return null;
        }
    }

    private static _PolyhedralBoundedSolidHalfEdge safePrevious(
        _PolyhedralBoundedSolidHalfEdge halfEdge)
    {
        try {
            return halfEdge.previous();
        }
        catch ( RuntimeException error ) {
            return null;
        }
    }

    private static _PolyhedralBoundedSolidHalfEdge safeMirror(
        _PolyhedralBoundedSolidHalfEdge halfEdge)
    {
        try {
            return halfEdge.mirrorHalfEdge();
        }
        catch ( RuntimeException error ) {
            return null;
        }
    }

    private static double loopAreaMagnitude(_PolyhedralBoundedSolidLoop loop)
    {
        Vector3Dd normalAccumulator = new Vector3Dd();
        int i;

        if ( loop == null || loop.getHalfEdgesList() == null ||
             loop.getHalfEdgesList().size() < 3 ) {
            return 0.0;
        }

        for ( i = 0; i < loop.getHalfEdgesList().size(); i++ ) {
            _PolyhedralBoundedSolidHalfEdge halfEdge =
                loop.getHalfEdgesList().get(i);
            _PolyhedralBoundedSolidHalfEdge next = safeNext(halfEdge);
            if ( halfEdge == null || next == null ||
                 halfEdge.getStartingVertex() == null ||
                 next.getStartingVertex() == null ||
                 halfEdge.getStartingVertex().getPosition() == null ||
                 next.getStartingVertex().getPosition() == null ) {
                return 0.0;
            }

            Vector3Dd p = halfEdge.getStartingVertex().getPosition();
            Vector3Dd q = next.getStartingVertex().getPosition();

            normalAccumulator = normalAccumulator.add(new Vector3Dd(
                (p.y() - q.y()) * (p.z() + q.z()),
                (p.z() - q.z()) * (p.x() + q.x()),
                (p.x() - q.x()) * (p.y() + q.y())));
        }
        return normalAccumulator.length();
    }

    private static boolean samePosition(Vector3Dd first, Vector3Dd second)
    {
        if ( first == null || second == null ) {
            return false;
        }
        return first.subtract(second).length() <= TOLERANCE;
    }
}
