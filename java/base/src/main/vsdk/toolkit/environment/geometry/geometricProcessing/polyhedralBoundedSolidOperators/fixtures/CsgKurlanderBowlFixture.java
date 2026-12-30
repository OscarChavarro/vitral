package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;

import vsdk.toolkit.environment.geometry.volume.Cone;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidEulerConstructions;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidEulerOperators;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.volume.Sphere;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidValidationEngine;

public class CsgKurlanderBowlFixture
{
    private static final int CYLINDER_SIDES = 30;
    private static final int MOTIF_RING_COUNT = 4;
    private static final int MOTIFS_PER_TYPE_RING = 5;
    private static final int STAR_COUNT =
        MOTIF_RING_COUNT * MOTIFS_PER_TYPE_RING;
    private static final int MOON_COUNT =
        MOTIF_RING_COUNT * MOTIFS_PER_TYPE_RING;
    private static final double[] STAR_Z_VALUES = {
        9.0, 6.5, 14.0, 4.0, 11.5
    };
    private static final double[] STAR_AZIMUTH_OFFSETS = {
        0.0, -22.5, -45.0, -45.0, -67.5
    };
    private static final double[] MOON_Z_VALUES = {
        4.0, 14.0, 11.5, 9.0, 6.5
    };
    private static final double[] MOON_AZIMUTH_OFFSETS = {
        0.0, 0.0, -22.5, -45.0, -67.5
    };
    private static final double OBJECT_SCALE = 0.1;
    private static final double MOTIF_RADIAL_DISTANCE = 6.0;
    private static final double STAR_AXIS_ROLL_DEGREES = -90.0;
    private static final double MOON_AXIS_ROLL_DEGREES = 90.0;
    private static final double MOON_BOWL_INSET_FRACTION = 0.10;
    private static final double MOON_CYLINDER_HEIGHT = 5.5;
    private static final double MOON_AXIS_PROXIMITY_FRACTION = 0.1;
    private static final double MOON_AXIS_PROXIMITY_REFERENCE_HEIGHT = 5.0;
    private static final double MOON_AXIS_PROXIMITY_SHIFT =
        MOON_AXIS_PROXIMITY_FRACTION
            * scale(MOON_AXIS_PROXIMITY_REFERENCE_HEIGHT);

    private CsgKurlanderBowlFixture()
    {
    }

    private static double scale(double value)
    {
        return value * OBJECT_SCALE;
    }

    /// OWN: `a`, `b`: released by the callee.
    /// OWN (return): new solid; the caller holds it.
    private static PolyhedralBoundedSolid booleanOp(
        PolyhedralBoundedSolid a, PolyhedralBoundedSolid b, int op)
    {
        return PolyhedralBoundedSolidModeler.setOp(a, b, op, false);
    }

    /// OWN: `a`, `b`: released by the callee.
    /// OWN (return): new solid; the caller holds it.
    private static PolyhedralBoundedSolid booleanOpWithoutFaceMaximization(
        PolyhedralBoundedSolid a, PolyhedralBoundedSolid b, int op)
    {
        return PolyhedralBoundedSolidModeler.setOp(a, b, op, false, false);
    }

    /// OWN (return): new solid; the caller holds it.
    private static PolyhedralBoundedSolid createSphere(double radius,
                                                       Vector3Dd center)
    {
        /// OWN: new solid; returned to the caller.
        PolyhedralBoundedSolid solid = new Sphere(radius)
            .exportToPolyhedralBoundedSolid();
        Matrix4x4d t = new Matrix4x4d();
        t = t.translation(center);
        PolyhedralBoundedSolidModeler.applyTransformation(solid, t);
        return solid;
    }

    /// OWN (return): new object; the caller holds it.
    private static PolyhedralBoundedSolid createCylinder(double radius,
                                                         double height,
                                                         Vector3Dd translation)
    {
        Cone cylinder = new Cone(radius, radius, height);
        /// OWN: returned to the caller.
        PolyhedralBoundedSolid solid =
            cylinder.exportToPolyhedralBoundedSolid(CYLINDER_SIDES, 1);

        Matrix4x4d move = new Matrix4x4d();
        move = move.translation(translation);
        PolyhedralBoundedSolidModeler.applyTransformation(solid, move);
        PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid, false);
        return solid;
    }

    /// OWN (return): new solid; the caller holds it.
    private static PolyhedralBoundedSolid createExtrudedPolygon(
        Vector3Dd[] points, double thickness)
    {
        int i;
        /// OWN: handed to `parentSolidRef`, returned to the caller.
        PolyhedralBoundedSolid solid = new PolyhedralBoundedSolid();
        PolyhedralBoundedSolidEulerOperators.mvfs(solid, points[0], 1, 1);

        for ( i = 1; i < points.length; i++ ) {
            PolyhedralBoundedSolidEulerOperators.smev(solid, 1, i, i + 1, points[i]);
        }
        PolyhedralBoundedSolidEulerOperators.smef(solid, 1, points.length, 1, 2);

        Matrix4x4d t = new Matrix4x4d();
        t = t.translation(0.0, 0.0, thickness);
        PolyhedralBoundedSolidEulerConstructions.translationalSweepExtrudeFacePlanar(
            solid, solid.findFace(1), t);
        return solid;
    }

    /// OWN (return): new object; the caller holds it.
    private static PolyhedralBoundedSolid createStar()
    {
        int i;
        int n = 10;
        double outerR = scale(2.0);
        double innerR = scale(0.77);
        double start = Math.toRadians(-90.0);
        Vector3Dd[] points = new Vector3Dd[n];

        for ( i = 0; i < n; i++ ) {
            double a = start + i * Math.PI / 5.0;
            double r = (i % 2 == 0) ? outerR : innerR;
            points[i] = new Vector3Dd(r * Math.cos(a), r * Math.sin(a), 0.0);
        }

        return createExtrudedPolygon(points, scale(5.5));
    }

    /// OWN (return): new solid; the caller holds it.
    private static PolyhedralBoundedSolid createMoon()
    {
        /// OWN: used only in this method; released at its end.
        PolyhedralBoundedSolid a = createCylinder(
            scale(1.5), scale(MOON_CYLINDER_HEIGHT), new Vector3Dd(0, 0, 0));
        /// OWN: used only in this method; released at its end.
        PolyhedralBoundedSolid b = createCylinder(
            scale(1.5), scale(MOON_CYLINDER_HEIGHT),
            new Vector3Dd(scale(1.1), 0, scale(0.6)));
        return booleanOp(a, b, PolyhedralBoundedSolidModeler.SUBTRACT);
    }

    /// OWN: `star`: moved in place and returned; the caller of this method holds it.
    /// OWN (return): the solid received, now placed; the caller holds it.
    private static PolyhedralBoundedSolid placeStar(
        PolyhedralBoundedSolid star, double z, double azimuthDeg)
    {
        return placeMotif(star, z, azimuthDeg, 1.0, 0.0,
            STAR_AXIS_ROLL_DEGREES);
    }

    static Matrix4x4d createStarPlacementTransformation(
        double z, double azimuthDeg)
    {
        return createMotifPlacementTransformation(z, azimuthDeg, 1.0, 0.0,
            STAR_AXIS_ROLL_DEGREES);
    }

    /// OWN: `moon`: moved in place and returned; the caller of this method holds it.
    /// OWN (return): the solid received, now placed; the caller holds it.
    private static PolyhedralBoundedSolid placeMoon(
        PolyhedralBoundedSolid moon, double z, double azimuthDeg)
    {
        return placeMotif(moon, z, azimuthDeg,
            1.0 - MOON_BOWL_INSET_FRACTION, -MOON_AXIS_PROXIMITY_SHIFT,
            MOON_AXIS_ROLL_DEGREES);
    }

    static Matrix4x4d createMoonPlacementTransformation(
        double z, double azimuthDeg)
    {
        return createMotifPlacementTransformation(z, azimuthDeg,
            1.0 - MOON_BOWL_INSET_FRACTION, -MOON_AXIS_PROXIMITY_SHIFT,
            MOON_AXIS_ROLL_DEGREES);
    }

    /// OWN: `motif`: moved in place and returned; the caller of this method holds it.
    /// OWN (return): the solid received, now placed; the caller holds it.
    private static PolyhedralBoundedSolid placeMotif(
        PolyhedralBoundedSolid motif, double z, double azimuthDeg,
        double radialDistanceFactor, double radialOffset, double axisRollDeg)
    {
        Matrix4x4d m = createMotifPlacementTransformation(
            z, azimuthDeg, radialDistanceFactor, radialOffset, axisRollDeg);

        PolyhedralBoundedSolidModeler.applyTransformation(motif, m);
        return motif;
    }

    /**
    Builds the rigid transformation that places a motif on the bowl's
    inner surface.

    @param z motif height along the bowl axis, in unscaled model units.
    @param azimuthDeg motif azimuth angle around the bowl axis, in degrees.
    @param radialDistanceFactor fraction of {@link #MOTIF_RADIAL_DISTANCE}
        used as the motif's nominal radial distance from the bowl axis.
    @param radialOffset additional radial displacement, in scaled world
        units, applied along the same azimuth direction; negative values
        move the motif closer to the bowl axis. Used to nudge moon motifs
        toward the axis by {@link #MOON_AXIS_PROXIMITY_SHIFT}.
    @param axisRollDeg roll angle, in degrees, applied to the motif around
        its own placement axis.
    @return the combined translation/rotation matrix for the motif.
    */
    private static Matrix4x4d createMotifPlacementTransformation(
        double z, double azimuthDeg, double radialDistanceFactor,
        double radialOffset, double axisRollDeg)
    {
        Matrix4x4d ry = new Matrix4x4d();
        Matrix4x4d rz = new Matrix4x4d();
        Matrix4x4d roll = new Matrix4x4d();
        Matrix4x4d t = new Matrix4x4d();
        Matrix4x4d m;
        double azimuthRad = Math.toRadians(azimuthDeg);
        double radialDistance = MOTIF_RADIAL_DISTANCE * radialDistanceFactor;
        double x = scale(radialDistance * Math.cos(azimuthRad))
            + radialOffset * Math.cos(azimuthRad);
        double y = scale(radialDistance * Math.sin(azimuthRad))
            + radialOffset * Math.sin(azimuthRad);

        ry = ry.axisRotation(Math.toRadians(90.0), 0, 1, 0);
        rz = rz.axisRotation(Math.toRadians(azimuthDeg), 0, 0, 1);
        roll = roll.axisRotation(Math.toRadians(axisRollDeg), 0, 0, 1);
        t = t.translation(x, y, scale(z));
        m = t.multiply(rz.multiply(ry.multiply(roll)));
        return m;
    }

    public static int getSingleMotifStarCount()
    {
        return STAR_COUNT;
    }

    public static int getSingleMotifMoonCount()
    {
        return MOON_COUNT;
    }

    public static int getSingleMotifCount()
    {
        return STAR_COUNT + MOON_COUNT;
    }

    public static int normalizeSingleMotifIndex(int motifIndex)
    {
        return Math.floorMod(motifIndex, getSingleMotifCount());
    }

    public static String describeSingleMotif(int motifIndex)
    {
        int normalizedIndex = normalizeSingleMotifIndex(motifIndex);
        int lastIndex = getSingleMotifCount() - 1;
        int typeIndex;

        if ( normalizedIndex < STAR_COUNT ) {
            typeIndex = normalizedIndex + 1;
            return "STAR " + typeIndex + "/" + STAR_COUNT +
                " index " + normalizedIndex + "/" + lastIndex;
        }

        typeIndex = normalizedIndex - STAR_COUNT + 1;
        return "MOON " + typeIndex + "/" + MOON_COUNT +
            " index " + normalizedIndex + "/" + lastIndex;
    }

    /**
    Returns the bowl base: outer sphere minus inner sphere, clipped by the
    guide cylinder.  This is operand A for all boolean subtraction tests.
    */
    /// OWN (return): new solid; the caller holds it.
    public static PolyhedralBoundedSolid createBowl()
    {
        /// OWN: new solid; passes to `booleanOp`, which holds it.
        PolyhedralBoundedSolid outer = createSphere(
            scale(10.0), new Vector3Dd(0, 0, scale(10.0)));
        /// OWN: new solid; passes to `booleanOp`, which holds it.
        PolyhedralBoundedSolid inner = createSphere(
            scale(9.5), new Vector3Dd(0, 0, scale(10.0)));
        /// OWN: new solid; passes to `booleanOp`, which holds it.
        PolyhedralBoundedSolid shell = booleanOp(
            outer, inner, PolyhedralBoundedSolidModeler.SUBTRACT);
        return booleanOp(
            shell,
            createCylinder(scale(10.5), scale(16.5), new Vector3Dd(0, 0, 0)),
            PolyhedralBoundedSolidModeler.INTERSECTION);
    }

    /**
    Returns the union of all 40 motifs (20 moons + 20 stars) as a single
    multi-shell solid.  The motifs are spatially disjoint so the union
    produces one shell per motif.
    */
    /// OWN (return): new solid; the caller holds it.
    public static PolyhedralBoundedSolid createAllMotifsUnion()
    {
        int i;
        int moonCount = getSingleMotifMoonCount();
        int starCount = getSingleMotifStarCount();
        int motifCount = moonCount + starCount;

        printProgressMessage(
            "createAllMotifsUnion: building " + motifCount + " motifs");

        /// OWN: new solid; returned to the caller.
        PolyhedralBoundedSolid result =
            placeMoon(createMoon(), getMoonZ(0), getMoonAzimuthDeg(0));
        printMotifProgress("moon", 1, moonCount, 1, motifCount);

        for ( i = 1; i < moonCount; i++ ) {
            printMotifProgress("moon", i + 1, moonCount, i + 1, motifCount);
            result = booleanOpWithoutFaceMaximization(result,
                placeMoon(createMoon(), getMoonZ(i), getMoonAzimuthDeg(i)),
                PolyhedralBoundedSolidModeler.UNION);
        }

        for ( i = 0; i < starCount; i++ ) {
            printMotifProgress("star", i + 1, starCount,
                moonCount + i + 1, motifCount);
            result = booleanOpWithoutFaceMaximization(result,
                placeStar(createStar(), getStarZ(i), getStarAzimuthDeg(i)),
                PolyhedralBoundedSolidModeler.UNION);
        }

        PolyhedralBoundedSolidValidationEngine.validateIntermediate(result, false);
        printProgressMessage("createAllMotifsUnion: finished");
        return result;
    }

    public static PolyhedralBoundedSolid[] createBowlAndFirstStarOperands()
    {
        return createBowlAndFirstStarOperands(0);
    }

    public static PolyhedralBoundedSolid[] createBowlAndFirstStarOperands(
        int motifIndex)
    {
        PolyhedralBoundedSolid[] operands =
            new PolyhedralBoundedSolid[2];
        /// OWN: new solid; passes to `booleanOp`, which holds it.
        PolyhedralBoundedSolid outer = createSphere(
            scale(10.0), new Vector3Dd(0, 0, scale(10.0)));
        /// OWN: new solid; passes to `booleanOp`, which holds it.
        PolyhedralBoundedSolid inner = createSphere(
            scale(9.5), new Vector3Dd(0, 0, scale(10.0)));
        /// OWN: new solid; passes to `booleanOp`, which holds it.
        PolyhedralBoundedSolid shell = booleanOp(
            outer, inner, PolyhedralBoundedSolidModeler.SUBTRACT);
        /// OWN: new solid; passes to the list of operands, whose caller releases it.
        PolyhedralBoundedSolid bowl = booleanOp(
            shell,
            createCylinder(scale(10.5), scale(16.5), new Vector3Dd(0, 0, 0)),
            PolyhedralBoundedSolidModeler.INTERSECTION);

        operands[0] = bowl;
        operands[1] = createSingleMotif(motifIndex);
        return operands;
    }

    /// OWN (return): new solid; the caller holds it.
    public static PolyhedralBoundedSolid createSingleMotif(int motifIndex)
    {
        int normalizedIndex = normalizeSingleMotifIndex(motifIndex);
        int motifTypeIndex;

        if ( normalizedIndex < STAR_COUNT ) {
            motifTypeIndex = normalizedIndex;
            return placeStar(createStar(),
                getStarZ(motifTypeIndex),
                getStarAzimuthDeg(motifTypeIndex));
        }

        motifTypeIndex = normalizedIndex - STAR_COUNT;
        return placeMoon(createMoon(),
            getMoonZ(motifTypeIndex),
            getMoonAzimuthDeg(motifTypeIndex));
    }

    private static double getStarZ(int motifTypeIndex)
    {
        return getMotifValue(motifTypeIndex, STAR_Z_VALUES);
    }

    private static double getMoonZ(int motifTypeIndex)
    {
        return getMotifValue(motifTypeIndex, MOON_Z_VALUES);
    }

    private static double getStarAzimuthDeg(int motifTypeIndex)
    {
        return getMotifAzimuthDeg(motifTypeIndex, STAR_AZIMUTH_OFFSETS);
    }

    private static double getMoonAzimuthDeg(int motifTypeIndex)
    {
        return getMotifAzimuthDeg(motifTypeIndex, MOON_AZIMUTH_OFFSETS);
    }

    /// BORROW: `valuesRef`: valid during the call.
    private static double getMotifValue(int motifTypeIndex, double[] valuesRef)
    {
        int positionIndex = motifTypeIndex % MOTIFS_PER_TYPE_RING;
        return valuesRef[positionIndex];
    }

    /// BORROW: `offsetsRef`: valid during the call.
    private static double getMotifAzimuthDeg(
        int motifTypeIndex, double[] offsetsRef)
    {
        int positionIndex = motifTypeIndex % MOTIFS_PER_TYPE_RING;
        int ringIndex = motifTypeIndex / MOTIFS_PER_TYPE_RING + 1;
        double base = -90.0 * ringIndex;

        return base + offsetsRef[positionIndex];
    }

    public static PolyhedralBoundedSolid[] createShellAndFirstMoonOperands()
    {
        PolyhedralBoundedSolid[] operands =
            new PolyhedralBoundedSolid[2];
        /// OWN: new solid; passes to `booleanOp`, which holds it.
        PolyhedralBoundedSolid outer = createSphere(
            scale(10.0), new Vector3Dd(0, 0, scale(10.0)));
        /// OWN: new solid; passes to `booleanOp`, which holds it.
        PolyhedralBoundedSolid inner = createSphere(
            scale(9.5), new Vector3Dd(0, 0, scale(10.0)));

        operands[0] = booleanOp(
            outer, inner, PolyhedralBoundedSolidModeler.SUBTRACT);
        operands[1] = placeMoon(createMoon(), 4.0, -90.0);
        return operands;
    }

    /// OWN (return): new solid; the caller holds it.
    public static PolyhedralBoundedSolid create()
    {
        int i;
        int moonIndex = 0;
        int starIndex = 0;
        int motifIndex = 0;
        int moonCount = getSingleMotifMoonCount();
        int starCount = getSingleMotifStarCount();
        int motifCount = moonCount + starCount;
        printProgressMessage(
            "Processing Kurlander bowl all motifs: starting base shell");
        /// OWN: new solid; passes to `booleanOp`, which holds it.
        PolyhedralBoundedSolid outer = createSphere(
            scale(10.0), new Vector3Dd(0, 0, scale(10.0)));
        /// OWN: new solid; passes to `booleanOp`, which holds it.
        PolyhedralBoundedSolid inner = createSphere(
            scale(9.5), new Vector3Dd(0, 0, scale(10.0)));
        /// OWN: new solid; passes to `booleanOpWithoutFaceMaximization` or `booleanOp`, which holds
        /// it.
        PolyhedralBoundedSolid shell = booleanOp(
            outer, inner, PolyhedralBoundedSolidModeler.SUBTRACT);
        printProgressMessage(
            "Processing Kurlander bowl all motifs: base shell ready");

        for ( i = 0; i < moonCount; i++ ) {
            moonIndex++;
            motifIndex++;
            printMotifProgress("moon", moonIndex, moonCount,
                motifIndex, motifCount);
            shell = booleanOpWithoutFaceMaximization(shell,
                placeMoon(createMoon(), getMoonZ(i), getMoonAzimuthDeg(i)),
                PolyhedralBoundedSolidModeler.SUBTRACT);
        }

        for ( i = 0; i < starCount; i++ ) {
            starIndex++;
            motifIndex++;
            printMotifProgress("star", starIndex, starCount,
                motifIndex, motifCount);
            shell = booleanOpWithoutFaceMaximization(shell,
                placeStar(createStar(), getStarZ(i), getStarAzimuthDeg(i)),
                PolyhedralBoundedSolidModeler.SUBTRACT);
        }

        /// OWN: used only in this method; released at its end.
        PolyhedralBoundedSolid guide = createCylinder(
            scale(10.5), scale(16.5), new Vector3Dd(0, 0, 0));
        printProgressMessage(
            "Processing Kurlander bowl all motifs: clipping final bowl");
        /// OWN: new solid; returned to the caller.
        PolyhedralBoundedSolid result = booleanOpWithoutFaceMaximization(
            shell, guide, PolyhedralBoundedSolidModeler.INTERSECTION);

        PolyhedralBoundedSolidValidationEngine.validateIntermediate(result, false);
        printProgressMessage(
            "Processing Kurlander bowl all motifs: finished");
        return result;
    }

    private static void printMotifProgress(String motifType,
                                           int typeIndex,
                                           int typeCount,
                                           int motifIndex,
                                           int motifCount)
    {
        printProgressMessage("Processing " + motifType + " " + typeIndex +
            "/" + typeCount + ", motif " + motifIndex + "/" + motifCount);
    }

    private static void printProgressMessage(String message)
    {
        System.out.println(message);
        System.out.flush();
        System.err.println(message);
        System.err.flush();
    }
}
