package vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import vsdk.toolkit.environment.geometry.element.PlanarFace;

/**
The input of a Galerkin solve: one row per face of the scene, indexed by the
dense face index the caller gives every face (0 to getNumberOfFaces() - 1).
Each row holds plain data only:

- the geometry of the face, a PlanarFace (positions, plane, area,
  parametrization), and its bounding box, the box of its vertices taken in
  vertex order
- its diffuse reflectance Rd and its diffuse emittance Ed, as the material
  gives them (Ed is an exitance: the solver divides it by pi), and whether the
  face is a light source
- the face index of its twin face (the other side of a double-sided
  surface), or -1

The rows are also kept in the order in which they were added, the order in
which the iterations visit the faces (getFaceInOrder).

The caller fills the table before the solve (addFace) and empties it after
(clear); the solver only reads it, so any number of threads can share it.
*/
public final class GalerkinFaceTable {
    private static final int MINIMUM_CAPACITY = 64;
    // The content of an empty row (PlanarFace and ColorRgb are immutable)
    private static final PlanarFace EMPTY_FACE = new PlanarFace();
    private static final ColorRgb BLACK = new ColorRgb();

    /// OWN: part of this object; released with it, or in `GalerkinFaceTable.ensureCapacity`.
    private PlanarFace[] face;
    /// OWN: part of this object; released with it, or in `GalerkinFaceTable.ensureCapacity`.
    private AxisAlignedBoundingBox[] bounds;
    /// OWN: part of this object; released with it, or in `GalerkinFaceTable.ensureCapacity`.
    private ColorRgb[] diffuseReflectance;
    /// OWN: part of this object; released with it, or in `GalerkinFaceTable.ensureCapacity`.
    private ColorRgb[] diffuseEmittance;
    /// OWN: part of this object; released with it, or in `GalerkinFaceTable.ensureCapacity`.
    private boolean[] lightSource;
    /// OWN: part of this object; released with it, or in `GalerkinFaceTable.ensureCapacity`.
    private int[] twin;
    /// OWN: part of this object; released with it, or in `GalerkinFaceTable.ensureCapacity`.
    private int[] order;
    private int numberOfFaces; // Rows: the largest face index added plus one
    private int numberOfOrderedFaces; // Faces added
    private int capacity;

    public GalerkinFaceTable() {
        face = null;
        bounds = null;
        diffuseReflectance = null;
        diffuseEmittance = null;
        lightSource = null;
        twin = null;
        order = null;
        numberOfFaces = 0;
        numberOfOrderedFaces = 0;
        capacity = 0;
    }

    /**
    Grows the columns to hold at least the given number of rows, keeping the
    rows there are; the new rows are empty (no face, no twin)
    */
    private void ensureCapacity(int rows) {
        if ( rows <= capacity ) {
            return;
        }
        int newCapacity = capacity > 0 ? capacity : MINIMUM_CAPACITY;
        while ( newCapacity < rows ) {
            newCapacity *= 2;
        }

        /// OWN: handed to `face`.
        PlanarFace[] newFace = new PlanarFace[newCapacity];
        /// OWN: handed to `bounds`.
        AxisAlignedBoundingBox[] newBounds = new AxisAlignedBoundingBox[newCapacity];
        /// OWN: handed to `diffuseReflectance`.
        ColorRgb[] newRd = new ColorRgb[newCapacity];
        /// OWN: handed to `diffuseEmittance`.
        ColorRgb[] newEd = new ColorRgb[newCapacity];
        /// OWN: handed to `lightSource`.
        boolean[] newLightSource = new boolean[newCapacity];
        /// OWN: handed to `twin`.
        int[] newTwin = new int[newCapacity];
        /// OWN: handed to `order`.
        int[] newOrder = new int[newCapacity];
        for ( int i = 0; i < newCapacity; i++ ) {
            if ( i < capacity ) {
                newFace[i] = face[i];
                newBounds[i] = bounds[i];
                newRd[i] = diffuseReflectance[i];
                newEd[i] = diffuseEmittance[i];
                newLightSource[i] = lightSource[i];
                newTwin[i] = twin[i];
                newOrder[i] = order[i];
            } else {
                newFace[i] = EMPTY_FACE;
                newBounds[i] = AxisAlignedBoundingBox.empty();
                newRd[i] = BLACK;
                newEd[i] = BLACK;
                newLightSource[i] = false;
                newTwin[i] = -1;
                newOrder[i] = -1;
            }
        }

        face = newFace;
        bounds = newBounds;
        diffuseReflectance = newRd;
        diffuseEmittance = newEd;
        lightSource = newLightSource;
        twin = newTwin;
        order = newOrder;
        capacity = newCapacity;
    }

    /** Adds the row of a face; the order of the calls is the order of getFaceInOrder */
    public void addFace(
        int faceIndex,
        PlanarFace inFace,
        ColorRgb inRd,
        ColorRgb inEd,
        boolean inLightSource,
        int inTwin)
    {
        ensureCapacity((faceIndex > numberOfOrderedFaces ? faceIndex : numberOfOrderedFaces) + 1);

        face[faceIndex] = inFace;
        // The box of the vertices, in vertex order
        AxisAlignedBoundingBox box = AxisAlignedBoundingBox.empty();
        for ( int i = 0; i < inFace.getNumberOfVertices(); i++ ) {
            box = box.expandedBy(inFace.getPosition(i));
        }
        bounds[faceIndex] = box;
        diffuseReflectance[faceIndex] = inRd;
        diffuseEmittance[faceIndex] = inEd;
        lightSource[faceIndex] = inLightSource;
        twin[faceIndex] = inTwin;
        order[numberOfOrderedFaces] = faceIndex;
        numberOfOrderedFaces++;
        if ( faceIndex + 1 > numberOfFaces ) {
            numberOfFaces = faceIndex + 1;
        }
    }

    /** Removes every row */
    public void clear() {
        numberOfFaces = 0;
        numberOfOrderedFaces = 0;
        for ( int i = 0; i < capacity; i++ ) {
            face[i] = EMPTY_FACE;
            bounds[i] = AxisAlignedBoundingBox.empty();
            diffuseReflectance[i] = BLACK;
            diffuseEmittance[i] = BLACK;
            lightSource[i] = false;
            twin[i] = -1;
            order[i] = -1;
        }
    }

    public int getNumberOfFaces() {
        return numberOfFaces;
    }

    public int getNumberOfOrderedFaces() {
        return numberOfOrderedFaces;
    }

    /** The face index of the k-th face added */
    public int getFaceInOrder(int k) {
        return order[k];
    }

    public PlanarFace getFace(int faceIndex) {
        return face[faceIndex];
    }

    public AxisAlignedBoundingBox getBounds(int faceIndex) {
        return bounds[faceIndex];
    }

    public ColorRgb getRd(int faceIndex) {
        return diffuseReflectance[faceIndex];
    }

    public ColorRgb getEd(int faceIndex) {
        return diffuseEmittance[faceIndex];
    }

    public boolean isLightSource(int faceIndex) {
        return lightSource[faceIndex];
    }

    /** The face index of the twin face, or -1 */
    public int getTwin(int faceIndex) {
        return twin[faceIndex];
    }
}
