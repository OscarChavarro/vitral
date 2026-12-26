#include <cmath>
#include <cstring>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/sketchpad/display/SketchpadPicker.h"
#include "vsdk/toolkit/environment/sketchpad/display/SketchpadWindow.h"
#include "vsdk/toolkit/environment/sketchpad/threeD/SketchpadBounds3.h"
#include "vsdk/toolkit/environment/sketchpad/threeD/SketchpadViewSet3.h"

typedef SketchpadView3 V;

// Of a quarter of the scope, with a small space to the lines between views
static const double QUARTER_HALF = 0.49;
static const double MAXIMUM_ELEVATION = 0.5 * java::Math::PI;
static const double MINIMUM_APERTURE = 1e-3;
static const double MAXIMUM_APERTURE = 2.0;
static const double MAXIMUM_DISTANCE = 1e7;

static double
clamp(double value, double minimum, double maximum)
{
    return java::Math::max(minimum, java::Math::min(maximum, value));
}

static double
clampSize(double value)
{
    return clamp(value, SketchpadWindow::MINIMUM_HALF_SIZE, SketchpadWindow::MAXIMUM_HALF_SIZE);
}

static double
clampDistance(double value)
{
    return clamp(value, SketchpadWindow::MINIMUM_HALF_SIZE, MAXIMUM_DISTANCE);
}

const int SketchpadViewSet3::FOUR_VIEWS;

SketchpadViewSet3::SketchpadViewSet3() : layout(FOUR_VIEWS)
{
    for ( int i = 0; i < V::COUNT; i++ ) {
        views[i] = SketchpadView3(static_cast<Kind>(i));
        presentations[i] = SketchpadPresentation3::WIREFRAME;
    }
}

const char *
SketchpadViewSet3::getLayoutName(int layout)
{
    return layout == FOUR_VIEWS ? "four" : SketchpadView3(static_cast<Kind>(layout)).getName();
}

int
SketchpadViewSet3::findLayout(const char *nameRef)
{
    for ( int i = FOUR_VIEWS; i < V::COUNT; i++ ) {
        if ( strcmp(getLayoutName(i), nameRef) == 0 ) {
            return i;
        }
    }
    return FOUR_VIEWS - 1;
}

double
SketchpadViewSet3::getWorkPlane(int kind) const
{
    return kind == V::TOP ? workPoint.z() : (kind == V::FRONT ? workPoint.y() : workPoint.x());
}

void
SketchpadViewSet3::setWorkPlane(int kind, double value)
{
    workPoint = kind == V::TOP ? workPoint.withZ(value) :
        (kind == V::FRONT ? workPoint.withY(value) : workPoint.withX(value));
}

Vector3Dd
SketchpadViewSet3::placeOnWorkPlane(int kind, double u, double v) const
{
    double ignoredU;
    double ignoredV;
    double depth;
    if ( !views[kind].project(workPoint, ignoredU, ignoredV, depth) ) {
        depth = views[kind].getDistance();
    }
    return views[kind].unproject(u, v, depth);
}

void
SketchpadViewSet3::getViewport(int kind, double &outCenterX, double &outCenterY, double &outHalf) const
{
    if ( layout != FOUR_VIEWS ) {
        outCenterX = 0.0;
        outCenterY = 0.0;
        outHalf = 1.0;
        return;
    }
    outCenterX = kind == V::TOP || kind == V::FRONT ? -0.5 : 0.5;
    outCenterY = kind == V::TOP || kind == V::PERSPECTIVE ? 0.5 : -0.5;
    outHalf = QUARTER_HALF;
}

SketchpadView3::Kind
SketchpadViewSet3::findView(double scopeX, double scopeY) const
{
    if ( layout != FOUR_VIEWS ) {
        return static_cast<Kind>(layout);
    }
    if ( scopeX < 0.0 ) {
        return scopeY < 0.0 ? V::FRONT : V::TOP;
    }
    return scopeY < 0.0 ? V::SIDE : V::PERSPECTIVE;
}

void
SketchpadViewSet3::toView(int kind, double scopeX, double scopeY, double &outU, double &outV) const
{
    double centerX;
    double centerY;
    double half;
    getViewport(kind, centerX, centerY, half);
    outU = (scopeX - centerX) / half;
    outV = (scopeY - centerY) / half;
}

bool
SketchpadViewSet3::toScope(int kind, const Vector3Dd &point, double &outScopeX, double &outScopeY) const
{
    double u;
    double v;
    double depth;
    if ( !isShown(kind) || !views[kind].project(point, u, v, depth) || !(java::Math::abs(u) <= 1.0) ||
        !(java::Math::abs(v) <= 1.0) ) {
        return false;
    }
    double centerX;
    double centerY;
    double half;
    getViewport(kind, centerX, centerY, half);
    outScopeX = centerX + u * half;
    outScopeY = centerY + v * half;
    return true;
}

double
SketchpadViewSet3::getTolerance(int kind, double depth) const
{
    double centerX;
    double centerY;
    double half;
    getViewport(kind, centerX, centerY, half);
    const SketchpadView3 &view = views[kind];
    return SketchpadUnits::PICK_TOLERANCE / half *
        (view.isPerspective() ? depth * view.getHalfAperture() : view.getHalfSize());
}

SketchpadPick
SketchpadViewSet3::pick(const SketchpadPicker &picker, const SketchpadModel &model, double scopeX,
    double scopeY) const
{
    const Kind kind = findView(scopeX, scopeY);
    SketchpadPick result = picker.pick(model, scopeX, scopeY, SketchpadUnits::PICK_TOLERANCE, kind);
    result.setView(kind);
    for ( long i = 0; i < result.getCandidates().size(); i++ ) {
        result.setCandidateDepth(i, views[kind].fromImageDepth(result.getCandidateDepth(i)));
    }
    if ( !result.isEmpty() ) {
        result.setDepth(result.getCandidateDepth(0));
    }
    return result;
}

void
SketchpadViewSet3::move(int kind, double u, double v)
{
    SketchpadView3 &view = views[kind];
    if ( !view.isPerspective() ) {
        view.setCenter(view.getCenterU() + u * view.getHalfSize(), view.getCenterV() + v * view.getHalfSize());
        return;
    }
    view.setTarget(view.unproject(u, v, view.getDistance()));
}

void
SketchpadViewSet3::zoom(int kind, double amount, double u, double v)
{
    SketchpadView3 &view = views[kind];
    const double factor = std::exp(amount);
    // The place under the pen stays where it is
    if ( !view.isPerspective() ) {
        const double before = view.getHalfSize();
        view.setHalfSize(clampSize(before * factor));
        const double change = before - view.getHalfSize();
        view.setCenter(view.getCenterU() + u * change, view.getCenterV() + v * change);
        return;
    }
    const double distance = clampDistance(view.getDistance() * factor);
    const double change = 1.0 - distance / view.getDistance();
    move(kind, u * change, v * change);
    view.setDistance(distance);
}

void
SketchpadViewSet3::turn(double azimuth, double elevation)
{
    SketchpadView3 &view = views[V::PERSPECTIVE];
    const double full = 2.0 * java::Math::PI;
    const double angle = view.getAzimuth() + azimuth;
    view.setOrientation(angle - full * std::floor(angle / full + 0.5),
        clamp(view.getElevation() + elevation, -MAXIMUM_ELEVATION, MAXIMUM_ELEVATION));
}

void
SketchpadViewSet3::converge(double amount)
{
    SketchpadView3 &view = views[V::PERSPECTIVE];
    const double size = view.getHalfAperture() * view.getDistance();
    view.setHalfAperture(clamp(view.getHalfAperture() * std::exp(amount), MINIMUM_APERTURE, MAXIMUM_APERTURE));
    view.setDistance(clampDistance(size / view.getHalfAperture()));
}

void
SketchpadViewSet3::showAll(const SketchpadBounds3 &bounds)
{
    if ( bounds.isEmpty() ) {
        for ( int i = 0; i < V::COUNT; i++ ) {
            views[i] = SketchpadView3(static_cast<Kind>(i));
        }
        return;
    }
    const Vector3Dd middle = bounds.getMinimum().midpoint(bounds.getMaximum());
    const Vector3Dd size = bounds.getMaximum().subtract(bounds.getMinimum());
    for ( int i = 0; i < V::PERSPECTIVE; i++ ) {
        Vector3Dd right;
        Vector3Dd up;
        Vector3Dd toEye;
        views[i].getAxes(right, up, toEye);
        const double extent = java::Math::max(size.dotProduct(right), size.dotProduct(up));
        views[i].setCenter(middle.dotProduct(right), middle.dotProduct(up));
        views[i].setHalfSize(extent > 0.0 ? clampSize(0.55 * extent) : SketchpadUnits::DEFAULT_SCOPE_HALF_SIZE);
    }
    SketchpadView3 &perspective = views[V::PERSPECTIVE];
    const double radius = 0.5 * size.length();
    const double aperture = perspective.getHalfAperture();
    perspective.setTarget(middle);
    if ( radius > 0.0 ) {
        // The sphere around the drawing touches the sides of the view
        perspective.setDistance(clampDistance(1.02 * radius * std::sqrt(1.0 + aperture * aperture) / aperture));
    }
}
