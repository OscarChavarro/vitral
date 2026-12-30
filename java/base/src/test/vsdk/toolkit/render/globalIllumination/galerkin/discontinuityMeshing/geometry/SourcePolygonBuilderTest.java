package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.geometry;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.render.globalIllumination.galerkin.GalerkinTestScene;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectGe;
import static vsdk.toolkit.GTestAssertions.expectNear;

/**
The merge of the patches of a source level into source polygons, and the
polygon it makes.
*/
class SourcePolygonBuilderTest {
    /** Gives every mesh the level */
    private static void setLevels(GalerkinTestScene scene, int level) {
        for ( int i = 0; i < scene.getMeshes().size(); i++ ) {
            scene.getMeshes().get(i).setSourceLevel(level);
        }
    }

    /** Twice the area of the first loop of the polygon */
    private static double doubleAreaOf(final SourcePolygon polygon, int first) {
        Vector3Dd sum = new Vector3Dd(0, 0, 0);
        int i = first;
        int next = polygon.nextInLoop(i);
        while ( next != first ) {
            sum = sum.add(polygon.getVertex(i).crossProduct(polygon.getVertex(next)));
            i = next;
            next = polygon.nextInLoop(i);
        }
        sum = sum.add(polygon.getVertex(i).crossProduct(polygon.getVertex(first)));
        return sum.dotProduct(polygon.getNormal());
    }

    private static void deleteAll(ArrayList<SourcePolygon> sources) {
        sources.clear();
    }

    @Test
    void adjacentCoplanarPatchesBecomeOnePolygonWithoutCollinearVertices() {
        // Arrange: three squares in a row
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addFloor(0, 0, 2, 1, 0, 1);
        scene.addFloor(1, 0, 2, 1, 0, 1);
        scene.addFloor(2, 0, 2, 1, 0, 1);
        scene.buildMeshes();
        setLevels(scene, 1);
        ArrayList<SourcePolygon> sources = new ArrayList<>();

        // Act
        SourcePolygonBuilder.build(scene.getMeshes(), 1, sources);

        // Assert: a rectangle of 3 x 1
        expectEq(1, sources.size());
        final SourcePolygon polygon = sources.get(0);
        expectEq(0, polygon.getIndex());
        expectEq(1, polygon.getLevel());
        expectEq(4, polygon.getNumberOfVertices());
        expectEq(3, polygon.getNumberOfMembers());
        expectEq(2, polygon.getMember(2));
        expectNear(6.0, doubleAreaOf(polygon, 0), 1.0e-9);
        expectDoubleEq(0.0, polygon.getMinimum().x());
        expectDoubleEq(3.0, polygon.getMaximum().x());
        expectDoubleEq(1.0, polygon.getMaximum().y());
        expectDoubleEq(1.0, polygon.getNormal().z());
        expectDoubleEq(-2.0, polygon.getConstant());
        for ( int i = 0; i < 3; i++ ) {
            expectEq(0, scene.getMeshes().get(i).getSourcePolygonIndex());
        }
        deleteAll(sources);
    }

    @Test
    void aRingOfPatchesHasAnOuterLoopAndAHole() {
        // Arrange: the eight squares around the middle one of a 3 x 3 grid
        GalerkinTestScene scene = new GalerkinTestScene();
        for ( int i = 0; i < 9; i++ ) {
            if ( i != 4 ) {
                scene.addFloor(i % 3, i / 3, 0, 1, 0, 1);
            }
        }
        scene.buildMeshes();
        setLevels(scene, 1);
        ArrayList<SourcePolygon> sources = new ArrayList<>();

        // Act
        SourcePolygonBuilder.build(scene.getMeshes(), 1, sources);

        // Assert: a loop around 9 squares and one, reversed, around the hole
        expectEq(1, sources.size());
        final SourcePolygon polygon = sources.get(0);
        expectEq(8, polygon.getNumberOfVertices());
        expectEq(0, polygon.nextInLoop(3));
        expectEq(4, polygon.nextInLoop(7));
        expectNear(18.0, doubleAreaOf(polygon, 0), 1.0e-9);
        expectNear(-2.0, doubleAreaOf(polygon, 4), 1.0e-9);
        deleteAll(sources);
    }

    @Test
    void patchesApartInPlaneMaterialOrLevelAreNotMerged() {
        // Arrange: a floor and a wall that share an edge, a coplanar square of other
        // material, a parallel square above, and one of level 2
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addFloor(0, 0, 0, 1, 0, 1);
        scene.addRectangle(new Vector3Dd(0, 0, 0), new Vector3Dd(0, 1, 0), new Vector3Dd(0, 0, 1), 0, 1);
        scene.addFloor(1, 0, 0, 1, 0.5, 0);
        scene.addFloor(0, 0, 1, 1, 0, 1);
        scene.addFloor(0, 1, 0, 1, 0, 1);
        scene.buildMeshes();
        setLevels(scene, 1);
        scene.getMeshes().get(4).setSourceLevel(2);
        ArrayList<SourcePolygon> sources = new ArrayList<>();

        // Act
        SourcePolygonBuilder.build(scene.getMeshes(), 2, sources);

        // Assert: one polygon per patch, in the order of the patches inside a level
        expectEq(5, sources.size());
        for ( int i = 0; i < 5; i++ ) {
            expectEq(1, sources.get(i).getNumberOfMembers());
            expectEq(i, scene.getMeshes().get(i).getSourcePolygonIndex());
        }
        expectEq(2, sources.get(4).getLevel());
        deleteAll(sources);
    }

    @Test
    void patchesWithoutLevelGiveNoPolygon() {
        // Arrange
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addFloor(0, 0, 0, 1, 0.5, 0);
        scene.buildMeshes();
        ArrayList<SourcePolygon> sources = new ArrayList<>();

        // Act
        SourcePolygonBuilder.build(scene.getMeshes(), 3, sources);

        // Assert
        expectEq(0, sources.size());
        expectEq(-1, scene.getMeshes().get(0).getSourcePolygonIndex());
    }

    @Test
    void aTessellatedLuminaireHasNoSourcePolygons() {
        // Arrange: a fan of n triangles of different slopes around one apex
        GalerkinTestScene few = new GalerkinTestScene();
        GalerkinTestScene many = new GalerkinTestScene();
        for ( int i = 0; i < 12; i++ ) {
            final double a = 2.0 * Math.PI * i / 12.0;
            final double b = 2.0 * Math.PI * (i + 1) / 12.0;
            few.addTriangle(
                new Vector3Dd(0, 0, 1), new Vector3Dd(Math.cos(a), Math.sin(a), 0), new Vector3Dd(Math.cos(b), Math.sin(b), 0), 0, 1);
        }
        for ( int i = 0; i < 13; i++ ) {
            final double a = 2.0 * Math.PI * i / 13.0;
            final double b = 2.0 * Math.PI * (i + 1) / 13.0;
            many.addTriangle(
                new Vector3Dd(0, 0, 1), new Vector3Dd(Math.cos(a), Math.sin(a), 0), new Vector3Dd(Math.cos(b), Math.sin(b), 0), 0, 1);
        }
        few.buildMeshes();
        many.buildMeshes();
        setLevels(few, 1);
        setLevels(many, 1);
        ArrayList<SourcePolygon> fewSources = new ArrayList<>();
        ArrayList<SourcePolygon> manySources = new ArrayList<>();

        // Act
        SourcePolygonBuilder.build(few.getMeshes(), 1, fewSources);
        SourcePolygonBuilder.build(many.getMeshes(), 1, manySources);

        // Assert: at most 12 polygons per luminaire
        expectEq(12, fewSources.size());
        expectEq(0, manySources.size());
        deleteAll(fewSources);
    }

    @Test
    void aBoundaryThatDoesNotChainGivesAPolygonPerPatch() {
        // Arrange: two triangles that overlap: they share two vertices but
        // go over the common edge in the same direction. The third one lies on
        // the other side of that edge and cancels it only once
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addTriangle(new Vector3Dd(0, 0, 0), new Vector3Dd(1, 0, 0), new Vector3Dd(0, 1, 0), 0, 1);
        scene.addTriangle(new Vector3Dd(0, 0, 0), new Vector3Dd(1, 0, 0), new Vector3Dd(1, 1, 0), 0, 1);
        scene.addTriangle(new Vector3Dd(1, 0, 0), new Vector3Dd(0, 0, 0), new Vector3Dd(0, -1, 0), 0, 1);
        scene.buildMeshes();
        setLevels(scene, 1);
        ArrayList<SourcePolygon> sources = new ArrayList<>();

        // Act
        SourcePolygonBuilder.build(scene.getMeshes(), 1, sources);

        // Assert: every patch belongs to a polygon that covers it
        int members = 0;
        for ( int i = 0; i < sources.size(); i++ ) {
            members += sources.get(i).getNumberOfMembers();
            expectGe(sources.get(i).getNumberOfVertices(), 3);
        }
        expectEq(3, members);
        deleteAll(sources);
    }

    @Test
    void aTJunctionInTheBoundaryGivesAPolygonPerPatch() {
        // Arrange: over the edge from (0, 0) to (2, 0) of a rectangle, two squares
        // have an edge each: between them they close a loop without area. A triangle
        // on the other side joins the rectangle and the squares into one group
        GalerkinTestScene scene = new GalerkinTestScene();
        scene.addRectangle(new Vector3Dd(0, 0, 0), new Vector3Dd(2, 0, 0), new Vector3Dd(0, 1, 0), 0, 1);
        scene.addFloor(0, -1, 0, 1, 0, 1);
        scene.addFloor(1, -1, 0, 1, 0, 1);
        scene.addTriangle(new Vector3Dd(2, -1, 0), new Vector3Dd(3, 0, 0), new Vector3Dd(2, 0, 0), 0, 1);
        scene.addTriangle(new Vector3Dd(2, 0, 0), new Vector3Dd(3, 0, 0), new Vector3Dd(2, 1, 0), 0, 1);
        scene.buildMeshes();
        setLevels(scene, 1);
        ArrayList<SourcePolygon> sources = new ArrayList<>();

        // Act
        SourcePolygonBuilder.build(scene.getMeshes(), 1, sources);

        // Assert: the area of the patches is the area of the polygons
        int members = 0;
        for ( int i = 0; i < sources.size(); i++ ) {
            members += sources.get(i).getNumberOfMembers();
            expectEq(i, sources.get(i).getIndex());
            expectEq(sources.get(i).getMember(0) < 3 ? 4 : 3, sources.get(i).getNumberOfVertices());
        }
        expectEq(5, sources.size());
        expectEq(5, members);
        deleteAll(sources);
    }

    @Test
    void nextInLoopOfAVertexOfNoLoopIsItself() {
        // Arrange: vertices without loops, and an empty polygon
        ArrayList<Vector3Dd> vertices = new ArrayList<>();
        ArrayList<Integer> none = new ArrayList<>();
        final SourcePolygon empty = new SourcePolygon(0, 1, new Vector3Dd(0, 0, 1), 0.0, vertices, none, none);
        vertices.add(new Vector3Dd(1, 5, 3));
        vertices.add(new Vector3Dd(4, 2, 6));
        final SourcePolygon polygon = new SourcePolygon(7, 2, new Vector3Dd(0, 0, 1), 0.0, vertices, none, none);

        // Act / Assert
        expectEq(1, polygon.nextInLoop(1));
        expectEq(7, polygon.getIndex());
        expectDoubleEq(1.0, polygon.getMinimum().x());
        expectDoubleEq(2.0, polygon.getMinimum().y());
        expectDoubleEq(6.0, polygon.getMaximum().z());
        expectEq(0, empty.getNumberOfVertices());
    }
}
