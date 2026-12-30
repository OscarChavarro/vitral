package vsdk.toolkit.environment.scene.csg;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.GeometryContainment;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayCrossingQuery;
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
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/scene/csg/CsgSolidEquivalenceTest.cpp`;
each test method has the name of its cpp test.
*/
class CsgSolidEquivalenceTest
{
    @Test
    void SpheresSupportPermutationsReflectionsAndRadiusScale()
    {
        // 1. Arrange
        SimpleBody a = new SimpleBody();
        SimpleBody b = new SimpleBody();
        SimpleBody nearby = new SimpleBody();
        a.setGeometry(new Sphere(2));
        b.setGeometry(new Sphere(1));
        nearby.setGeometry(new Sphere(1));
        final Matrix4x4d rotation=Matrix4x4d.identityMatrix().withVal(0,0,0).withVal(0,1,-1).withVal(1,0,1).withVal(1,1,0);
        final Matrix4x4d placement=new Matrix4x4d().translation(3,0,0).multiply(rotation).multiply(new Matrix4x4d().scale(2,2,2));
        final Matrix4x4d inverse=new Matrix4x4d().scale(0.5,0.5,0.5).multiply(rotation.transpose()).multiply(new Matrix4x4d().translation(-3,0,0));
        a.setPosition(new Vector3Dd(3,0,0));
        final AffinePlacementStatus placementStatus = b.setAffinePlacement(placement,inverse);
        nearby.setPosition(new Vector3Dd(3.00000001,0,0));
        nearby.setScale(new Vector3Dd(2,2,2));
        CsgBodyOperand aa = new CsgBodyOperand(a);
        CsgBodyOperand bb = new CsgBodyOperand(b);
        CsgBodyOperand cc = new CsgBodyOperand(nearby);
        CsgTree difference = new CsgTree(CsgOperation.DIFFERENCE);

        // Action
        final boolean bbSameSolid = aa.isSameSolid(bb);
        final boolean aaSameSolid = bb.isSameSolid(aa);
        final boolean ccSameSolid = aa.isSameSolid(cc);
        final boolean aaAdded = difference.addOperand(aa);
        final boolean bbAdded = difference.addOperand(bb);
        final GeometryContainment containment =
            CsgPointClassification.classify(difference,new Vector3Dd(5,0,0),0.1);

        // Assert
        expectEq(AffinePlacementStatus.Valid, placementStatus);
        expectTrue(bbSameSolid);
        expectTrue(aaSameSolid);
        expectFalse(ccSameSolid);
        expectTrue(aaAdded);
        expectTrue(bbAdded);
        expectEq(GeometryContainment.Outside, containment);
    }

    @Test
    void BoxesSupportTranslatedBoundsAndAffineEdgeReparameterization()
    {
        // 1. Arrange
        SimpleBody a = new SimpleBody();
        SimpleBody b = new SimpleBody();
        SimpleBody c = new SimpleBody();
        SimpleBody shearA = new SimpleBody();
        SimpleBody shearB = new SimpleBody();
        a.setGeometry(new Box(new Vector3Dd(-1,-1,-1),new Vector3Dd(1,1,1)));
        b.setGeometry(new Box(new Vector3Dd(0,0,0),new Vector3Dd(4,4,4)));
        b.setPosition(new Vector3Dd(-1,-1,-1));
        b.setScale(new Vector3Dd(0.5,0.5,0.5));
        c.setGeometry(new Box(new Vector3Dd(0,0,0),new Vector3Dd(4,4,4)));
        c.setPosition(new Vector3Dd(-1+1e-12,-1,-1));
        c.setScale(new Vector3Dd(0.5,0.5,0.5));
        CsgBodyOperand aa = new CsgBodyOperand(a);
        CsgBodyOperand bb = new CsgBodyOperand(b);
        CsgBodyOperand cc = new CsgBodyOperand(c);
        final Matrix4x4d shear=Matrix4x4d.identityMatrix().withVal(0,1,0.5);
        final Matrix4x4d unshear=Matrix4x4d.identityMatrix().withVal(0,1,-0.5);

        // Action
        final boolean bbSameSolid = aa.isSameSolid(bb);
        final boolean aaSameSolid = bb.isSameSolid(aa);
        final boolean ccSameSolid = aa.isSameSolid(cc);

        // Assert
        expectTrue(bbSameSolid);
        expectTrue(aaSameSolid);
        expectFalse(ccSameSolid);

        // Action
        shearA.setGeometry(new Box(new Vector3Dd(-1,-2,-3),new Vector3Dd(1,2,3)));
        shearB.setGeometry(new Box(new Vector3Dd(-0.5,-2,-3),new Vector3Dd(0.5,2,3)));
        final AffinePlacementStatus shearAPlacementStatus = shearA.setAffinePlacement(shear,unshear);
        final AffinePlacementStatus shearBPlacementStatus =
            shearB.setAffinePlacement(shear.multiply(new Matrix4x4d().scale(2,1,1)),
            new Matrix4x4d().scale(0.5,1,1).multiply(unshear));

        // Assert
        expectEq(AffinePlacementStatus.Valid, shearAPlacementStatus);
        expectEq(AffinePlacementStatus.Valid, shearBPlacementStatus);

        // Action
        CsgBodyOperand sa = new CsgBodyOperand(shearA);
        CsgBodyOperand sb = new CsgBodyOperand(shearB);
        final boolean sbSameSolid = sa.isSameSolid(sb);
        final boolean saSameSolid = sb.isSameSolid(sa);

        // Assert
        expectTrue(sbSameSolid);
        expectTrue(saSameSolid);
    }

    @Test
    void HalfSpacesAndQuadricsPreserveSignAndAxisMappings()
    {
        // 1. Arrange
        SimpleBody ha = new SimpleBody();
        SimpleBody hb = new SimpleBody();
        SimpleBody hc = new SimpleBody();
        SimpleBody qa = new SimpleBody();
        SimpleBody qb = new SimpleBody();
        SimpleBody qc = new SimpleBody();
        ha.setGeometry(new PlanarHalfSpace(1,2,0,-3));
        hb.setGeometry(new PlanarHalfSpace(2,-1,0,-3));
        hc.setGeometry(new PlanarHalfSpace(-1,-2,0,3));
        final Matrix4x4d rotation=Matrix4x4d.identityMatrix().withVal(0,0,0).withVal(0,1,-1).withVal(1,0,1).withVal(1,1,0);
        final AffinePlacementStatus hbPlacementStatus =
            hb.setAffinePlacement(rotation,rotation.transpose());
        CsgBodyOperand a = new CsgBodyOperand(ha);
        CsgBodyOperand b = new CsgBodyOperand(hb);
        CsgBodyOperand c = new CsgBodyOperand(hc);

        // Action
        final boolean bSameSolid = a.isSameSolid(b);
        final boolean aSameSolid = b.isSameSolid(a);
        final boolean cSameSolid = a.isSameSolid(c);

        // Assert
        expectEq(AffinePlacementStatus.Valid, hbPlacementStatus);
        expectTrue(bSameSolid);
        expectTrue(aSameSolid);
        expectFalse(cSameSolid);

        // Action
        qa.setGeometry(new QuadricSurface(new Vector3Dd(1,2,3),new Vector3Dd(),new Vector3Dd(),-1));
        qb.setGeometry(new QuadricSurface(new Vector3Dd(6,3,9),new Vector3Dd(),new Vector3Dd(),-3));
        qc.setGeometry(new QuadricSurface(new Vector3Dd(-1,-2,-3),new Vector3Dd(),new Vector3Dd(),1));
        final AffinePlacementStatus qbPlacementStatus =
            qb.setAffinePlacement(rotation,rotation.transpose());

        // Assert
        expectEq(AffinePlacementStatus.Valid, qbPlacementStatus);

        // Action
        CsgBodyOperand x = new CsgBodyOperand(qa);
        CsgBodyOperand y = new CsgBodyOperand(qb);
        CsgBodyOperand z = new CsgBodyOperand(qc);
        final boolean ySameSolid = x.isSameSolid(y);
        final boolean xSameSolid = y.isSameSolid(x);
        final boolean zSameSolid = x.isSameSolid(z);

        // Assert
        expectTrue(ySameSolid);
        expectTrue(xSameSolid);
        expectFalse(zSameSolid);
    }

    @Test
    void PlacedViewsOfSameExpressionMustHaveSamePlacement()
    {
        // 1. Arrange
        SimpleBody a = new SimpleBody();
        a.setGeometry(new Sphere(1));
        CsgBodyOperand leaf = new CsgBodyOperand(a);
        CsgTree child = new CsgTree(CsgOperation.UNION);
        final boolean leafAdded = child.addOperand(leaf);
        CsgPlacedExpression first = new CsgPlacedExpression(child);
        CsgPlacedExpression second = new CsgPlacedExpression(child);
        CsgPlacedExpression shifted = new CsgPlacedExpression(child);
        final AffinePlacementStatus firstPlacementStatus =
            first.setAffinePlacement(new Matrix4x4d().translation(3,0,0),new Matrix4x4d().translation(-3,0,0));
        final AffinePlacementStatus secondPlacementStatus =
            second.setAffinePlacement(new Matrix4x4d().translation(3,0,0),new Matrix4x4d().translation(-3,0,0));
        final AffinePlacementStatus shiftedPlacementStatus =
            shifted.setAffinePlacement(new Matrix4x4d().translation(4,0,0),new Matrix4x4d().translation(-4,0,0));
        CsgTree difference = new CsgTree(CsgOperation.DIFFERENCE);

        // Action
        final boolean secondSameSolid = first.isSameSolid(second);
        final boolean firstSameSolid = second.isSameSolid(first);
        final boolean shiftedSameSolid = first.isSameSolid(shifted);
        final boolean firstAdded = difference.addOperand(first);
        final boolean secondAdded = difference.addOperand(second);
        final GeometryContainment containment =
            CsgPointClassification.classify(difference,new Vector3Dd(4,0,0),0.1);

        // Assert
        expectTrue(leafAdded);
        expectEq(AffinePlacementStatus.Valid, firstPlacementStatus);
        expectEq(AffinePlacementStatus.Valid, secondPlacementStatus);
        expectEq(AffinePlacementStatus.Valid, shiftedPlacementStatus);
        expectTrue(secondSameSolid);
        expectTrue(firstSameSolid);
        expectFalse(shiftedSameSolid);
        expectTrue(firstAdded);
        expectTrue(secondAdded);
        expectEq(GeometryContainment.Outside, containment);
    }

    @Test
    void RecognizesEquivalentCrossFamilySolids()
    {
        // 1. Arrange
        SimpleBody sphere = new SimpleBody();
        SimpleBody sphericalQuadric = new SimpleBody();
        SimpleBody complement = new SimpleBody();
        SimpleBody halfspace = new SimpleBody();
        SimpleBody linearQuadric = new SimpleBody();
        SimpleBody wrongHalfspace = new SimpleBody();
        sphere.setGeometry(new Sphere(2));
        sphericalQuadric.setGeometry(new QuadricSurface(new Vector3Dd(3,3,3),new Vector3Dd(),new Vector3Dd(),-12));
        complement.setGeometry(new QuadricSurface(new Vector3Dd(-3,-3,-3),new Vector3Dd(),new Vector3Dd(),12));
        halfspace.setGeometry(new PlanarHalfSpace(1,2,0,-3));
        linearQuadric.setGeometry(new QuadricSurface(new Vector3Dd(),new Vector3Dd(),new Vector3Dd(2,4,0),-6));
        wrongHalfspace.setGeometry(new QuadricSurface(new Vector3Dd(),new Vector3Dd(),new Vector3Dd(-2,-4,0),6));
        CsgBodyOperand a = new CsgBodyOperand(sphere);
        CsgBodyOperand b = new CsgBodyOperand(sphericalQuadric);
        CsgBodyOperand c = new CsgBodyOperand(complement);
        CsgBodyOperand d = new CsgBodyOperand(halfspace);
        CsgBodyOperand e = new CsgBodyOperand(linearQuadric);
        CsgBodyOperand f = new CsgBodyOperand(wrongHalfspace);

        // Action
        final boolean bSameSolid = a.isSameSolid(b);
        final boolean aSameSolid = b.isSameSolid(a);
        final boolean cSameSolid = a.isSameSolid(c);
        final boolean eSameSolid = d.isSameSolid(e);
        final boolean dSameSolid = e.isSameSolid(d);
        final boolean fSameSolid = d.isSameSolid(f);

        // Assert
        expectTrue(bSameSolid);
        expectTrue(aSameSolid);
        expectFalse(cSameSolid);
        expectTrue(eSameSolid);
        expectTrue(dSameSolid);
        expectFalse(fSameSolid);
    }

    @Test
    void DoesNotEquateRoundedCoincidentBoxEndpoints()
    {
        // 1. Arrange
        SimpleBody a = new SimpleBody();
        SimpleBody b = new SimpleBody();
        a.setGeometry(new Box(new Vector3Dd(0,0,0),new Vector3Dd(1,1,1)));
        b.setGeometry(new Box(new Vector3Dd(0,0,0),new Vector3Dd(0.5,1,1)));
        final double translation=Math.scalb(1.0,53);
        a.setPosition(new Vector3Dd(translation,0,0));
        b.setPosition(new Vector3Dd(translation,0,0));
        CsgBodyOperand aa = new CsgBodyOperand(a);
        CsgBodyOperand bb = new CsgBodyOperand(b);

        // Action
        final boolean aaSameSolid = aa.isSameSolid(bb);
        final boolean bbSameSolid = bb.isSameSolid(aa);

        // Assert
        expectDoubleEq(translation+1, translation+0.5);  // Binary64 endpoints round together.
        expectFalse(aaSameSolid);
        expectFalse(bbSameSolid);
    }

    @Test
    void AxisHalfSpacesAllowDifferentTranslationsAndScales()
    {
        // 1. Arrange
        SimpleBody a = new SimpleBody();
        SimpleBody b = new SimpleBody();
        SimpleBody c = new SimpleBody();
        SimpleBody d = new SimpleBody();
        a.setGeometry(new PlanarHalfSpace(1,0,0,-2));
        b.setGeometry(new PlanarHalfSpace(2,0,0,-2));
        c.setGeometry(new PlanarHalfSpace(-2,0,0,2));
        d.setGeometry(new QuadricSurface(new Vector3Dd(),new Vector3Dd(),new Vector3Dd(2,0,0),-2));
        b.setPosition(new Vector3Dd(1,9,-4));
        c.setPosition(new Vector3Dd(1,9,-4));
        d.setPosition(new Vector3Dd(1,-3,4));
        CsgBodyOperand aa = new CsgBodyOperand(a);
        CsgBodyOperand bb = new CsgBodyOperand(b);
        CsgBodyOperand cc = new CsgBodyOperand(c);
        CsgBodyOperand dd = new CsgBodyOperand(d);

        // Action
        final boolean isFirstSameSolid = aa.isSameSolid(bb);
        final boolean isSecondSameSolid = bb.isSameSolid(aa);
        final boolean isThirdSameSolid = aa.isSameSolid(dd);
        final boolean isFourthSameSolid = dd.isSameSolid(aa);
        final boolean isFifthSameSolid = aa.isSameSolid(cc);

        // Assert
        expectTrue(isFirstSameSolid);
        expectTrue(isSecondSameSolid);
        expectTrue(isThirdSameSolid);
        expectTrue(isFourthSameSolid);
        expectFalse(isFifthSameSolid);

        // Action
        b.setPosition(new Vector3Dd(1+1e-12,9,-4));
        final boolean isSixthSameSolid = aa.isSameSolid(bb);

        // Assert
        expectFalse(isSixthSameSolid);
    }

    @Test
    void QuadricMixedTermsAndLinearSignsTransformExactly()
    {
        // 1. Arrange
        SimpleBody a = new SimpleBody();
        SimpleBody b = new SimpleBody();
        SimpleBody c = new SimpleBody();
        a.setGeometry(new QuadricSurface(new Vector3Dd(1,2,3),new Vector3Dd(4,5,6),new Vector3Dd(7,8,9),-10));
        b.setGeometry(new QuadricSurface(new Vector3Dd(6,3,9),new Vector3Dd(-12,18,-15),new Vector3Dd(24,-21,27),-30));
        c.setGeometry(new QuadricSurface(new Vector3Dd(6,3,9),new Vector3Dd(12,18,-15),new Vector3Dd(24,-21,27),-30));
        final Matrix4x4d rotation=Matrix4x4d.identityMatrix().withVal(0,0,0).withVal(0,1,-1).withVal(1,0,1).withVal(1,1,0);
        final AffinePlacementStatus bPlacementStatus =
            b.setAffinePlacement(rotation,rotation.transpose());
        final AffinePlacementStatus cPlacementStatus =
            c.setAffinePlacement(rotation,rotation.transpose());
        CsgBodyOperand aa = new CsgBodyOperand(a);
        CsgBodyOperand bb = new CsgBodyOperand(b);
        CsgBodyOperand cc = new CsgBodyOperand(c);

        // Action
        final boolean bbSameSolid = aa.isSameSolid(bb);
        final boolean aaSameSolid = bb.isSameSolid(aa);
        final boolean ccSameSolid = aa.isSameSolid(cc);

        // Assert
        expectEq(AffinePlacementStatus.Valid, bPlacementStatus);
        expectEq(AffinePlacementStatus.Valid, cPlacementStatus);
        expectTrue(bbSameSolid);
        expectTrue(aaSameSolid);
        expectFalse(ccSameSolid);
    }

    @Test
    void EllipsoidsSupportExactNonPermutationReparameterization()
    {
        // 1. Arrange
        SimpleBody a = new SimpleBody();
        SimpleBody b = new SimpleBody();
        SimpleBody quadric = new SimpleBody();
        SimpleBody nearby = new SimpleBody();
        a.setGeometry(new Sphere(1));
        b.setGeometry(new Sphere(1));
        nearby.setGeometry(new Sphere(1));
        quadric.setGeometry(new QuadricSurface(new Vector3Dd(1,1,1),new Vector3Dd(),new Vector3Dd(),-1));
        final Matrix4x4d forwardA=new Matrix4x4d().scale(5,5,5), inverseA=new Matrix4x4d().scale(0.2,0.2,0.2);
        final Matrix4x4d forwardB=Matrix4x4d.identityMatrix().withVal(0,0,3).withVal(0,1,-4)
            .withVal(1,0,4).withVal(1,1,3).withVal(2,2,5);
        final Matrix4x4d inverseB=Matrix4x4d.identityMatrix().withVal(0,0,0.12).withVal(0,1,0.16)
            .withVal(1,0,-0.16).withVal(1,1,0.12).withVal(2,2,0.2);
        final AffinePlacementStatus aPlacementStatus = a.setAffinePlacement(forwardA,inverseA);
        final AffinePlacementStatus bPlacementStatus = b.setAffinePlacement(forwardB,inverseB);
        final AffinePlacementStatus quadricPlacementStatus =
            quadric.setAffinePlacement(forwardB,inverseB);
        nearby.setScale(new Vector3Dd(5,5,4.999999));
        CsgBodyOperand aa = new CsgBodyOperand(a);
        CsgBodyOperand bb = new CsgBodyOperand(b);
        CsgBodyOperand qq = new CsgBodyOperand(quadric);
        CsgBodyOperand cc = new CsgBodyOperand(nearby);

        // Action
        final boolean isFirstSameSolid = aa.isSameSolid(bb);
        final boolean isSecondSameSolid = bb.isSameSolid(aa);
        final boolean isThirdSameSolid = aa.isSameSolid(qq);
        final boolean isFourthSameSolid = qq.isSameSolid(aa);
        final boolean isFifthSameSolid = aa.isSameSolid(cc);

        // Assert
        expectEq(AffinePlacementStatus.Valid, aPlacementStatus);
        expectEq(AffinePlacementStatus.Valid, bPlacementStatus);
        expectEq(AffinePlacementStatus.Valid, quadricPlacementStatus);
        expectTrue(isFirstSameSolid);
        expectTrue(isSecondSameSolid);
        expectTrue(isThirdSameSolid);
        expectTrue(isFourthSameSolid);
        expectFalse(isFifthSameSolid);
    }

    @Test
    void AffineBoxesSupportTranslatedLocalOrigins()
    {
        // 1. Arrange
        SimpleBody a = new SimpleBody();
        SimpleBody b = new SimpleBody();
        SimpleBody nearby = new SimpleBody();
        a.setGeometry(new Box(new Vector3Dd(-1,-1,-1),new Vector3Dd(1,1,1)));
        b.setGeometry(new Box(new Vector3Dd(0,0,0),new Vector3Dd(2,2,2)));
        nearby.setGeometry(new Box(new Vector3Dd(0,0,0),new Vector3Dd(2,2,2)));
        final Matrix4x4d shear=Matrix4x4d.identityMatrix().withVal(0,1,0.5);
        final Matrix4x4d unshear=Matrix4x4d.identityMatrix().withVal(0,1,-0.5);
        final Matrix4x4d shifted=new Matrix4x4d().translation(-1.5,-1,-1).multiply(shear);
        final Matrix4x4d shiftedInverse=unshear.multiply(new Matrix4x4d().translation(1.5,1,1));
        final AffinePlacementStatus aPlacementStatus = a.setAffinePlacement(shear,unshear);
        final AffinePlacementStatus bPlacementStatus = b.setAffinePlacement(shifted,shiftedInverse);
        final AffinePlacementStatus nearbyPlacementStatus = nearby.setAffinePlacement(
            new Matrix4x4d().translation(-1.500001,-1,-1).multiply(shear),
            unshear.multiply(new Matrix4x4d().translation(1.500001,1,1)));
        CsgBodyOperand aa = new CsgBodyOperand(a);
        CsgBodyOperand bb = new CsgBodyOperand(b);
        CsgBodyOperand cc = new CsgBodyOperand(nearby);

        // Action
        final boolean bbSameSolid = aa.isSameSolid(bb);
        final boolean aaSameSolid = bb.isSameSolid(aa);
        final boolean ccSameSolid = aa.isSameSolid(cc);

        // Assert
        expectEq(AffinePlacementStatus.Valid, aPlacementStatus);
        expectEq(AffinePlacementStatus.Valid, bPlacementStatus);
        expectEq(AffinePlacementStatus.Valid, nearbyPlacementStatus);
        expectTrue(bbSameSolid);
        expectTrue(aaSameSolid);
        expectFalse(ccSameSolid);
    }

    @Test
    void ObliquePlanesSupportTranslatedReflectedAndShearedFrames()
    {
        // 1. Arrange
        SimpleBody a = new SimpleBody();
        SimpleBody b = new SimpleBody();
        SimpleBody quadric = new SimpleBody();
        SimpleBody opposite = new SimpleBody();
        a.setGeometry(new PlanarHalfSpace(1,2,0,-3));
        b.setGeometry(new PlanarHalfSpace(-1,2.5,0,-2));
        quadric.setGeometry(new QuadricSurface(new Vector3Dd(),new Vector3Dd(),new Vector3Dd(-2,5,0),-4));
        opposite.setGeometry(new PlanarHalfSpace(1,-2.5,0,2));
        final Matrix4x4d linear=Matrix4x4d.identityMatrix().withVal(0,0,-1).withVal(0,1,0.5);
        final Matrix4x4d forward=new Matrix4x4d().translation(1,0,0).multiply(linear);
        final Matrix4x4d inverse=linear.multiply(new Matrix4x4d().translation(-1,0,0));
        final AffinePlacementStatus bPlacementStatus = b.setAffinePlacement(forward,inverse);
        final AffinePlacementStatus quadricPlacementStatus =
            quadric.setAffinePlacement(forward,inverse);
        final AffinePlacementStatus oppositePlacementStatus =
            opposite.setAffinePlacement(forward,inverse);
        CsgBodyOperand aa = new CsgBodyOperand(a);
        CsgBodyOperand bb = new CsgBodyOperand(b);
        CsgBodyOperand qq = new CsgBodyOperand(quadric);
        CsgBodyOperand cc = new CsgBodyOperand(opposite);

        // Action
        final boolean isFirstSameSolid = aa.isSameSolid(bb);
        final boolean isSecondSameSolid = bb.isSameSolid(aa);
        final boolean isThirdSameSolid = aa.isSameSolid(qq);
        final boolean isFourthSameSolid = qq.isSameSolid(aa);
        final boolean isFifthSameSolid = aa.isSameSolid(cc);

        // Assert
        expectEq(AffinePlacementStatus.Valid, bPlacementStatus);
        expectEq(AffinePlacementStatus.Valid, quadricPlacementStatus);
        expectEq(AffinePlacementStatus.Valid, oppositePlacementStatus);
        expectTrue(isFirstSameSolid);
        expectTrue(isSecondSameSolid);
        expectTrue(isThirdSameSolid);
        expectTrue(isFourthSameSolid);
        expectFalse(isFifthSameSolid);
    }

    @Test
    void QuadricsAllowGeneralExactAffineReparameterization()
    {
        // 1. Arrange
        SimpleBody a = new SimpleBody();
        SimpleBody b = new SimpleBody();
        SimpleBody c = new SimpleBody();
        SimpleBody sphere = new SimpleBody();
        SimpleBody shiftedQuadric = new SimpleBody();
        a.setGeometry(new QuadricSurface(new Vector3Dd(1,2,3),new Vector3Dd(4,5,6),new Vector3Dd(7,8,9),-10));
        // new F(-u_x + 0.5 u_y + 1,u_y,u_z) in the reflected/sheared frame.
        b.setGeometry(new QuadricSurface(new Vector3Dd(1,4.25,3),new Vector3Dd(-5,-5,8.5),new Vector3Dd(-9,16.5,14),-2));
        c.setGeometry(new QuadricSurface(new Vector3Dd(1,4.25,3),new Vector3Dd(-5,-5,8.500001),new Vector3Dd(-9,16.5,14),-2));
        final Matrix4x4d linear=Matrix4x4d.identityMatrix().withVal(0,0,-1).withVal(0,1,0.5);
        final Matrix4x4d forward=new Matrix4x4d().translation(1,0,0).multiply(linear);
        final Matrix4x4d inverse=linear.multiply(new Matrix4x4d().translation(-1,0,0));
        final AffinePlacementStatus bPlacementStatus = b.setAffinePlacement(forward,inverse);
        final AffinePlacementStatus cPlacementStatus = c.setAffinePlacement(forward,inverse);
        CsgBodyOperand aa = new CsgBodyOperand(a);
        CsgBodyOperand bb = new CsgBodyOperand(b);
        CsgBodyOperand cc = new CsgBodyOperand(c);

        // Action
        final boolean bbSameSolid = aa.isSameSolid(bb);
        final boolean aaSameSolid = bb.isSameSolid(aa);
        final boolean ccSameSolid = aa.isSameSolid(cc);

        // Assert
        expectEq(AffinePlacementStatus.Valid, bPlacementStatus);
        expectEq(AffinePlacementStatus.Valid, cPlacementStatus);
        expectTrue(bbSameSolid);
        expectTrue(aaSameSolid);
        expectFalse(ccSameSolid);

        // Action
        sphere.setGeometry(new Sphere(1));
        sphere.setPosition(new Vector3Dd(1,0,0));
        shiftedQuadric.setGeometry(new QuadricSurface(new Vector3Dd(1,1,1),new Vector3Dd(),new Vector3Dd(-2,0,0),0));
        CsgBodyOperand ss = new CsgBodyOperand(sphere);
        CsgBodyOperand qq = new CsgBodyOperand(shiftedQuadric);
        final boolean qqSameSolid = ss.isSameSolid(qq);
        final boolean ssSameSolid = qq.isSameSolid(ss);

        // Assert
        expectTrue(qqSameSolid);
        expectTrue(ssSameSolid);
    }

    @Test
    void IndependentlyBuiltCompositionsPreserveBooleanSemantics()
    {
        // 1. Arrange
        SimpleBody first = new SimpleBody();
        SimpleBody second = new SimpleBody();
        SimpleBody third = new SimpleBody();
        first.setGeometry(new Sphere(1));
        second.setGeometry(new Sphere(1));
        third.setGeometry(new Sphere(1));
        second.setPosition(new Vector3Dd(4,0,0));
        third.setPosition(new Vector3Dd(8,0,0));
        CsgBodyOperand a = new CsgBodyOperand(first);
        CsgBodyOperand b = new CsgBodyOperand(second);
        CsgBodyOperand c = new CsgBodyOperand(third);
        CsgTree left = new CsgTree(CsgOperation.UNION);
        CsgTree right = new CsgTree(CsgOperation.UNION);
        CsgTree wrong = new CsgTree(CsgOperation.UNION);
        final boolean leftAAdded = left.addOperand(a);
        final boolean leftBAdded = left.addOperand(b);
        final boolean rightBAdded = right.addOperand(b);
        final boolean rightAAdded = right.addOperand(a);
        final boolean wrongAAdded = wrong.addOperand(a);
        final boolean wrongCAdded = wrong.addOperand(c);
        CsgTree minusA = new CsgTree(CsgOperation.DIFFERENCE);
        CsgTree minusB = new CsgTree(CsgOperation.DIFFERENCE);
        CsgTree minusWrong = new CsgTree(CsgOperation.DIFFERENCE);
        final Matrix4x4d p=new Matrix4x4d().translation(2,0,0), inv=new Matrix4x4d().translation(-2,0,0);
        CsgPointAttribution owners = new CsgPointAttribution();

        // Action
        final boolean rightSameSolid = left.isSameSolid(right);
        final boolean leftSameSolid = right.isSameSolid(left);
        final boolean wrongSameSolid = left.isSameSolid(wrong);
        final boolean minusAAAdded = minusA.addOperand(a);
        final boolean minusABAdded = minusA.addOperand(b);
        final boolean minusACAdded = minusA.addOperand(c);
        final boolean minusBAAdded = minusB.addOperand(a);
        final boolean minusBCAdded = minusB.addOperand(c);
        final boolean minusBBAdded = minusB.addOperand(b);
        final boolean minusWrongBAdded = minusWrong.addOperand(b);
        final boolean minusWrongAAdded = minusWrong.addOperand(a);
        final boolean minusWrongCAdded = minusWrong.addOperand(c);
        final boolean minusBSameSolid = minusA.isSameSolid(minusB);
        final boolean minusWrongSameSolid = minusA.isSameSolid(minusWrong);

        // Assert
        expectTrue(leftAAdded);
        expectTrue(leftBAdded);
        expectTrue(rightBAdded);
        expectTrue(rightAAdded);
        expectTrue(wrongAAdded);
        expectTrue(wrongCAdded);
        expectTrue(rightSameSolid);
        expectTrue(leftSameSolid);
        expectFalse(wrongSameSolid);
        expectTrue(minusAAAdded);
        expectTrue(minusABAdded);
        expectTrue(minusACAdded);
        expectTrue(minusBAAdded);
        expectTrue(minusBCAdded);
        expectTrue(minusBBAdded);
        expectTrue(minusWrongBAdded);
        expectTrue(minusWrongAAdded);
        expectTrue(minusWrongCAdded);
        expectTrue(minusBSameSolid);
        expectFalse(minusWrongSameSolid);

        // Action
        CsgPlacedExpression placedA = new CsgPlacedExpression(left);
        CsgPlacedExpression placedB = new CsgPlacedExpression(right);
        CsgPlacedExpression shifted = new CsgPlacedExpression(right);
        final AffinePlacementStatus placedAPlacementStatus = placedA.setAffinePlacement(p,inv);
        final AffinePlacementStatus placedBPlacementStatus = placedB.setAffinePlacement(p,inv);
        final AffinePlacementStatus shiftedPlacementStatus =
            shifted.setAffinePlacement(new Matrix4x4d().translation(3,0,0),new Matrix4x4d().translation(-3,0,0));
        final boolean placedBSameSolid = placedA.isSameSolid(placedB);
        final boolean shiftedSameSolid = placedA.isSameSolid(shifted);

        // Assert
        expectEq(AffinePlacementStatus.Valid, placedAPlacementStatus);
        expectEq(AffinePlacementStatus.Valid, placedBPlacementStatus);
        expectEq(AffinePlacementStatus.Valid, shiftedPlacementStatus);
        expectTrue(placedBSameSolid);
        expectFalse(shiftedSameSolid);

        // Action
        CsgTree composed = new CsgTree(CsgOperation.UNION);
        final boolean leftAdded = composed.addOperand(left);
        final boolean rightAdded = composed.addOperand(right);
        final GeometryContainment containment =
            CsgPointClassification.classifyWithAttribution(composed,new Vector3Dd(1,0,0),0.01,owners);

        // Assert
        expectTrue(leftAdded);
        expectTrue(rightAdded);
        expectEq(GeometryContainment.Boundary, containment);
        expectEq(2, owners.getCount());
        expectEq(left, owners.getOwner(0).getOperand(0));
        expectEq(a, owners.getOwner(0).getOperand(1));
        expectEq(right, owners.getOwner(1).getOperand(0));
        expectEq(a, owners.getOwner(1).getOperand(1));
    }

    @Test
    void DoesNotDeclareCyclicExpressionsEquivalent()
    {
        // 1. Arrange
        CsgCycleTestOperand a = new CsgCycleTestOperand();
        CsgCycleTestOperand b = new CsgCycleTestOperand();
        CsgPlacedExpression first = new CsgPlacedExpression(a);
        CsgPlacedExpression second = new CsgPlacedExpression(b);
        CsgTree root = new CsgTree(CsgOperation.UNION);

        // Action
        final boolean firstSameSolid = first.isSameSolid(second);
        final boolean secondSameSolid = second.isSameSolid(first);
        final boolean firstAdded = root.addOperand(first);
        final GeometryContainment containment =
            CsgPointClassification.classify(root,new Vector3Dd(),0.1);

        // Assert
        expectFalse(firstSameSolid);
        expectFalse(secondSameSolid);
        expectTrue(firstAdded);
        expectEq(GeometryContainment.InvalidInput, containment);
    }

    @Test
    void DoesNotIgnoreUnknownScenePolicy()
    {
        // 1. Arrange
        SimpleBody sphere = new SimpleBody();
        sphere.setGeometry(new Sphere(1));
        CsgBodyOperand leaf = new CsgBodyOperand(sphere);
        CsgTree child = new CsgTree(CsgOperation.UNION);
        final boolean leafAdded = child.addOperand(leaf);
        CsgPolicyTestOperand normal = new CsgPolicyTestOperand(child,false);
        CsgPolicyTestOperand inverted = new CsgPolicyTestOperand(child,true);
        CsgTree first = new CsgTree(CsgOperation.UNION);
        CsgTree second = new CsgTree(CsgOperation.UNION);
        final boolean normalAdded = first.addOperand(normal);
        final boolean invertedAdded = second.addOperand(inverted);
        CsgRayLeafBatch leaves = new CsgRayLeafBatch();

        // Action
        final boolean firstSameSolid = first.isSameSolid(second);
        final boolean secondSameSolid = second.isSameSolid(first);
        final GeometryContainment containment =
            CsgPointClassification.classify(first,new Vector3Dd(),0.1);
        final RaySolidQueryStatus status = CsgRayLeafQuery.query(first,
            Ray.fromAffine(new Vector3Dd(-3,0,0),new Vector3Dd(1,0,0)),new RayCrossingQuery(0,10),leaves);

        // Assert
        expectTrue(leafAdded);
        expectTrue(normalAdded);
        expectTrue(invertedAdded);
        expectFalse(firstSameSolid);
        expectFalse(secondSameSolid);
        expectEq(GeometryContainment.Unsupported, containment);
        expectEq(RaySolidQueryStatus.Unsupported, status);
        expectEq(0, leaves.size());
    }

    @Test
    void SceneSubclassMustOptIntoStructuralTraversal()
    {
        // 1. Arrange
        SimpleBody sphere = new SimpleBody();
        sphere.setGeometry(new Sphere(1));
        CsgBodyOperand leaf = new CsgBodyOperand(sphere);
        CsgPolicyTestTree custom = new CsgPolicyTestTree();
        final boolean leafAdded = custom.addOperand(leaf);
        CsgTree root = new CsgTree(CsgOperation.UNION);
        final boolean customAdded = root.addOperand(custom);
        CsgRayLeafBatch leaves = new CsgRayLeafBatch();

        // Action
        final GeometryContainment containment =
            CsgPointClassification.classify(root,new Vector3Dd(),0.1);

        // Assert
        expectTrue(leafAdded);
        expectTrue(customAdded);
        expectFalse(custom.isStructuralTraversalSafe());
        expectEq(GeometryContainment.Unsupported, containment);

        // Action
        final RaySolidQueryStatus status = CsgRayLeafQuery.query(root,
            Ray.fromAffine(new Vector3Dd(-3,0,0),new Vector3Dd(1,0,0)),new RayCrossingQuery(0,10),leaves);

        // Assert
        expectEq(RaySolidQueryStatus.Unsupported, status);
    }

    @Test
    void OpaqueExpressionMustOptIntoTraversal()
    {
        // 1. Arrange
        SimpleBody sphere = new SimpleBody();
        sphere.setGeometry(new Sphere(1));
        CsgBodyOperand leaf = new CsgBodyOperand(sphere);
        CsgOpaqueTestExpression opaque = new CsgOpaqueTestExpression(leaf);
        CsgPlacedExpression wrapped = new CsgPlacedExpression(opaque);
        CsgTree root = new CsgTree(CsgOperation.UNION);
        final boolean wrappedAdded = root.addOperand(wrapped);
        CsgRayLeafBatch leaves = new CsgRayLeafBatch();

        // Action
        final GeometryContainment containment =
            CsgPointClassification.classify(root,new Vector3Dd(),0.1);
        final RaySolidQueryStatus status = CsgRayLeafQuery.query(root,
            Ray.fromAffine(new Vector3Dd(-3,0,0),new Vector3Dd(1,0,0)),new RayCrossingQuery(0,10),leaves);

        // Assert
        expectTrue(wrappedAdded);
        expectEq(GeometryContainment.Unsupported, containment);
        expectEq(RaySolidQueryStatus.Unsupported, status);
        expectEq(0, leaves.size());
    }

    @Test
    void AssociatesAndDeduplicatesBooleanSolidSets()
    {
        // 1. Arrange
        SimpleBody one = new SimpleBody();
        SimpleBody two = new SimpleBody();
        SimpleBody three = new SimpleBody();
        one.setGeometry(new Sphere(1));
        two.setGeometry(new Sphere(1));
        three.setGeometry(new Sphere(1));
        two.setPosition(new Vector3Dd(4,0,0));
        three.setPosition(new Vector3Dd(8,0,0));
        CsgBodyOperand a = new CsgBodyOperand(one);
        CsgBodyOperand b = new CsgBodyOperand(two);
        CsgBodyOperand c = new CsgBodyOperand(three);
        CsgTree inner = new CsgTree(CsgOperation.UNION);
        CsgTree flat = new CsgTree(CsgOperation.UNION);
        CsgTree nested = new CsgTree(CsgOperation.UNION);
        final boolean innerCAdded = inner.addOperand(c);
        final boolean innerBAdded = inner.addOperand(b);
        final boolean firstAAdded = flat.addOperand(a);
        final boolean flatBAdded = flat.addOperand(b);
        final boolean flatCAdded = flat.addOperand(c);
        final boolean nestedInnerAdded = nested.addOperand(inner);
        final boolean secondAAdded = nested.addOperand(a);
        final boolean thirdAAdded = nested.addOperand(a);
        CsgTree innerI = new CsgTree(CsgOperation.INTERSECTION);
        CsgTree flatI = new CsgTree(CsgOperation.INTERSECTION);
        CsgTree nestedI = new CsgTree(CsgOperation.INTERSECTION);

        // Action
        final boolean nestedSameSolid = flat.isSameSolid(nested);
        final boolean flatSameSolid = nested.isSameSolid(flat);
        final boolean innerICAdded = innerI.addOperand(c);
        final boolean innerIBAdded = innerI.addOperand(b);
        final boolean fourthAAdded = flatI.addOperand(a);
        final boolean flatIBAdded = flatI.addOperand(b);
        final boolean flatICAdded = flatI.addOperand(c);
        final boolean innerIAdded = nestedI.addOperand(innerI);
        final boolean fifthAAdded = nestedI.addOperand(a);
        final boolean sixthAAdded = nestedI.addOperand(a);
        final boolean nestedISameSolid = flatI.isSameSolid(nestedI);

        // Assert
        expectTrue(innerCAdded);
        expectTrue(innerBAdded);
        expectTrue(firstAAdded);
        expectTrue(flatBAdded);
        expectTrue(flatCAdded);
        expectTrue(nestedInnerAdded);
        expectTrue(secondAAdded);
        expectTrue(thirdAAdded);
        expectTrue(nestedSameSolid);
        expectTrue(flatSameSolid);
        expectTrue(innerICAdded);
        expectTrue(innerIBAdded);
        expectTrue(fourthAAdded);
        expectTrue(flatIBAdded);
        expectTrue(flatICAdded);
        expectTrue(innerIAdded);
        expectTrue(fifthAAdded);
        expectTrue(sixthAAdded);
        expectTrue(nestedISameSolid);

        // Action
        CsgTree minusFlat = new CsgTree(CsgOperation.DIFFERENCE);
        CsgTree minusUnion = new CsgTree(CsgOperation.DIFFERENCE);
        CsgTree wrong = new CsgTree(CsgOperation.DIFFERENCE);
        final boolean seventhAAdded = minusFlat.addOperand(a);
        final boolean minusFlatBAdded = minusFlat.addOperand(b);
        final boolean minusFlatCAdded = minusFlat.addOperand(c);
        final boolean eighthAAdded = minusUnion.addOperand(a);
        final boolean minusUnionInnerAdded = minusUnion.addOperand(inner);
        final boolean wrongBAdded = wrong.addOperand(b);
        final boolean ninthAAdded = wrong.addOperand(a);
        final boolean wrongCAdded = wrong.addOperand(c);
        final boolean minusUnionSameSolid = minusFlat.isSameSolid(minusUnion);
        final boolean wrongSameSolid = minusFlat.isSameSolid(wrong);

        // Assert
        expectTrue(seventhAAdded);
        expectTrue(minusFlatBAdded);
        expectTrue(minusFlatCAdded);
        expectTrue(eighthAAdded);
        expectTrue(minusUnionInnerAdded);
        expectTrue(wrongBAdded);
        expectTrue(ninthAAdded);
        expectTrue(wrongCAdded);
        expectTrue(minusUnionSameSolid);
        expectFalse(wrongSameSolid);

        // Action
        CsgPlacedExpression translated = new CsgPlacedExpression(inner);
        final AffinePlacementStatus placementStatus =
            translated.setAffinePlacement(new Matrix4x4d().translation(1,0,0),new Matrix4x4d().translation(-1,0,0));

        // Assert
        expectEq(AffinePlacementStatus.Valid, placementStatus);

        // Action
        CsgTree different = new CsgTree(CsgOperation.UNION);
        final boolean tenthAAdded = different.addOperand(a);
        final boolean translatedAdded = different.addOperand(translated);
        final boolean differentSameSolid = flat.isSameSolid(different);

        // Assert
        expectTrue(tenthAAdded);
        expectTrue(translatedAdded);
        expectFalse(differentSameSolid);
    }

    @Test
    void DyadicCertificatesHandleUnrepresentableAffineIntermediates()
    {
        // 1. Arrange
        SimpleBody planeA = new SimpleBody();
        SimpleBody planeB = new SimpleBody();
        SimpleBody quadricA = new SimpleBody();
        SimpleBody quadricB = new SimpleBody();
        SimpleBody sphere = new SimpleBody();
        SimpleBody translatedQuadric = new SimpleBody();
        SimpleBody nearby = new SimpleBody();
        SimpleBody nearbyQuadric = new SimpleBody();
        planeA.setGeometry(new PlanarHalfSpace(0,1,0,-1));
        planeB.setGeometry(new PlanarHalfSpace(0,1,0.1,-1));
        quadricA.setGeometry(new QuadricSurface(new Vector3Dd(),new Vector3Dd(0,0,1),new Vector3Dd(),0));
        quadricB.setGeometry(new QuadricSurface(new Vector3Dd(0,0,0.1),new Vector3Dd(0,0,1),new Vector3Dd(),0));
        nearbyQuadric.setGeometry(new QuadricSurface(new Vector3Dd(0,0,Math.nextAfter(0.1,1)),new Vector3Dd(0,0,1),new Vector3Dd(),0));
        sphere.setGeometry(new Sphere(1));
        translatedQuadric.setGeometry(new QuadricSurface(new Vector3Dd(1,1,1),new Vector3Dd(),new Vector3Dd(0,0,2),0));
        nearby.setGeometry(new PlanarHalfSpace(0,1,Math.nextAfter(0.1,1),-1));
        final Matrix4x4d linear=Matrix4x4d.identityMatrix().withVal(0,1,0.1).withVal(1,2,0.1);
        final Matrix4x4d inverse=Matrix4x4d.identityMatrix().withVal(0,1,-0.1).withVal(0,2,0.01).withVal(1,2,-0.1);
        final AffinePlacementStatus planeBPlacementStatus = planeB.setAffinePlacement(linear,inverse);
        final AffinePlacementStatus quadricBPlacementStatus =
            quadricB.setAffinePlacement(linear,inverse);
        final AffinePlacementStatus nearbyQuadricPlacementStatus =
            nearbyQuadric.setAffinePlacement(linear,inverse);
        final AffinePlacementStatus nearbyPlacementStatus = nearby.setAffinePlacement(linear,inverse);
        final AffinePlacementStatus spherePlacementStatus = sphere.setAffinePlacement(linear,inverse);
        final Matrix4x4d shifted=new Matrix4x4d().translation(0,0.1,1).multiply(linear);
        final Matrix4x4d shiftedInverse=inverse.multiply(new Matrix4x4d().translation(0,-0.1,-1));
        final AffinePlacementStatus translatedQuadricPlacementStatus =
            translatedQuadric.setAffinePlacement(shifted,shiftedInverse);
        CsgBodyOperand pa = new CsgBodyOperand(planeA);
        CsgBodyOperand pb = new CsgBodyOperand(planeB);
        CsgBodyOperand qa = new CsgBodyOperand(quadricA);
        CsgBodyOperand qb = new CsgBodyOperand(quadricB);
        CsgBodyOperand s = new CsgBodyOperand(sphere);
        CsgBodyOperand q = new CsgBodyOperand(translatedQuadric);
        CsgBodyOperand n = new CsgBodyOperand(nearby);
        CsgBodyOperand nq = new CsgBodyOperand(nearbyQuadric);

        // Action
        final boolean pbSameSolid = pa.isSameSolid(pb);
        final boolean paSameSolid = pb.isSameSolid(pa);
        final boolean nSameSolid = pa.isSameSolid(n);
        final boolean qbSameSolid = qa.isSameSolid(qb);
        final boolean qaSameSolid = qb.isSameSolid(qa);
        final boolean nqSameSolid = qa.isSameSolid(nq);
        final boolean qSameSolid = s.isSameSolid(q);
        final boolean sSameSolid = q.isSameSolid(s);

        // Assert
        expectEq(AffinePlacementStatus.Valid, planeBPlacementStatus);
        expectEq(AffinePlacementStatus.Valid, quadricBPlacementStatus);
        expectEq(AffinePlacementStatus.Valid, nearbyQuadricPlacementStatus);
        expectEq(AffinePlacementStatus.Valid, nearbyPlacementStatus);
        expectEq(AffinePlacementStatus.Valid, spherePlacementStatus);
        expectEq(AffinePlacementStatus.Valid, translatedQuadricPlacementStatus);
        expectTrue(pbSameSolid);
        expectTrue(paSameSolid);
        expectFalse(nSameSolid);
        expectTrue(qbSameSolid);
        expectTrue(qaSameSolid);
        expectFalse(nqSameSolid);
        expectTrue(qSameSolid);
        expectTrue(sSameSolid);
    }

    @Test
    void DyadicGramHandlesRoundedRadiusProducts()
    {
        // 1. Arrange
        SimpleBody a = new SimpleBody();
        SimpleBody b = new SimpleBody();
        SimpleBody nearby = new SimpleBody();
        a.setGeometry(new Sphere(0.1));
        b.setGeometry(new Sphere(0.1));
        nearby.setGeometry(new Sphere(Math.nextAfter(0.1,1)));
        final Matrix4x4d forwardA=new Matrix4x4d().scale(5,5,5), inverseA=new Matrix4x4d().scale(0.2,0.2,0.2);
        final Matrix4x4d forwardB=Matrix4x4d.identityMatrix().withVal(0,0,3).withVal(0,1,-4)
            .withVal(1,0,4).withVal(1,1,3).withVal(2,2,5);
        final Matrix4x4d inverseB=Matrix4x4d.identityMatrix().withVal(0,0,0.12).withVal(0,1,0.16)
            .withVal(1,0,-0.16).withVal(1,1,0.12).withVal(2,2,0.2);
        final AffinePlacementStatus aPlacementStatus = a.setAffinePlacement(forwardA,inverseA);
        final AffinePlacementStatus bPlacementStatus = b.setAffinePlacement(forwardB,inverseB);
        final AffinePlacementStatus nearbyPlacementStatus =
            nearby.setAffinePlacement(forwardB,inverseB);
        CsgBodyOperand aa = new CsgBodyOperand(a);
        CsgBodyOperand bb = new CsgBodyOperand(b);
        CsgBodyOperand cc = new CsgBodyOperand(nearby);

        // Action
        final boolean bbSameSolid = aa.isSameSolid(bb);
        final boolean aaSameSolid = bb.isSameSolid(aa);
        final boolean ccSameSolid = aa.isSameSolid(cc);

        // Assert
        expectEq(AffinePlacementStatus.Valid, aPlacementStatus);
        expectEq(AffinePlacementStatus.Valid, bPlacementStatus);
        expectEq(AffinePlacementStatus.Valid, nearbyPlacementStatus);
        expectTrue(bbSameSolid);
        expectTrue(aaSameSolid);
        expectFalse(ccSameSolid);
    }
}
