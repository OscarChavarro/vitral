package vsdk.toolkit.environment.scene.csg;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.GeometryContainment;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayCrossingQuery;
import vsdk.toolkit.environment.geometry.element.RaySolidClassification;
import vsdk.toolkit.environment.geometry.element.RaySolidQueryStatus;
import vsdk.toolkit.environment.geometry.volume.Box;
import vsdk.toolkit.environment.geometry.volume.PlanarHalfSpace;
import vsdk.toolkit.environment.geometry.volume.QuadricSurface;
import vsdk.toolkit.environment.geometry.volume.Sphere;
import vsdk.toolkit.environment.scene.AffinePlacementStatus;
import vsdk.toolkit.environment.scene.SimpleBody;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectNe;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/scene/csg/CsgRayLeafQueryTest.cpp`;
each test method has the name of its cpp test.
*/
class CsgRayLeafQueryTest
{
    @Test
    void CollectsPlacedDifferenceAndPreservesOrientation()
    {
        // 1. Arrange
        SimpleBody outer = new SimpleBody();
        SimpleBody inner = new SimpleBody();
        outer.setGeometry(new Sphere(2));
        inner.setGeometry(new Sphere(1));
        CsgBodyOperand a = new CsgBodyOperand(outer);
        CsgBodyOperand b = new CsgBodyOperand(inner);
        CsgTree difference = new CsgTree(CsgOperation.DIFFERENCE);
        final boolean aAdded = difference.addOperand(a);
        final boolean bAdded = difference.addOperand(b);
        CsgPlacedExpression placed = new CsgPlacedExpression(difference);
        final Matrix4x4d forward=new Matrix4x4d().translation(3,0,0).multiply(new Matrix4x4d().scale(2,1,1));
        final Matrix4x4d inverse=new Matrix4x4d().scale(0.5,1,1).multiply(new Matrix4x4d().translation(-3,0,0));
        final AffinePlacementStatus placementStatus = placed.setAffinePlacement(forward,inverse);
        CsgTree root = new CsgTree(CsgOperation.UNION);
        final boolean placedAdded = root.addOperand(placed);
        CsgRayLeafBatch batch = new CsgRayLeafBatch();

        // Action
        final RaySolidQueryStatus status = CsgRayLeafQuery.query(root,
            Ray.fromAffine(new Vector3Dd(-5,0,0),new Vector3Dd(1,0,0)),new RayCrossingQuery(0,20),batch);

        // Assert
        final CsgRayLeaf first=batch.get(0);
        final CsgRayLeaf second=batch.get(1);
        final RaySolidClassification out =first.getClassification();
        final RaySolidClassification in =second.getClassification();
        final CsgRayPlacement parent=first.getPlacement(0);
        expectTrue(aAdded);
        expectTrue(bAdded);
        expectEq(AffinePlacementStatus.Valid, placementStatus);
        expectTrue(placedAdded);
        expectEq(RaySolidQueryStatus.Supported, status);
        expectEq(2, batch.size());
        expectEq(2, first.getPath().getLength());
        expectEq(2, second.getPath().getLength());
        expectEq(placed, first.getPath().getOperand(0));
        expectEq(a, first.getPath().getOperand(1));
        expectEq(b, second.getPath().getOperand(1));
        expectFalse(first.getPath().isReversed());
        expectTrue(second.getPath().isReversed());
        expectEq(2, out.getBoundaries().size());
        expectEq(2, in.getBoundaries().size());
        expectEq(3, out.getInsideSegments().size());
        expectEq(3, in.getInsideSegments().size());
        expectDoubleEq(4, out.getBoundaries().get(0).getT());
        expectDoubleEq(12, out.getBoundaries().get(1).getT());
        expectDoubleEq(6, in.getBoundaries().get(0).getT());
        expectDoubleEq(10, in.getBoundaries().get(1).getT());
        expectFalse(out.getInsideSegments().get(0));
        expectTrue(out.getInsideSegments().get(1));
        expectFalse(out.getInsideSegments().get(2));
        expectFalse(in.getInsideSegments().get(0));
        expectTrue(in.getInsideSegments().get(1));
        expectFalse(in.getInsideSegments().get(2));
        expectFalse(out.getBoundaries().get(0).isNormalReversed());
        expectTrue(in.getBoundaries().get(0).isNormalReversed());
        expectEq(1, out.getBoundaries().get(0).getInstanceCount());
        expectEq(1, first.getPlacementCount());
        expectNe(null, parent);
        expectEq(placed, parent.getOperand());
        expectDoubleEq(3, parent.getChildToParent().multiply(new Vector3Dd()).x());
    }

    @Test
    void KeepsCoincidentLeavesAndClearsResultsOnFailure()
    {
        // 1. Arrange
        SimpleBody sphere = new SimpleBody();
        sphere.setGeometry(new Sphere(1));
        CsgBodyOperand a = new CsgBodyOperand(sphere);
        CsgBodyOperand alias = new CsgBodyOperand(sphere);
        CsgTree equal = new CsgTree(CsgOperation.DIFFERENCE);
        final boolean equalAAdded = equal.addOperand(a);
        final boolean aliasAdded = equal.addOperand(alias);
        CsgRayLeafBatch batch = new CsgRayLeafBatch();
        final Ray ray=Ray.fromAffine(new Vector3Dd(-3,0,0),new Vector3Dd(1,0,0));

        // Action
        final RaySolidQueryStatus firstStatus =
            CsgRayLeafQuery.query(equal,ray,new RayCrossingQuery(0,10),batch);
        CsgTestOperand unsupported = new CsgTestOperand(GeometryContainment.Indeterminate);
        CsgTree partial = new CsgTree(CsgOperation.UNION);
        final boolean partialAAdded = partial.addOperand(a);
        final boolean unsupportedAdded = partial.addOperand(unsupported);

        // Assert
        expectTrue(equalAAdded);
        expectTrue(aliasAdded);
        expectEq(RaySolidQueryStatus.Supported, firstStatus);
        expectEq(2, batch.size());
        expectDoubleEq(batch.get(0).getClassification().getBoundaries().get(0).getT(), batch.get(1).getClassification().getBoundaries().get(0).getT());
        expectFalse(batch.get(0).getPath().isReversed());
        expectTrue(batch.get(1).getPath().isReversed());
        expectTrue(partialAAdded);
        expectTrue(unsupportedAdded);

        // Action
        final RaySolidQueryStatus secondStatus =
            CsgRayLeafQuery.query(partial,ray,new RayCrossingQuery(0,10),batch);
        unsupported.setMalformedRay(true);

        // Assert
        expectEq(RaySolidQueryStatus.Unsupported, secondStatus);
        expectEq(0, batch.size());

        // Action
        final RaySolidQueryStatus thirdStatus =
            CsgRayLeafQuery.query(partial,ray,new RayCrossingQuery(0,10),batch);

        // Assert
        expectEq(RaySolidQueryStatus.Indeterminate, thirdStatus);
        expectEq(0, batch.size());

        // Action
        final RaySolidQueryStatus fourthStatus =
            CsgRayLeafQuery.query(equal,ray,new RayCrossingQuery(1,1),batch);

        // Assert
        expectEq(RaySolidQueryStatus.InvalidInput, fourthStatus);
        expectEq(0, batch.size());
    }

    @Test
    void NestedDifferencesPreserveParityAndLeafParameter()
    {
        // 1. Arrange
        SimpleBody outer = new SimpleBody();
        SimpleBody middle = new SimpleBody();
        SimpleBody inner = new SimpleBody();
        outer.setGeometry(new Sphere(3));
        middle.setGeometry(new Sphere(2));
        inner.setGeometry(new Sphere(1));
        CsgBodyOperand a = new CsgBodyOperand(outer);
        CsgBodyOperand b = new CsgBodyOperand(middle);
        CsgBodyOperand c = new CsgBodyOperand(inner);
        CsgTree nested = new CsgTree(CsgOperation.DIFFERENCE);
        CsgTree root = new CsgTree(CsgOperation.DIFFERENCE);
        final boolean bAdded = nested.addOperand(b);
        final boolean cAdded = nested.addOperand(c);
        final boolean aAdded = root.addOperand(a);
        final boolean nestedAdded = root.addOperand(nested);
        CsgRayLeafBatch batch = new CsgRayLeafBatch();

        // Action
        final RaySolidQueryStatus status = CsgRayLeafQuery.query(root,
            Ray.fromAffine(new Vector3Dd(-5,0,0),new Vector3Dd(2,0,0)),new RayCrossingQuery(0,10),batch);

        // Assert
        expectTrue(bAdded);
        expectTrue(cAdded);
        expectTrue(aAdded);
        expectTrue(nestedAdded);
        expectEq(RaySolidQueryStatus.Supported, status);
        expectEq(3, batch.size());
        expectFalse(batch.get(0).getPath().isReversed());
        expectTrue(batch.get(1).getPath().isReversed());
        expectFalse(batch.get(2).getPath().isReversed());
        expectTrue(batch.get(1).getClassification().getBoundaries().get(0).isNormalReversed());
        expectFalse(batch.get(2).getClassification().getBoundaries().get(0).isNormalReversed());
        expectDoubleEq(1, batch.get(0).getClassification().getBoundaries().get(0).getT());
        expectDoubleEq(1.5, batch.get(1).getClassification().getBoundaries().get(0).getT());
        expectDoubleEq(2, batch.get(2).getClassification().getBoundaries().get(0).getT());
    }

    @Test
    void CollectsBasicSolidFamiliesAndEndpointEvents()
    {
        // 1. Arrange
        SimpleBody box = new SimpleBody();
        SimpleBody halfspace = new SimpleBody();
        SimpleBody quadric = new SimpleBody();
        box.setGeometry(new Box(2,2,2));
        halfspace.setGeometry(new PlanarHalfSpace(1,0,0,0));
        quadric.setGeometry(new QuadricSurface(new Vector3Dd(1,1,1),new Vector3Dd(),new Vector3Dd(),-1));
        CsgBodyOperand a = new CsgBodyOperand(box);
        CsgBodyOperand b = new CsgBodyOperand(halfspace);
        CsgBodyOperand c = new CsgBodyOperand(quadric);
        CsgTree root = new CsgTree(CsgOperation.INTERSECTION);
        final boolean aAdded = root.addOperand(a);
        final boolean bAdded = root.addOperand(b);
        final boolean cAdded = root.addOperand(c);
        CsgRayLeafBatch batch = new CsgRayLeafBatch();

        // Action
        final RaySolidQueryStatus status = CsgRayLeafQuery.query(root,
            Ray.fromAffine(new Vector3Dd(-3,0,0),new Vector3Dd(1,0,0)),new RayCrossingQuery(2,4),batch);

        // Assert
        expectTrue(aAdded);
        expectTrue(bAdded);
        expectTrue(cAdded);
        expectEq(RaySolidQueryStatus.Supported, status);
        expectEq(3, batch.size());
        expectEq(2, batch.get(0).getClassification().getBoundaries().size());
        expectEq(1, batch.get(1).getClassification().getBoundaries().size());
        expectEq(2, batch.get(2).getClassification().getBoundaries().size());
        expectDoubleEq(2, batch.get(0).getClassification().getBoundaries().get(0).getT());
        expectDoubleEq(4, batch.get(0).getClassification().getBoundaries().get(1).getT());
        expectDoubleEq(3, batch.get(1).getClassification().getBoundaries().get(0).getT());
        expectDoubleEq(2, batch.get(2).getClassification().getBoundaries().get(0).getT());
        expectDoubleEq(4, batch.get(2).getClassification().getBoundaries().get(1).getT());
    }
}
