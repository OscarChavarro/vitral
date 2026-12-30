package vsdk.toolkit.environment.scene.csg;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;

/** Exact sufficient certificates; failure never establishes non-equivalence. */
public class CsgDyadicSolid {
    private static CsgDyadic[][] square(int n) {
        CsgDyadic[][] result = new CsgDyadic[n][];
        for (int i = 0; i < n; i++) result[i] = CsgDyadic.newArray(n);
        return result;
    }

    /// BORROW: `aRef`, `bRef`: valid during the call.
    private static boolean proportional(CsgDyadic[] aRef, CsgDyadic[] bRef, int count) {
        int pivot=-1;
        for (int i=0;i<count;++i) if (aRef[i].getSign() != 0 || bRef[i].getSign() != 0) { pivot=i; break; }
        if (pivot<0 || aRef[pivot].getSign() == 0 || aRef[pivot].getSign()!=bRef[pivot].getSign()) return false;
        for (int i=0;i<count;++i) {
            CsgDyadic x = new CsgDyadic(), y = new CsgDyadic();
            if (!CsgDyadic.multiply(aRef[i],bRef[pivot],x) || !CsgDyadic.multiply(bRef[i],aRef[pivot],y) || !x.equals(y)) return false;
        }
        return true;
    }

    /// BORROW: `localRef`, `resultRef`: valid during the call.
    private static boolean planeWorld(double[] localRef, Matrix4x4d forward, CsgDyadic[] resultRef) {
        if (localRef == null || resultRef == null || (localRef[0]==0 && localRef[1]==0 && localRef[2]==0)) return false;
        CsgDyadic[] input = CsgDyadic.newArray(4), candidate = CsgDyadic.newArray(4);
        CsgDyadic[][] inverse = square(4);
        for (int i=0;i<4;++i) if (!CsgDyadic.fromDouble(localRef[i],input[i])) return false;
        if (!CsgDyadicTransform.inverseNumerator(forward,inverse)) return false;
        for (int i=0;i<4;++i) {
            CsgDyadic[] column = new CsgDyadic[4]; for (int j=0;j<4;++j) column[j]=new CsgDyadic(inverse[j][i]);
            if (!CsgDyadicTransform.dot(column,input,4,candidate[i])) return false;
            if (inverse[3][3].getSign()<0) candidate[i].negate();
        }
        for (int i=0;i<4;++i) resultRef[i].assign(candidate[i]);
        return true;
    }

    /// BORROW: `localRef`, `resultRef`: valid during the call.
    private static boolean quadricLocal(double[] localRef, CsgDyadic[] resultRef) {
        if (localRef == null || resultRef == null) return false;
        CsgDyadic[] candidate = CsgDyadic.newArray(10);
        for (int i=0;i<10;++i) if (!CsgDyadic.fromDouble(localRef[i],candidate[i])) return false;
        for (int i=0;i<10;++i) resultRef[i].assign(candidate[i]);
        return true;
    }

    /// BORROW: `localRef`, `resultRef`: valid during the call.
    private static boolean quadricWorld(CsgDyadic[] localRef, Matrix4x4d forward, CsgDyadic[] resultRef) {
        if (localRef == null || resultRef == null) return false;
        CsgDyadic[][] inverse = square(4); if (!CsgDyadicTransform.inverseNumerator(forward,inverse)) return false;
        // Use twice the homogeneous coefficient matrix, avoiding any division.
        CsgDyadic[][] q = square(4), intermediate = square(4), world = square(4);
        for (int i=0;i<3;++i) if (!CsgDyadic.add(localRef[i],localRef[i],q[i][i])) return false;
        if (!CsgDyadic.add(localRef[9],localRef[9],q[3][3])) return false;
        final int[] row={0,0,1,0,1,2}, col={1,2,2,3,3,3};
        for (int i=0;i<6;++i) { q[col[i]][row[i]].assign(localRef[3+i]); q[row[i]][col[i]].assign(q[col[i]][row[i]]); }
        for (int i=0;i<4;++i) for (int j=0;j<4;++j) {
            CsgDyadic[] column = new CsgDyadic[4]; for (int k=0;k<4;++k) column[k]=new CsgDyadic(inverse[k][j]);
            if (!CsgDyadicTransform.dot(q[i],column,4,intermediate[i][j])) return false;
        }
        for (int i=0;i<4;++i) for (int j=0;j<4;++j) {
            CsgDyadic[] column = new CsgDyadic[4], values = new CsgDyadic[4];
            for (int k=0;k<4;++k) { column[k]=new CsgDyadic(inverse[k][i]); values[k]=new CsgDyadic(intermediate[k][j]); }
            if (!CsgDyadicTransform.dot(column,values,4,world[i][j])) return false;
        }
        resultRef[0].assign(world[0][0]); resultRef[1].assign(world[1][1]); resultRef[2].assign(world[2][2]);
        for (int i=0;i<6;++i) resultRef[3+i].assign(world[row[i]][col[i]]);
        resultRef[9].assign(world[3][3]);
        return true;
    }

    /// BORROW: `aRef`, `bRef`: valid during the call.
    public static boolean samePlanes(double[] aRef, Matrix4x4d pa, double[] bRef, Matrix4x4d pb) {
        CsgDyadic[] x = CsgDyadic.newArray(4), y = CsgDyadic.newArray(4);
        return planeWorld(aRef,pa,x) && planeWorld(bRef,pb,y) && proportional(x,y,4);
    }

    /// BORROW: `aRef`, `bRef`: valid during the call.
    public static boolean sameQuadrics(double[] aRef, Matrix4x4d pa, double[] bRef, Matrix4x4d pb) {
        CsgDyadic[] qa = CsgDyadic.newArray(10), qb = CsgDyadic.newArray(10),
            x = CsgDyadic.newArray(10), y = CsgDyadic.newArray(10);
        return quadricLocal(aRef,qa) && quadricLocal(bRef,qb) && quadricWorld(qa,pa,x) && quadricWorld(qb,pb,y) && proportional(x,y,10);
    }

    /// BORROW: `qRef`: valid during the call.
    public static boolean sphereQuadric(double radius, Matrix4x4d ps, double[] qRef, Matrix4x4d pq) {
        if (!Double.isFinite(radius) || radius<=0) return false;
        CsgDyadic[] local = CsgDyadic.newArray(10), quadric = CsgDyadic.newArray(10),
            x = CsgDyadic.newArray(10), y = CsgDyadic.newArray(10);
        CsgDyadic r = new CsgDyadic();
        if (!CsgDyadic.fromDouble(1,local[0]) || !CsgDyadic.fromDouble(radius,r)) return false;
        local[2].assign(local[0]); local[1].assign(local[2]);
        if (!CsgDyadic.multiply(r,r,local[9])) return false;
        local[9].negate();
        return quadricLocal(qRef,quadric) && quadricWorld(local,ps,x) && quadricWorld(quadric,pq,y) && proportional(x,y,10);
    }

    public static boolean sameEllipsoids(double ra, Matrix4x4d pa, double rb, Matrix4x4d pb) {
        if (!Double.isFinite(ra) || !Double.isFinite(rb) || ra<=0 || rb<=0) return false;
        for (int i=0;i<3;++i) if (pa.get(i,3)!=pb.get(i,3)) return false;
        CsgDyadic rA = new CsgDyadic(), rB = new CsgDyadic();
        CsgDyadic[][] x = square(3), y = square(3);
        if (!CsgDyadic.fromDouble(ra,rA) || !CsgDyadic.fromDouble(rb,rB)) return false;
        for (int i=0;i<3;++i) for (int j=0;j<3;++j) {
            CsgDyadic a = new CsgDyadic(), b = new CsgDyadic();
            if (!CsgDyadic.fromDouble(pa.get(i,j),a) || !CsgDyadic.fromDouble(pb.get(i,j),b) ||
                !CsgDyadic.multiply(a,rA,x[i][j]) || !CsgDyadic.multiply(b,rB,y[i][j])) return false;
        }
        for (int i=0;i<3;++i) for (int j=i;j<3;++j) {
            CsgDyadic a = new CsgDyadic(), b = new CsgDyadic();
            if (!CsgDyadicTransform.dot(x[i],x[j],3,a) || !CsgDyadicTransform.dot(y[i],y[j],3,b) || !a.equals(b)) return false;
        }
        return true;
    }
}
