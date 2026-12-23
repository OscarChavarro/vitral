package vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling;

import java.util.ArrayList;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;

/**
The occluder candidates of a visibility test of a Galerkin solve: an ordered
list of entries, each one either a node of the GalerkinGeometryTable or a face
set made by shaft culling (the faces of a primitive node that lie in a shaft),
which holds its faces (face indices of the GalerkinFaceTable) and the bounding
box around them.

The visibility tests visit the entries in their order. A face set is visited
as a FACE_SET node: its bounding box first, then its faces.

Mutable while shaft culling fills it; then read-only.
*/
public final class GalerkinCandidateList {
    private final ArrayList<Integer> node; // The node of each entry, -1 for a face set
    private final ArrayList<Integer> firstFace; // Of the face set of each entry in faces
    private final ArrayList<Integer> numberOfFaces;
    private final ArrayList<AxisAlignedBoundingBox> bounds; // Of the face set of each entry
    private final ArrayList<Integer> faces; // The faces of every face set, contiguous per entry

    public GalerkinCandidateList() {
        node = new ArrayList<>();
        firstFace = new ArrayList<>();
        numberOfFaces = new ArrayList<>();
        bounds = new ArrayList<>();
        faces = new ArrayList<>();
    }

    /** Appends a node of the geometry table */
    public void addNode(int inNode) {
        node.add(inNode);
        firstFace.add(faces.size());
        numberOfFaces.add(0);
        bounds.add(AxisAlignedBoundingBox.empty());
    }

    /** Appends a face set: the faces of the list, with the bounding box given */
    public void addFaceSet(ArrayList<Integer> faceList, AxisAlignedBoundingBox faceSetBounds) {
        node.add(-1);
        firstFace.add(faces.size());
        numberOfFaces.add(faceList.size());
        bounds.add(faceSetBounds);
        for ( int i = 0; i < faceList.size(); i++ ) {
            faces.add(faceList.get(i));
        }
    }

    /** Appends a copy of the entry of another list */
    public void addEntryOf(GalerkinCandidateList other, int entry) {
        if ( !other.isFaceSet(entry) ) {
            addNode(other.getNode(entry));
            return;
        }
        node.add(-1);
        firstFace.add(faces.size());
        numberOfFaces.add(other.getNumberOfFaces(entry));
        bounds.add(other.getBounds(entry));
        for ( int k = 0; k < other.getNumberOfFaces(entry); k++ ) {
            faces.add(other.getFace(entry, k));
        }
    }

    /** Removes every entry */
    public void clear() {
        node.clear();
        firstFace.clear();
        numberOfFaces.clear();
        bounds.clear();
        faces.clear();
    }

    public int size() {
        return node.size();
    }

    /** The node of the entry, -1 when the entry is a face set */
    public int getNode(int entry) {
        return node.get(entry);
    }

    public boolean isFaceSet(int entry) {
        return node.get(entry) < 0;
    }

    public int getNumberOfFaces(int entry) {
        return numberOfFaces.get(entry);
    }

    /** The k-th face of the face set of the entry */
    public int getFace(int entry, int k) {
        return faces.get(firstFace.get(entry) + k);
    }

    public AxisAlignedBoundingBox getBounds(int entry) {
        return bounds.get(entry);
    }
}
