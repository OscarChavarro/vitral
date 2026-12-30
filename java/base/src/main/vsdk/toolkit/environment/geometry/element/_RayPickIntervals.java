package vsdk.toolkit.environment.geometry.element;

import java.util.ArrayList;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
Where the line of a ray is inside a union of convex pick volumes (the
spheres around points, the capsules around segments) that give curves and
points a thickness for ray queries. Each volume meets the line in one
interval of its parameter; the boundaries of their union are the points
where the line enters or leaves the union, each one owned by the volume
whose interval ends there.

Package-internal helper of the curve and point geometries.
*/
public class _RayPickIntervals {
    private ArrayList<Double> starts;

    private ArrayList<Double> ends;

    private ArrayList<Integer> owners;

    private ArrayList<Double> boundaries;

    private ArrayList<Integer> boundaryOwners;

    public _RayPickIntervals()
    {
        owners = new ArrayList<Integer>();
        starts = new ArrayList<Double>();
        ends = new ArrayList<Double>();
        boundaries = new ArrayList<Double>();
        boundaryOwners = new ArrayList<Integer>();
    }

    /**
    Interval of the line of the ray inside the sphere.
    @return false when the line misses it
    */
    /// BORROW: `startRef`, `endRef`: valid during the call.
    public static boolean sphere(Ray ray, Vector3Dd center, double radius, double[] startRef, double[] endRef)
    {
        Vector3Dd d = ray.getDirection();
        Vector3Dd w = ray.getOrigin().subtract(center);
        double a = d.dotProduct(d);
        double b = d.dotProduct(w);
        double c = w.dotProduct(w) - radius * radius;
        double discriminant = b * b - a * c;
        if ( !(discriminant >= 0) || !(a > 0) ) {
            return false;
        }
        double root = Math.sqrt(discriminant);
        // No cancellation in either root
        double q = b > 0 ? -b - root : root - b;
        double t0 = q / a;
        double t1 = q != 0 ? c / q : t0;
        startRef[0] = t0 < t1 ? t0 : t1;
        endRef[0] = t0 < t1 ? t1 : t0;
        return true;
    }

    /**
    Interval of the line of the ray inside the capsule of the given radius
    around segment a-b (a cylinder and two half spheres; a sphere when the
    segment has no length).
    @return false when the line misses it
    */
    /// BORROW: `startRef`, `endRef`: valid during the call.
    public static boolean capsule(Ray ray, Vector3Dd a, Vector3Dd b, double radius, double[] startRef, double[] endRef)
    {
        double infinity = Double.POSITIVE_INFINITY;
        boolean found = false;
        double[] s = {0};
        double[] e = {0};
        // The capsule is convex: its interval is the hull of the intervals of
        // its two spheres and its cylinder, which overlap
        for ( int k = 0; k < 2; k++ ) {
            if ( sphere(ray, k == 0 ? a : b, radius, s, e) ) {
                startRef[0] = found && startRef[0] < s[0] ? startRef[0] : s[0];
                endRef[0] = found && endRef[0] > e[0] ? endRef[0] : e[0];
                found = true;
            }
        }
        Vector3Dd axis = b.subtract(a);
        double length = axis.length();
        if ( !(length > 0) ) {
            return found;
        }
        Vector3Dd u = axis.multiply(1.0 / length);
        Vector3Dd d = ray.getDirection();
        Vector3Dd w = ray.getOrigin().subtract(a);
        double du = d.dotProduct(u);
        double wu = w.dotProduct(u);

        // Slab 0 <= (P - a) . u <= length
        double low = -infinity;
        double high = infinity;
        if ( du == 0 ) {
            if ( wu < 0 || wu > length ) {
                return found;
            }
        } else {
            double t0 = -wu / du;
            double t1 = (length - wu) / du;
            low = t0 < t1 ? t0 : t1;
            high = t0 < t1 ? t1 : t0;
        }

        // Infinite cylinder: the parts of d and w across the axis
        Vector3Dd dp = d.subtract(u.multiply(du));
        Vector3Dd wp = w.subtract(u.multiply(wu));
        double qa = dp.dotProduct(dp);
        double qb = dp.dotProduct(wp);
        double qc = wp.dotProduct(wp) - radius * radius;
        if ( qa == 0 ) {
            if ( qc > 0 ) {
                return found;
            }
        } else {
            double discriminant = qb * qb - qa * qc;
            if ( !(discriminant >= 0) ) {
                return found;
            }
            double root = Math.sqrt(discriminant);
            double q = qb > 0 ? -qb - root : root - qb;
            double t0 = q / qa;
            double t1 = q != 0 ? qc / q : t0;
            low = Math.max(low, t0 < t1 ? t0 : t1);
            high = Math.min(high, t0 < t1 ? t1 : t0);
        }
        if ( low <= high ) {
            startRef[0] = found && startRef[0] < low ? startRef[0] : low;
            endRef[0] = found && endRef[0] > high ? endRef[0] : high;
            found = true;
        }
        return found;
    }

    /**
    @return `Hit` when the query can be answered, else why not
    */
    public static RayFirstHitStatus validate(Ray ray, RayCrossingQuery query)
    {
        Vector3Dd p = ray.getOrigin();
        Vector3Dd d = ray.getDirection();
        if ( Double.isNaN(query.getMinT()) || Double.isNaN(query.getMaxT()) ||
             query.getMinT() > query.getMaxT() ||
             !Double.isFinite(query.getMinimumChordSquared()) ||
             query.getMinimumChordSquared() < 0 ||
             Double.isNaN(query.getMinimumExteriorApproach()) ||
             !Double.isFinite(p.x()) || !Double.isFinite(p.y()) ||
             !Double.isFinite(p.z()) || !Double.isFinite(d.x()) ||
             !Double.isFinite(d.y()) || !Double.isFinite(d.z()) ||
             (d.x() == 0 && d.y() == 0 && d.z() == 0) ) {
            return RayFirstHitStatus.InvalidInput;
        }
        if ( query.getMinimumChordSquared() != 0 ||
             query.getMinimumExteriorApproach() != Double.NEGATIVE_INFINITY ) {
            return RayFirstHitStatus.Unsupported;
        }
        return RayFirstHitStatus.Hit;
    }

    /** Adds the interval of volume `owner`. */
    public void add(int owner, double start, double end)
    {
        // Sorted by start
        int at = starts.size();
        while ( at > 0 && starts.get(at - 1) > start ) {
            at--;
        }
        starts.add(at, start);
        ends.add(at, end);
        owners.add(at, owner);
    }

    /** Computes the boundaries of the union of the intervals added. */
    public void merge()
    {
        boundaries.clear();
        boundaryOwners.clear();
        int i = 0;
        while ( i < starts.size() ) {
            double end = ends.get(i);
            int endOwner = owners.get(i);
            boundaries.add(starts.get(i));
            boundaryOwners.add(owners.get(i));
            int j = i + 1;
            while ( j < starts.size() && starts.get(j) <= end ) {
                if ( ends.get(j) > end ) {
                    end = ends.get(j);
                    endOwner = owners.get(j);
                }
                j++;
            }
            boundaries.add(end);
            boundaryOwners.add(endOwner);
            i = j;
        }
    }

    public int getBoundaryCount()
    {
        return (int)boundaries.size();
    }

    public double getBoundary(int index)
    {
        return boundaries.get(index);
    }

    public int getBoundaryOwner(int index)
    {
        return boundaryOwners.get(index);
    }
}
