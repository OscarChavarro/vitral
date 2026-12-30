package vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid;
import org.junit.jupiter.api.Test;
import vsdk.toolkit.mathCore.linealAlgebra.*;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators.SimpleTestGeometryLibrary;
import static org.assertj.core.api.Assertions.assertThat;

class PolyhedralBoundedSolidPredicatesTest {
    static final double[][] BOX = {
        {0.5,0.1,0.1, 0.5,0.1,0.1},{0.5,0.9,0.1, 0.5,0.1,0.1},
        {0.1,0.5,0.1, 0.1,0.5,0.1},{0.9,0.5,0.1, 0.1,0.5,0.1},
        {0.1,0.5,0.1, 0.1,0.5,0.1},{0.1,0.5,0.9, 0.1,0.5,0.1},
        {0.1,0.1,0.5, 0.1,0.1,0.5},{0.1,0.9,0.5, 0.1,0.1,0.5},
        {0.3,0.5,0.5, 0.3,0.1,0.1},{0.5,0.5,0.5, 0.1,0.1,0.5},
        {0.7,0.5,0.9, 0.3,0.1,0.1},{0.9,0.5,0.9, 0.1,0.5,0.1}
    };
    static boolean boxInside(Vector3Dd p){
        for(double[] b:BOX) if(Math.abs(p.x()-b[0])<=b[3]-1e-7&&Math.abs(p.y()-b[1])<=b[4]-1e-7&&Math.abs(p.z()-b[2])<=b[5]-1e-7) return true;
        return false; }
    static boolean march(Matrix4x4d mInv, Vector3Dd eye, Vector3Dd t){
        Vector3Dd d=t.subtract(eye); for(int i=1;i<3000;i++){double s=(double)i/3000; if(s>=1-3e-4)break;
            if(boxInside(mInv.multiply(eye.add(d.multiply(s))))) return true;} return false; }

    @Test void isPointInside_matches12BoxGroundTruth(){
        // 1. Arrange
        PolyhedralBoundedSolid solid=SimpleTestGeometryLibrary.createTestObjectAPPE1967_3();
        int bad=0, tested=0;

        // Action
        for(int ix=0;ix<=20;ix++)for(int iy=0;iy<=20;iy++)for(int iz=0;iz<=20;iz++){
            double x=ix/20.0,y=iy/20.0,z=iz/20.0;
            Vector3Dd p=new Vector3Dd(x,y,z);
            // skip points near any box boundary (genuinely ambiguous surface)
            boolean nearBoundary=false;
            for(double[] b:BOX){ for(int a=0;a<3;a++){ double c=(a==0?p.x():a==1?p.y():p.z()); double cc=b[a],h=b[3+a];
                if(Math.abs(Math.abs(c-cc)-h)<0.01) nearBoundary=true; } }
            if(nearBoundary) continue;
            tested++;
            boolean gt=boxInside(p);
            boolean got=PolyhedralBoundedSolidPredicates.isPointInside(solid,p);
            if(gt!=got){ bad++; if(bad<=10) System.out.printf("  inside mismatch p=(%.2f,%.2f,%.2f) gt=%b got=%b%n",x,y,z,gt,got); }
        }
        System.out.println("isPointInside tested="+tested+" bad="+bad);

        // Assert
        assertThat(bad).isZero();
    }


    @Test
    void given_boxSolid_when_pointsClassified_then_doContainmentTestDistinguishesFaces()
    {
        // 1. Arrange
        // Unit box centered at (2, 0, 0)
        PolyhedralBoundedSolid solid =
            PolyhedralBoundedSolidTestFixtures.createBoxSolid(1, 1, 1, 2, 0, 0);
        double tolerance = 0.01;

        // Action
        int firstContainment = solid.doContainmentTest(new Vector3Dd(2, 0, 0), tolerance);
        int secondContainment = solid.doContainmentTest(new Vector3Dd(2.5, 0.1, -0.2), tolerance);
        int thirdContainment = solid.doContainmentTest(new Vector3Dd(2, 0, 0.505), tolerance);
        int fourthContainment = solid.doContainmentTest(new Vector3Dd(2, 0, 0.6), tolerance);
        int fifthContainment = solid.doContainmentTest(new Vector3Dd(0, 0, 0), tolerance);

        // Assert
        assertThat(firstContainment).isEqualTo(Geometry.INSIDE);
        assertThat(secondContainment).isEqualTo(Geometry.LIMIT);
        assertThat(thirdContainment).isEqualTo(Geometry.LIMIT);
        assertThat(fourthContainment).isEqualTo(Geometry.OUTSIDE);
        assertThat(fifthContainment).isEqualTo(Geometry.OUTSIDE);
    }

    @Test
    void given_nonConvexSolid_when_pointInTheNotchClassified_then_itIsOutside()
    {
        // 1. Arrange
        // Profile of [MANT1986].4 in the XZ plane, extruded along Y
        // from y = 0.4 to y = 0; its top has a notch between x = 0.37 and
        // x = 0.60 down to z = 0.30
        PolyhedralBoundedSolid solid =
            PolyhedralBoundedSolidTestFixtures.createMant1986_1Solid();
        double tolerance = 0.001;

        // Action
        int firstContainment = solid.doContainmentTest(new Vector3Dd(0.48, 0.2, 0.40), tolerance);
        int secondContainment = solid.doContainmentTest(new Vector3Dd(0.48, 0.2, 0.20), tolerance);
        int thirdContainment = solid.doContainmentTest(new Vector3Dd(0.90, 0.2, 0.40), tolerance);
        int fourthContainment = solid.doContainmentTest(new Vector3Dd(0.48, 0.2, 0.30), tolerance);

        // Assert
        assertThat(firstContainment).isEqualTo(Geometry.OUTSIDE);
        assertThat(secondContainment).isEqualTo(Geometry.INSIDE);
        assertThat(thirdContainment).isEqualTo(Geometry.INSIDE);
        assertThat(fourthContainment).isEqualTo(Geometry.LIMIT);
    }
}
