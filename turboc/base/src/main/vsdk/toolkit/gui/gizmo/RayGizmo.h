#ifndef __RAY_GIZMO__
#define __RAY_GIZMO__

#include <time.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/PosixThreads.h"

#include "java/util/ArrayList.h"
#include "java/util/function/Function.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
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
    @param intersectionCallback computes the intersection of a ray with the
    scene (not owned, may be null)
    @param maxNumOfReflections number of reflected rays to follow
    */
    RayGizmo(Function<const Ray&, Intersection*>* intersectionCallback, int maxNumOfReflections);
    ~RayGizmo();

    Vector3Dd getPosition() const;
    Vector3Dd getDirection() const;
    void setRay(const Ray& ray, double rotationAngleInRadians);
    int getMaxNumOfReflections() const;
    void setMaxNumOfReflections(int maxNumOfReflections);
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
    RaySnapshot* acquireSnapshot();
    RaySnapshot* getCurrentSnapshot() const;
    double getRotationAngleInRadians() const;
    SimpleBody* getBody() const;
    Arrow* getArrow() const;
    /**
    Builds the visualization scene with the legacy (not view normalized)
    size.
    C++ port note: the bodies of the scene are owned by the caller, but the
    geometries of its ray arrows are owned by the gizmo and are valid until
    the next call to `buildScene`.
    */
    SimpleScene* buildScene() const;

    /**
    Builds the visualization scene with a thickness normalized to the
    active view.  Only dimensions perpendicular to each ray are scaled:
    its length continues to represent the intersection distance exactly.

    For a perspective camera the scale follows the vertical view angle;
    for an orthographic camera it follows its visible world height.  Thus a
    narrow (zoomed-in) view produces thinner rays and a wide (zoomed-out)
    view produces thicker ones, preserving their apparent thickness.

    @param camera active camera, or null to retain legacy size
    @return a renderer-independent scene describing the ray visualization
    */
    SimpleScene* buildScene(const Camera* camera) const;

    /**
    Returns the scale to apply to dimensions perpendicular to a ray.
    The reference perspective FOV is 60 degrees, so existing callers that
    use the default camera retain their former world-space thickness.
    */
    static double calculateViewThicknessScale(const Camera* camera);

    /**
    Calculates a normal-arrow length that occupies a stable, modest part
    of the viewport height at its hit point.

    @param camera active camera, or null to retain the legacy length
    @param position surface point where the normal starts, or null to
    retain the legacy length
    @return normal-arrow length in world units
    */
    static double calculateVisibleNormalLength(const Camera* camera,
                                               const Vector3Dd* position);
    static double calculateVisibleNormalLength(const Camera* camera,
                                               const Vector3Dd& position);

    /**
    Length of a ray that has no further intersection.  Its endpoint is
    deliberately tied to the visible normal at the ray origin so an open
    ray remains readable at every zoom level.
    */
    static double calculateMissingRayLength(const Camera* camera,
                                            const Vector3Dd& origin);

    /**
    Model matrix for the roll indicator, with the same view-normalized
    radial scale used by `buildScene(const Camera*)`.
    */
    Matrix4x4d getRollIndicatorModelMatrix(const Camera* camera) const;

    /**
    Model matrix of the roll indicator fin (see `buildRollIndicatorMesh`):
    the one of the arrow (see `getRollIndicatorModelMatrix`), turned by the
    roll angle of the gizmo around the ray direction.
    */
    Matrix4x4d getRollIndicatorTransformation(const Camera* camera) const;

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
    @param camera camera that views the gizmo
    @param headLight light given by the caller, set to a white light at the
    camera and selected when there are no lights (C++ port note: the Java
    version creates it)
    @return the lights the gizmo is lit with: the ones of the scene, or the
    head light if there are none
    */
    static ArrayList<Light*> selectLights(
        const ArrayList<Light*>& lights, const Camera* camera,
        PointLight* headLight);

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
        const float *getPositions() const { return positions; }
        float *getPositions() { return positions; }
        const float *getNormals() const { return normals; }
        float *getNormals() { return normals; }
        const float *getUvs() const { return uvs; }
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

    Arrow* arrow;
    Sphere* dotSphere;
    SimpleBody* body;
    Function<const Ray&, Intersection*>* intersectionCallback;
    InputGizmo inputGizmo;
    int maxNumOfReflections;
    pthread_mutex_t pendingMutex;
    RaySnapshot* pendingSnapshot;

    Vector3Dd currentPosition;
    Vector3Dd currentDirection;
    double currentRotationAngleInRadians;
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

    /// Geometries of the ray arrows of the last scene built (C++ port: the
    /// Java ones are collected with the scene)
    mutable ArrayList<Arrow*> sceneArrows;

    void clearSceneArrows() const;
    SimpleBody* buildRayBody(
        const Ray& ray, const Intersection* intersection, const ColorRgb& color,
        double arrowTotalLength, double displayedLength,
        double thicknessScale) const;
    static Arrow* buildRayArrow(double requestedLength);
    void addNormalBody(SimpleScene* scene, const Intersection* intersection,
        const ColorRgb& color, const Camera* camera,
        double thicknessScale) const;
    void addDotBodies(SimpleScene* scene, const Ray& ray, const Camera* camera,
        double rayLength, double normalLength, const ColorRgb& rayColor) const;
    static SimpleBody* buildBody(Arrow* geometry, const Vector3Dd& position, const Matrix4x4d& rotation,
        const Vector3Dd& scale, const ColorRgb& color);
    static SimpleBody* buildDotBody(Sphere* geometry, const Vector3Dd& position, const ColorRgb& color);
    static SimpleBody* cloneBody(const SimpleBody* source);
    static SimpleMaterial* materialFromColor(const ColorRgb& color);
    void recordDataArrival();
    BOOLEAN inactivityThresholdExceeded() const;
    void applyTransform(const Vector3Dd& position, const Vector3Dd& direction);
    void syncInputGizmo(const Vector3Dd& position, const Vector3Dd& direction);
    static Ray* computeReflectedRay(const Ray& incomingRay, const Intersection* intersection);
    static Matrix4x4d rotationFromZToDirection(const Vector3Dd& direction);
};

#endif
