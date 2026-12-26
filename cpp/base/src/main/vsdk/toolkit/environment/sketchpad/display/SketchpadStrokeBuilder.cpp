#include <cmath>

#include "java/lang/Math.h"

#include "vsdk/toolkit/environment/sketchpad/display/SketchpadStrokeBuilder.h"
#include "vsdk/toolkit/environment/sketchpad/model/SketchpadUnits.h"
#include "vsdk/toolkit/media/calligraphic/Calligraphic2DBuffer.h"
#include "vsdk/toolkit/media/font/VectorFont.h"

static const double DASH = 0.022;
static const double PERIOD = 0.036;
// Greatest distance of an arc to its strokes
static const double ARC_ERROR = 0.0004;
static const int MAXIMUM_ARC_STROKES = 16384;

SketchpadStrokeBuilder::SketchpadStrokeBuilder(SketchpadDisplayFile *inFileRef,
    const SketchpadDisplayOptions &inOptions)
    : fileRef(inFileRef), options(inOptions), entityId(0), pathNode(-1), strokeClass(SketchpadStrokeClass::NORMAL),
      intensity(1.0), moving(false), view(-1), minX(-1.0), minY(-1.0), maxX(1.0), maxY(1.0), depth(0.0),
      pickOnly(false)
{
}

void
SketchpadStrokeBuilder::setTags(int inEntityId, int inPathNode, SketchpadStrokeClass::Value inClass,
    double inIntensity, bool inMoving)
{
    entityId = inEntityId;
    pathNode = inPathNode;
    strokeClass = inClass;
    intensity = inIntensity;
    moving = inMoving;
}

void
SketchpadStrokeBuilder::setView(int inView, double inMinX, double inMinY, double inMaxX, double inMaxY)
{
    view = inView;
    minX = inMinX;
    minY = inMinY;
    maxX = inMaxX;
    maxY = inMaxY;
}

bool
SketchpadStrokeBuilder::isFull() const
{
    return fileRef->getStrokes().size() + tail.size() >= options.getMaximumStrokes();
}

void
SketchpadStrokeBuilder::emit(double x0, double y0, double x1, double y1, double depth0, double depth1)
{
    if ( isFull() ) {
        fileRef->setTruncated(true);
        return;
    }
    SketchpadStroke stroke(x0, y0, x1, y1, entityId, pathNode, strokeClass, intensity, moving);
    stroke.setView(view, depth0, depth1);
    if ( pickOnly ) {
        if ( !moving ) {
            fileRef->getPickOnly().add(stroke);
        }
    }
    else if ( moving ) {
        tail.add(stroke);
    }
    else {
        fileRef->getStrokes().add(stroke);
    }
}

// Liang-Barsky with one side: keeps in [t0, t1] what is under the limit
static bool
cut(double p, double q, double &t0, double &t1)
{
    if ( p == 0.0 ) {
        return q >= 0.0;
    }
    const double r = q / p;
    if ( p < 0.0 ) {
        t0 = java::Math::max(t0, r);
    }
    else {
        t1 = java::Math::min(t1, r);
    }
    return t0 <= t1;
}

void
SketchpadStrokeBuilder::addLine(double x0, double y0, double x1, double y1, double depth0, double depth1)
{
    const double dx = x1 - x0;
    const double dy = y1 - y0;
    double t0 = 0.0;
    double t1 = 1.0;
    if ( !cut(-dx, x0 - minX, t0, t1) || !cut(dx, maxX - x0, t0, t1) || !cut(-dy, y0 - minY, t0, t1) ||
        !cut(dy, maxY - y0, t0, t1) ) {
        return;
    }
    const double length = std::sqrt(dx * dx + dy * dy);
    if ( strokeClass != SketchpadStrokeClass::HIDDEN || options.isDashedByDevice() || length <= 0.0 ) {
        emit(t0 == 0.0 ? x0 : x0 + t0 * dx, t0 == 0.0 ? y0 : y0 + t0 * dy, t1 == 1.0 ? x1 : x0 + t1 * dx,
            t1 == 1.0 ? y1 : y0 + t1 * dy, depth0 + t0 * (depth1 - depth0), depth0 + t1 * (depth1 - depth0));
        return;
    }
    for ( double at = std::floor(t0 * length / PERIOD) * PERIOD; at < t1 * length; at += PERIOD ) {
        const double from = java::Math::max(t0, at / length);
        const double to = java::Math::min(t1, (at + DASH) / length);
        if ( from < to ) {
            emit(x0 + from * dx, y0 + from * dy, x0 + to * dx, y0 + to * dy, depth0 + from * (depth1 - depth0),
                depth0 + to * (depth1 - depth0));
        }
    }
}

void
SketchpadStrokeBuilder::addArc(double centerX, double centerY, double radius, double startAngle, double sweep)
{
    if ( radius <= 0.0 || centerX - radius > maxX || centerX + radius < minX || centerY - radius > maxY ||
        centerY + radius < minY ) {
        return;
    }
    const double full = 2.0 * java::Math::PI;
    const double turn = java::Math::max(-full, java::Math::min(full, sweep));
    const double step = 2.0 * std::acos(java::Math::max(0.5, 1.0 - ARC_ERROR / radius));
    const int count = static_cast<int>(java::Math::min(static_cast<double>(MAXIMUM_ARC_STROKES),
        java::Math::max(1.0, std::ceil(java::Math::abs(turn) / step))));
    double x = centerX + radius * std::cos(startAngle);
    double y = centerY + radius * std::sin(startAngle);
    for ( int i = 1; i <= count; i++ ) {
        const double angle = startAngle + turn * i / count;
        const double nextX = centerX + radius * std::cos(angle);
        const double nextY = centerY + radius * std::sin(angle);
        addLine(x, y, nextX, nextY);
        x = nextX;
        y = nextY;
    }
}

void
SketchpadStrokeBuilder::addText(const java::String &text, double cosine, double sine, double x, double y,
    double height)
{
    // Centered at the origin, then turned and moved to its place
    Calligraphic2DBuffer lines;
    VectorFont::addText(text, -0.5 * VectorFont::getTextWidth(text, height), -0.5 * height, height, lines);
    double x0;
    double y0;
    double x1;
    double y1;
    for ( int i = 0; lines.get2DLine(i, x0, y0, x1, y1); i++ ) {
        addLine(x + cosine * x0 + sine * y0, y - sine * x0 + cosine * y0,
            x + cosine * x1 + sine * y1, y - sine * x1 + cosine * y1);
    }
}

void
SketchpadStrokeBuilder::addMark(double x, double y, double halfSize, bool diagonal)
{
    if ( diagonal ) {
        addLine(x - halfSize, y - halfSize, x + halfSize, y + halfSize);
        addLine(x - halfSize, y + halfSize, x + halfSize, y - halfSize);
        return;
    }
    addLine(x - halfSize, y, x + halfSize, y);
    addLine(x, y - halfSize, x, y + halfSize);
}

void
SketchpadStrokeBuilder::finish()
{
    fileRef->setMovingStart(fileRef->getStrokes().size());
    fileRef->getStrokes().addAll(tail);
    tail.clear();
}
