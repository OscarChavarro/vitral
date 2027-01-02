#ifndef __SOLID_SKIN_VALIDATOR__
#define __SOLID_SKIN_VALIDATOR__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/SolidSkin.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/SolidSkinPatch.h"

/**
Checks a skin and its patches. It compares each patch with the others of its
face, so it is for tests and for what is saved, and not for each edit.
*/
class SolidSkinValidator {
  private:
    static void checkRegions(const SolidSkinFace &face, double tolerance, ArrayList<String> &problems);
    static ArrayList<Vector2Dd> checkPatch(const SolidSkinPatch &patch, const SolidSkinFace &face,
        double tolerance, ArrayList<String> &problems);
    static void checkInside(const SolidSkinFace &face, const SolidSkinRegion &region, const Vector2Dd &point,
        double tolerance, ArrayList<String> &problems);
    static void checkPieces(const SolidSkinFace &face, long region,
        const ArrayList<ArrayList<Vector2Dd> > &pieces, BOOLEAN isMatched, double tolerance,
        ArrayList<String> &problems);
    static BOOLEAN hasSeparatingSide(const ArrayList<Vector2Dd> &first, const ArrayList<Vector2Dd> &second,
        double tolerance);
    static void checkMatch(const SolidSkinFace &face, const ArrayList<Vector2Dd> &first,
        const ArrayList<Vector2Dd> &second, double tolerance, ArrayList<String> &problems);
    static void checkArea(const SolidSkinFace &face, const ArrayList<ArrayList<Vector2Dd> > &contours,
        double area, double tolerance, const String &parts, ArrayList<String> &problems);
    static void addProblem(ArrayList<String> &problems, const SolidSkinFace &face,
        const Vector2Dd &place, const String &text);

  public:
    /**
    @param isMatched whether the corners of the patches of one region must meet
    @return one line for each problem, with its place; empty when there is none
    */
    static ArrayList<String> validate(const SolidSkin &skin,
        const ArrayList<SolidSkinPatch> &patches, BOOLEAN isMatched);
};

#endif
