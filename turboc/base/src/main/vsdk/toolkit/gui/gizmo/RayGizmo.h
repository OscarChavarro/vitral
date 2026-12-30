#ifndef __RAY_GIZMO__
#define __RAY_GIZMO__

#include <time.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/PosixThreads.h"

#include "java/util/ArrayList.h"
#include "java/util/function/Function.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/Intersection.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/gui/gizmo/InputGizmo.h"
#include "vsdk/toolkit/environment/light/PointLight.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"

class Arrow;
class Camera;
class Light;
class Sphere;
class SimpleBody;
class SimpleScene;
class SimpleMaterial;

class RayGizmo {
public:
    // Boxes of the input gizmo: x, y, z, yaw and pitch
    enum { NUMBER_OF_INPUT_FIELDS = 5 };

    static const double DEFAULT_DISABLE_TIME;
    static const ColorRgb DEFAULT_RAY_COLOR;
    static const ColorRgb DEFAULT_NORMAL_COLOR;

    class RaySnapshot {
    private:
        double rotationAngleInRadians;
        ArrayList<Ray> rays;
        /// OWN: elements deleted in `RaySnapshot::clear`.
        ArrayList<Intersection*> intersections;

    public:
        RaySnapshot();
        RaySnapshot(
            double rotationAngleInRadians,
            const ArrayList<Ray>& rays,
            const ArrayList<Intersection*>& intersections);
        RaySnapshot(const RaySnapshot& other);
        RaySnapshot& operator=(const RaySnapshot& other);
        ~RaySnapshot();
        void clear();

        double getRotationAngleInRadians() const { return rotationAngleInRadians; }
        const ArrayList<Ray> &getRays() const { return rays; }
        ArrayList<Ray> &getRays() { return rays; }
        const ArrayList<Intersection*> &getIntersections() const { return intersections; }
        ArrayList<Intersection*> &getIntersections() { return intersections; }
    };

    /**
    @param intersectionCallbackRef computes the intersection of a ray with the
    scene (not owned, may be null)
    @param maxNumOfReflections number of reflected rays to follow
    */
    /// BORROW: `intersectionCallbackRef`: kept in attribute `intersectionCallback` (see its owner);
    /// never deleted here.
    RayGizmo(Function<const Ray&, Intersection*>* intersectionCallbackRef, int maxNumOfReflections);
    ~RayGizmo();

    Vector3Dd getPosition() const;
    Vector3Dd getDirection() const;
    void setRay(const Ray& ray, double rotationAngleInRadians);
    int getMaxNumOfReflections() const;
    void setMaxNumOfReflections(int maxNumOfReflections);
    /// BORROW (return): address of `inputGizmo`; never deleted by the caller.
    InputGizmo* getInputGizmo();
    void update();
    BOOLEAN isVisible() const;
    void setVisible(BOOLEAN visible);
    /// The roll marker is opt-in: most ray sources do not provide roll.
    BOOLEAN isRollIndicatorEnabled() const;
    void setRollIndicatorEnabled(BOOLEAN enabled);
    double getDisableAfterElapsedSeconds() const;
    void setDisableAfterElapsedSeconds(double disableAfterElapsedSeconds);
    time_t getLastDataTime() const;
    time_t getPreviousDataTime() const;
    /// BORROW (return): new current snapshot, or null; owned by this gizmo; valid until the next
    /// `acquireSnapshot`; never deleted by the caller.
    RaySnapshot* acquireSnapshot();
    /// BORROW (return): attribute `currentSnapshot`; never deleted by the caller.
    RaySnapshot* getCurrentSnapshot() const;
    double getRotationAngleInRadians() const;
    /// BORROW (return): attribute `body`; never deleted by the caller.
    SimpleBody* getBody() const;
    /// BORROW (return): attribute `arrow`; never deleted by the caller.
    Arrow* getArrow() const;
    /**
    Builds the visualization scene with the legacy (not view normalized)
    size.
    C++ port note: the bodies of the scene own their ray arrows, but the
    geometries of its normals and dots are shared with the gizmo, which must
    outlive the scene.
    */
    /// OWN (return): new scene; the caller deletes it, before this gizmo: the bodies of its
    /// normals and dots refer to `arrow` and `dotSphere`.
    SimpleScene* buildScene() const;

    /**
    Builds the visualization scene with a thickness normalized to the
    active view.  Only dimensions perpendicular to each ray are scaled:
    its length continues to represent the intersection distance exactly.

    For a perspective camera the scale follows the vertical view angle;
    for an orthographic camera it follows its visible world height.  Thus a
    narrow (zoomed-in) view produces thinner rays and a wide (zoomed-out)
    view produces thicker ones, preserving their apparent thickness.

    @param cameraRef active camera, or null to retain legacy size
    @return a renderer-independent scene describing the ray visualization
    */
    /// BORROW: `cameraRef`: valid during the call; never deleted here.
    /// OWN (return): new scene; the caller deletes it, before this gizmo: the bodies of its
    /// normals and dots refer to `arrow` and `dotSphere`.
    SimpleScene* buildScene(const Camera* cameraRef) const;

    /**
    Returns the scale to apply to dimensions perpendicular to a ray.
    The reference perspective FOV is 60 degrees, so existing callers that
    use the default camera retain their former world-space thickness.
    */
    /// BORROW: `cameraRef`: valid during the call; never deleted here.
    static double calculateViewThicknessScale(const Camera* cameraRef);

    /**
    Calculates a normal-arrow length that occupies a stable, modest part
    of the viewport height at its hit point.

    @param cameraRef active camera, or null to retain the legacy length
    @param positionRef surface point where the normal starts, or null to
    retain the legacy length
    @return normal-arrow length in world units
    */
    /// BORROW: `cameraRef`, `positionRef`: valid during the call; never deleted here.
    static double calculateVisibleNormalLength(const Camera* cameraRef,
                                               const Vector3Dd* positionRef);
    /// BORROW: `cameraRef`: valid during the call; never deleted here.
    static double calculateVisibleNormalLength(const Camera* cameraRef,
                                               const Vector3Dd& position);

    /**
    Length of a ray that has no further intersection.  Its endpoint is
    deliberately tied to the visible normal at the ray origin so an open
    ray remains readable at every zoom level.
    */
    /// BORROW: `cameraRef`: valid during the call; never deleted here.
    static double calculateMissingRayLength(const Camera* cameraRef,
                                            const Vector3Dd& origin);

    /**
    Model matrix for the roll indicator, with the same view-normalized
    radial scale used by `buildScene(const Camera*)`.
    */
    /// BORROW: `cameraRef`: valid during the call; never deleted here.
    Matrix4x4d getRollIndicatorModelMatrix(const Camera* cameraRef) const;

    /**
    Model matrix of the roll indicator fin (see `buildRollIndicatorMesh`):
    the one of the arrow (see `getRollIndicatorModelMatrix`), turned by the
    roll angle of the gizmo around the ray direction.
    */
    /// BORROW: `cameraRef`: valid during the call; never deleted here.
    Matrix4x4d getRollIndicatorTransformation(const Camera* cameraRef) const;

    /**
    @return the material of the roll indicator fin: a bright yellow
    */
    static SimpleMaterial createRollIndicatorMaterial();

    /**
    @return the configuration the bodies of the gizmo are drawn with:
    lit surfaces, without wires, points nor textures
    */
    static RendererConfiguration createSurfaceQuality();

    /**
    @param lights lights of the scene
    @param cameraRef camera that views the gizmo
    @param headLightRef light given by the caller, set to a white light at the
    camera and selected when there are no lights (C++ port note: the Java
    version creates it)
    @return the lights the gizmo is lit with: the ones of the scene, or the
    head light if there are none
    */
    /// BORROW: `cameraRef`: valid during the call; never deleted here.
    /// BORROW: `headLightRef`: light of the caller, may be in the returned list; must outlive that
    /// list; never deleted here.
    static ArrayList<Light*> selectLights(
        const ArrayList<Light*>& lights, const Camera* cameraRef,
        PointLight* headLightRef);

    /**
    Geometry of a single triangle, used to mark the current roll angle
    around the ray direction: a fin pointing in local +X at the base of the
    arrow (z=0), with its tip lifted towards +Z. It is generated once around
    the local +Z axis; the renderer rotates it by the roll angle of the
    gizmo (see `getRotationAngleInRadians`) and transforms it with the body
    of the arrow.
    */
    class RollIndicatorMesh {
    private:
        /// 3 vertexes (tip, base-left, base-right), 3 floats each
        float positions[9];
        /// one repeated flat normal, 3 floats each
        float normals[9];
        /// 3 texture coordinates, 2 floats each
        float uvs[6];

    public:
        /// BORROW (return): array `positions`; never deleted by the caller.
        const float *getPositions() const { return positions; }
        /// BORROW (return): array `positions`; never deleted by the caller.
        float *getPositions() { return positions; }
        /// BORROW (return): array `normals`; never deleted by the caller.
        const float *getNormals() const { return normals; }
        /// BORROW (return): array `normals`; never deleted by the caller.
        float *getNormals() { return normals; }
        /// BORROW (return): array `uvs`; never deleted by the caller.
        const float *getUvs() const { return uvs; }
        /// BORROW (return): array `uvs`; never deleted by the caller.
        float *getUvs() { return uvs; }
    };

    /**
    @return the geometry of the roll indicator fin, in the local space of
    the arrow (see `RollIndicatorMesh`)
    */
    static RollIndicatorMesh buildRollIndicatorMesh();

    ColorRgb getSourceRayColor() const;
    void setSourceRayColor(const ColorRgb& sourceRayColor);
    ArrayList<ColorRgb>& getNormalRayColors();
    void setNormalRayColors(const ArrayList<ColorRgb>& normalRayColors);
    ArrayList<ColorRgb>& getReflectedRayColors();
    void setReflectedRayColors(const ArrayList<ColorRgb>& reflectedRayColors);
    ArrayList<ColorRgb>& getRefractedRayColors();
    void setRefractedRayColors(const ArrayList<ColorRgb>& refractedRayColors);

private:
    static const double ARROW_BASE_LENGTH;
    static const double ARROW_HEAD_LENGTH;
    /** Global visual weight for ray shafts, heads and miss markers. */
    static const double RAY_THICKNESS_FACTOR;
    static const double ARROW_BASE_RADIUS;
    static const double ARROW_HEAD_RADIUS;
    /** The FOV at which the original, unscaled ray thickness is preserved. */
    static const double REFERENCE_VERTICAL_FOV_DEGREES;
    /** Fraction of the viewport height used by a surface-normal arrow. */
    static const double NORMAL_VIEWPORT_HEIGHT_FRACTION;
    /// Outer radius of the roll indicator fin (see `buildRollIndicatorMesh`)
    static const float ROLL_INDICATOR_OUTER_RADIUS;
    /// Inner radius of the roll indicator fin
    static const float ROLL_INDICATOR_INNER_RADIUS;
    /// Half width of the roll indicator fin, at its base
    static const float ROLL_INDICATOR_HALF_WIDTH;
    /// Distance of the tip of the roll indicator fin, along +Z
    static const float ROLL_INDICATOR_TIP_Z;

    /// OWN: deleted in `RayGizmo::~RayGizmo`.
    Arrow* arrow;
    /// OWN: deleted in `RayGizmo::~RayGizmo`.
    Sphere* dotSphere;
    /// OWN: deleted in `RayGizmo::~RayGizmo`.
    SimpleBody* body;
    /// OWN: each call gives a new intersection or null; `RayGizmo::setRay` deletes it.
    Function<const Ray&, Intersection*>* intersectionCallback;
    InputGizmo inputGizmo;
    int maxNumOfReflections;
    pthread_mutex_t pendingMutex;
    /// OWN: deleted in `RayGizmo::acquireSnapshot`, `RayGizmo::setRay`, `RayGizmo::~RayGizmo`.
    RaySnapshot* pendingSnapshot;

    Vector3Dd currentPosition;
    Vector3Dd currentDirection;
    double currentRotationAngleInRadians;
    /// OWN: deleted in `RayGizmo::acquireSnapshot`, `RayGizmo::~RayGizmo`.
    RaySnapshot* currentSnapshot;

    time_t lastDataTime;
    time_t previousDataTime;
    BOOLEAN visible;
    BOOLEAN rollIndicatorEnabled;
    double disableAfterElapsedSeconds;

    ColorRgb sourceRayColor;
    ArrayList<ColorRgb> normalRayColors;
    ArrayList<ColorRgb> reflectedRayColors;
    ArrayList<ColorRgb> refractedRayColors;

    /// BORROW: `intersectionRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    SimpleBody* buildRayBody(
        const Ray& ray, const Intersection* intersectionRef, const ColorRgb& color,
        double arrowTotalLength, double displayedLength,
        double thicknessScale) const;
    /// OWN (return): new object; the caller deletes it.
    static Arrow* buildRayArrow(double requestedLength);
    /// BORROW: `sceneRef`, `intersectionRef`, `cameraRef`: valid during the call; never deleted
    /// here.
    void addNormalBody(SimpleScene* sceneRef, const Intersection* intersectionRef,
        const ColorRgb& color, const Camera* cameraRef,
        double thicknessScale) const;
    /// BORROW: `sceneRef`, `cameraRef`: valid during the call; never deleted here.
    void addDotBodies(SimpleScene* sceneRef, const Ray& ray, const Camera* cameraRef,
        double rayLength, double normalLength, const ColorRgb& rayColor) const;
    /// BORROW: `geometryRef`: `arrow` of the gizmo, or the new arrow of a ray; must outlive the new
    /// body; never deleted by it.
    /// OWN (return): new object; the caller deletes it.
    static SimpleBody* buildBody(Arrow* geometryRef, const Vector3Dd& position, const Matrix4x4d& rotation,
        const Vector3Dd& scale, const ColorRgb& color);
    /// BORROW: `geometryRef`: sphere `dotSphere` of the gizmo; must outlive the new body; never
    /// deleted by it.
    /// OWN (return): new object; the caller deletes it.
    static SimpleBody* buildDotBody(Sphere* geometryRef, const Vector3Dd& position, const ColorRgb& color);
    /// OWN (return): new object; the caller deletes it.
    static SimpleMaterial* materialFromColor(const ColorRgb& color);
    void recordDataArrival();
    BOOLEAN inactivityThresholdExceeded() const;
    void applyTransform(const Vector3Dd& position, const Vector3Dd& direction);
    void syncInputGizmo(const Vector3Dd& position, const Vector3Dd& direction);
    /// BORROW: `intersectionRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static Ray* computeReflectedRay(const Ray& incomingRay, const Intersection* intersectionRef);
    static Matrix4x4d rotationFromZToDirection(const Vector3Dd& direction);
};

#endif
