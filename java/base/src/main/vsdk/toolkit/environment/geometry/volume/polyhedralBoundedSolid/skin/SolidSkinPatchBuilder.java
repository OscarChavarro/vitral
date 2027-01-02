package vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.skin;

import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/** Divides the regions of a skin into convex patches */
public abstract class SolidSkinPatchBuilder
{
    /**
    @return the patches of all the faces, in their order
    */
    /// BORROW: `skinRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public ArrayList<SolidSkinPatch> build(SolidSkin skinRef)
    {
        ArrayList<SolidSkinPatch> patches = new ArrayList<SolidSkinPatch>();
        for ( int i = 0; i < skinRef.getFaces().size(); i++ ) {
            /// BORROW: element of the faces of `skinRef`; valid in this method.
            SolidSkinFace faceRef = skinRef.getFaces().get(i);
            ArrayList<ArrayList<ArrayList<Vector2Dd>>> pieces = divide(faceRef, skinRef.getTolerance());
            for ( int j = 0; j < pieces.size(); j++ ) {
                for ( int k = 0; k < pieces.get(j).size(); k++ ) {
                    ArrayList<Vector3Dd> corners = new ArrayList<Vector3Dd>();
                    for ( int m = 0; m < pieces.get(j).get(k).size(); m++ ) {
                        corners.add(faceRef.getPlane().unproject(pieces.get(j).get(k).get(m)));
                    }
                    patches.add(new SolidSkinPatch(faceRef.getRegions().get(j).getSlot(), i, j,
                        faceRef.getPlane().getNormal(), corners));
                }
            }
        }
        return patches;
    }

    /**
    @return for each region of the face, its pieces: convex and counterclockwise
    */
    /// BORROW: `faceRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    protected abstract ArrayList<ArrayList<ArrayList<Vector2Dd>>> divide(SolidSkinFace faceRef, double tolerance);
}
