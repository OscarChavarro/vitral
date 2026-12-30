#ifndef __INFINITE_PLANE_GIZMO__
#define __INFINITE_PLANE_GIZMO__

#include <ctime>
#include <pthread.h>

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"

class Camera;

class InfinitePlaneGizmo {
public:
    static const double DEFAULT_DISABLE_TIME;
    static const ColorRgb DEFAULT_FRAME_COLOR;

    class PlaneSnapshot {
    private:
        InfinitePlane plane;
        Vector3Dd point;
        Vector3Dd normal;

    public:

        PlaneSnapshot();
        PlaneSnapshot(const InfinitePlane& plane, const Vector3Dd& point, const Vector3Dd& normal);

        const InfinitePlane &getPlane() const { return plane; }
        InfinitePlane &getPlane() { return plane; }
        const Vector3Dd &getPoint() const { return point; }
        const Vector3Dd &getNormal() const { return normal; }
    };

    InfinitePlaneGizmo();
    ~InfinitePlaneGizmo();

    void setPlane(const InfinitePlane& plane, const Vector3Dd& point, const Vector3Dd& normal);
    void setPlane(const Vector3Dd& point, const Vector3Dd& normal);
    /// BORROW (return): `currentSnapshot`, or null when there is no new one; valid until the next
    /// snapshot is acquired or this gizmo ends; never deleted by the caller.
    PlaneSnapshot* acquireSnapshot();
    void update();
    InfinitePlane getPlane() const;
    Vector3Dd getPoint() const;
    Vector3Dd getNormal() const;
    bool isVisible() const;
    void setVisible(bool visible);
    double getDisableAfterElapsedSeconds() const;
    void setDisableAfterElapsedSeconds(double disableAfterElapsedSeconds);
    std::time_t getLastDataTime() const;
    std::time_t getPreviousDataTime() const;
    ColorRgb getFrameColor() const;
    void setFrameColor(const ColorRgb& frameColor);

    /**
    Builds the square frame that represents the plane of this gizmo, as seen
    from a camera: a square centered at the point of the plane, contained in
    it, oriented so one of its sides is as parallel as possible to the screen,
    and sized so it covers a fixed fraction of the area of the viewport (the
    more the plane is seen edge-on, the larger it is, up to a limit).

    @param cameraRef camera that views the gizmo; its vectors are updated
    @param outCornersRef the 4 corners of the frame, in the order they are drawn
    as a closed contour
    @return false if the plane is degenerate (the Java version returns null)
    */
    /// BORROW: `cameraRef`, `outCornersRef`: valid during the call; never deleted here.
    bool buildFrameCorners(Camera* cameraRef, Vector3Dd outCornersRef[4]) const;

private:
    pthread_mutex_t pendingMutex;
    /// OWN: deleted in `InfinitePlaneGizmo::setPlane`, `InfinitePlaneGizmo::~InfinitePlaneGizmo`.
    PlaneSnapshot* pendingSnapshot;
    /// OWN: last acquired snapshot; deleted when replaced and in the destructor.
    PlaneSnapshot* currentSnapshot;

    InfinitePlane currentPlane;
    Vector3Dd currentPoint;
    Vector3Dd currentNormal;

    std::time_t lastDataTime;
    std::time_t previousDataTime;
    bool visible;
    double disableAfterElapsedSeconds;
    ColorRgb frameColor;

    /// Fraction of the visible area of the viewport the frame of the plane
    /// should cover
    static const double VIEWPORT_AREA_FRACTION;
    /// Lower bound for the cosine of the angle between the normal of the
    /// plane and the front vector of the camera, so the frame does not grow
    /// without bound when the plane is seen edge-on
    static const double MIN_PROJECTED_COSINE;

    /// BORROW: `cameraRef`: valid during the call; never deleted here.
    static Vector3Dd buildTangent(const Vector3Dd& normal,
                                  const Camera* cameraRef);
    /// BORROW: `cameraRef`: valid during the call; never deleted here.
    static double calculateHalfSide(const Camera* cameraRef,
                                    const Vector3Dd& center,
                                    const Vector3Dd& normal);
    void recordDataArrival();
    bool inactivityThresholdExceeded() const;
};

#endif
