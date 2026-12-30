package vsdk.toolkit.environment.scene;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectLe;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/scene/AffineToleranceMapTest.cpp`;
each test method has the name of its cpp test.
*/
class AffineToleranceMapTest
{
    @Test
    void EnclosesInverseImagesAndDoesNotMutateOnFailure()
    {
        // 1. Arrange
        final Matrix4x4d forward=new Matrix4x4d().translation(4,-1,2).multiply(
            Matrix4x4d.identityMatrix().withVal(0,1,0.5)).multiply(new Matrix4x4d().scale(-2,1,0.5));
        final Matrix4x4d inverse=new Matrix4x4d().scale(-0.5,1,2).multiply(
            Matrix4x4d.identityMatrix().withVal(0,1,-0.5)).multiply(new Matrix4x4d().translation(-4,1,-2));
        final Vector3Dd point = new Vector3Dd(4.3,-0.7,2.1);
        Vector3Dd[] center = {new Vector3Dd()};
        double[] bound = {0};
        double[] inner = {-1};

        // Action
        final AffinePlacementStatus firstPlacementStatus =
            AffineToleranceMap.map(forward,point,0.4,center,bound,inner);

        // Assert
        expectEq(AffinePlacementStatus.Valid, firstPlacementStatus);
        expectGt(inner[0], 0);
        for (int x=-1;x<=1;++x) for (int y=-1;y<=1;++y) for (int z=-1;z<=1;++z) {
            final double length=Math.sqrt((double)(x*x+y*y+z*z));
            if (length==0) continue;
            final Vector3Dd sample=point.add(new Vector3Dd(x,y,z).multiply(0.4/length));
            expectLe(inverse.multiply(sample).subtract(center[0]).length(), bound[0]);
            final Vector3Dd childSample=center[0].add(new Vector3Dd(x,y,z).multiply(inner[0]/length));
            expectLe(forward.multiply(childSample).subtract(point).length(), 0.4);
        }

        // Action
        center[0]=new Vector3Dd(7,8,9);
        bound[0]=42;
        final AffinePlacementStatus secondPlacementStatus =
            AffineToleranceMap.map(new Matrix4x4d().scale(0,1,1),point,0.4,center,bound);

        // Assert
        expectEq(AffinePlacementStatus.Indeterminate, secondPlacementStatus);
        expectDoubleEq(7, center[0].x());
        expectDoubleEq(42, bound[0]);

        // Action
        final AffinePlacementStatus thirdPlacementStatus =
            AffineToleranceMap.map(forward,point,-1,center,bound);

        // Assert
        expectEq(AffinePlacementStatus.Invalid, thirdPlacementStatus);
        expectDoubleEq(7, center[0].x());
        expectDoubleEq(42, bound[0]);
    }

    @Test
    void NearSingularMappingPreservesFailureOutputs()
    {
        // 1. Arrange
        // The exact determinant of these binary64 entries is zero, but the rounded
        // products cannot decide its sign.
        final Matrix4x4d nearlySingular=Matrix4x4d.identityMatrix().withVal(0,0,0.1).withVal(0,1,0.3)
            .withVal(1,0,0.2).withVal(1,1,0.6);
        Vector3Dd[] point = {new Vector3Dd(7,8,9)};
        double[] tolerance={42};
        // An exactly representable determinant 2^-52 is decided, however small.
        final Matrix4x4d tiny=Matrix4x4d.identityMatrix().withVal(0,0,1).withVal(0,1,1)
            .withVal(1,0,1).withVal(1,1,Math.nextAfter(1,2));

        // Action
        final AffinePlacementStatus nearlySingularPlacementStatus =
            AffineToleranceMap.map(nearlySingular,new Vector3Dd(),0.1,point,tolerance);

        // Assert
        expectEq(AffinePlacementStatus.Indeterminate, nearlySingularPlacementStatus);
        expectDoubleEq(7, point[0].x());
        expectDoubleEq(42, tolerance[0]);

        // Action
        final AffinePlacementStatus tinyPlacementStatus =
            AffineToleranceMap.map(tiny,new Vector3Dd(),0.1,point,tolerance);

        // Assert
        expectEq(AffinePlacementStatus.Valid, tinyPlacementStatus);
    }

    @Test
    void EnclosesSamplesAcrossScalesAndShears()
    {
        // 1. Arrange
        final double[] scales = {0.01,0.5,2,100};

        for (int i=0;i<4;++i) for (int j=0;j<4;++j) {
            final double sx=scales[i], sy=scales[j], sz=(i%2!=0 ? -1.5 : 1.5);
            final Matrix4x4d forward=new Matrix4x4d().translation(5,-3,2).multiply(
                Matrix4x4d.identityMatrix().withVal(0,1,0.75).withVal(1,2,-0.25)).multiply(
                new Matrix4x4d().scale(sx,sy,sz));
            final Matrix4x4d inverse=new Matrix4x4d().scale(1/sx,1/sy,1/sz).multiply(
                Matrix4x4d.identityMatrix().withVal(0,1,-0.75).withVal(1,2,0.25).withVal(0,2,-0.1875)).multiply(
                new Matrix4x4d().translation(-5,3,-2));
            final Vector3Dd point = new Vector3Dd(5.25,-3.5,2.125);
            Vector3Dd[] center = {null};
            double[] outer={0}, inner={-1};

            // Action
            final AffinePlacementStatus placementStatus =
                AffineToleranceMap.map(forward,point,0.25,center,outer,inner);

            // Assert
            expectEq(AffinePlacementStatus.Valid, placementStatus);
            expectGt(inner[0], 0);
            for (int x=-1;x<=1;++x) for (int y=-1;y<=1;++y) for (int z=-1;z<=1;++z) {
                final double length=Math.sqrt((double)(x*x+y*y+z*z));
                if (length==0) continue;
                final Vector3Dd direction=new Vector3Dd(x,y,z).multiply(1/length);
                final Vector3Dd parentSample=point.add(direction.multiply(0.25));
                expectLe(inverse.multiply(parentSample).subtract(center[0]).length(), outer[0]);
                final Vector3Dd childSample=center[0].add(direction.multiply(inner[0]));
                expectLe(forward.multiply(childSample).subtract(point).length(), 0.25);
            }
        }
    }
}
