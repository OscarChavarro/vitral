package vsdk.toolkit.environment.scene.csg;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.GeometryContainment;
import vsdk.toolkit.environment.geometry.volume.Sphere;
import vsdk.toolkit.environment.scene.SimpleBody;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/scene/csg/CsgPointClassificationTest.cpp`;
each test method has the name of its cpp test.
*/
class CsgPointClassificationTest
{
    @Test
    void PlacedSpheresAndNestedBooleanOperations()
    {
        // 1. Arrange
        SimpleBody a = new SimpleBody();
        SimpleBody b = new SimpleBody();
        a.setGeometry(new Sphere(2));
        b.setGeometry(new Sphere(1));
        b.setPosition(new Vector3Dd(1,0,0));
        CsgBodyOperand aOperand = new CsgBodyOperand(a);
        CsgBodyOperand bOperand = new CsgBodyOperand(b);
        CsgTree united = new CsgTree(CsgOperation.UNION);
        CsgTree intersected = new CsgTree(CsgOperation.INTERSECTION);
        CsgTree difference = new CsgTree(CsgOperation.DIFFERENCE);
        boolean unitedAOperandAdded = united.addOperand(aOperand);
        boolean unitedBOperandAdded = united.addOperand(bOperand);
        boolean intersectedAOperandAdded = intersected.addOperand(aOperand);
        boolean intersectedBOperandAdded = intersected.addOperand(bOperand);
        boolean differenceAOperandAdded = difference.addOperand(aOperand);
        boolean differenceBOperandAdded = difference.addOperand(bOperand);
        CsgTree nested = new CsgTree(CsgOperation.INTERSECTION);
        CsgTree empty = new CsgTree(CsgOperation.UNION);

        // Action
        GeometryContainment firstContainment =
            CsgPointClassification.classify(united,new Vector3Dd(-1,0,0),0.1);
        GeometryContainment secondContainment =
            CsgPointClassification.classify(united,new Vector3Dd(4,0,0),0.1);
        GeometryContainment thirdContainment =
            CsgPointClassification.classify(intersected,new Vector3Dd(1,0,0),0.1);
        GeometryContainment fourthContainment =
            CsgPointClassification.classify(intersected,new Vector3Dd(-1,0,0),0.1);
        GeometryContainment fifthContainment =
            CsgPointClassification.classify(difference,new Vector3Dd(-1,0,0),0.1);
        GeometryContainment sixthContainment =
            CsgPointClassification.classify(difference,new Vector3Dd(1,0,0),0.1);
        GeometryContainment seventhContainment =
            CsgPointClassification.classify(difference,new Vector3Dd(0,0,0),0.1);
        boolean unitedAdded = nested.addOperand(united);
        boolean nestedAOperandAdded = nested.addOperand(aOperand);
        GeometryContainment eighthContainment =
            CsgPointClassification.classify(nested,new Vector3Dd(-1,0,0),0.1);
        GeometryContainment ninthContainment =
            CsgPointClassification.classify(nested,new Vector3Dd(),-1);
        GeometryContainment tenthContainment = CsgPointClassification.classify(empty,new Vector3Dd(),0);

        // Assert
        expectTrue(unitedAOperandAdded);
        expectTrue(unitedBOperandAdded);
        expectTrue(intersectedAOperandAdded);
        expectTrue(intersectedBOperandAdded);
        expectTrue(differenceAOperandAdded);
        expectTrue(differenceBOperandAdded);
        expectEq(GeometryContainment.Inside, firstContainment);
        expectEq(GeometryContainment.Outside, secondContainment);
        expectEq(GeometryContainment.Inside, thirdContainment);
        expectEq(GeometryContainment.Outside, fourthContainment);
        expectEq(GeometryContainment.Inside, fifthContainment);
        expectEq(GeometryContainment.Outside, sixthContainment);
        expectEq(GeometryContainment.Boundary, seventhContainment);
        expectTrue(unitedAdded);
        expectTrue(nestedAOperandAdded);
        expectEq(GeometryContainment.Inside, eighthContainment);
        expectEq(GeometryContainment.InvalidInput, ninthContainment);
        expectEq(GeometryContainment.InvalidInput, tenthContainment);
    }

    @Test
    void PreservesUncertaintyAndProvesMaskedResults()
    {
        // 1. Arrange
        CsgTestOperand inside = new CsgTestOperand(GeometryContainment.Inside);
        CsgTestOperand outside = new CsgTestOperand(GeometryContainment.Outside);
        CsgTestOperand boundary = new CsgTestOperand(GeometryContainment.Boundary);
        CsgTestOperand unknown = new CsgTestOperand(GeometryContainment.Indeterminate);
        CsgTestOperand unsupported = new CsgTestOperand(GeometryContainment.Unsupported);
        CsgTestOperand invalid = new CsgTestOperand(GeometryContainment.InvalidInput);
        CsgTree hiddenBoundary = new CsgTree(CsgOperation.UNION);
        CsgTree exposedBoundary = new CsgTree(CsgOperation.UNION);
        boolean hiddenBoundaryInsideAdded = hiddenBoundary.addOperand(inside);
        boolean hiddenBoundaryBoundaryAdded = hiddenBoundary.addOperand(boundary);
        boolean exposedBoundaryOutsideAdded = exposedBoundary.addOperand(outside);
        boolean exposedBoundaryBoundaryAdded = exposedBoundary.addOperand(boundary);
        CsgTree unknownUnion = new CsgTree(CsgOperation.UNION);
        CsgTree unknownIntersection = new CsgTree(CsgOperation.INTERSECTION);

        // Action
        GeometryContainment hiddenBoundaryContainment =
            CsgPointClassification.classify(hiddenBoundary,new Vector3Dd(),0.1);
        GeometryContainment exposedBoundaryContainment =
            CsgPointClassification.classify(exposedBoundary,new Vector3Dd(),0.1);
        boolean unknownUnionOutsideAdded = unknownUnion.addOperand(outside);
        boolean unknownUnionUnknownAdded = unknownUnion.addOperand(unknown);
        boolean unknownIntersectionInsideAdded = unknownIntersection.addOperand(inside);
        boolean unsupportedAdded = unknownIntersection.addOperand(unsupported);
        GeometryContainment unknownUnionContainment =
            CsgPointClassification.classify(unknownUnion,new Vector3Dd(),0.1);
        GeometryContainment unknownIntersectionContainment =
            CsgPointClassification.classify(unknownIntersection,new Vector3Dd(),0.1);

        // Assert
        expectTrue(hiddenBoundaryInsideAdded);
        expectTrue(hiddenBoundaryBoundaryAdded);
        expectTrue(exposedBoundaryOutsideAdded);
        expectTrue(exposedBoundaryBoundaryAdded);
        expectEq(GeometryContainment.Inside, hiddenBoundaryContainment);
        expectEq(GeometryContainment.Boundary, exposedBoundaryContainment);
        expectTrue(unknownUnionOutsideAdded);
        expectTrue(unknownUnionUnknownAdded);
        expectTrue(unknownIntersectionInsideAdded);
        expectTrue(unsupportedAdded);
        expectEq(GeometryContainment.Indeterminate, unknownUnionContainment);
        expectEq(GeometryContainment.Unsupported, unknownIntersectionContainment);

        // Action
        CsgTree decisive = new CsgTree(CsgOperation.INTERSECTION);
        CsgTree malformed = new CsgTree(CsgOperation.UNION);
        boolean decisiveOutsideAdded = decisive.addOperand(outside);
        boolean decisiveUnknownAdded = decisive.addOperand(unknown);
        boolean malformedInsideAdded = malformed.addOperand(inside);
        boolean invalidAdded = malformed.addOperand(invalid);
        GeometryContainment decisiveContainment =
            CsgPointClassification.classify(decisive,new Vector3Dd(),0.1);
        GeometryContainment malformedContainment =
            CsgPointClassification.classify(malformed,new Vector3Dd(),0.1);

        // Assert
        expectTrue(decisiveOutsideAdded);
        expectTrue(decisiveUnknownAdded);
        expectTrue(malformedInsideAdded);
        expectTrue(invalidAdded);
        expectEq(GeometryContainment.Outside, decisiveContainment);
        expectEq(GeometryContainment.InvalidInput, malformedContainment);
    }
}
