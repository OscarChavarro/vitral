//= References:                                                             =
//= [PERL1989] Perlin, Ken and Hoffert, Eric M. "Hypertexture", Computer    =
//=     Graphics 23(3), SIGGRAPH '89 Proceedings, 1989.                     =
//=     PDF: doc/references/[PERL1989]_*.pdf                                =
//= [HART1989b] Hart, John C., Sandin, Daniel J. and Kauffman, Louis H.     =
//=     "Ray Tracing Deterministic 3-D Fractals", Computer Graphics 23(3),  =
//=     SIGGRAPH '89 Proceedings, 1989.                                     =
//=     PDF: doc/references/[HART1989b]_*.pdf                               =
//= [KALR1989] Kalra, Devendra and Barr, Alan H. "Guaranteed Ray            =
//=     Intersections with Implicit Surfaces", Computer Graphics 23(3),     =
//=     SIGGRAPH '89 Proceedings, 1989.                                     =
//=     PDF: doc/references/[KALR1989]_*.pdf                                =
//= [MITC1990] Mitchell, Don P. "Robust Ray Intersection with Interval      =
//=     Arithmetic", Proceedings of Graphics Interface '90, 1990.           =
//=     PDF: doc/references/[MITC1990]_*.pdf                                =
//= [HART1996a] Hart, John C. "Sphere Tracing: A Geometric Method for the   =
//=     Antialiased Ray Tracing of Implicit Surfaces", The Visual           =
//=     Computer 12, 1996.                                                  =
//=     PDF: doc/references/[HART1996a]_*.pdf                               =

#ifndef __RAYMARCHING_METHOD__
#define __RAYMARCHING_METHOD__

/**
How a ray advances through the distances of a scene. The methods stay in the
order of their publication, and none replaces the previous ones.
*/
enum class RaymarchingMethod {
    /** Steps of constant size [PERL1989], section 3.1 */
    FIXED_STEP,

    /** Steps of the size of the distance [HART1989b], section 3 */
    UNBOUNDING_SPHERES,

    /** Segments of the ray proved to have one crossing, or none [KALR1989] */
    GUARANTEED_INTERSECTIONS,

    /** The same, proved by evaluating the field with intervals [MITC1990] */
    INTERVAL_ARITHMETIC,

    /** Steps of the size of the distance, or longer to convex solids, up to a precision [HART1996a] */
    SPHERE_TRACING,

    /** Longer steps that are checked afterwards, up to the size of a pixel [KEIN2014] */
    ENHANCED_SPHERE_TRACING,

    /** Steps that are the best ones towards a plane, checked afterwards, up to a precision [BALI2018] */
    PLANAR_SPHERE_TRACING,

    /** Steps by the slope of the field in the next segment of the ray, up to a precision [GALI2020] */
    SEGMENT_TRACING,

    /** The voxels solved in the cells that the ray crosses, and the other solids by segments [HANS2022] */
    ANALYTIC_VOXELS
};

class RaymarchingMethodUtil {
  public:
    static const int COUNT = 9;

    /** @return the name of the method in command lines and protocols */
    /// BORROW (return): string constant; never deleted.
    static const char* name(RaymarchingMethod method)
    {
        switch ( method ) {
          case RaymarchingMethod::FIXED_STEP:
            return "fixed-step";
          case RaymarchingMethod::UNBOUNDING_SPHERES:
            return "unbounding-spheres";
          case RaymarchingMethod::GUARANTEED_INTERSECTIONS:
            return "guaranteed-intersections";
          case RaymarchingMethod::INTERVAL_ARITHMETIC:
            return "interval-arithmetic";
          case RaymarchingMethod::SPHERE_TRACING:
            return "sphere-tracing";
          case RaymarchingMethod::ENHANCED_SPHERE_TRACING:
            return "enhanced-sphere-tracing";
          case RaymarchingMethod::PLANAR_SPHERE_TRACING:
            return "planar-sphere-tracing";
          case RaymarchingMethod::SEGMENT_TRACING:
            return "segment-tracing";
          case RaymarchingMethod::ANALYTIC_VOXELS:
            return "analytic-voxels";
        }
        return "";
    }

    /** @return true if the method searches for the roots of the field, and does not advance by its distance */
    static bool isolatesRoots(RaymarchingMethod method)
    {
        return method == RaymarchingMethod::GUARANTEED_INTERSECTIONS ||
            method == RaymarchingMethod::INTERVAL_ARITHMETIC;
    }

    /** @return true if a hit is a position as near to the surface as a part of a pixel */
    static bool stopsAtPixelSize(RaymarchingMethod method)
    {
        return method == RaymarchingMethod::UNBOUNDING_SPHERES ||
            method == RaymarchingMethod::ENHANCED_SPHERE_TRACING;
    }

    /**
    @return true if the steps may be longer than the distance, and are checked at the next position; in
    `SEGMENT_TRACING` and `ANALYTIC_VOXELS`, only those of the solids whose slope is not known
    */
    static bool checksSteps(RaymarchingMethod method)
    {
        return method == RaymarchingMethod::ENHANCED_SPHERE_TRACING ||
            method == RaymarchingMethod::PLANAR_SPHERE_TRACING || usesSegments(method);
    }

    /** @return true if the solids with a field, and CSG, advance as in `SEGMENT_TRACING` */
    static bool usesSegments(RaymarchingMethod method)
    {
        return method == RaymarchingMethod::SEGMENT_TRACING || method == RaymarchingMethod::ANALYTIC_VOXELS;
    }

  private:
    RaymarchingMethodUtil() {}
};

#endif
