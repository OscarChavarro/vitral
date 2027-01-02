#include "java/lang/Double.h"
#include "java/lang/Float.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/SolidSkinValidator.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/_PlanarContours.h"

java::ArrayList<java::String>
SolidSkinValidator::validate(const SolidSkin &skin, const java::ArrayList<SolidSkinPatch> &patches, bool isMatched)
{
    java::ArrayList<java::String> problems;
    for ( long i = 0; i < skin.getFaces().size(); i++ ) {
        const SolidSkinFace &face = skin.getFaces().get(i);
        checkRegions(face, skin.getTolerance(), problems);
        for ( long j = 0; j < face.getRegions().size(); j++ ) {
            java::ArrayList<java::ArrayList<Vector2Dd>> pieces;
            for ( long k = 0; k < patches.size(); k++ ) {
                if ( patches.get(k).getFace() == i && patches.get(k).getRegion() == j ) {
                    pieces.add(checkPatch(patches.get(k), face, skin.getTolerance(), problems));
                }
            }
            checkPieces(face, j, pieces, isMatched, skin.getTolerance(), problems);
        }
    }
    return problems;
}

void
SolidSkinValidator::checkRegions(const SolidSkinFace &face, double tolerance,
    java::ArrayList<java::String> &problems)
{
    double area = 0.0;
    for ( long i = 0; i < face.getRegions().size(); i++ ) {
        const SolidSkinRegion &region = face.getRegions().get(i);
        area += region.getArea();
        if ( region.getSlot() == SolidSkin::UNCLAIMED ) {
            addProblem(problems, face, region.getContours().get(0).get(0),
                java::String("nothing claims ") + java::Double::toString(region.getArea()) + " m2");
        }
        for ( long j = 0; j < i; j++ ) {
            java::ArrayList<java::ArrayList<Vector2Dd>> common;
            java::ArrayList<java::ArrayList<Vector2Dd>> others;
            _PlanarContours::divide(face.getRegions().get(j).getContours(), region.getContours(), tolerance,
                common, others);
            if ( !common.isEmpty() ) {
                addProblem(problems, face, common.get(0).get(0), "two regions have the same place");
            }
        }
    }
    checkArea(face, face.getContours(), area, tolerance, "the regions", problems);
}

/**
@return the corners in the coordinates of the face
*/
java::ArrayList<Vector2Dd>
SolidSkinValidator::checkPatch(const SolidSkinPatch &patch, const SolidSkinFace &face, double tolerance,
    java::ArrayList<java::String> &problems)
{
    java::ArrayList<Vector2Dd> corners;
    Vector2Dd center;
    for ( long i = 0; i < patch.getCorners().size(); i++ ) {
        const Vector3Dd &place = patch.getCorners().get(i);
        corners.add(face.getPlane().project(place));
        center = center.add(corners.get(i));
        if ( java::Math::abs(face.getPlane().signedDistance(place)) > tolerance ) {
            addProblem(problems, face, corners.get(i), "a patch is out of the plane");
        }
    }
    center = center.multiply(1.0/corners.size());
    const SolidSkinRegion &region = face.getRegions().get(patch.getRegion());
    if ( patch.getSlot() != region.getSlot() ) {
        addProblem(problems, face, center, "a patch has not the slot of its region");
    }
    for ( long j = 0; j < corners.size(); j++ ) {
        const Vector2Dd &corner = corners.get(j);
        const Vector2Dd side = _PlanarContours::next(corners, j).subtract(corner);
        const Vector2Dd before = corner.subtract(_PlanarContours::previous(corners, j));
        if ( side.length() <= tolerance ||
             (_PlanarContours::cross(before, side) <= 0.0 && corners.size() <= 4) ||
             _PlanarContours::cross(before, side) < -tolerance*(before.length() + side.length()) ) {
            addProblem(problems, face, corner, "a patch is not convex, or is clockwise");
        }
        checkInside(face, region, corner, tolerance, problems);
        checkInside(face, region, corner.add(side.multiply(0.5)), tolerance, problems);
    }
    checkInside(face, region, center, tolerance, problems);
    return corners;
}

void
SolidSkinValidator::checkInside(const SolidSkinFace &face, const SolidSkinRegion &region, const Vector2Dd &point,
    double tolerance, java::ArrayList<java::String> &problems)
{
    if ( !_PlanarContours::contains(region.getContours(), point) &&
         !_PlanarContours::isInBorder(region.getContours(), point, tolerance) ) {
        addProblem(problems, face, point, "a patch goes out of its region");
    }
}

void
SolidSkinValidator::checkPieces(const SolidSkinFace &face, long region,
    const java::ArrayList<java::ArrayList<Vector2Dd>> &pieces, bool isMatched, double tolerance,
    java::ArrayList<java::String> &problems)
{
    // Four numbers for each piece
    java::ArrayList<double> bounds;
    for ( long k = 0; k < pieces.size(); k++ ) {
        java::ArrayList<java::ArrayList<Vector2Dd>> piece;
        double box[4];
        piece.add(pieces.get(k));
        _PlanarContours::boundsOf(piece, box);
        for ( int m = 0; m < 4; m++ ) {
            bounds.add(box[m]);
        }
    }
    for ( long i = 0; i < pieces.size(); i++ ) {
        for ( long j = 0; j < pieces.size(); j++ ) {
            if ( _PlanarContours::areApart(&bounds.get(4*i), &bounds.get(4*j), tolerance) ) {
                continue;
            }
            if ( j < i && !hasSeparatingSide(pieces.get(i), pieces.get(j), tolerance) &&
                 !hasSeparatingSide(pieces.get(j), pieces.get(i), tolerance) ) {
                addProblem(problems, face, pieces.get(i).get(0), "two patches have the same place");
            }
            if ( isMatched && i != j ) {
                checkMatch(face, pieces.get(i), pieces.get(j), tolerance, problems);
            }
        }
    }
    checkArea(face, face.getRegions().get(region).getContours(), _PlanarContours::areaOf(pieces), tolerance,
        "the patches", problems);
}

bool
SolidSkinValidator::hasSeparatingSide(const java::ArrayList<Vector2Dd> &first,
    const java::ArrayList<Vector2Dd> &second, double tolerance)
{
    for ( long i = 0; i < first.size(); i++ ) {
        const Vector2Dd direction = _PlanarContours::direction(first.get(i), _PlanarContours::next(first, i));
        bool isOut = true;
        for ( long j = 0; j < second.size() && isOut; j++ ) {
            isOut = _PlanarContours::cross(direction, second.get(j).subtract(first.get(i))) <= tolerance;
        }
        if ( isOut ) {
            return true;
        }
    }
    return false;
}

void
SolidSkinValidator::checkMatch(const SolidSkinFace &face, const java::ArrayList<Vector2Dd> &first,
    const java::ArrayList<Vector2Dd> &second, double tolerance, java::ArrayList<java::String> &problems)
{
    for ( long i = 0; i < first.size(); i++ ) {
        for ( long j = 0; j < second.size(); j++ ) {
            const Vector2Dd &start = second.get(j);
            const Vector2Dd &end = _PlanarContours::next(second, j);
            if ( _PlanarContours::distanceToSegment(first.get(i), start, end) <= tolerance &&
                 Vector2Dd::distance(first.get(i), start) > 2.0*tolerance &&
                 Vector2Dd::distance(first.get(i), end) > 2.0*tolerance ) {
                addProblem(problems, face, first.get(i), "a corner is in the middle of a side");
            }
        }
    }
}

void
SolidSkinValidator::checkArea(const SolidSkinFace &face, const java::ArrayList<java::ArrayList<Vector2Dd>> &contours,
    double area, double tolerance, const java::String &parts, java::ArrayList<java::String> &problems)
{
    double perimeter = 0.0;
    for ( long i = 0; i < contours.size(); i++ ) {
        for ( long j = 0; j < contours.get(i).size(); j++ ) {
            perimeter += Vector2Dd::distance(contours.get(i).get(j), _PlanarContours::next(contours.get(i), j));
        }
    }
    const double expected = _PlanarContours::areaOf(contours);
    if ( java::Math::abs(area - expected) > tolerance*perimeter ) {
        addProblem(problems, face, contours.get(0).get(0),
            parts + " have " + java::Double::toString(area) + " m2, and not " + java::Double::toString(expected));
    }
}

void
SolidSkinValidator::addProblem(java::ArrayList<java::String> &problems, const SolidSkinFace &face,
    const Vector2Dd &place, const java::String &text)
{
    const Vector3Dd point = face.getPlane().unproject(place);
    problems.add(java::String::format("Face %d, at (", face.getId()) + java::Float::toString((float)point.x()) + ", " +
        java::Float::toString((float)point.y()) + ", " + java::Float::toString((float)point.z()) + "): " + text);
}
