#ifndef __SOLID_SKIN_VALIDATOR__
#define __SOLID_SKIN_VALIDATOR__

#include "java/lang/String.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/SolidSkin.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/SolidSkinPatch.h"

/**
Checks a skin and its patches. It compares each patch with the others of its
face, so it is for tests and for what is saved, and not for each edit.
*/
class SolidSkinValidator final {
  private:
    static void checkRegions(const SolidSkinFace &face, double tolerance, java::ArrayList<java::String> &problems);
    static java::ArrayList<Vector2Dd> checkPatch(const SolidSkinPatch &patch, const SolidSkinFace &face,
        double tolerance, java::ArrayList<java::String> &problems);
    static void checkInside(const SolidSkinFace &face, const SolidSkinRegion &region, const Vector2Dd &point,
        double tolerance, java::ArrayList<java::String> &problems);
    static void checkPieces(const SolidSkinFace &face, long region,
        const java::ArrayList<java::ArrayList<Vector2Dd>> &pieces, bool isMatched, double tolerance,
        java::ArrayList<java::String> &problems);
    static bool hasSeparatingSide(const java::ArrayList<Vector2Dd> &first, const java::ArrayList<Vector2Dd> &second,
        double tolerance);
    static void checkMatch(const SolidSkinFace &face, const java::ArrayList<Vector2Dd> &first,
        const java::ArrayList<Vector2Dd> &second, double tolerance, java::ArrayList<java::String> &problems);
    static void checkArea(const SolidSkinFace &face, const java::ArrayList<java::ArrayList<Vector2Dd>> &contours,
        double area, double tolerance, const java::String &parts, java::ArrayList<java::String> &problems);
    static void addProblem(java::ArrayList<java::String> &problems, const SolidSkinFace &face,
        const Vector2Dd &place, const java::String &text);

  public:
    SolidSkinValidator() = delete;

    /**
    @param isMatched whether the corners of the patches of one region must meet
    @return one line for each problem, with its place; empty when there is none
    */
    static java::ArrayList<java::String> validate(const SolidSkin &skin,
        const java::ArrayList<SolidSkinPatch> &patches, bool isMatched);
};

#endif
