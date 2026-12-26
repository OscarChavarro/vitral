#include <cmath>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/sketchpad/constraints/SketchpadTransform3D.h"
#include "vsdk/toolkit/environment/sketchpad/model/SketchpadModel.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadPolyhedron.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidBuilder.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidScene.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidValidator.h"

typedef SketchpadEntityKind K;

bool
SketchpadSolidBuilder::arePositive(double a, double b, double c)
{
    return a > 0.0 && b > 0.0 && c > 0.0 && std::isfinite(a) && std::isfinite(b) && std::isfinite(c);
}

SketchpadResult
SketchpadSolidBuilder::badSize()
{
    return SketchpadResult::failure(SketchpadResult::INVALID_ARGUMENT,
        "the sizes of a solid must be positive, and in their order");
}

/** The point of the same construction that is already in a place, or 0 */
int
SketchpadSolidBuilder::findPoint(const SketchpadModel &model, const java::ArrayList<int> &pointIds,
    const Vector3Dd &position)
{
    const double tolerance = 1e-12 * (1.0 + position.length());
    for ( long i = 0; i < pointIds.size(); i++ ) {
        const SketchpadEntity &point = *model.get(pointIds.get(i));
        if ( std::fabs(point.getValue(0) - position.x()) <= tolerance &&
            std::fabs(point.getValue(1) - position.y()) <= tolerance &&
            std::fabs(point.getValue(2) - position.z()) <= tolerance ) {
            return point.getId();
        }
    }
    return 0;
}

SketchpadResult
SketchpadSolidBuilder::addModule(SketchpadModel &model, int pictureId, const java::ArrayList<Vector3Dd> &corners,
    const java::ArrayList<java::ArrayList<int> > &loops, java::ArrayList<int> &pointIds,
    java::ArrayList<int> &outSolidIds)
{
    java::ArrayList<int> cornerIds;
    for ( long i = 0; i < corners.size(); i++ ) {
        const Vector3Dd &p = corners.get(i);
        int id = findPoint(model, pointIds, p);
        if ( id == 0 ) {
            id = model.addPoint3(pictureId, p.x(), p.y(), p.z());
            pointIds.add(id);
        }
        cornerIds.add(id);
    }
    java::ArrayList<int> faceIds;
    SketchpadSolidCheck check;
    for ( long i = 0; i < loops.size(); i++ ) {
        java::ArrayList<int> loop;
        for ( long j = 0; j < loops.get(i).size(); j++ ) {
            loop.add(cornerIds.get(loops.get(i).get(j)));
        }
        const SketchpadResult face = createFace(model, pictureId, loop, check);
        if ( !face.isOk() ) {
            return face;
        }
        faceIds.add(face.getId());
    }
    const SketchpadResult solid = createSolid(model, pictureId, faceIds, true, check);
    if ( solid.isOk() ) {
        outSolidIds.add(solid.getId());
    }
    return solid;
}

SketchpadResult
SketchpadSolidBuilder::addPrism(SketchpadModel &model, int pictureId, const java::ArrayList<Vector3Dd> &base,
    const Vector3Dd &sweep, java::ArrayList<int> &pointIds, java::ArrayList<int> &outSolidIds)
{
    const int n = static_cast<int>(base.size());
    java::ArrayList<Vector3Dd> corners;
    for ( int i = 0; i < 2 * n; i++ ) {
        corners.add(i < n ? base.get(i) : base.get(i - n).add(sweep));
    }
    java::ArrayList<java::ArrayList<int> > loops;
    java::ArrayList<int> bottom;
    java::ArrayList<int> top;
    for ( int i = 0; i < n; i++ ) {
        bottom.add(n - 1 - i);
        top.add(n + i);
    }
    loops.add(bottom);
    loops.add(top);
    for ( int i = 0; i < n; i++ ) {
        const int next = (i + 1) % n;
        java::ArrayList<int> side;
        side.add(i);
        side.add(next);
        side.add(n + next);
        side.add(n + i);
        loops.add(side);
    }
    return addModule(model, pictureId, corners, loops, pointIds, outSolidIds);
}

SketchpadResult
SketchpadSolidBuilder::addBox(SketchpadModel &model, int pictureId, const Vector3Dd &low, const Vector3Dd &high,
    java::ArrayList<int> &pointIds, java::ArrayList<int> &outSolidIds)
{
    java::ArrayList<Vector3Dd> base;
    base.add(low);
    base.add(Vector3Dd(high.x(), low.y(), low.z()));
    base.add(Vector3Dd(high.x(), high.y(), low.z()));
    base.add(Vector3Dd(low.x(), high.y(), low.z()));
    java::ArrayList<Vector3Dd> corners = base;
    for ( long i = 0; i < 4; i++ ) {
        // The height as it was given: the modules above have the same number
        corners.add(base.get(i).withZ(high.z()));
    }
    static const int FACES[6][4] = {{3, 2, 1, 0}, {4, 5, 6, 7}, {0, 1, 5, 4}, {1, 2, 6, 5}, {2, 3, 7, 6},
        {3, 0, 4, 7}};
    java::ArrayList<java::ArrayList<int> > loops;
    for ( int i = 0; i < 6; i++ ) {
        java::ArrayList<int> loop;
        for ( int j = 0; j < 4; j++ ) {
            loop.add(FACES[i][j]);
        }
        loops.add(loop);
    }
    return addModule(model, pictureId, corners, loops, pointIds, outSolidIds);
}

SketchpadResult
SketchpadSolidBuilder::createBox(SketchpadModel &model, int pictureId, const Vector3Dd &base, double width,
    double depth, double height)
{
    if ( !arePositive(width, depth, height) ) {
        return badSize();
    }
    java::ArrayList<int> points;
    java::ArrayList<int> solids;
    return addBox(model, pictureId, base.add(Vector3Dd(-0.5 * width, -0.5 * depth, 0)),
        base.add(Vector3Dd(0.5 * width, 0.5 * depth, height)), points, solids);
}

static java::ArrayList<Vector3Dd>
regularPolygon(const Vector3Dd &middle, int sides, double radius)
{
    java::ArrayList<Vector3Dd> polygon;
    for ( int i = 0; i < sides; i++ ) {
        const double angle = -0.5 * java::Math::PI + java::Math::PI * (2 * i - 1) / sides;
        polygon.add(middle.add(Vector3Dd(radius * std::cos(angle), radius * std::sin(angle), 0)));
    }
    return polygon;
}

SketchpadResult
SketchpadSolidBuilder::createPrism(SketchpadModel &model, int pictureId, const Vector3Dd &base, int sides,
    double radius, double height)
{
    if ( !arePositive(radius, height, 1.0) || sides < 3 || sides > MAXIMUM_SIDES ) {
        return badSize();
    }
    return createPrism(model, pictureId, regularPolygon(base, sides, radius), Vector3Dd(0, 0, height));
}

SketchpadResult
SketchpadSolidBuilder::createPrism(SketchpadModel &model, int pictureId, const java::ArrayList<Vector3Dd> &polygon,
    const Vector3Dd &sweep)
{
    java::ArrayList<int> points;
    java::ArrayList<int> solids;
    return addPrism(model, pictureId, polygon, sweep, points, solids);
}

SketchpadResult
SketchpadSolidBuilder::createPyramid(SketchpadModel &model, int pictureId, const Vector3Dd &base, int sides,
    double radius, double height)
{
    if ( !arePositive(radius, height, 1.0) || sides < 3 || sides > MAXIMUM_SIDES ) {
        return badSize();
    }
    java::ArrayList<Vector3Dd> corners = regularPolygon(base, sides, radius);
    corners.add(base.add(Vector3Dd(0, 0, height)));
    java::ArrayList<java::ArrayList<int> > loops;
    java::ArrayList<int> bottom;
    for ( int i = 0; i < sides; i++ ) {
        bottom.add(sides - 1 - i);
        java::ArrayList<int> side;
        side.add(i);
        side.add((i + 1) % sides);
        side.add(sides);
        loops.add(side);
    }
    loops.add(bottom);
    java::ArrayList<int> points;
    java::ArrayList<int> solids;
    return addModule(model, pictureId, corners, loops, points, solids);
}

SketchpadResult
SketchpadSolidBuilder::createWedge(SketchpadModel &model, int pictureId, const Vector3Dd &base, double width,
    double depth, double height)
{
    if ( !arePositive(width, depth, height) ) {
        return badSize();
    }
    java::ArrayList<Vector3Dd> profile;
    profile.add(base.add(Vector3Dd(-0.5 * width, -0.5 * depth, 0)));
    profile.add(base.add(Vector3Dd(0.5 * width, -0.5 * depth, 0)));
    profile.add(base.add(Vector3Dd(0.5 * width, -0.5 * depth, height)));
    return createPrism(model, pictureId, profile, Vector3Dd(0, depth, 0));
}

SketchpadResult
SketchpadSolidBuilder::createChair(SketchpadModel &model, int pictureId, const Vector3Dd &base, double width,
    double depth, double seatHeight, double height, java::ArrayList<int> &outSolidIds)
{
    outSolidIds.clear();
    if ( !arePositive(width, depth, seatHeight) || !(height > seatHeight) || !std::isfinite(height) ) {
        return badSize();
    }
    const double x0 = base.x() - 0.5 * width;
    const double x1 = base.x() + 0.5 * width;
    const double y0 = base.y() - 0.5 * depth;
    const double y1 = base.y() + 0.5 * depth;
    const double leg = 0.12 * java::Math::min(width, depth);
    const double top = base.z() + seatHeight;
    const double under = top - java::Math::min(leg, 0.5 * seatHeight);
    java::ArrayList<int> points;

    SketchpadResult result = addBox(model, pictureId, Vector3Dd(x0, y0, under), Vector3Dd(x1, y1, top), points,
        outSolidIds);
    if ( result.isOk() ) {
        result = addBox(model, pictureId, Vector3Dd(x0, y1 - leg, top), Vector3Dd(x1, y1, base.z() + height),
            points, outSolidIds);
    }
    for ( int i = 0; i < 4 && result.isOk(); i++ ) {
        const double x = i % 2 == 0 ? x0 : x1 - leg;
        const double y = i < 2 ? y0 : y1 - leg;
        result = addBox(model, pictureId, Vector3Dd(x, y, base.z()),
            Vector3Dd(i % 2 == 0 ? x0 + leg : x1, i < 2 ? y0 + leg : y1, under), points, outSolidIds);
    }
    return result.isOk() ? SketchpadResult::success(outSolidIds.get(0L)) : result;
}

SketchpadResult
SketchpadSolidBuilder::createHouse(SketchpadModel &model, int pictureId, const Vector3Dd &base, double width,
    double depth, double wallHeight, double height, java::ArrayList<int> &outSolidIds)
{
    outSolidIds.clear();
    if ( !arePositive(width, depth, wallHeight) || !(height > wallHeight) || !std::isfinite(height) ) {
        return badSize();
    }
    const double x0 = base.x() - 0.5 * width;
    const double x1 = base.x() + 0.5 * width;
    const double y0 = base.y() - 0.5 * depth;
    const double y1 = base.y() + 0.5 * depth;
    const double eaves = base.z() + wallHeight;
    java::ArrayList<int> points;
    SketchpadResult result = addBox(model, pictureId, Vector3Dd(x0, y0, base.z()), Vector3Dd(x1, y1, eaves), points,
        outSolidIds);
    if ( result.isOk() ) {
        java::ArrayList<Vector3Dd> gable;
        gable.add(Vector3Dd(x0, y0, eaves));
        gable.add(Vector3Dd(x0, y1, eaves));
        gable.add(Vector3Dd(x0, base.y(), base.z() + height));
        result = addPrism(model, pictureId, gable, Vector3Dd(x1 - x0, 0, 0), points, outSolidIds);
    }
    return result.isOk() ? SketchpadResult::success(outSolidIds.get(0L)) : result;
}

SketchpadResult
SketchpadSolidBuilder::createFace(SketchpadModel &model, int pictureId, const java::ArrayList<int> &pointIds,
    SketchpadSolidCheck &outCheck)
{
    SketchpadPolyhedron face;
    java::ArrayList<int> loop;
    outCheck = SketchpadSolidCheck();
    if ( model.getPicture(pictureId) == nullptr || !model.getPicture(pictureId)->isThreeDimensional() ) {
        return SketchpadResult::failure(SketchpadResult::INCOMPATIBLE, "a face needs a three-dimensional picture");
    }
    for ( long i = 0; i < pointIds.size(); i++ ) {
        const int pointId = pointIds.get(i);
        if ( !model.isKind(pointId, K::POINT3) || model.get(pointId)->getPictureId() != pictureId ) {
            outCheck = SketchpadSolidCheck(SketchpadSolidProblem::UNKNOWN_ENTITY,
                java::String("there is no point in space of this picture with the id ") +
                java::String::valueOf(pointId));
            return outCheck.toResult();
        }
        const long known = face.getPointIds().indexOf(pointId);
        const SketchpadEntity &point = *model.get(pointId);
        loop.add(known >= 0 ? static_cast<int>(known) :
            face.addPoint(pointId, Vector3Dd(point.getValue(0), point.getValue(1), point.getValue(2))));
    }
    face.addFace(0, loop);
    face.complete();
    outCheck = SketchpadSolidValidator::checkFace(face, 0);
    if ( !outCheck.isOk() ) {
        return outCheck.toResult();
    }
    for ( long i = 0; i < pointIds.size(); i++ ) {
        const int from = pointIds.get(i);
        const int to = pointIds.get((i + 1) % pointIds.size());
        if ( SketchpadSolidScene::findLine(model, from, to) == 0 ) {
            model.addLine3(pictureId, from, to);
        }
    }
    return SketchpadResult::success(model.addFace3(pictureId, pointIds));
}

SketchpadResult
SketchpadSolidBuilder::createSolid(SketchpadModel &model, int pictureId, const java::ArrayList<int> &faceIds,
    bool correctOrientation, SketchpadSolidCheck &outCheck)
{
    if ( model.getPicture(pictureId) == nullptr || !model.getPicture(pictureId)->isThreeDimensional() ) {
        outCheck = SketchpadSolidCheck();
        return SketchpadResult::failure(SketchpadResult::INCOMPATIBLE, "a solid needs a three-dimensional picture");
    }
    SketchpadPolyhedron solid;
    outCheck = SketchpadSolidScene::readFaces(model, faceIds, SketchpadTransform3D(), solid);
    for ( long i = 0; i < faceIds.size() && outCheck.isOk(); i++ ) {
        if ( model.get(faceIds.get(i))->getPictureId() != pictureId ) {
            outCheck = SketchpadSolidCheck(SketchpadSolidProblem::UNKNOWN_ENTITY,
                java::String("other picture has the face ") + java::String::valueOf(faceIds.get(i)));
        }
    }
    if ( outCheck.isOk() ) {
        outCheck = SketchpadSolidValidator::check(solid);
    }
    java::ArrayList<int> reversed;
    if ( outCheck.isCorrectable() && correctOrientation && SketchpadSolidValidator::orient(solid, reversed) ) {
        outCheck = SketchpadSolidCheck();
    }
    if ( !outCheck.isOk() ) {
        return outCheck.toResult();
    }

    java::ArrayList<int> finalIds = faceIds;
    for ( long i = 0; i < reversed.size(); i++ ) {
        const int place = reversed.get(i);
        const int faceId = faceIds.get(place);
        java::ArrayList<int> loop;
        for ( long j = model.get(faceId)->getReferences().size() - 1; j >= 0; j-- ) {
            loop.add(model.get(faceId)->getReferences().get(j));
        }
        bool shared = false;
        for ( long j = 0; j < model.get(faceId)->getDependents().size(); j++ ) {
            shared = shared || model.isKind(model.get(faceId)->getDependents().get(j), K::SOLID3);
        }
        if ( shared ) {
            finalIds.set(place, model.addFace3(pictureId, loop));
        }
        else {
            // The same points: their dependents do not change
            model.get(faceId)->getReferences() = loop;
            model.touchStructure();
        }
    }
    for ( long i = 0; i < solid.getEdges().size(); i++ ) {
        const SketchpadSolidEdge &edge = solid.getEdges().get(i);
        if ( edge.getLineId() == 0 ) {
            model.addLine3(pictureId, solid.getPointIds().get(edge.getStart()),
                solid.getPointIds().get(edge.getEnd()));
        }
    }
    return SketchpadResult::success(model.addSolid3(pictureId, finalIds));
}

SketchpadSolidCheck
SketchpadSolidBuilder::check(const SketchpadModel &model, int solidId, bool convexNeeded)
{
    SketchpadPolyhedron solid;
    SketchpadSolidCheck result = SketchpadSolidScene::read(model, solidId, SketchpadTransform3D(), solid);
    if ( result.isOk() ) {
        result = SketchpadSolidValidator::check(solid);
    }
    if ( result.isOk() && convexNeeded ) {
        result = SketchpadSolidValidator::checkConvex(solid);
    }
    result.setSolidId(solidId);
    return result;
}
