package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidEulerOperators;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidValidationEngine;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidNumericPolicy;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidLoop;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidVertex;

import static org.assertj.core.api.Assertions.assertThat;

class CsgKurlanderBowlFirstStarRegressionTest
{
    private static final int STAR_VERTEX_COUNT = 10;

    @Test
    void given_kurlanderSingleMotifSelector_whenIndexing_thenStarsComeBeforeMoonsAndWrapsCircularly()
    {
        // 1. Arrange
        int starCount = CsgKurlanderBowlFixture.getSingleMotifStarCount();
        int moonCount = CsgKurlanderBowlFixture.getSingleMotifMoonCount();
        int motifCount = CsgKurlanderBowlFixture.getSingleMotifCount();

        // Action
        int firstMotifIndex = CsgKurlanderBowlFixture.normalizeSingleMotifIndex(0);
        int secondMotifIndex = CsgKurlanderBowlFixture.normalizeSingleMotifIndex(
            motifCount);
        int thirdMotifIndex = CsgKurlanderBowlFixture.normalizeSingleMotifIndex(-1);
        String firstMotifDescription = CsgKurlanderBowlFixture.describeSingleMotif(0);
        String secondMotifDescription = CsgKurlanderBowlFixture.describeSingleMotif(starCount);

        // Assert
        assertThat(starCount).isEqualTo(20);
        assertThat(moonCount).isEqualTo(20);
        assertThat(motifCount).isEqualTo(40);
        assertThat(firstMotifIndex).isZero();
        assertThat(secondMotifIndex).isZero();
        assertThat(thirdMotifIndex).isEqualTo(motifCount - 1);
        assertThat(firstMotifDescription).startsWith("STAR 1/20");
        assertThat(secondMotifDescription).startsWith("MOON 1/20");
    }

    @Test
    void given_kurlanderBowlAndFirstStar_when_subtractingStarFromBowl_then_resultStaysNonEmptyAndIntermediateValid()
    {
        // 1. Arrange
        PolyhedralBoundedSolid[] operands =
            CsgKurlanderBowlFixture.createBowlAndFirstStarOperands(0);

        // Action
        PolyhedralBoundedSolid result = PolyhedralBoundedSolidModeler.setOp(
            operands[0], operands[1], PolyhedralBoundedSolidModeler.SUBTRACT,
            false);

        // Assert
        assertThat(result).isNotNull();
        assertThat(result.getPolygonsList().size()).isGreaterThan(0);
        assertThat(result.getEdgesList().size()).isGreaterThan(0);
        assertThat(result.getVerticesList().size()).isGreaterThan(0);
        assertThat(PolyhedralBoundedSolidValidationEngine
            .validateIntermediate(result, false)).isTrue();
    }

    @Test
    void given_kurlanderBowlAndFirstStar_when_subtractingStarFromBowl_then_connectStageClosesAllStarEdges()
    {
        // 1. Arrange
        PolyhedralBoundedSolid[] operands =
            CsgKurlanderBowlFixture.createBowlAndFirstStarOperands();

        // Action
        PolyhedralBoundedSolid result = PolyhedralBoundedSolidModeler.setOp(
            operands[0], operands[1], PolyhedralBoundedSolidModeler.SUBTRACT,
            false);

        // Assert
        assertThat(result).isNotNull();
        assertThat(_PolyhedralBoundedSolidSetNullEdgesConnector
            .getLastLooseEndCount()).isZero();
    }

    @Test
    void given_kurlanderBowlAndFirstStar_when_subtractingStarFromBowl_then_noZeroAreaLoopWalksTwiceAroundClosedStar()
    {
        // 1. Arrange
        PolyhedralBoundedSolid[] operands =
            CsgKurlanderBowlFixture.createBowlAndFirstStarOperands();

        // Action
        PolyhedralBoundedSolid result = PolyhedralBoundedSolidModeler.setOp(
            operands[0], operands[1], PolyhedralBoundedSolidModeler.SUBTRACT,
            false);
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext =
            PolyhedralBoundedSolidNumericPolicy.forSolid(result);

        int zeroAreaClosedStarDoubleWalkLoopsCount = countZeroAreaClosedStarDoubleWalkLoops(result,
            numericContext);

        // Assert
        assertThat(zeroAreaClosedStarDoubleWalkLoopsCount).isZero();
    }

    @Test
    void given_kurlanderBowlAndFifthStar_when_subtractingStarFromBowl_then_resultIsValidAndPairIndexMatchingSucceeds()
    {
        // 1. Arrange
        PolyhedralBoundedSolid[] operands =
            CsgKurlanderBowlFixture.createBowlAndFirstStarOperands(4);

        // Action
        PolyhedralBoundedSolid result = PolyhedralBoundedSolidModeler.setOp(
            operands[0], operands[1], PolyhedralBoundedSolidModeler.SUBTRACT,
            false);

        // Assert
        assertThat(result).isNotNull();
        assertThat(result.getPolygonsList().size()).isGreaterThan(0);
        assertThat(result.getEdgesList().size()).isGreaterThan(0);
        assertThat(result.getVerticesList().size()).isGreaterThan(0);
        // §9.1: pairIndex matching worked for the curved-surface case;
        // otherwise finish would have thrown SolidOperationFailedException.
        // §9.2: triangulateNonPlanarFaces fires for curved surfaces (expected)
        // — the bowl is tessellated; adjacent faces have different normals.
        // The counter merely records how many lmef splits were needed; it is
        // expected to be > 0 for curved-surface operands. Assert result is valid.
        assertThat(PolyhedralBoundedSolidValidationEngine.validateIntermediate(result, false))
            .as("result of bowl minus star 5 must pass intermediate validation")
            .isTrue();
    }

    @Test
    void given_closedStarLoopWalkedForwardAndBackward_whenScanningLoops_then_zeroAreaDoubleWalkIsDetected()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createClosedDoubleWalkStarLamina();
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext =
            PolyhedralBoundedSolidNumericPolicy.forSolid(solid);

        // Action
        int zeroAreaClosedStarDoubleWalkLoopsCount = countZeroAreaClosedStarDoubleWalkLoops(solid,
            numericContext);

        // Assert
        assertThat(zeroAreaClosedStarDoubleWalkLoopsCount).isGreaterThan(0);
    }

    private static PolyhedralBoundedSolid createClosedDoubleWalkStarLamina()
    {
        PolyhedralBoundedSolid solid = new PolyhedralBoundedSolid();
        Vector3Dd[] starPoints = createStarPoints();
        int vertexId = 1;
        int i;

        PolyhedralBoundedSolidEulerOperators.mvfs(solid, starPoints[0], 1, 1);
        for ( i = 1; i < starPoints.length; i++ ) {
            vertexId++;
            PolyhedralBoundedSolidEulerOperators.smev(solid, 1, vertexId - 1,
                vertexId, starPoints[i]);
        }
        for ( i = starPoints.length - 2; i >= 1; i-- ) {
            vertexId++;
            PolyhedralBoundedSolidEulerOperators.smev(solid, 1, vertexId - 1,
                vertexId, starPoints[i]);
        }
        PolyhedralBoundedSolidEulerOperators.smef(solid, 1, vertexId, 1, 2);
        return solid;
    }

    private static Vector3Dd[] createStarPoints()
    {
        Vector3Dd[] points = new Vector3Dd[STAR_VERTEX_COUNT];
        double outerRadius = 2.0;
        double innerRadius = 0.77;
        double start = Math.toRadians(-90.0);
        int i;

        for ( i = 0; i < points.length; i++ ) {
            double angle = start + i * Math.PI / 5.0;
            double radius = (i % 2 == 0) ? outerRadius : innerRadius;
            points[i] = new Vector3Dd(
                radius * Math.cos(angle),
                radius * Math.sin(angle),
                0.0);
        }
        return points;
    }

    private static int countZeroAreaClosedStarDoubleWalkLoops(
        PolyhedralBoundedSolid solid,
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext)
    {
        int count = 0;
        int i;
        int j;

        for ( i = 0; i < solid.getPolygonsList().size(); i++ ) {
            _PolyhedralBoundedSolidFace face = solid.getPolygonsList().get(i);
            for ( j = 0; j < face.getBoundariesList().size(); j++ ) {
                _PolyhedralBoundedSolidLoop loop = face.getBoundariesList().get(j);
                if ( isZeroAreaClosedStarDoubleWalkLoop(loop, numericContext) ) {
                    count++;
                }
            }
        }
        return count;
    }

    private static boolean isZeroAreaClosedStarDoubleWalkLoop(
        _PolyhedralBoundedSolidLoop loop,
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext)
    {
        if ( loop == null ||
             loop.getBoundaryStartHalfEdge() == null ||
             loop.getHalfEdgesList().size() < (STAR_VERTEX_COUNT - 1) * 2 ) {
            return false;
        }
        if ( loopAreaMagnitude(loop) > numericContext.bigEpsilon() ) {
            return false;
        }
        return countUniqueLoopPositions(loop, numericContext) <= STAR_VERTEX_COUNT;
    }

    private static int countClosedDoubleBoundaryContours(
        PolyhedralBoundedSolid solid,
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext)
    {
        int count = 0;
        int i;
        int j;

        for ( i = 0; i < solid.getPolygonsList().size(); i++ ) {
            _PolyhedralBoundedSolidFace face = solid.getPolygonsList().get(i);
            for ( j = 0; j < face.getBoundariesList().size(); j++ ) {
                _PolyhedralBoundedSolidLoop loop = face.getBoundariesList().get(j);
                if ( isClosedDoubleBoundaryContour(solid, loop,
                     numericContext) ) {
                    count++;
                }
            }
        }
        return count;
    }

    private static boolean isClosedDoubleBoundaryContour(
        PolyhedralBoundedSolid solid,
        _PolyhedralBoundedSolidLoop loop,
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext)
    {
        int i;

        if ( loop == null ||
             loop.getBoundaryStartHalfEdge() == null ||
             loop.getHalfEdgesList().size() < STAR_VERTEX_COUNT ) {
            return false;
        }

        for ( i = 0; i < loop.getHalfEdgesList().size(); i++ ) {
            _PolyhedralBoundedSolidHalfEdge halfEdge = loop.getHalfEdgesList().get(i);
            if ( halfEdge == null ||
                 halfEdge.next() == null ||
                 halfEdge.getParentEdge() == null ||
                 !hasCoincidentPartnerVertex(solid, halfEdge.getStartingVertex(),
                     numericContext) ) {
                return false;
            }
        }
        return loopWalkReturnsToStart(loop);
    }

    private static boolean loopWalkReturnsToStart(
        _PolyhedralBoundedSolidLoop loop)
    {
        _PolyhedralBoundedSolidHalfEdge halfEdge =
            loop.getBoundaryStartHalfEdge();
        int i;

        for ( i = 0; i < loop.getHalfEdgesList().size(); i++ ) {
            if ( halfEdge == null ) {
                return false;
            }
            halfEdge = halfEdge.next();
        }
        return halfEdge == loop.getBoundaryStartHalfEdge();
    }

    private static boolean hasCoincidentPartnerVertex(
        PolyhedralBoundedSolid solid,
        _PolyhedralBoundedSolidVertex vertex,
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext)
    {
        int i;

        for ( i = 0; i < solid.getVerticesList().size(); i++ ) {
            _PolyhedralBoundedSolidVertex candidate =
                solid.getVerticesList().get(i);
            if ( candidate != vertex &&
                 PolyhedralBoundedSolidNumericPolicy.pointsCoincident(
                     candidate.getPosition(),
                     vertex.getPosition(),
                     numericContext) ) {
                return true;
            }
        }
        return false;
    }

    private static double loopAreaMagnitude(_PolyhedralBoundedSolidLoop loop)
    {
        _PolyhedralBoundedSolidHalfEdge he = loop.getBoundaryStartHalfEdge();
        _PolyhedralBoundedSolidHalfEdge start = he;
        Vector3Dd normalAccumulator = new Vector3Dd();

        do {
            Vector3Dd p = he.getStartingVertex().getPosition();
            Vector3Dd q = he.next().getStartingVertex().getPosition();

            normalAccumulator = normalAccumulator.add(new Vector3Dd(
                (p.y() - q.y()) * (p.z() + q.z()),
                (p.z() - q.z()) * (p.x() + q.x()),
                (p.x() - q.x()) * (p.y() + q.y())));
            he = he.next();
        } while ( he != start );
        return normalAccumulator.length();
    }

    private static int countUniqueLoopPositions(
        _PolyhedralBoundedSolidLoop loop,
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext)
    {
        int uniqueCount = 0;
        int i;

        for ( i = 0; i < loop.getHalfEdgesList().size(); i++ ) {
            _PolyhedralBoundedSolidHalfEdge he = loop.getHalfEdgesList().get(i);
            if ( !hasPreviousMatchingPosition(loop, i, he, numericContext) ) {
                uniqueCount++;
            }
        }
        return uniqueCount;
    }

    private static boolean hasPreviousMatchingPosition(
        _PolyhedralBoundedSolidLoop loop,
        int currentIndex,
        _PolyhedralBoundedSolidHalfEdge current,
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext)
    {
        int i;

        for ( i = 0; i < currentIndex; i++ ) {
            _PolyhedralBoundedSolidHalfEdge previous = loop.getHalfEdgesList().get(i);
            if ( PolyhedralBoundedSolidNumericPolicy.pointsCoincident(
                     previous.getStartingVertex().getPosition(),
                     current.getStartingVertex().getPosition(),
                     numericContext) ) {
                return true;
            }
        }
        return false;
    }
}
