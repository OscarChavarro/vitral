#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/SolidSkin.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/SolidSkinPatchBuilder.h"

java::ArrayList<SolidSkinPatch>
SolidSkinPatchBuilder::build(const SolidSkin &skin) const
{
    java::ArrayList<SolidSkinPatch> patches;
    for ( long i = 0; i < skin.getFaces().size(); i++ ) {
        const SolidSkinFace &face = skin.getFaces().get(i);
        const java::ArrayList<java::ArrayList<java::ArrayList<Vector2Dd>>> pieces = divide(face, skin.getTolerance());
        for ( long j = 0; j < pieces.size(); j++ ) {
            for ( long k = 0; k < pieces.get(j).size(); k++ ) {
                const java::ArrayList<Vector2Dd> &piece = pieces.get(j).get(k);
                java::ArrayList<Vector3Dd> corners;
                for ( long m = 0; m < piece.size(); m++ ) {
                    corners.add(face.getPlane().unproject(piece.get(m)));
                }
                patches.add(SolidSkinPatch(face.getRegions().get(j).getSlot(), (int)i, (int)j,
                    face.getPlane().getNormal(), corners));
            }
        }
    }
    return patches;
}
