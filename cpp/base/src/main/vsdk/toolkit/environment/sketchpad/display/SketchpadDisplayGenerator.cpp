#include <cmath>

#include "java/lang/Math.h"

#include "vsdk/toolkit/environment/sketchpad/constraints/SketchpadConstraintCatalog.h"
#include "vsdk/toolkit/environment/sketchpad/display/SketchpadDisplayGenerator.h"
#include "vsdk/toolkit/environment/sketchpad/model/SketchpadModel.h"

typedef SketchpadEntityKind K;

static const double CONSTRUCTION_INTENSITY = 0.45;
static const double GLYPH_INTENSITY = 0.7;
static const int MAXIMUM_DEPTH = 64;
// An instance farther than this many times its size is not looked at
static const double CULLING_FACTOR = 1.5;

SketchpadDisplayGenerator::SketchpadDisplayGenerator(const SketchpadModel &inModel, const SketchpadWindow &inWindow,
    const SketchpadDisplayOptions &inOptions, const java::ArrayList<int> &inMoving, SketchpadDisplayFile &outFile)
    : model(inModel), window(inWindow), options(inOptions), moving(inMoving), file(outFile),
      builder(&outFile, inOptions)
{
}

void
SketchpadDisplayGenerator::generate(const SketchpadModel &model, int pictureId, const SketchpadWindow &window,
    const SketchpadDisplayOptions &options, const java::ArrayList<int> &movingIds, SketchpadDisplayFile &outFile)
{
    SketchpadDisplayGenerator generator(model, window, options, movingIds, outFile);
    generator.generate(pictureId);
}

void
SketchpadDisplayGenerator::generate(int pictureId)
{
    file.clear();
    const double scale = 1.0 / window.getHalfSize();
    drawPicture(pictureId, SketchpadTransform2D(scale, 0.0, -window.getCenterX() * scale,
        -window.getCenterY() * scale), -1, false, 1.0);
    if ( options.isShowingConstraints() && model.getPicture(pictureId) != nullptr ) {
        const SketchpadTransform2D toScope(scale, 0.0, -window.getCenterX() * scale, -window.getCenterY() * scale);
        const java::ArrayList<int> &own = model.getPicture(pictureId)->getEntities();
        for ( long i = 0; i < own.size(); i++ ) {
            const SketchpadEntity &entity = *model.get(own.get(i));
            if ( entity.getKind() == K::CONSTRAINT ) {
                drawConstraint(entity, toScope);
            }
            double x;
            double y;
            if ( entity.getKind() == K::SCALAR && findAnchor(model, entity.getId(), x, y) ) {
                // Under the digits, so that both can be pointed at
                builder.setTags(entity.getId(), -1, SketchpadStrokeClass::GLYPH, GLYPH_INTENSITY, false);
                builder.addText("#", 1.0, 0.0, toScope.transformX(x, y),
                    toScope.transformY(x, y) - 2.0 * GLYPH_RADIUS, GLYPH_RADIUS);
            }
        }
    }
    builder.finish();
}

bool
SketchpadDisplayGenerator::isMoving(const SketchpadEntity &entity) const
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

void
SketchpadDisplayGenerator::drawPoint(const SketchpadEntity &point, const SketchpadTransform2D &toScope,
    int pathNode, bool pointMoving)
{
    const double x = toScope.transformX(point.getX(), point.getY());
    const double y = toScope.transformY(point.getX(), point.getY());
    const bool own = pathNode < 0;
    if ( java::Math::abs(x) > 1.0 || java::Math::abs(y) > 1.0 ) {
        return;
    }
    if ( own && !pointMoving ) {
        file.getPoints().add(SketchpadPointTag(x, y, point.getId()));
    }
    builder.setTags(point.getId(), pathNode, SketchpadStrokeClass::NORMAL, 1.0, pointMoving);
    if ( own && options.isShowingConstraints() && model.isAttacher(point.getId()) ) {
        builder.addMark(x, y, 1.6 * POINT_MARK, true);
    }
    if ( own && point.isFixed() ) {
        builder.addMark(x, y - 2.0 * POINT_MARK, POINT_MARK, false);
    }
    // The end of a line is seen by the line
    for ( long i = 0; i < point.getDependents().size(); i++ ) {
        const SketchpadEntity &dependent = *model.get(point.getDependents().get(i));
        if ( dependent.getKind() == K::LINE || (dependent.getKind() == K::ARC &&
            dependent.getReference(0) != point.getId()) ||
            (dependent.getKind() == K::CONSTRAINT && dependent.isAutomatic() &&
                dependent.getConstraintType() == SketchpadConstraintType::INSTANCE_POINT) ) {
            return;
        }
    }
    if ( own || point.getDependents().isEmpty() ) {
        builder.addMark(x, y, POINT_MARK, false);
    }
}

void
SketchpadDisplayGenerator::drawPicture(int pictureId, const SketchpadTransform2D &toScope, int pathNode,
    bool pictureMoving, double intensity)
{
    const SketchpadPicture *pictureRef = model.getPicture(pictureId);
    if ( pictureRef == nullptr ) {
        return;
    }
    pictureStack.add(pictureId);
    const double scale = std::sqrt(toScope.getScaleSquared());
    const java::ArrayList<int> &own = pictureRef->getEntities();
    for ( long i = 0; i < own.size(); i++ ) {
        const SketchpadEntity &entity = *model.get(own.get(i));
        if ( entity.getVisibility() == SketchpadVisibility::HIDDEN ||
            (entity.getVisibility() == SketchpadVisibility::CONSTRUCTION && !options.isShowingConstruction()) ) {
            continue;
        }
        if ( builder.isFull() ) {
            file.setTruncated(true);
            break;
        }
        const bool entityMoving = pictureMoving || (pathNode < 0 && isMoving(entity));
        const bool construction = entity.getVisibility() == SketchpadVisibility::CONSTRUCTION;
        const double brightness = construction ? CONSTRUCTION_INTENSITY : intensity;
        const SketchpadStrokeClass::Value strokeClass = construction ? SketchpadStrokeClass::CONSTRUCTION :
            SketchpadStrokeClass::NORMAL;
        switch ( entity.getKind() ) {
          case K::POINT:
            drawPoint(entity, toScope, pathNode, entityMoving);
            break;
          case K::DUMMY:
            if ( pathNode < 0 ) {
                const double x = toScope.transformX(entity.getX(), entity.getY());
                const double y = toScope.transformY(entity.getX(), entity.getY());
                builder.setTags(entity.getId(), pathNode, SketchpadStrokeClass::GLYPH, 1.0, entityMoving);
                builder.addMark(x, y, 2.0 * POINT_MARK, true);
                if ( !entityMoving ) {
                    file.getPoints().add(SketchpadPointTag(x, y, entity.getId()));
                }
            }
            break;
          case K::LINE: {
            const SketchpadEntity &start = *model.get(entity.getReference(0));
            const SketchpadEntity &end = *model.get(entity.getReference(1));
            builder.setTags(entity.getId(), pathNode, strokeClass, brightness, entityMoving);
            builder.addLine(toScope.transformX(start.getX(), start.getY()),
                toScope.transformY(start.getX(), start.getY()), toScope.transformX(end.getX(), end.getY()),
                toScope.transformY(end.getX(), end.getY()));
            break;
          }
          case K::ARC: {
            const SketchpadEntity &center = *model.get(entity.getReference(0));
            const SketchpadEntity &start = *model.get(entity.getReference(1));
            const double centerX = toScope.transformX(center.getX(), center.getY());
            const double centerY = toScope.transformY(center.getX(), center.getY());
            builder.setTags(entity.getId(), pathNode, strokeClass, brightness, entityMoving);
            builder.addArc(centerX, centerY, entity.getRadius() * scale,
                std::atan2(toScope.transformY(start.getX(), start.getY()) - centerY,
                    toScope.transformX(start.getX(), start.getY()) - centerX), entity.getSweep());
            break;
          }
          case K::TEXT:
          case K::DIGITS: {
            const double size = entity.getSize();
            if ( size <= 0.0 ) {
                break;
            }
            const double a = (toScope.getScaledCosine() * entity.getValue(0) - toScope.getScaledSine() * entity.getValue(1)) /
                (scale * size);
            const double b = (toScope.getScaledCosine() * entity.getValue(1) + toScope.getScaledSine() * entity.getValue(0)) /
                (scale * size);
            builder.setTags(entity.getId(), pathNode, SketchpadStrokeClass::TEXT, brightness, entityMoving);
            builder.addText(entity.getKind() == K::TEXT ? entity.getText() :
                formatNumber(model.get(entity.getReference(0))->getValue(0), options.isShowingDecimals()), a, b,
                toScope.transformX(entity.getX(), entity.getY()), toScope.transformY(entity.getX(), entity.getY()),
                size * scale);
            break;
          }
          case K::INSTANCE:
            drawInstance(entity, toScope, pathNode, entityMoving, brightness);
            break;
          default:
            break;
        }
    }
    pictureStack.remove(pictureStack.size() - 1);
}

void
SketchpadDisplayGenerator::drawInstance(const SketchpadEntity &instance, const SketchpadTransform2D &toScope,
    int pathNode, bool instanceMoving, double intensity)
{
    const double scale = std::sqrt(toScope.getScaleSquared());
    const double half = instance.getSize() * scale;
    const double x = toScope.transformX(instance.getX(), instance.getY());
    const double y = toScope.transformY(instance.getX(), instance.getY());
    const int masterId = instance.getMasterPictureId();
    const SketchpadPicture *masterRef = model.getPicture(masterId);
    // The corner of the square of the master is at 1.41 times the size, but a
    // master that grew after its first use may be greater
    const double reach = 1.0 + CULLING_FACTOR * half;
    if ( (java::Math::abs(x) > reach || java::Math::abs(y) > reach) && half < 1e6 ) {
        double minX;
        double minY;
        double maxX;
        double maxY;
        if ( masterRef == nullptr || !model.getBounds(masterId, minX, minY, maxX, maxY) ) {
            return;
        }
        const double extent = java::Math::max(java::Math::max(java::Math::abs(minX), java::Math::abs(maxX)),
            java::Math::max(java::Math::abs(minY), java::Math::abs(maxY)));
        const double grown = masterRef->getNaturalSize() > 0.0 ? extent / masterRef->getNaturalSize() : 1.0;
        if ( java::Math::abs(x) > 1.0 + CULLING_FACTOR * half * grown ||
            java::Math::abs(y) > 1.0 + CULLING_FACTOR * half * grown ) {
            return;
        }
    }
    const int node = file.addPathNode(instance.getId(), pathNode);
    const bool recursive = pictureStack.contains(masterId) || pictureStack.size() >= MAXIMUM_DEPTH;
    const bool empty = masterRef == nullptr || masterRef->getEntities().isEmpty();
    if ( options.isExpandingInstances() && !recursive && !empty ) {
        drawPicture(masterId, toScope.compose(model.getInstanceTransform(instance)), node, instanceMoving,
            intensity);
        return;
    }
    if ( recursive && options.isExpandingInstances() ) {
        return;
    }
    const SketchpadTransform2D frame = toScope.compose(SketchpadTransform2D(instance.getValue(0),
        instance.getValue(1), instance.getX(), instance.getY()));
    static const double CORNERS[5][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}, {-1, -1}};
    builder.setTags(instance.getId(), pathNode, SketchpadStrokeClass::FRAME, intensity, instanceMoving);
    for ( int i = 0; i < 4; i++ ) {
        builder.addLine(frame.transformX(CORNERS[i][0], CORNERS[i][1]), frame.transformY(CORNERS[i][0],
            CORNERS[i][1]), frame.transformX(CORNERS[i + 1][0], CORNERS[i + 1][1]),
            frame.transformY(CORNERS[i + 1][0], CORNERS[i + 1][1]));
    }
}

bool
SketchpadDisplayGenerator::findAnchor(const SketchpadModel &model, int id, double &outX, double &outY)
{
    const SketchpadEntity &entity = *model.get(id);
    if ( entity.getKind() != K::SCALAR ) {
        outX = entity.getX();
        outY = entity.getY();
        return !K::is3D(entity.getKind());
    }
    for ( int pass = 0; pass < 2; pass++ ) {
        for ( long i = 0; i < entity.getDependents().size(); i++ ) {
            const SketchpadEntity &dependent = *model.get(entity.getDependents().get(i));
            if ( pass == 0 && dependent.getKind() == K::DIGITS ) {
                outX = dependent.getX();
                outY = dependent.getY();
                return true;
            }
            if ( pass == 1 && dependent.getKind() == K::CONSTRAINT ) {
                double sumX = 0.0;
                double sumY = 0.0;
                int count = 0;
                for ( int j = 0; j < dependent.getReferences().size(); j++ ) {
                    const SketchpadEntity &variable = *model.get(dependent.getReference(j));
                    if ( variable.getKind() != K::SCALAR && !K::is3D(variable.getKind()) ) {
                        sumX += variable.getX();
                        sumY += variable.getY();
                        count++;
                    }
                }
                if ( count > 0 ) {
                    outX = sumX / count;
                    outY = sumY / count;
                    return true;
                }
            }
        }
    }
    return false;
}

bool
SketchpadDisplayGenerator::findGlyphCenter(const SketchpadModel &model, const SketchpadEntity &constraint,
    double &outX, double &outY)
{
    outX = 0.0;
    outY = 0.0;
    int count = 0;
    for ( int i = 0; i < constraint.getReferences().size(); i++ ) {
        const SketchpadEntity &variable = *model.get(constraint.getReference(i));
        double x;
        double y;
        if ( variable.getPictureId() == constraint.getPictureId() && findAnchor(model, variable.getId(), x, y) ) {
            outX += x;
            outY += y;
            count++;
        }
    }
    if ( count == 0 ) {
        return false;
    }
    outX /= count;
    outY /= count;
    return true;
}

void
SketchpadDisplayGenerator::drawConstraint(const SketchpadEntity &constraint, const SketchpadTransform2D &toScope)
{
    double pageX;
    double pageY;
    if ( !findGlyphCenter(model, constraint, pageX, pageY) ) {
        return;
    }
    double x = toScope.transformX(pageX, pageY);
    const double y = toScope.transformY(pageX, pageY);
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
    builder.addArc(x, y, GLYPH_RADIUS, 0.0, 2.0 * java::Math::PI);
    const char letter[2] = {SketchpadConstraintCatalog::get(constraint.getConstraintType()).glyph, '\0'};
    builder.addText(letter, 1.0, 0.0, x, y, 1.1 * GLYPH_RADIUS);
    for ( int i = 0; i < constraint.getReferences().size(); i++ ) {
        double endX;
        double endY;
        if ( model.get(constraint.getReference(i))->getPictureId() != constraint.getPictureId() ||
            !findAnchor(model, constraint.getReference(i), endX, endY) ) {
            continue;
        }
        const double dx = toScope.transformX(endX, endY) - x;
        const double dy = toScope.transformY(endX, endY) - y;
        const double length = std::sqrt(dx * dx + dy * dy);
        if ( length > GLYPH_RADIUS ) {
            const double start = GLYPH_RADIUS / length;
            builder.addLine(x + start * dx, y + start * dy, x + dx, y + dy);
        }
    }
}

java::String
SketchpadDisplayGenerator::formatNumber(double value, bool decimals)
{
    if ( decimals ) {
        return java::String::format("%.3f", java::Math::abs(value) < 0.0005 ? 0.0 : value);
    }
    const double counts = std::floor(java::Math::abs(value) * 1000.0 + 0.5);
    return java::String::format("%s%.0f", value < 0.0 && counts > 0.0 ? "-" : "+",
        java::Math::min(counts, 99999.0));
}
