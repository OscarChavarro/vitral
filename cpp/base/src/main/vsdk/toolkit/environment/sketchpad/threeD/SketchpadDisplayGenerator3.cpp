#include <cmath>

#include "java/lang/Math.h"

#include "vsdk/toolkit/environment/sketchpad/constraints/SketchpadConstraintCatalog.h"
#include "vsdk/toolkit/environment/sketchpad/display/SketchpadDisplayGenerator.h"
#include "vsdk/toolkit/environment/sketchpad/model/SketchpadModel.h"
#include "vsdk/toolkit/environment/sketchpad/threeD/SketchpadBounds3.h"
#include "vsdk/toolkit/environment/sketchpad/threeD/SketchpadDisplayGenerator3.h"
#include "vsdk/toolkit/environment/sketchpad/threeD/SketchpadSegment3.h"
#include "vsdk/toolkit/environment/sketchpad/threeD/SketchpadVisibility3.h"

typedef SketchpadEntityKind K;
typedef SketchpadConstraintType T;

// As those of the flat pictures
static const double CONSTRUCTION_INTENSITY = 0.45;
static const double GLYPH_INTENSITY = 0.7;
static const double SEPARATOR_INTENSITY = 0.3;
static const int MAXIMUM_DEPTH = 64;
static const double GLYPH_RADIUS = SketchpadDisplayGenerator::GLYPH_RADIUS;
static const double POINT_MARK = SketchpadDisplayGenerator::POINT_MARK;

static Vector3Dd
getPosition(const SketchpadEntity &entity)
{
    return Vector3Dd(entity.getValue(0), entity.getValue(1), entity.getValue(2));
}

SketchpadDisplayGenerator3::SketchpadDisplayGenerator3(const SketchpadModel &inModel,
    const SketchpadViewSet3 &inViewSet, const SketchpadDisplayOptions &inOptions,
    const java::ArrayList<int> &inMoving, SketchpadVisibility3 *inVisibilityRef, SketchpadDisplayFile &outFile)
    : model(inModel), viewSet(inViewSet), options(inOptions), moving(inMoving), visibilityRef(inVisibilityRef),
      file(outFile), builder(&outFile, inOptions), kind(0), centerX(0.0), centerY(0.0), half(1.0),
      linesAreClassified(false)
{
}

void
SketchpadDisplayGenerator3::generate(int pictureId)
{
    file.clear();
    if ( viewSet.getLayout() == SketchpadViewSet3::FOUR_VIEWS ) {
        builder.setTags(0, -1, SketchpadStrokeClass::FRAME, SEPARATOR_INTENSITY, false);
        builder.addLine(-1.0, 0.0, 1.0, 0.0);
        builder.addLine(0.0, -1.0, 0.0, 1.0);
    }
    for ( kind = 0; kind < SketchpadView3::COUNT; kind++ ) {
        if ( viewSet.isShown(kind) ) {
            viewSet.getViewport(kind, centerX, centerY, half);
            builder.setView(kind, centerX - half, centerY - half, centerX + half, centerY + half);
            drawView(pictureId);
        }
    }
    builder.finish();
}

void
SketchpadDisplayGenerator3::drawView(int pictureId)
{
    linesAreClassified = false;
    glyphCenters.clear();
    if ( viewSet.getPresentation(kind) != SketchpadPresentation3::WIREFRAME && visibilityRef != nullptr ) {
        drawSegments(pictureId);
    }
    drawPicture(pictureId, SketchpadTransform3D(), -1, false, 1.0);
    const SketchpadPicture *pictureRef = model.getPicture(pictureId);
    for ( long i = 0; options.isShowingConstraints() && pictureRef != nullptr &&
        i < pictureRef->getEntities().size(); i++ ) {
        const SketchpadEntity &entity = *model.get(pictureRef->getEntities().get(i));
        if ( entity.getKind() == K::CONSTRAINT ) {
            drawConstraint(entity);
        }
    }
}

bool
SketchpadDisplayGenerator3::toScope(const Vector3Dd &point, double &outX, double &outY, double &outDepth) const
{
    const SketchpadView3 &view = viewSet.getView(kind);
    double u;
    double v;
    if ( !view.project(point, u, v, outDepth) ) {
        return false;
    }
    outX = centerX + u * half;
    outY = centerY + v * half;
    outDepth = view.toImageDepth(outDepth);
    return true;
}

bool
SketchpadDisplayGenerator3::isInView(double x, double y) const
{
    return java::Math::abs(x - centerX) <= half && java::Math::abs(y - centerY) <= half;
}

// The part of the line that is in front of the eye
void
SketchpadDisplayGenerator3::addLine(const Vector3Dd &start, const Vector3Dd &end)
{
    double x[2];
    double y[2];
    double depth[2];
    const bool startSeen = toScope(start, x[0], y[0], depth[0]);
    const bool endSeen = toScope(end, x[1], y[1], depth[1]);
    if ( !startSeen && !endSeen ) {
        return;
    }
    if ( !startSeen || !endSeen ) {
        // Without the projection the depth is still the real one
        const double limit = SketchpadView3::NEAR_LIMIT * viewSet.getView(kind).getDistance() * (1.0 + 1e-6);
        const int behind = startSeen ? 1 : 0;
        const double other = viewSet.getView(kind).fromImageDepth(depth[1 - behind]);
        const double t = (limit - depth[behind]) / (other - depth[behind]);
        const Vector3Dd &hidden = startSeen ? end : start;
        const Vector3Dd &seen = startSeen ? start : end;
        if ( !toScope(hidden.add(seen.subtract(hidden).multiply(t)), x[behind], y[behind], depth[behind]) ) {
            return;
        }
    }
    builder.addLine(x[0], y[0], x[1], y[1], depth[0], depth[1]);
}

void
SketchpadDisplayGenerator3::addBox(const Vector3Dd &minimum, const Vector3Dd &maximum,
    const SketchpadTransform3D &transform)
{
    Vector3Dd corners[8];
    for ( int i = 0; i < 8; i++ ) {
        corners[i] = transform.transform((i & 1) != 0 ? maximum.x() : minimum.x(),
            (i & 2) != 0 ? maximum.y() : minimum.y(), (i & 4) != 0 ? maximum.z() : minimum.z());
    }
    for ( int i = 0; i < 8; i++ ) {
        for ( int bit = 1; bit < 8; bit *= 2 ) {
            if ( (i & bit) == 0 ) {
                addLine(corners[i], corners[i | bit]);
            }
        }
    }
}

bool
SketchpadDisplayGenerator3::isMoving(const SketchpadEntity &entity) const
{
    if ( moving.isEmpty() ) {
        return false;
    }
    if ( moving.contains(entity.getId()) ) {
        return true;
    }
    for ( long i = 0; i < entity.getReferences().size(); i++ ) {
        if ( moving.contains(entity.getReferences().get(i)) ) {
            return true;
        }
    }
    return false;
}

bool
SketchpadDisplayGenerator3::isHidden(const SketchpadEntity &entity) const
{
    return entity.getVisibility() == SketchpadVisibility::HIDDEN ||
        (entity.getVisibility() == SketchpadVisibility::CONSTRUCTION && !options.isShowingConstruction());
}

// @return the intensity of the entity
double
SketchpadDisplayGenerator3::tagEntity(const SketchpadEntity &entity, int pathNode, double intensity,
    bool entityMoving)
{
    const bool construction = entity.getVisibility() == SketchpadVisibility::CONSTRUCTION;
    const double brightness = construction ? CONSTRUCTION_INTENSITY : intensity;
    builder.setTags(entity.getId(), pathNode, construction ? SketchpadStrokeClass::CONSTRUCTION :
        SketchpadStrokeClass::NORMAL, brightness, entityMoving);
    return brightness;
}

int
SketchpadDisplayGenerator3::findPathNode(const java::ArrayList<int> &path)
{
    int node = -1;
    for ( long i = 0; i < path.size(); i++ ) {
        node = file.findOrAddPathNode(path.get(i), node);
    }
    return node;
}

// The lines as the solids leave them
void
SketchpadDisplayGenerator3::drawSegments(int pictureId)
{
    java::ArrayList<SketchpadSegment3> segments;
    linesAreClassified = visibilityRef->classify(model, pictureId, viewSet.getView(kind), segments);
    const bool dashed = viewSet.getPresentation(kind) == SketchpadPresentation3::DASHED_HIDDEN;
    for ( long i = 0; linesAreClassified && i < segments.size(); i++ ) {
        const SketchpadSegment3 &segment = segments.get(i);
        const SketchpadEntity *entityRef = model.get(segment.getEntityId());
        const java::ArrayList<int> &path = segment.getPath();
        bool skipped = entityRef == nullptr || isHidden(*entityRef) ||
            (!path.isEmpty() && !options.isExpandingInstances());
        double intensity = 1.0;
        for ( long j = 0; j < path.size() && !skipped; j++ ) {
            const SketchpadEntity *instanceRef = model.get(path.get(j));
            skipped = instanceRef == nullptr || isHidden(*instanceRef);
            if ( !skipped && instanceRef->getVisibility() == SketchpadVisibility::CONSTRUCTION ) {
                intensity = CONSTRUCTION_INTENSITY;
            }
        }
        if ( skipped ) {
            continue;
        }
        const bool segmentMoving = isMoving(path.isEmpty() ? *entityRef : *model.get(path.get(0)));
        const int node = findPathNode(path);
        intensity = tagEntity(*entityRef, node, intensity, segmentMoving);
        if ( !segment.isVisible() ) {
            builder.setTags(entityRef->getId(), node, SketchpadStrokeClass::HIDDEN, intensity, segmentMoving);
            builder.setPickOnly(!dashed);
        }
        addLine(segment.getStart(), segment.getEnd());
        builder.setPickOnly(false);
    }
}

void
SketchpadDisplayGenerator3::drawPicture(int pictureId, const SketchpadTransform3D &transform, int pathNode,
    bool pictureMoving, double intensity)
{
    const SketchpadPicture *pictureRef = model.getPicture(pictureId);
    if ( pictureRef == nullptr ) {
        return;
    }
    pictureStack.add(pictureId);
    const java::ArrayList<int> &own = pictureRef->getEntities();
    for ( long i = 0; i < own.size(); i++ ) {
        const SketchpadEntity &entity = *model.get(own.get(i));
        if ( isHidden(entity) ) {
            continue;
        }
        if ( builder.isFull() ) {
            file.setTruncated(true);
            break;
        }
        const bool entityMoving = pictureMoving || (pathNode < 0 && isMoving(entity));
        const double brightness = tagEntity(entity, pathNode, intensity, entityMoving);
        switch ( entity.getKind() ) {
          case K::POINT3:
            drawPoint(entity, transform, pathNode, entityMoving);
            break;
          case K::LINE3:
            if ( !linesAreClassified ) {
                const SketchpadEntity &start = *model.get(entity.getReference(0));
                const SketchpadEntity &end = *model.get(entity.getReference(1));
                addLine(transform.transform(start.getValue(0), start.getValue(1), start.getValue(2)),
                    transform.transform(end.getValue(0), end.getValue(1), end.getValue(2)));
            }
            break;
          case K::FACE3:
            if ( !linesAreClassified ) {
                drawFace(entity, transform);
            }
            break;
          case K::INSTANCE3:
            drawInstance(entity, transform, pathNode, entityMoving, brightness);
            break;
          case K::SCALAR:
            if ( pathNode < 0 ) {
                drawNumber(entity, brightness);
            }
            break;
          default:
            break;
        }
    }
    pictureStack.remove(pictureStack.size() - 1);
}

// The sides that no line and no older face draws
void
SketchpadDisplayGenerator3::drawFace(const SketchpadEntity &face, const SketchpadTransform3D &transform)
{
    const int count = static_cast<int>(face.getReferences().size());
    for ( int i = 0; i < count; i++ ) {
        const SketchpadEntity &start = *model.get(face.getReference(i));
        const SketchpadEntity &end = *model.get(face.getReference((i + 1) % count));
        bool drawn = false;
        for ( long j = 0; j < start.getDependents().size() && !drawn; j++ ) {
            const SketchpadEntity &other = *model.get(start.getDependents().get(j));
            if ( isHidden(other) || (other.getKind() != K::LINE3 &&
                (other.getKind() != K::FACE3 || other.getId() >= face.getId())) ) {
                continue;
            }
            const int size = static_cast<int>(other.getReferences().size());
            for ( int k = 0; k < size && !drawn; k++ ) {
                const int a = other.getReference(k);
                const int b = other.getReference((k + 1) % size);
                drawn = (a == start.getId() && b == end.getId()) || (a == end.getId() && b == start.getId());
            }
        }
        if ( !drawn ) {
            addLine(transform.transform(start.getValue(0), start.getValue(1), start.getValue(2)),
                transform.transform(end.getValue(0), end.getValue(1), end.getValue(2)));
        }
    }
}

void
SketchpadDisplayGenerator3::drawInstance(const SketchpadEntity &instance, const SketchpadTransform3D &transform,
    int pathNode, bool instanceMoving, double intensity)
{
    const int masterId = instance.getMasterPictureId();
    const SketchpadPicture *masterRef = model.getPicture(masterId);
    const SketchpadTransform3D inner = transform.compose(SketchpadTransform3D(instance));
    const bool empty = masterRef == nullptr || masterRef->getEntities().isEmpty();
    if ( options.isExpandingInstances() && !empty ) {
        // A picture inside itself is drawn once
        if ( !pictureStack.contains(masterId) && pictureStack.size() < MAXIMUM_DEPTH ) {
            drawPicture(masterId, inner, file.addPathNode(instance.getId(), pathNode), instanceMoving, intensity);
        }
        return;
    }
    const SketchpadBounds3 bounds(model, masterId);
    builder.setTags(instance.getId(), pathNode, SketchpadStrokeClass::FRAME, intensity, instanceMoving);
    if ( bounds.isEmpty() ) {
        addBox(Vector3Dd(-1, -1, -1), Vector3Dd(1, 1, 1), inner);
    }
    else {
        addBox(bounds.getMinimum(), bounds.getMaximum(), inner);
    }
}

void
SketchpadDisplayGenerator3::drawPoint(const SketchpadEntity &point, const SketchpadTransform3D &transform,
    int pathNode, bool pointMoving)
{
    double x;
    double y;
    double depth;
    if ( !toScope(transform.transform(point.getValue(0), point.getValue(1), point.getValue(2)), x, y, depth) ||
        !isInView(x, y) ) {
        return;
    }
    const bool own = pathNode < 0;
    if ( own && !pointMoving ) {
        file.getPoints().add(SketchpadPointTag(x, y, point.getId(), kind, depth));
    }
    builder.setDepth(depth);
    if ( own && options.isShowingConstraints() && model.isAttacher(point.getId()) ) {
        builder.addMark(x, y, 1.6 * POINT_MARK, true);
    }
    if ( own && point.isFixed() ) {
        builder.addMark(x, y - 2.0 * POINT_MARK, POINT_MARK, false);
    }
    // The end of a line is seen by the line
    for ( long i = 0; i < point.getDependents().size(); i++ ) {
        const SketchpadEntity &dependent = *model.get(point.getDependents().get(i));
        if ( dependent.getKind() == K::LINE3 || dependent.getKind() == K::FACE3 ||
            (dependent.getKind() == K::CONSTRAINT && dependent.isAutomatic() &&
                dependent.getConstraintType() == T::INSTANCE_POINT3) ) {
            return;
        }
    }
    if ( own || point.getDependents().isEmpty() ) {
        builder.addMark(x, y, POINT_MARK, false);
    }
}

bool
SketchpadDisplayGenerator3::findAnchor(const SketchpadModel &model, int id, Vector3Dd &outPosition)
{
    const SketchpadEntity &entity = *model.get(id);
    if ( entity.getKind() == K::POINT3 || entity.getKind() == K::INSTANCE3 ) {
        outPosition = getPosition(entity);
        return true;
    }
    if ( entity.getKind() != K::SCALAR ) {
        return false;
    }
    for ( long i = 0; i < entity.getDependents().size(); i++ ) {
        const SketchpadEntity &dependent = *model.get(entity.getDependents().get(i));
        if ( dependent.getKind() == K::CONSTRAINT && dependent.getConstraintType() == T::SCALAR_DISTANCE3 &&
            model.isKind(dependent.getReference(1), K::POINT3) &&
            model.isKind(dependent.getReference(2), K::POINT3) ) {
            outPosition = getPosition(*model.get(dependent.getReference(1))).midpoint(
                getPosition(*model.get(dependent.getReference(2))));
            return true;
        }
    }
    return false;
}

// A distance is written over the middle of its points
void
SketchpadDisplayGenerator3::drawNumber(const SketchpadEntity &scalar, double intensity)
{
    Vector3Dd anchor;
    double x;
    double y;
    double depth;
    if ( !findAnchor(model, scalar.getId(), anchor) || !toScope(anchor, x, y, depth) || !isInView(x, y) ) {
        return;
    }
    builder.setTags(scalar.getId(), -1, SketchpadStrokeClass::TEXT, intensity, false);
    builder.setDepth(depth);
    builder.addText(SketchpadDisplayGenerator::formatNumber(scalar.getValue(0), options.isShowingDecimals()), 1.0,
        0.0, x, y + 2.0 * GLYPH_RADIUS, GLYPH_RADIUS);
}

void
SketchpadDisplayGenerator3::drawConstraint(const SketchpadEntity &constraint)
{
    // As in the flat pictures, in the middle of its variables
    Vector3Dd middle;
    java::ArrayList<Vector3Dd> anchors;
    for ( int i = 0; i < constraint.getReferences().size(); i++ ) {
        Vector3Dd anchor;
        if ( model.get(constraint.getReference(i))->getPictureId() == constraint.getPictureId() &&
            findAnchor(model, constraint.getReference(i), anchor) ) {
            anchors.add(anchor);
            middle = middle.add(anchor);
        }
    }
    double x;
    double y;
    double depth;
    if ( anchors.isEmpty() || !toScope(middle.multiply(1.0 / anchors.size()), x, y, depth) || !isInView(x, y) ) {
        return;
    }
    for ( long i = 0; i < glyphCenters.size(); i += 2 ) {
        if ( java::Math::abs(glyphCenters.get(i) - x) < GLYPH_RADIUS &&
            java::Math::abs(glyphCenters.get(i + 1) - y) < GLYPH_RADIUS ) {
            x += 2.2 * GLYPH_RADIUS;
            i = -2;
        }
    }
    glyphCenters.add(x);
    glyphCenters.add(y);
    builder.setTags(constraint.getId(), -1, SketchpadStrokeClass::GLYPH, GLYPH_INTENSITY, isMoving(constraint));
    builder.setDepth(depth);
    builder.addArc(x, y, GLYPH_RADIUS, 0.0, 2.0 * java::Math::PI);
    const char letter[2] = {SketchpadConstraintCatalog::get(constraint.getConstraintType()).glyph, '\0'};
    builder.addText(letter, 1.0, 0.0, x, y, 1.1 * GLYPH_RADIUS);
    for ( long i = 0; i < anchors.size(); i++ ) {
        double endX;
        double endY;
        double endDepth;
        if ( !toScope(anchors.get(i), endX, endY, endDepth) ) {
            continue;
        }
        const double length = std::sqrt((endX - x) * (endX - x) + (endY - y) * (endY - y));
        if ( length > GLYPH_RADIUS ) {
            const double start = GLYPH_RADIUS / length;
            builder.addLine(x + start * (endX - x), y + start * (endY - y), endX, endY, depth, endDepth);
        }
    }
}
