import { ArrayList } from "../../../../../../../java/util/ArrayList.js";
import type { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import type { Vector3Dd } from "../../../../../mathCore/linealAlgebra/Vector3Dd.js";
import type { SolidSkin } from "./SolidSkin.js";
import type { SolidSkinFace } from "./SolidSkinFace.js";
import { SolidSkinPatch } from "./SolidSkinPatch.js";

/** Divides the regions of a skin into convex patches */
export abstract class SolidSkinPatchBuilder {
    /**
    @return the patches of all the faces, in their order
    */
    /// BORROW: `skinRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public build(skinRef: SolidSkin): ArrayList<SolidSkinPatch> {
        const patches = new ArrayList<SolidSkinPatch>();
        for (let i = 0; i < skinRef.getFaces().size(); i++) {
            /// BORROW: element of the faces of `skinRef`; valid in this method.
            const faceRef = skinRef.getFaces().get(i);
            const pieces = this.divide(faceRef, skinRef.getTolerance());
            for (let j = 0; j < pieces.size(); j++) {
                for (let k = 0; k < pieces.get(j).size(); k++) {
                    const corners = new ArrayList<Vector3Dd>();
                    for (let m = 0; m < pieces.get(j).get(k).size(); m++) {
                        corners.add(faceRef.getPlane().unproject(pieces.get(j).get(k).get(m)));
                    }
                    patches.add(
                        new SolidSkinPatch(
                            faceRef.getRegions().get(j).getSlot(),
                            i,
                            j,
                            faceRef.getPlane().getNormal(),
                            corners,
                        ),
                    );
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
    protected abstract divide(faceRef: SolidSkinFace, tolerance: number): ArrayList<ArrayList<ArrayList<Vector2Dd>>>;
}
