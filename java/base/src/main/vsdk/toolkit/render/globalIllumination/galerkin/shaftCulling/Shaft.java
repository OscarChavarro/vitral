package vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling;

import java.util.ArrayList;

import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import vsdk.toolkit.environment.geometry.element.PlanarFace;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinFaceTable;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinGeometryTable;

/**
References:

- [HAIN1991] Haines, E. A. and Wallace, J. R. "Shaft culling for efficient ray-traced radiosity",
  2nd Euro-graphics Workshop on Rendering, Barcelona, Spain, May 1991
*/

/**
The shaft is the region bounded by extent and referenceItem1 and referenceItem2 (if defined)
and on the negative side of the numberOfPlanesInSet.

Note: the name "Shaft" can be misleading. From [HAIN1991] it can be seen that this is more
a kind of convex envelope.

Shaft culling reads the faces of the GalerkinFaceTable and the nodes of the
GalerkinGeometryTable, and writes the occluder candidates that it keeps to a
GalerkinCandidateList: nodes kept whole, and face sets with the faces of the
primitive nodes it opens that lie in the shaft. A Shaft is mutable, owned by
one culling pass.
*/
public class Shaft {
    private static final GalerkinRayExclusions NO_EXCLUSIONS = new GalerkinRayExclusions();

    private static final int MAX_SKIP_ELEMENTS = 2;
    // A face is a triangle or a quadrilateral
    private static final int MAXIMUM_FACE_VERTICES = 4;
    // Maximum 16 numberOfPlanesInSet in plane-set: maximum 8 for a box-to-box shaft (see figure [HAIN1991].2),
    // maximum 2 times the total number of vertices for a patch-to-patch shaft
    private static final int SHAFT_MAX_PLANES = 16;
    private static final int NUMBER_OF_AXES = 3;
    private static final int MIN_MAX_DIMENSIONS = 2 * NUMBER_OF_AXES; // Bounds of a box: minimum then maximum corner
    private static final int NONE = -1;

    /// BORROW: table of the state; must outlive this shaft.
    private final GalerkinFaceTable facesRef; // Not owned; geometry and bounds of the culled faces
    /// BORROW: table of the state; must outlive this shaft.
    private final GalerkinGeometryTable geometriesRef; // Not owned; the nodes culled

    /// BORROW: box of the caller of `constructFromBoundingBoxes`; must live during the culling;
    /// null for polygons.
    private AxisAlignedBoundingBox referenceItem1Ref; // Bounding boxes of the reference items
    /// BORROW: box of the caller of `constructFromBoundingBoxes`; must live during the culling;
    /// null for polygons.
    private AxisAlignedBoundingBox referenceItem2Ref;
    private AxisAlignedBoundingBox extentBoundingBox;
    private final ShaftPlane[] planeSet;
    private long numberOfPlanesInSet; // Number of planes in plane-set

    private final int[] facesToOmit; // Faces to be ignored during shaft culling, maximum 2
    private int numberOfFacesToOmit;
    private final int[] nodesToAvoidOpening; // Nodes not to be opened during shaft culling, maximum 2
    private int numberOfNodesToAvoidOpen;

    private Vector3Dd center1; // The line segment from center1 to center2 is guaranteed to lay within the shaft
    private Vector3Dd center2;
    private boolean cut; // Full occlusion flag set when one patch cuts the shaft

    private static void lowerBoundContribution(double own, double other, double epsilon, boolean[] ownFlags, boolean[] otherFlags, int index) {
        if ( own < other ) {
            ownFlags[index] = true;
        } else {
            final double difference = own - other;
            if ( !(difference > -epsilon && difference < epsilon) ) {
                otherFlags[index] = true;
            }
        }
    }

    private static void upperBoundContribution(double own, double other, double epsilon, boolean[] ownFlags, boolean[] otherFlags, int index) {
        if ( own > other ) {
            ownFlags[index] = true;
        } else {
            final double difference = own - other;
            if ( !(difference > -epsilon && difference < epsilon) ) {
                otherFlags[index] = true;
            }
        }
    }

    /**
    Returns one of the six bounds of a box: bounds 0, 1 and 2 are the x, y and z
    components of its minimum corner, bounds 3, 4 and 5 those of its maximum corner
    */
    private static double boundValue(AxisAlignedBoundingBox box, int bound) {
        return bound < NUMBER_OF_AXES ? box.getMin().component(bound) : box.getMax().component(bound - NUMBER_OF_AXES);
    }

    /**
    Evaluates n . c + d for the corner c of the box nearest to the negative side of
    the plane: on each axis, the minimum bound where the normal is positive and the
    maximum bound elsewhere
    */
    private static double nearestCornerValue(ShaftPlane plane, AxisAlignedBoundingBox box) {
        final Vector3Dd min = box.getMin();
        final Vector3Dd max = box.getMax();
        return plane.getNormal()[0] * (plane.getNormal()[0] > 0.0 ? min.x() : max.x()) +
               plane.getNormal()[1] * (plane.getNormal()[1] > 0.0 ? min.y() : max.y()) +
               plane.getNormal()[2] * (plane.getNormal()[2] > 0.0 ? min.z() : max.z()) +
               plane.getConstantCoefficient();
    }

    /**
    Evaluates n . c + d for the corner c of the box farthest from the negative side
    of the plane, the one opposite to the nearest corner
    */
    private static double farthestCornerValue(ShaftPlane plane, AxisAlignedBoundingBox box) {
        final Vector3Dd min = box.getMin();
        final Vector3Dd max = box.getMax();
        return plane.getNormal()[0] * (plane.getNormal()[0] > 0.0 ? max.x() : min.x()) +
               plane.getNormal()[1] * (plane.getNormal()[1] > 0.0 ? max.y() : min.y()) +
               plane.getNormal()[2] * (plane.getNormal()[2] > 0.0 ? max.z() : min.z()) +
               plane.getConstantCoefficient();
    }

    /**
    For each of the six bounds of the boxes (indexed as in boundValue), flags in
    hasMinMax1 when box1 extends further than box2, and in hasMinMax2 when box2
    extends further by more than epsilon. These flags mark the culled edges of the
    extent box [HAIN1991]
    */
    /// BORROW: `hasMinMax1Ref`, `hasMinMax2Ref`: valid during the call.
    private static void computeContributionFlags(
        AxisAlignedBoundingBox box1,
        AxisAlignedBoundingBox box2,
        boolean[] hasMinMax1Ref,
        boolean[] hasMinMax2Ref,
        double epsilon) {
        final Vector3Dd min1 = box1.getMin();
        final Vector3Dd min2 = box2.getMin();
        final Vector3Dd max1 = box1.getMax();
        final Vector3Dd max2 = box2.getMax();
        for ( int axis = 0; axis < NUMBER_OF_AXES; axis++ ) {
            final int upper = axis + NUMBER_OF_AXES;
            lowerBoundContribution(min1.component(axis), min2.component(axis), epsilon, hasMinMax1Ref, hasMinMax2Ref, axis);
            upperBoundContribution(max1.component(axis), max2.component(axis), epsilon, hasMinMax1Ref, hasMinMax2Ref, upper);
        }
    }

    /// BORROW: `inFacesRef`: kept in attribute `facesRef` (see its owner).
    /// BORROW: `inGeometriesRef`: kept in attribute `geometriesRef` (see its owner).
    public Shaft(GalerkinFaceTable inFacesRef, GalerkinGeometryTable inGeometriesRef) {
        facesRef = inFacesRef;
        geometriesRef = inGeometriesRef;
        referenceItem1Ref = null;
        referenceItem2Ref = null;
        extentBoundingBox = AxisAlignedBoundingBox.empty();
        planeSet = new ShaftPlane[SHAFT_MAX_PLANES];
        for (int i = 0; i < planeSet.length; i++) {
            planeSet[i] = new ShaftPlane();
        }
        numberOfPlanesInSet = 0;
        facesToOmit = new int[MAX_SKIP_ELEMENTS];
        nodesToAvoidOpening = new int[MAX_SKIP_ELEMENTS];
        numberOfFacesToOmit = 0;
        numberOfNodesToAvoidOpen = 0;
        center1 = new Vector3Dd();
        center2 = new Vector3Dd();
        cut = false;
    }

    public boolean isCut() {
        return cut;
    }

    /**
    Marks a face as to be omitted during shaft culling (the source or receiver of
    the interaction): cullFace will not add it to the culled faces, even if
    it overlaps or is inside the shaft
    */
    public void setShaftOmit(int face) {
        facesToOmit[numberOfFacesToOmit++] = face;
    }

    /**
    Marks a node (a cluster source or receiver) as one not to be opened during
    shaft culling
    */
    public void setShaftDontOpen(int node) {
        nodesToAvoidOpening[numberOfNodesToAvoidOpen++] = node;
    }

    /**
    Constructs a shaft for two given bounding boxes.
    */
    /// BORROW: `boundingBox1Ref`: kept in attribute `referenceItem1Ref` (see its owner).
    /// BORROW: `boundingBox2Ref`: kept in attribute `referenceItem2Ref` (see its owner).
    public void constructFromBoundingBoxes(AxisAlignedBoundingBox boundingBox1Ref, AxisAlignedBoundingBox boundingBox2Ref, double epsilon) {
        numberOfFacesToOmit = 0;
        numberOfNodesToAvoidOpen = 0;
        cut = false;

        // 1. Obtain the bounding boxes for the reference items [HAIN1991]
        referenceItem1Ref = boundingBox1Ref;
        referenceItem2Ref = boundingBox2Ref;
        // Midpoints of the reference boxes define a line that is guaranteed to lay within the shaft
        center1 = boundingBox1Ref.centroid();
        center2 = boundingBox2Ref.centroid();

        // 2. Compute the extent bounding box containing both reference items [HAIN1991]
        boolean[] hasMinMax1 = new boolean[MIN_MAX_DIMENSIONS]; // Representation of culled edges for extent box
        boolean[] hasMinMax2 = new boolean[MIN_MAX_DIMENSIONS];
        for (int i = 0; i < MIN_MAX_DIMENSIONS; i++) {
            hasMinMax1[i] = false;
            hasMinMax2[i] = false;
        }

        extentBoundingBox = referenceItem1Ref.enclosing(referenceItem2Ref);
        computeContributionFlags(referenceItem1Ref, referenceItem2Ref, hasMinMax1, hasMinMax2, epsilon);

        // 3. Create the plane set between the two reference items' boxes [HAIN1991]
        int localPlaneIndex = 0;
        for (int i = 0; i < MIN_MAX_DIMENSIONS; i++) {
            if (!hasMinMax1[i]) {
                continue;
            }

            for (int j = 0; j < MIN_MAX_DIMENSIONS; j++) {
                // 3.1. Compute plane normal for marked borders
                int a = i % NUMBER_OF_AXES; // Directions
                int b = j % NUMBER_OF_AXES;

                if (!hasMinMax2[j] || a == b) {
                    // Same direction
                    continue;
                }

                double u1 = boundValue(referenceItem1Ref, i);
                double v1 = boundValue(referenceItem1Ref, j);
                double u2 = boundValue(referenceItem2Ref, i);
                double v2 = boundValue(referenceItem2Ref, j);

                double du;
                double dv;

                if ((i < NUMBER_OF_AXES) == (j < NUMBER_OF_AXES)) {
                    // Both bounds on the minimum corner, or both on the maximum one
                    du = v2 - v1;
                    dv = u1 - u2;
                }
                else {
                    // Normal must point outwards shaft
                    du = v1 - v2;
                    dv = u2 - u1;
                }

                // 3.2. Build the newly identified plane
                ShaftPlane localPlane = planeSet[localPlaneIndex];
                localPlane.getNormal()[a] = du;
                localPlane.getNormal()[b] = dv;
                localPlane.getNormal()[3 - a - b] = 0.0;
                localPlane.setConstantCoefficient(-(du * u1 + dv * v1));

                localPlaneIndex++;
            }
        }
        numberOfPlanesInSet = localPlaneIndex;
    }

    /**
    Tests a polygon with respect to the plane defined by the given normal and plane
    constant. Returns INSIDE if the polygon is totally on the negative side of
    the plane, OUTSIDE if the polygon is all on the positive side, OVERLAP
    if the polygon is cut by the plane and COPLANAR if the polygon lies on the
    plane within tolerance distance d*epsilon.
    */
    /// BORROW: `polygonRef`, `normalRef`: valid during the call.
    private static ShaftPlanePosition testPolygonWithRespectToPlane(ShaftPolygon polygonRef, Vector3Dd normalRef, double d, double epsilon) {
        boolean out = false; // out = there are positions on the positive side of the plane
        boolean in = false; // in  = there are positions on the negative side of the plane

        for (int i = 0; i < polygonRef.getNumberOfVertices(); i++) {
            double e = normalRef.dotProduct(polygonRef.getVertex(i)) + d;
            double tolerance = Math.abs(d) * epsilon + (epsilon) * polygonRef.getVertex(i).manhattanLength();
            out |= (e > tolerance);
            in |= (e < -tolerance);
            if (out && in) {
                return ShaftPlanePosition.OVERLAP;
            }
        }

        if (out) {
            return ShaftPlanePosition.OUTSIDE;
        }
        return in ? ShaftPlanePosition.INSIDE : ShaftPlanePosition.COPLANAR;
    }

    /**
    Verifies whether the polygon is on the given side of the plane. Returns true if
    so, and false if not.
    */
    /// BORROW: `polygonRef`, `normalRef`: valid during the call.
    private static boolean verifyPolygonWithRespectToPlane(
        ShaftPolygon polygonRef,
        Vector3Dd normalRef,
        double d,
        ShaftPlanePosition side,
        double epsilon)
    {
        boolean out = false;
        boolean in = false;

        for (int i = 0; i < polygonRef.getNumberOfVertices(); i++) {
            double e = normalRef.dotProduct(polygonRef.getVertex(i)) + d;
            double tolerance = Math.abs(d) * epsilon + (epsilon) * polygonRef.getVertex(i).manhattanLength();
            out |= e > tolerance;
            if (out && side == ShaftPlanePosition.INSIDE) {
                return false;
            }
            in |= e < -tolerance;
            if (in && side == ShaftPlanePosition.OUTSIDE) {
                return false;
            }
        }

        if (in) {
            if (side == ShaftPlanePosition.INSIDE) {
                return true;
            }
        }
        else if (out) {
            if (side == ShaftPlanePosition.OUTSIDE) {
                return true;
            }
        }
        return false;
    }

    /**
    Tests the position of a point with respect to a plane. Returns OUTSIDE if the point is
    on the positive side of the plane, INSIDE if on the negative side, and COPLANAR
    if the point is on the plane within tolerance distance d*epsilon.
    */
    /// BORROW: `pRef`, `normalRef`: valid during the call.
    private static ShaftPlanePosition testPointWithRespectToPlane(Vector3Dd pRef, Vector3Dd normalRef, double d, double epsilon) {
        double tolerance = Math.abs(d * epsilon) + (epsilon) * pRef.manhattanLength();
        double e = normalRef.dotProduct(pRef) + d;
        if (e < -tolerance) {
            return ShaftPlanePosition.INSIDE;
        }
        if (e > +tolerance) {
            return ShaftPlanePosition.OUTSIDE;
        }
        return ShaftPlanePosition.COPLANAR;
    }

    /**
    Compare two shaft planes. Returns 0 if they are the same and -1 or +1
    if not. It is assumed that plane normals are normalized.
    */
    /// BORROW: `plane1Ref`, `plane2Ref`: valid during the call.
    private static int compareShaftPlanes(ShaftPlane plane1Ref, ShaftPlane plane2Ref, double epsilon) {
        // Compare components of plane normal (normalized vector, so components
        // are in the range [-1, 1]).
        if (plane1Ref.getNormal()[0] < plane2Ref.getNormal()[0] - epsilon) {
            return -1;
        }
        else if (plane1Ref.getNormal()[0] > plane2Ref.getNormal()[0] + epsilon) {
            return +1;
        }

        if (plane1Ref.getNormal()[1] < plane2Ref.getNormal()[1] - epsilon) {
            return -1;
        }
        else if (plane1Ref.getNormal()[1] > plane2Ref.getNormal()[1] + epsilon) {
            return +1;
        }

        if (plane1Ref.getNormal()[2] < plane2Ref.getNormal()[2] - epsilon) {
            return -1;
        }
        else if (plane1Ref.getNormal()[2] > plane2Ref.getNormal()[2] + epsilon) {
            return +1;
        }

        // Compare plane constants
        double tolerance = Math.abs(Math.max(plane1Ref.getConstantCoefficient(), plane2Ref.getConstantCoefficient()) * epsilon);
        if (plane1Ref.getConstantCoefficient() < plane2Ref.getConstantCoefficient() - tolerance) {
            return -1;
        }
        else if (plane1Ref.getConstantCoefficient() > plane2Ref.getConstantCoefficient() + tolerance) {
            return +1;
        }
        return 0;
    }

    /**
    Plane is a reference to one of the shaft planes. Returns true if the plane
    differs from all previous defined planes.
    */
    /// BORROW: `parameterPlaneRef`: valid during the call.
    private boolean uniqueShaftPlane(ShaftPlane parameterPlaneRef, double epsilon) {
        for (int i = 0; planeSet[i] != parameterPlaneRef; i++) {
            if (compareShaftPlanes(planeSet[i], parameterPlaneRef, epsilon) == 0) {
                return false;
            }
        }
        return true;
    }

    /**
    Fills in normal and plane constant
    */
    /// BORROW: `planeRef`: valid during the call.
    private static void fillInPlane(ShaftPlane planeRef, double nx, double ny, double nz, double d) {
        planeRef.getNormal()[0] = nx;
        planeRef.getNormal()[1] = ny;
        planeRef.getNormal()[2] = nz;
        planeRef.setConstantCoefficient(d);
    }

    /**
    Construct the planes determining the shaft that use edges of polygon1 and vertices of polygon2.
    */
    /// BORROW: `polygon1Ref`, `polygon2Ref`: valid during the call.
    private void constructPolygonToPolygonPlanes(ShaftPolygon polygon1Ref, ShaftPolygon polygon2Ref, double epsilon) {
        Vector3Dd normal = new Vector3Dd();
        int localPlaneIndex = (int)numberOfPlanesInSet;
        int maxPlanesPerEdge;

        // Test polygon2 wrt plane of polygon1
        normal = polygon1Ref.getNormal(); // Convert to double precision equivalent
        switch (testPolygonWithRespectToPlane(polygon2Ref, normal, polygon1Ref.getPlaneConstant(), epsilon)) {
            case INSIDE:
                // polygon2 is on negative side of plane of polygon1.
                fillInPlane(
                    planeSet[localPlaneIndex],
                    polygon1Ref.getNormal().x(), polygon1Ref.getNormal().y(), polygon1Ref.getNormal().z(), polygon1Ref.getPlaneConstant());
                if (uniqueShaftPlane(planeSet[localPlaneIndex], epsilon)) {
                    localPlaneIndex++;
                }
                maxPlanesPerEdge = 1;
                break;
            case OUTSIDE:
                // polygon2 is on positive side of plane of polygon1; invert normal and constant.
                fillInPlane(
                    planeSet[localPlaneIndex],
                    -polygon1Ref.getNormal().x(), -polygon1Ref.getNormal().y(), -polygon1Ref.getNormal().z(), -polygon1Ref.getPlaneConstant());
                if (uniqueShaftPlane(planeSet[localPlaneIndex], epsilon)) {
                    localPlaneIndex++;
                }
                maxPlanesPerEdge = 1;
                break;
            case OVERLAP:
                // Plane of polygon1 cuts polygon2: up to two shaft planes per edge.
                maxPlanesPerEdge = 2;
                break;
            default:
                // COPLANAR degenerate case
                return;
        }

        for (int i = 0; i < polygon1Ref.getNumberOfVertices(); i++) {
            // For each edge of polygon1
            /// BORROW: result of `ShaftPolygon.getVertex`; valid in this method.
            Vector3Dd currentRef = polygon1Ref.getVertex(i);
            /// BORROW: result of `ShaftPolygon.getVertex`; valid in this method.
            Vector3Dd nextRef = polygon1Ref.getVertex((i + 1) % polygon1Ref.getNumberOfVertices());
            int planesFoundForEdge = 0;

            for (int j = 0; j < polygon2Ref.getNumberOfVertices() && planesFoundForEdge < maxPlanesPerEdge; j++) {
                // For each vertex of polygon2
                /// BORROW: result of `ShaftPolygon.getVertex`; valid in this method.
                Vector3Dd otherRef = polygon2Ref.getVertex(j);

                // Compute normal and plane constant of plane formed by current, next and other
                normal = otherRef.subtract(nextRef).crossProduct(currentRef.subtract(nextRef));
                double localNorm = normal.length();
                if (localNorm < epsilon) {
                    continue;
                }
                // Co-linear vertices, try next vertex on polygon2
                normal = normal.multiplyByInverse(localNorm, epsilon);
                double d = -normal.dotProduct(currentRef);

                // Test position of polygon1 with respect to constructed plane.
                ShaftPlanePosition side =
                    testPointWithRespectToPlane(polygon1Ref.getVertex((i + 2) % polygon1Ref.getNumberOfVertices()), normal, d, epsilon);
                for (int k = (i + 3) % polygon1Ref.getNumberOfVertices(); k != i; k = (k + 1) % polygon1Ref.getNumberOfVertices()) {
                    ShaftPlanePosition nSide = testPointWithRespectToPlane(polygon1Ref.getVertex(k), normal, d, epsilon);
                    if (side == ShaftPlanePosition.COPLANAR) {
                        side = nSide;
                    }
                    else if (nSide != ShaftPlanePosition.COPLANAR && side != nSide) {
                        // side==INSIDE and nSide==OUTSIDE or vice versa
                        side = ShaftPlanePosition.OVERLAP;
                    }
                }
                if (side != ShaftPlanePosition.INSIDE && side != ShaftPlanePosition.OUTSIDE) {
                    continue; // Not a valid candidate shaft plane
                }

                // Verify whether polygon2 is on the same side of constructed plane.
                if (verifyPolygonWithRespectToPlane(polygon2Ref, normal, d, side, epsilon)) {
                    if (side == ShaftPlanePosition.INSIDE) {
                        // polygon1 and polygon2 are on negative side as it should be
                        fillInPlane(planeSet[localPlaneIndex], normal.x(), normal.y(), normal.z(), d);
                    }
                    else {
                        fillInPlane(planeSet[localPlaneIndex], -normal.x(), -normal.y(), -normal.z(), -d);
                    }
                    if (uniqueShaftPlane(planeSet[localPlaneIndex], epsilon)) {
                        localPlaneIndex++;
                    }
                    planesFoundForEdge++;
                }
            }
        }

        numberOfPlanesInSet = localPlaneIndex;
    }

    /**
    Constructs a shaft enclosing the two given polygons.
    */
    /// BORROW: `polygon1Ref`, `polygon2Ref`: valid during the call.
    public void constructFromPolygonToPolygon(ShaftPolygon polygon1Ref, ShaftPolygon polygon2Ref, double epsilon) {
        // No reference bounding boxes to test with
        referenceItem1Ref = null;
        referenceItem2Ref = null;

        // Shaft extent: bounding box containing the bounding boxes of the polygons
        extentBoundingBox = polygon1Ref.getBounds();
        extentBoundingBox = extentBoundingBox.enclosing(polygon2Ref.getBounds());

        // Nothing (yet) to omit
        facesToOmit[0] = NONE;
        facesToOmit[1] = NONE;
        nodesToAvoidOpening[0] = NONE;
        nodesToAvoidOpening[1] = NONE;
        numberOfFacesToOmit = 0;
        numberOfNodesToAvoidOpen = 0;
        cut = false;

        // Center positions of polygons define a line guaranteed to lie inside shaft
        center1 = polygon1Ref.getVertex(0);
        for (int i = 1; i < polygon1Ref.getNumberOfVertices(); i++) {
            center1 = center1.add(polygon1Ref.getVertex(i));
        }
        center1 = center1.multiplyByInverse((double)polygon1Ref.getNumberOfVertices(), epsilon);

        center2 = polygon2Ref.getVertex(0);
        for (int i = 1; i < polygon2Ref.getNumberOfVertices(); i++) {
            center2 = center2.add(polygon2Ref.getVertex(i));
        }
        center2 = center2.multiplyByInverse((double)polygon2Ref.getNumberOfVertices(), epsilon);

        // Determine shaft planes
        numberOfPlanesInSet = 0;
        constructPolygonToPolygonPlanes(polygon1Ref, polygon2Ref, epsilon);
        constructPolygonToPolygonPlanes(polygon2Ref, polygon1Ref, epsilon);
    }

    /**
    Tests a bounding volume against the shaft: returns INSIDE if inside shaft,
    OVERLAP if it overlaps, OUTSIDE if it is outside shaft.
    */
    /// BORROW: `parameterBoundingBoxRef`: valid during the call.
    private ShaftPlanePosition boundingBoxTest(AxisAlignedBoundingBox parameterBoundingBoxRef, double epsilon) {
        // Test against extent box
        if (parameterBoundingBoxRef.isDisjointFrom(extentBoundingBox)) {
            return ShaftPlanePosition.OUTSIDE;
        }

        // Test against plane set: if nearest corner is on/outside any shaft plane, object is outside
        for (int i = 0; i < numberOfPlanesInSet; i++) {
            /// BORROW: a member; valid in this method.
            ShaftPlane localPlaneRef = planeSet[i];
            if (nearestCornerValue(localPlaneRef, parameterBoundingBoxRef) > -Math.abs(localPlaneRef.getConstantCoefficient() * epsilon)) {
                return ShaftPlanePosition.OUTSIDE;
            }
        }

        // Test against reference bounding boxes
        if ((referenceItem1Ref != null && !parameterBoundingBoxRef.isDisjointFrom(referenceItem1Ref))
            || (referenceItem2Ref != null && !parameterBoundingBoxRef.isDisjointFrom(referenceItem2Ref))) {
            return ShaftPlanePosition.OVERLAP;
        }

        // If farthest corner is outside any shaft plane, it overlaps; otherwise inside
        for (int i = 0; i < numberOfPlanesInSet; i++) {
            /// BORROW: a member; valid in this method.
            ShaftPlane localPlaneRef = planeSet[i];
            if (farthestCornerValue(localPlaneRef, parameterBoundingBoxRef) > Math.abs(localPlaneRef.getConstantCoefficient() * epsilon)) {
                return ShaftPlanePosition.OVERLAP;
            }
        }

        return ShaftPlanePosition.INSIDE;
    }

    /**
    Tests a face against shaft: INSIDE, OVERLAP or OUTSIDE.
    Sets cut=true if full occlusion is detected.
    */
    // Scratch storage of shaftFaceTest, reused across its calls on this shaft
    // (a shaft is owned by one culling pass; the C++ port keeps these on the
    // stack). Every slot that is read is written first on each call.
    private final int[] shaftFaceTestScratchInAll = new int[MAXIMUM_FACE_VERTICES];
    private final double[] shaftFaceTestScratchTMin = new double[MAXIMUM_FACE_VERTICES];
    private final double[] shaftFaceTestScratchTMax = new double[MAXIMUM_FACE_VERTICES];
    private final double[] shaftFaceTestScratchPTol = new double[MAXIMUM_FACE_VERTICES];
    private final double[] shaftFaceTestScratchE = new double[MAXIMUM_FACE_VERTICES];
    private final ShaftPlanePosition[] shaftFaceTestScratchSide = new ShaftPlanePosition[MAXIMUM_FACE_VERTICES];
    private final double[] shaftFaceTestScratchDistance = new double[1];

    private ShaftPlanePosition shaftFaceTest(int faceIndex, double epsilon) {
        int[] inAll = shaftFaceTestScratchInAll;
        double[] tMin = shaftFaceTestScratchTMin;
        double[] tMax = shaftFaceTestScratchTMax;
        double[] pTol = shaftFaceTestScratchPTol;

        final PlanarFace face = facesRef.getFace(faceIndex);

        // Start by assuming all vertices are inside all shaft planes
        boolean someOut = false;
        for (int j = 0; j < face.getNumberOfVertices(); j++) {
            inAll[j] = 1;
            tMin[j] = 0.0;
            tMax[j] = 1.0;
            pTol[j] = (epsilon) * face.getPosition(j).manhattanLength();
        }

        for (int i = 0; i < numberOfPlanesInSet; i++) {
            // Test patch against i-th shaft plane
            ShaftPlane localPlane = planeSet[i];
            double[] e = shaftFaceTestScratchE;
            ShaftPlanePosition[] side = shaftFaceTestScratchSide;
            boolean in = false;
            boolean out = false;

            for (int j = 0; j < face.getNumberOfVertices(); j++) {
                Vector3Dd v = face.getPosition(j);
                // planeNormal.dotProduct(v) + d in the C++ port, written out to
                // avoid allocating the normal per plane (same operation order)
                e[j] = localPlane.getNormal()[0] * v.x() + localPlane.getNormal()[1] * v.y() + localPlane.getNormal()[2] * v.z() + localPlane.getConstantCoefficient();
                double tolerance = Math.abs(localPlane.getConstantCoefficient()) * epsilon + pTol[j];
                side[j] = ShaftPlanePosition.COPLANAR;
                if (e[j] > tolerance) {
                    side[j] = ShaftPlanePosition.OUTSIDE;
                    out = true;
                }
                else if (e[j] < -tolerance) {
                    side[j] = ShaftPlanePosition.INSIDE;
                    in = true;
                }
                if (side[j] != ShaftPlanePosition.INSIDE) {
                    inAll[j] = 0;
                }
            }

            if (!in) {
                // Patch contains no vertices on inside side of plane
                return ShaftPlanePosition.OUTSIDE;
            }

            if (out) {
                // At least one vertex inside and one outside this plane
                someOut = true;

                for (int j = 0; j < face.getNumberOfVertices(); j++) {
                    // Reduce segment of edge that can lie within shaft
                    int k = (j + 1) % face.getNumberOfVertices();
                    if (side[j] != side[k]) {
                        if (side[k] == ShaftPlanePosition.OUTSIDE) {
                            // Decrease tMax[j]
                            if (side[j] == ShaftPlanePosition.INSIDE) {
                                if (tMax[j] > tMin[j]) {
                                    double t = e[j] / (e[j] - e[k]);
                                    if (t < tMax[j]) {
                                        tMax[j] = t;
                                    }
                                }
                            }
                            else {
                                // side[j] == COPLANAR, whole edge lies outside
                                tMax[j] = -epsilon;
                            }
                        }
                        else if (side[j] == ShaftPlanePosition.OUTSIDE) {
                            // Increase tMin[j]
                            if (side[k] == ShaftPlanePosition.INSIDE) {
                                if (tMin[j] < tMax[j]) {
                                    double t = e[j] / (e[j] - e[k]);
                                    if (t > tMin[j]) {
                                        tMin[j] = t;
                                    }
                                }
                            }
                            else {
                                // side[k] == COPLANAR, whole edge lies outside
                                tMin[j] = 1.0 + epsilon;
                            }
                        }
                    }
                    else if (side[j] == ShaftPlanePosition.OUTSIDE) {
                        // Whole edge lies outside
                        tMax[j] = -epsilon;
                    }
                }
            }
        }

        // Remaining tests only work if shaft planes alone determine shaft
        if (referenceItem1Ref != null || referenceItem2Ref != null) {
            return ShaftPlanePosition.OVERLAP;
        }

        if (!someOut) {
            // No patch vertices are outside shaft
            return ShaftPlanePosition.INSIDE;
        }

        for (int j = 0; j < face.getNumberOfVertices(); j++) {
            if (inAll[j] != 0) {
                // At least one patch vertex is really inside shaft
                return ShaftPlanePosition.OVERLAP;
            }
        }

        // All vertices are outside or on shaft. Check whether edges intersect shaft
        for (int j = 0; j < face.getNumberOfVertices(); j++) {
            if (tMin[j] + epsilon < tMax[j] - epsilon) {
                return ShaftPlanePosition.OVERLAP;
            }
        }

        // All vertices and edges are outside shaft. Either patch is fully outside,
        // or it cuts the shaft.
        final Ray ray = Ray.fromAffine(center1, center2.subtract(center1));
        double[] dist = shaftFaceTestScratchDistance;
        dist[0] = 1.0 - epsilon;
        if (GalerkinOccluderTest.faceHit(facesRef, faceIndex, ray, true, true, epsilon, dist, NO_EXCLUSIONS)) {
            cut = true;
            return ShaftPlanePosition.OVERLAP;
        }

        return ShaftPlanePosition.OUTSIDE;
    }

    /**
    Returns true if the face is not to be enclosed in the shaft
    */
    private boolean faceIsOnOmitSet(int face) {
        for (int i = 0; i < numberOfFacesToOmit && i < MAX_SKIP_ELEMENTS; i++) {
            if (facesToOmit[i] == face) {
                return true;
            }
        }
        return false;
    }

    /**
    Returns true if the node is not to be opened during shaft culling
    */
    private boolean closedNode(int node) {
        for (int i = 0; i < numberOfNodesToAvoidOpen && i < MAX_SKIP_ELEMENTS; i++) {
            if (nodesToAvoidOpening[i] == node) {
                return true;
            }
        }
        return false;
    }

    /**
    Checks whether the face is inside, outside or overlapping the shaft. An inside
    or overlapping face is appended to culledFaces
    */
    /// BORROW: `culledFacesRef`: valid during the call.
    private void cullFace(int face, ArrayList<Integer> culledFacesRef, double epsilon) {
        if (faceIsOnOmitSet(face)) {
            return;
        }

        ShaftPlanePosition boundingBoxSide = boundingBoxTest(facesRef.getBounds(face), epsilon);
        // Face bounding box is inside the shaft, or overlaps with it. If it
        // overlaps, do a more expensive, but definitive, test to see whether
        // the face itself is inside, outside or overlapping the shaft
        if (boundingBoxSide != ShaftPlanePosition.OUTSIDE &&
            (boundingBoxSide == ShaftPlanePosition.INSIDE
            || shaftFaceTest(face, epsilon) != ShaftPlanePosition.OUTSIDE)) {
            culledFacesRef.add(face);
        }
    }

    /**
    Appends the culled faces, when there are some, as a face set
    */
    /// BORROW: `candidateListRef`: valid during the call.
    private void addFaceSet(ArrayList<Integer> culledFaces, GalerkinCandidateList candidateListRef, double epsilon) {
        if (culledFaces.size() > 0) {
            candidateListRef.addFaceSet(culledFaces, GalerkinOccluderTest.faceSetBounds(facesRef, culledFaces, epsilon));
        }
    }

    /**
    Breaks the node into its components and does shaft culling on the components:
    the children of an aggregate, the faces of a primitive
    */
    /// BORROW: `candidateListRef`: valid during the call.
    private void shaftCullOpenNode(int node, GalerkinCandidateList candidateListRef, ShaftCullStrategy strategy, double epsilon) {
        if (geometriesRef.isAggregate(node)) {
            for (int i = 0; i < geometriesRef.getNumberOfItems(node) && !cut; i++) {
                cullNode(geometriesRef.getItem(node, i), candidateListRef, strategy, epsilon);
            }
        }
        else {
            ArrayList<Integer> culledFaces = new ArrayList<>();
            for (int i = 0; i < geometriesRef.getNumberOfItems(node) && !cut; i++) {
                cullFace(geometriesRef.getItem(node, i), culledFaces, epsilon);
            }
            addFaceSet(culledFaces, candidateListRef, epsilon);
        }
    }

    /**
    Tests the node with respect to the shaft: if the node is inside or overlaps
    the shaft, it is kept or broken open depending on the current shaft culling
    strategy. Appends to candidateList the node, or its parts.
    */
    /// BORROW: `candidateListRef`: valid during the call.
    public void cullNode(int node, GalerkinCandidateList candidateListRef, ShaftCullStrategy strategy, double epsilon) {
        // Unbounded nodes always overlap the shaft
        ShaftPlanePosition side = geometriesRef.isBounded(node) ? boundingBoxTest(geometriesRef.getBounds(node), epsilon) : ShaftPlanePosition.OVERLAP;
        switch (side) {
            case INSIDE:
                if (strategy == ShaftCullStrategy.ALWAYS_OPEN && !closedNode(node)) {
                    shaftCullOpenNode(node, candidateListRef, strategy, epsilon);
                }
                else {
                    candidateListRef.addNode(node);
                }
                break;
            case OVERLAP:
                if (closedNode(node)) {
                    candidateListRef.addNode(node);
                }
                else {
                    shaftCullOpenNode(node, candidateListRef, strategy, epsilon);
                }
                break;
            default:
                break;
        }
    }

    /**
    Tests a face set of an earlier culling with respect to the shaft, as cullNode
    a primitive node that is never closed: kept whole, or broken open into the
    faces inside or overlapping the shaft
    */
    /// BORROW: `candidateListRef`: valid during the call.
    private void cullFaceSet(
        GalerkinCandidateList world,
        int entry,
        GalerkinCandidateList candidateListRef,
        ShaftCullStrategy strategy,
        double epsilon)
    {
        final ShaftPlanePosition side = boundingBoxTest(world.getBounds(entry), epsilon);
        if (side == ShaftPlanePosition.INSIDE && strategy != ShaftCullStrategy.ALWAYS_OPEN) {
            candidateListRef.addEntryOf(world, entry);
        }
        else if (side == ShaftPlanePosition.INSIDE || side == ShaftPlanePosition.OVERLAP) {
            ArrayList<Integer> culledFaces = new ArrayList<>();
            for (int i = 0; i < world.getNumberOfFaces(entry) && !cut; i++) {
                cullFace(world.getFace(entry, i), culledFaces, epsilon);
            }
            addFaceSet(culledFaces, candidateListRef, epsilon);
        }
    }

    /**
    Appends to candidateList the entries of world that overlap or lie inside the
    shaft
    */
    /// BORROW: `worldRef`, `candidateListRef`: valid during the call.
    public void doCulling(GalerkinCandidateList worldRef, GalerkinCandidateList candidateListRef, ShaftCullStrategy strategy, double epsilon) {
        for (int i = 0; worldRef != null && i < worldRef.size() && !cut; i++) {
            if (worldRef.isFaceSet(i)) {
                cullFaceSet(worldRef, i, candidateListRef, strategy, epsilon);
            }
            else {
                cullNode(worldRef.getNode(i), candidateListRef, strategy, epsilon);
            }
        }
    }
}
