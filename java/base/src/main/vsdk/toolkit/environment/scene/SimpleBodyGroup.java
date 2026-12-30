package vsdk.toolkit.environment.scene;
import java.io.Serial;

import java.util.ArrayList;

import vsdk.toolkit.common.Entity;
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayHit;

public class SimpleBodyGroup extends Entity {
    @Serial private static final long serialVersionUID = 20070526L;

    //=======================================================================
    //- Model (1/6): set of bodies ------------------------------------
    /// BORROW: bodies of whoever fills the list, who releases them; they must outlive this group.
    private ArrayList <SimpleBody> bodies;

    //- Model (2/6): body geometric transformations -------------------
    private Vector3Dd position;
    private Vector3Dd scale;
    /// Warning: The translation value in this matrix must be <0, 0, 0>
    private Matrix4x4d rotation;
    /// Warning: The translation value in this matrix must be <0, 0, 0>
    private Matrix4x4d rotationInverse;

    //- Model (3/6): body visual data ---------------------------------

    //- Model (4/6): body physical data -------------------------------

    //- Model (5/6): body structural relationships --------------------

    //- Model (6/6): body semantic data -------------------------------
    /// This string should be used for specific application defined
    /// functionality. Can be null.
    private String name;
    //=======================================================================

    public SimpleBodyGroup()
    {
        bodies = new ArrayList<SimpleBody>();
        rotation = new Matrix4x4d();
        rotationInverse = new Matrix4x4d();
        position = new Vector3Dd(0, 0, 0);
        scale = new Vector3Dd(1, 1, 1);
    }

    public ArrayList <SimpleBody> getBodies()
    {
        return bodies;
    }

    public String getName()
    {
        return name;
    }

    public void setName(String n)
    {
        name = n;
    }

    public Matrix4x4d getRotation()
    {
        return rotation;
    }

    public void setRotation(Matrix4x4d rotation)
    {
        // This is an homogeneous matrix, but it should contain only rotation.
        this.rotation = rotation.withoutTranslation();
    }

    public Matrix4x4d getRotationInverse()
    {
        return rotationInverse;
    }

    public void setRotationInverse(Matrix4x4d value)
    {
        this.rotationInverse = value;
    }

    public Vector3Dd getPosition()
    {
        return position;
    }

    public void setPosition(Vector3Dd p)
    {
        position = p;
    }

    public Vector3Dd getScale()
    {
        return scale;
    }

    public void setScale(Vector3Dd s)
    {
        scale = s;
    }

    public Matrix4x4d getTransformationMatrix()
    {
        Matrix4x4d S = new Matrix4x4d(), T = new Matrix4x4d(), M;
        S = S.scale(scale);
        T = T.translation(position);
        M = T.multiply(rotation.multiply(S));
        return M;
    }

    /**
    Given a Ray in world coordinates, this method calculates its nearest
    intersection with the bodies of the group. Each body is placed inside the
    group by its own transformation, and the group by its position, rotation
    and scale (see `getTransformationMatrix`).
    @param inOutRay
    @return the given ray (with unit direction) with the distance to the
    nearest intersection, or null if it intersects no body or the scale of the
    group is not invertible
    */
    /// OWN (return): new object; the caller holds it.
    public Ray doIntersectionFirstHit(Ray inOutRay)
    {
        int i;

        if ( Math.abs(scale.x()) <= VSDK.EPSILON ||
             Math.abs(scale.y()) <= VSDK.EPSILON ||
             Math.abs(scale.z()) <= VSDK.EPSILON ) {
            return null;
        }

        inOutRay = inOutRay.withT(Double.MAX_VALUE);

        Vector3Dd origin = rotationInverse.multiply(inOutRay.getOrigin().subtract(position));
        Vector3Dd direction = rotationInverse.multiply(inOutRay.getDirection());
        direction = new Vector3Dd(direction.x() / scale.x(),
            direction.y() / scale.y(), direction.z() / scale.z());
        // Length in the group of a unit of distance in the world
        double groupLength = direction.length();
        Ray myRay = new Ray(
            new Vector3Dd(origin.x() / scale.x(), origin.y() / scale.y(),
                origin.z() / scale.z()),
            direction, inOutRay.getT());

        /// OWN: used only in this method, returned to the caller.
        Ray nearestHit = null;

        for ( i = 0; i < bodies.size(); i++ ) {
            RayHit hit = new RayHit();
            if ( bodies.get(i).doIntersectionFirstHit(myRay, hit) && hit.getRay() != null ) {
                double t = hit.getRay().getT() / groupLength;
                if ( t < inOutRay.getT() ) {
                    inOutRay = inOutRay.withT(t);
                    nearestHit = inOutRay;
                }
            }
        }
        return nearestHit;
    }

    /**
    @return minimum and maximum coordinates of the bodies of the group, in the
    coordinates of the group (without the transformation of the group itself).
    Bodies without geometry are skipped. For a group without geometry the
    minimums are greater than the maximums
    */
    /// OWN (return): new array of 6 values; the caller holds it.
    public double[] getMinMax()
    {
        //-----------------------------------------------------------------
        int i;
        /// BORROW: element of `bodies`; valid in this method.
        SimpleBody biRef;
        Matrix4x4d T = new Matrix4x4d(), R, S = new Matrix4x4d(), M;
        Vector3Dd p2;
        ArrayList<Vector3Dd> points = new ArrayList<Vector3Dd>();
        /// OWN: used only in this method; released at its end.
        double[] minmaxSub;

        for ( i = 0; i < bodies.size(); i++ ) {
            biRef = bodies.get(i);
            if ( biRef.getGeometry() == null ) {
                continue;
            }
            minmaxSub = biRef.getGeometry().getMinMax();
            if ( biRef.supportsDecomposedPlacement() ) {
                R = biRef.getRotation();
                T = T.translation(biRef.getPosition());
                S = S.scale(biRef.getScale());
                M = T.multiply(R).multiply(S);
            }
            else {
                M = biRef.getTransformationMatrix();
            }

            p2 = M.multiply(new Vector3Dd(minmaxSub[0], minmaxSub[1], minmaxSub[2]));
            points.add(p2);

            p2 = M.multiply(new Vector3Dd(minmaxSub[3], minmaxSub[1], minmaxSub[2]));
            points.add(p2);

            p2 = M.multiply(new Vector3Dd(minmaxSub[0], minmaxSub[4], minmaxSub[2]));
            points.add(p2);

            p2 = M.multiply(new Vector3Dd(minmaxSub[3], minmaxSub[4], minmaxSub[2]));
            points.add(p2);

            p2 = M.multiply(new Vector3Dd(minmaxSub[0], minmaxSub[1], minmaxSub[5]));
            points.add(p2);

            p2 = M.multiply(new Vector3Dd(minmaxSub[3], minmaxSub[1], minmaxSub[5]));
            points.add(p2);

            p2 = M.multiply(new Vector3Dd(minmaxSub[0], minmaxSub[4], minmaxSub[5]));
            points.add(p2);

            p2 = M.multiply(new Vector3Dd(minmaxSub[3], minmaxSub[4], minmaxSub[5]));
            points.add(p2);
        }

        //-----------------------------------------------------------------
        /// OWN: returned to the caller.
        double[] MinMax = new double[6];
        double minX = Double.MAX_VALUE, minY = Double.MAX_VALUE,
            minZ = Double.MAX_VALUE;
        double maxX = -Double.MAX_VALUE, maxY = -Double.MAX_VALUE,
            maxZ = -Double.MAX_VALUE;

        for ( i = 0; i < points.size(); i++ ) {
            Vector3Dd p = points.get(i);
            if ( p.x() < minX ) minX = p.x();
            if ( p.y() < minY ) minY = p.y();
            if ( p.z() < minZ ) minZ = p.z();
            if ( p.x() > maxX ) maxX = p.x();
            if ( p.y() > maxY ) maxY = p.y();
            if ( p.z() > maxZ ) maxZ = p.z();
        }
        MinMax[0] = minX;
        MinMax[1] = minY;
        MinMax[2] = minZ;
        MinMax[3] = maxX;
        MinMax[4] = maxY;
        MinMax[5] = maxZ;

        return MinMax;
    }
}
