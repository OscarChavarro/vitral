#include <cmath>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/sketchpad/display/SketchpadDisplayFile.h"
#include "vsdk/toolkit/environment/sketchpad/display/SketchpadPicker.h"
#include "vsdk/toolkit/environment/sketchpad/model/SketchpadModel.h"

typedef SketchpadEntityKind K;

int
SketchpadPicker::toCell(double coordinate)
{
    const int cell = static_cast<int>(std::floor((coordinate + 1.0) * 0.5 * CELLS));
    return java::Math::max(0, java::Math::min(CELLS - 1, cell));
}

// Those that move are not here, and those that are not shown are at the end
const SketchpadStroke &
SketchpadPicker::getStroke(long index) const
{
    return index < fileRef->getMovingStart() ? fileRef->getStrokes().get(index) :
        fileRef->getPickOnly().get(index - fileRef->getMovingStart());
}

// Lists by cell from (cell, element) pairs, by counting
static void
sortByCell(const java::ArrayList<int> &cells, const java::ArrayList<int> &elements, int cellCount,
    java::ArrayList<int> &outStarts, java::ArrayList<int> &outElements)
{
    outStarts.clear();
    outElements.clear();
    for ( int i = 0; i <= cellCount; i++ ) {
        outStarts.add(0);
    }
    for ( long i = 0; i < cells.size(); i++ ) {
        outStarts.get(cells.get(i) + 1)++;
        outElements.add(0);
    }
    for ( int i = 0; i < cellCount; i++ ) {
        outStarts.get(i + 1) += outStarts.get(i);
    }
    java::ArrayList<int> next = outStarts;
    for ( long i = 0; i < cells.size(); i++ ) {
        outElements.set(next.get(cells.get(i))++, elements.get(i));
    }
}

void
SketchpadPicker::build(const SketchpadDisplayFile &file)
{
    fileRef = &file;
    java::ArrayList<int> cells;
    java::ArrayList<int> elements;
    for ( long i = 0; i < file.getMovingStart() + file.getPickOnly().size(); i++ ) {
        const SketchpadStroke &stroke = getStroke(i);
        if ( stroke.getEntityId() == 0 ) {
            continue;
        }
        const int columns[2] = {toCell(java::Math::min(stroke.getStartX(), stroke.getEndX())),
            toCell(java::Math::max(stroke.getStartX(), stroke.getEndX()))};
        const double dx = stroke.getEndX() - stroke.getStartX();
        for ( int column = columns[0]; column <= columns[1]; column++ ) {
            // Rows of the part of the stroke in this column
            double t0 = 0.0;
            double t1 = 1.0;
            if ( columns[0] != columns[1] ) {
                const double left = -1.0 + 2.0 * column / CELLS;
                const double ta = (left - stroke.getStartX()) / dx;
                const double tb = (left + 2.0 / CELLS - stroke.getStartX()) / dx;
                t0 = java::Math::max(0.0, java::Math::min(ta, tb));
                t1 = java::Math::min(1.0, java::Math::max(ta, tb));
            }
            const double ya = stroke.getStartY() + t0 * (stroke.getEndY() - stroke.getStartY());
            const double yb = stroke.getStartY() + t1 * (stroke.getEndY() - stroke.getStartY());
            const int last = toCell(java::Math::max(ya, yb));
            for ( int row = toCell(java::Math::min(ya, yb)); row <= last; row++ ) {
                cells.add(row * CELLS + column);
                elements.add(static_cast<int>(i));
            }
        }
    }
    sortByCell(cells, elements, CELLS * CELLS, strokeStarts, cellStrokes);
    cells.clear();
    elements.clear();
    for ( long i = 0; i < file.getPoints().size(); i++ ) {
        cells.add(toCell(file.getPoints().get(i).getY()) * CELLS + toCell(file.getPoints().get(i).getX()));
        elements.add(static_cast<int>(i));
    }
    sortByCell(cells, elements, CELLS * CELLS, pointStarts, cellPoints);
}

// Two depths, or distances to the pen, that are the same
static const double DEPTH_EPSILON = 1e-9;
// Of the tolerance: nearer than this, two things are at the same place
static const double SAME_PLACE = 0.25;

static int
getPriority(K::Value kind)
{
    switch ( kind ) {
      case K::POINT:
      case K::POINT3:
      case K::DUMMY:
        return 0;
      case K::LINE:
      case K::LINE3:
        return 1;
      case K::ARC:
        return 2;
      case K::CONSTRAINT:
      case K::SCALAR:
        return 3;
      case K::TEXT:
      case K::DIGITS:
        return 4;
      default:
        return 5;
    }
}

static bool
intersect(const SketchpadStroke &a, const SketchpadStroke &b, double &outX, double &outY)
{
    const double ax = a.getEndX() - a.getStartX();
    const double ay = a.getEndY() - a.getStartY();
    const double bx = b.getEndX() - b.getStartX();
    const double by = b.getEndY() - b.getStartY();
    const double determinant = ax * by - ay * bx;
    if ( java::Math::abs(determinant) < 1e-12 ) {
        return false;
    }
    const double cx = b.getStartX() - a.getStartX();
    const double cy = b.getStartY() - a.getStartY();
    const double t = (cx * by - cy * bx) / determinant;
    const double u = (cx * ay - cy * ax) / determinant;
    const double margin = 1e-9;
    if ( t < -margin || t > 1.0 + margin || u < -margin || u > 1.0 + margin ) {
        return false;
    }
    outX = a.getStartX() + t * ax;
    outY = a.getStartY() + t * ay;
    return true;
}

SketchpadPick
SketchpadPicker::pick(const SketchpadModel &model, double x, double y, double tolerance, int view,
    const java::ArrayList<int> *ignoredRef) const
{
    SketchpadPick result;
    result.setPosition(x, y);
    if ( fileRef == nullptr ) {
        return result;
    }
    java::ArrayList<int> ids;
    java::ArrayList<double> distances;
    java::ArrayList<double> xs;
    java::ArrayList<double> ys;
    java::ArrayList<double> depths;
    java::ArrayList<bool> hiddens;
    const double epsilon = view < 0 ? 0.0 : DEPTH_EPSILON;
    // Strokes of lines and arcs near the pen, for the intersections
    java::ArrayList<int> near;
    java::ArrayList<int> visited;
    const int lastRow = toCell(y + tolerance);
    const int lastColumn = toCell(x + tolerance);
    for ( int row = toCell(y - tolerance); row <= lastRow; row++ ) {
        for ( int column = toCell(x - tolerance); column <= lastColumn; column++ ) {
            const int cell = row * CELLS + column;
            const int pointsStart = pointStarts.get(cell);
            const int pointsEnd = pointStarts.get(cell + 1);
            const int strokesEnd = strokeStarts.get(cell + 1);
            for ( int i = pointsStart - pointsEnd; i < strokesEnd - strokeStarts.get(cell); i++ ) {
                int id;
                double nearX;
                double nearY;
                double depth;
                bool hidden = false;
                int strokeIndex = -1;
                if ( i < 0 ) {
                    const SketchpadPointTag &point = fileRef->getPoints().get(cellPoints.get(pointsEnd + i));
                    if ( point.getView() != view ) {
                        continue;
                    }
                    id = point.getEntityId();
                    depth = point.getDepth();
                    nearX = point.getX();
                    nearY = point.getY();
                }
                else {
                    strokeIndex = cellStrokes.get(strokeStarts.get(cell) + i);
                    if ( visited.contains(strokeIndex) ) {
                        continue;
                    }
                    const SketchpadStroke &stroke = getStroke(strokeIndex);
                    if ( stroke.getView() != view ) {
                        continue;
                    }
                    hidden = strokeIndex >= fileRef->getMovingStart() ||
                        stroke.getStrokeClass() == SketchpadStrokeClass::HIDDEN;
                    id = fileRef->getPickedEntity(stroke);
                    const double dx = stroke.getEndX() - stroke.getStartX();
                    const double dy = stroke.getEndY() - stroke.getStartY();
                    const double squared = dx * dx + dy * dy;
                    const double t = squared <= 0.0 ? 0.0 : java::Math::max(0.0, java::Math::min(1.0,
                        ((x - stroke.getStartX()) * dx + (y - stroke.getStartY()) * dy) / squared));
                    nearX = stroke.getStartX() + t * dx;
                    nearY = stroke.getStartY() + t * dy;
                    depth = stroke.getDepth0() + t * (stroke.getDepth1() - stroke.getDepth0());
                }
                const double distance = std::sqrt((nearX - x) * (nearX - x) + (nearY - y) * (nearY - y));
                if ( distance > tolerance || model.get(id) == nullptr ||
                    (ignoredRef != nullptr && ignoredRef->contains(id)) ) {
                    continue;
                }
                const int priority = getPriority(model.get(id)->getKind());
                if ( strokeIndex >= 0 ) {
                    visited.add(strokeIndex);
                    if ( priority == 1 || priority == 2 ) {
                        near.add(strokeIndex);
                    }
                }
                long known = ids.indexOf(id);
                if ( known >= 0 && (distances.get(known) < distance - epsilon ||
                    (distances.get(known) <= distance + epsilon && depths.get(known) <= depth)) ) {
                    continue;
                }
                if ( known >= 0 ) {
                    ids.remove(known);
                    distances.remove(known);
                    xs.remove(known);
                    ys.remove(known);
                    depths.remove(known);
                    hiddens.remove(known);
                }
                long place = 0;
                while ( place < ids.size() ) {
                    const int other = getPriority(model.get(ids.get(place))->getKind());
                    if ( priority < other || (priority == other && (distance < distances.get(place) ||
                        (distance == distances.get(place) && id < ids.get(place)))) ) {
                        break;
                    }
                    place++;
                }
                ids.add(place, id);
                distances.add(place, distance);
                xs.add(place, nearX);
                ys.add(place, nearY);
                depths.add(place, depth);
                hiddens.add(place, hidden);
            }
        }
    }
    if ( ids.isEmpty() ) {
        return result;
    }
    result.setView(view);
    if ( view < 0 ) {
        for ( long i = 0; i < ids.size(); i++ ) {
            result.addCandidate(ids.get(i), xs.get(i), ys.get(i), 0.0, hiddens.get(i));
        }
        result.setDistance(distances.get(0));
        result.choose(0);
    }
    else {
        // Things at the same place are one over the other
        while ( !ids.isEmpty() ) {
            const int priority = getPriority(model.get(ids.get(0))->getKind());
            long first = 0;
            for ( long i = 1; i < ids.size() && getPriority(model.get(ids.get(i))->getKind()) == priority &&
                distances.get(i) <= distances.get(0) + SAME_PLACE * tolerance; i++ ) {
                const double difference = depths.get(i) - depths.get(first);
                if ( hiddens.get(i) != hiddens.get(first) ? hiddens.get(first) : (difference < -DEPTH_EPSILON ||
                    (difference <= DEPTH_EPSILON && ids.get(i) < ids.get(first))) ) {
                    first = i;
                }
            }
            if ( result.getCandidates().isEmpty() ) {
                result.setDistance(distances.get(first));
            }
            result.addCandidate(ids.get(first), xs.get(first), ys.get(first), depths.get(first), hiddens.get(first));
            ids.remove(first);
            distances.remove(first);
            xs.remove(first);
            ys.remove(first);
            depths.remove(first);
            hiddens.remove(first);
        }
        // Lines that cross in the image do not cross in the space
        result.choose(0);
        return result;
    }
    const int best = getPriority(model.get(ids.get(0))->getKind());
    if ( best != 1 && best != 2 ) {
        return result;
    }
    // Over a line: pulled to its intersection with others, when it is near
    result.getCrossed().add(ids.get(0));
    double bestDistance = tolerance;
    for ( long i = 0; i < near.size(); i++ ) {
        for ( long j = i + 1; j < near.size(); j++ ) {
            const SketchpadStroke &a = getStroke(near.get(i));
            const SketchpadStroke &b = getStroke(near.get(j));
            const int idA = fileRef->getPickedEntity(a);
            const int idB = fileRef->getPickedEntity(b);
            double crossX;
            double crossY;
            if ( idA == idB || !intersect(a, b, crossX, crossY) ) {
                continue;
            }
            const double distance = std::sqrt((crossX - x) * (crossX - x) + (crossY - y) * (crossY - y));
            if ( distance < bestDistance ) {
                bestDistance = distance;
                result.setPosition(crossX, crossY);
                result.setDistance(distance);
                result.setEntityId(java::Math::min(idA, idB));
                result.getCrossed().clear();
                result.getCrossed().add(java::Math::min(idA, idB));
                result.getCrossed().add(java::Math::max(idA, idB));
            }
        }
    }
    // Others by the same place
    for ( long i = 0; result.getCrossed().size() >= 2 && i < near.size(); i++ ) {
        const SketchpadStroke &stroke = getStroke(near.get(i));
        const int id = fileRef->getPickedEntity(stroke);
        const double dx = stroke.getEndX() - stroke.getStartX();
        const double dy = stroke.getEndY() - stroke.getStartY();
        const double length = std::sqrt(dx * dx + dy * dy);
        if ( !result.getCrossed().contains(id) && length > 0.0 && java::Math::abs((result.getX() -
            stroke.getStartX()) * dy - (result.getY() - stroke.getStartY()) * dx) / length < 1e-6 ) {
            result.getCrossed().add(id);
        }
    }
    return result;
}
