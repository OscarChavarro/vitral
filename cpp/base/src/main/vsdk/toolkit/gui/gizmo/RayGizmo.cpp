#include "java/lang/Math.h"
#include "java/lang/RuntimeException.h"
#include "java/util/function/Function.h"
#include <cmath>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/volume/Arrow.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/gui/gizmo/RayGizmo.h"

const double RayGizmo::DEFAULT_DISABLE_TIME = 2.0;
const double RayGizmo::ARROW_BASE_LENGTH = 3.0;
const double RayGizmo::ARROW_HEAD_LENGTH = 1.0;
const double RayGizmo::RAY_THICKNESS_FACTOR = 0.50;
const double RayGizmo::ARROW_BASE_RADIUS = 0.15 * RayGizmo::RAY_THICKNESS_FACTOR;
const double RayGizmo::ARROW_HEAD_RADIUS = 0.40 * RayGizmo::RAY_THICKNESS_FACTOR;
const double RayGizmo::REFERENCE_VERTICAL_FOV_DEGREES = 60.0;
const double RayGizmo::NORMAL_VIEWPORT_HEIGHT_FRACTION = 0.20;
const float RayGizmo::ROLL_INDICATOR_OUTER_RADIUS = 0.65f;
const float RayGizmo::ROLL_INDICATOR_INNER_RADIUS = 0.17f;
const float RayGizmo::ROLL_INDICATOR_HALF_WIDTH = 0.12f;
const float RayGizmo::ROLL_INDICATOR_TIP_Z = 0.30f;
const ColorRgb RayGizmo::DEFAULT_RAY_COLOR = ColorRgb(1, 0.8, 0.8);
const ColorRgb RayGizmo::DEFAULT_NORMAL_COLOR = ColorRgb(1, 1, 0.8);
const ColorRgb RayGizmo::INPUT_FIELD_COLORS[RayGizmo::NUMBER_OF_INPUT_FIELDS] = {
    ColorRgb(1, 0, 0),
    ColorRgb(0, 1, 0),
    ColorRgb(0, 0, 1),
    ColorRgb(1, 1, 0),
    ColorRgb(0, 1, 1)
};

RayGizmo::RaySnapshot::RaySnapshot()
    : rotationAngleInRadians(0.0)
{
}

RayGizmo::RaySnapshot::RaySnapshot(
    double rotationAngleInRadians,
    const java::ArrayList<Ray>& rays,
    const java::ArrayList<Intersection*>& intersections)
    : rotationAngleInRadians(rotationAngleInRadians)
{
    if ( rays.size() != intersections.size() ) {
        throw java::RuntimeException("rays and intersections must be the same size");
    }
    for ( long i = 0; i < rays.size(); i++ ) {
        this->rays.add(rays.get(i));
        /// BORROW: element of `intersections`; valid in this function; never deleted here.
        Intersection* pRef = intersections.get(i);
        this->intersections.add(pRef == 0 ? 0 : new Intersection(*pRef));
    }
}

RayGizmo::RaySnapshot::RaySnapshot(const RaySnapshot& other)
    : rotationAngleInRadians(other.rotationAngleInRadians)
{
    for ( long i = 0; i < other.rays.size(); i++ ) {
        rays.add(other.rays.get(i));
        /// BORROW: element of `intersections`; valid in this function; never deleted here.
        Intersection* pRef = other.intersections.get(i);
        intersections.add(pRef == 0 ? 0 : new Intersection(*pRef));
    }
}

RayGizmo::RaySnapshot& RayGizmo::RaySnapshot::operator=(const RaySnapshot& other)
{
    if ( this == &other ) {
        return *this;
    }
    clear();
    rotationAngleInRadians = other.rotationAngleInRadians;
    for ( long i = 0; i < other.rays.size(); i++ ) {
        rays.add(other.rays.get(i));
        /// BORROW: element of `intersections`; valid in this function; never deleted here.
        Intersection* pRef = other.intersections.get(i);
        intersections.add(pRef == 0 ? 0 : new Intersection(*pRef));
    }
    return *this;
}

RayGizmo::RaySnapshot::~RaySnapshot()
{
    clear();
}

void RayGizmo::RaySnapshot::clear()
{
    for ( long i = 0; i < intersections.size(); i++ ) {
        delete intersections.get(i);
    }
    intersections.clear();
    rays.clear();
}

RayGizmo::RayGizmo(java::Function<const Ray&, Intersection*> intersectionCallback, int maxNumOfReflections)
    : arrow(new Arrow(ARROW_BASE_LENGTH, ARROW_HEAD_LENGTH, ARROW_BASE_RADIUS, ARROW_HEAD_RADIUS)),
      dotSphere(new Sphere(ARROW_BASE_RADIUS)),
      body(new SimpleBody()),
      intersectionCallback(intersectionCallback),
      inputGizmo(5, 3, 3),
      maxNumOfReflections(maxNumOfReflections),
      pendingSnapshot(0),
      currentPosition(0, 0, 0),
      currentDirection(0, 0, 1),
      currentRotationAngleInRadians(0.0),
      currentSnapshot(0),
      lastDataTime(std::time(0)),
      previousDataTime(std::time(0)),
      visible(true),
      rollIndicatorEnabled(false),
      disableAfterElapsedSeconds(DEFAULT_DISABLE_TIME),
      sourceRayColor(DEFAULT_RAY_COLOR)
{
    pthread_mutex_init(&pendingMutex, 0);

    // The arrow is owned by the gizmo, and shared with the normal bodies
    body->setGeometryReference(arrow);

    /// OWN: handed to `material`.
    SimpleMaterial* mat = new SimpleMaterial();
    *mat = mat->withAmbient(ColorRgb(0.1, 0.0, 0.0));
    *mat = mat->withDiffuse(ColorRgb(0.9, 0.2, 0.1));
    *mat = mat->withSpecular(ColorRgb(1.0, 1.0, 1.0));
    *mat = mat->withPhongExponent(32.0);
    body->setMaterial(mat);

    for ( int i = 0; i < NUMBER_OF_INPUT_FIELDS; i++ ) {
        inputGizmo.setFieldColor(i, INPUT_FIELD_COLORS[i]);
    }

    currentPosition = Vector3Dd(0, 0, 0);
    currentDirection = Vector3Dd(0, 0, 1);
    applyTransform(currentPosition, currentDirection);
    syncInputGizmo(currentPosition, currentDirection);

    normalRayColors.add(DEFAULT_NORMAL_COLOR);
    reflectedRayColors.add(DEFAULT_RAY_COLOR);
    refractedRayColors.add(DEFAULT_RAY_COLOR);
}

RayGizmo::~RayGizmo()
{
    pthread_mutex_lock(&pendingMutex);
    delete pendingSnapshot;
    pendingSnapshot = 0;
    pthread_mutex_unlock(&pendingMutex);
    pthread_mutex_destroy(&pendingMutex);

    delete currentSnapshot;
    delete dotSphere;
    delete body;
    delete arrow;
}

Vector3Dd RayGizmo::getPosition() const
{
    return currentPosition;
}

Vector3Dd RayGizmo::getDirection() const
{
    return currentDirection;
}

void RayGizmo::setRay(const Ray& ray, double rotationAngleInRadians)
{
    java::ArrayList<Ray> rays;
    java::ArrayList<Intersection*> intersections;

    /// BORROW: result of `Function::apply`; valid in this function; never deleted here.
    Intersection* primaryIntersectionRef = intersectionCallback ? intersectionCallback.apply(ray) : 0;
    rays.add(ray);
    intersections.add(primaryIntersectionRef);

    if ( intersectionCallback && primaryIntersectionRef != 0 ) {
        Ray currentRay = ray;
        /// BORROW: `primaryIntersectionRef`, `reflectedIntersectionRef`; valid in this function;
        /// never deleted here.
        Intersection* currentIntersectionRef = primaryIntersectionRef;
        for ( int i = 0; i < maxNumOfReflections; i++ ) {
            /// OWN: deleted in this function.
            Ray* reflectedRay = computeReflectedRay(currentRay, currentIntersectionRef);
            if ( reflectedRay == 0 ) {
                break;
            }
            /// BORROW: result of `Function::apply`; valid in this function; never deleted here.
            Intersection* reflectedIntersectionRef = intersectionCallback.apply(*reflectedRay);
            rays.add(*reflectedRay);
            intersections.add(reflectedIntersectionRef);
            delete reflectedRay;
            if ( reflectedIntersectionRef == 0 ) {
                break;
            }
            currentRay = rays.get(rays.size() - 1);
            currentIntersectionRef = reflectedIntersectionRef;
        }
    }

    /// OWN: handed to `pendingSnapshot`.
    RaySnapshot* snap = new RaySnapshot(rotationAngleInRadians, rays, intersections);
    for ( long i = 0; i < intersections.size(); i++ ) {
        delete intersections.get(i);
    }

    pthread_mutex_lock(&pendingMutex);
    delete pendingSnapshot;
    pendingSnapshot = snap;
    pthread_mutex_unlock(&pendingMutex);

    syncInputGizmo(ray.getOrigin(), ray.getDirection());
    visible = true;
    recordDataArrival();
}

int RayGizmo::getMaxNumOfReflections() const
{
    return maxNumOfReflections;
}

void RayGizmo::setMaxNumOfReflections(int maxNumOfReflections)
{
    this->maxNumOfReflections =
        maxNumOfReflections < 0 ? 0 : maxNumOfReflections;
}

InputGizmo* RayGizmo::getInputGizmo()
{
    return &inputGizmo;
}

void RayGizmo::update()
{
    if ( inactivityThresholdExceeded() ) {
        visible = false;
    }
    previousDataTime = lastDataTime;
}

bool RayGizmo::isVisible() const
{
    return visible;
}

void RayGizmo::setVisible(bool visible)
{
    this->visible = visible;
}

bool RayGizmo::isRollIndicatorEnabled() const
{
    return rollIndicatorEnabled;
}

void RayGizmo::setRollIndicatorEnabled(bool enabled)
{
    rollIndicatorEnabled = enabled;
}

double RayGizmo::getDisableAfterElapsedSeconds() const
{
    return disableAfterElapsedSeconds;
}

void RayGizmo::setDisableAfterElapsedSeconds(double disableAfterElapsedSeconds)
{
    this->disableAfterElapsedSeconds = disableAfterElapsedSeconds;
}

std::time_t RayGizmo::getLastDataTime() const
{
    return lastDataTime;
}

std::time_t RayGizmo::getPreviousDataTime() const
{
    return previousDataTime;
}

RayGizmo::RaySnapshot* RayGizmo::acquireSnapshot()
{
    pthread_mutex_lock(&pendingMutex);
    /// OWN: taken from `pendingSnapshot`; deleted in this function.
    RaySnapshot* snap = pendingSnapshot;
    pendingSnapshot = 0;
    pthread_mutex_unlock(&pendingMutex);

    if ( snap == 0 ) {
        return 0;
    }
    if ( snap->getRays().size() > 0 ) {
        Ray primary = snap->getRays().get(0);
        applyTransform(primary.getOrigin(), primary.getDirection());
        syncInputGizmo(primary.getOrigin(), primary.getDirection());
    }
    currentRotationAngleInRadians = snap->getRotationAngleInRadians();
    delete currentSnapshot;
    currentSnapshot = new RaySnapshot(*snap);
    delete snap;
    return currentSnapshot;
}

RayGizmo::RaySnapshot* RayGizmo::getCurrentSnapshot() const
{
    return currentSnapshot;
}

double RayGizmo::getRotationAngleInRadians() const
{
    return currentRotationAngleInRadians;
}

SimpleBody* RayGizmo::getBody() const
{
    return body;
}

Arrow* RayGizmo::getArrow() const
{
    return arrow;
}

SimpleScene* RayGizmo::buildScene() const
{
    return buildScene(nullptr);
}

SimpleScene* RayGizmo::buildScene(const Camera* cameraRef) const
{
    /// OWN: returned to the caller.
    SimpleScene* scene = new SimpleScene();
    double arrowTotalLength = ARROW_BASE_LENGTH + ARROW_HEAD_LENGTH;
    double thicknessScale = calculateViewThicknessScale(cameraRef);

    if ( currentSnapshot == nullptr || currentSnapshot->getRays().size() == 0 ) {
        double missingRayLength = calculateMissingRayLength(cameraRef,
                                                            currentPosition);
        scene->addBody(buildRayBody(
            Ray(currentPosition, currentDirection), nullptr,
            sourceRayColor, arrowTotalLength, missingRayLength,
            thicknessScale));
        return scene;
    }

    // Source ray (index 0)
    Ray sourceRay = currentSnapshot->getRays().get(0);
    /// BORROW: element of a list; valid in this function; never deleted here.
    Intersection* sourceIntersectionRef = currentSnapshot->getIntersections().get(0);
    double sourceRayLength = sourceIntersectionRef == nullptr ?
        calculateMissingRayLength(cameraRef, sourceRay.getOrigin()) :
        arrowTotalLength;
    scene->addBody(buildRayBody(sourceRay, sourceIntersectionRef, sourceRayColor,
        arrowTotalLength, sourceRayLength, thicknessScale));

    if ( sourceIntersectionRef == nullptr ) {
        addDotBodies(scene, sourceRay, cameraRef, sourceRayLength,
            calculateVisibleNormalLength(cameraRef, sourceRay.getOrigin()),
            sourceRayColor);
    }
    else {
        addNormalBody(scene, sourceIntersectionRef,
            normalRayColors.get(0 % normalRayColors.size()), cameraRef,
            thicknessScale);
    }

    // Reflection bounces (index 1+)
    for ( long i = 1; i < currentSnapshot->getRays().size(); i++ ) {
        Ray reflRay = currentSnapshot->getRays().get(i);
        /// BORROW: element of a list; valid in this function; never deleted here.
        Intersection* reflIntersectionRef = currentSnapshot->getIntersections().get(i);
        ColorRgb reflColor =
            reflectedRayColors.get((i - 1) % reflectedRayColors.size());
        double reflectedRayLength = reflIntersectionRef == nullptr ?
            calculateMissingRayLength(cameraRef, reflRay.getOrigin()) :
            arrowTotalLength;
        scene->addBody(buildRayBody(reflRay, reflIntersectionRef, reflColor,
            arrowTotalLength, reflectedRayLength, thicknessScale));

        if ( reflIntersectionRef == nullptr ) {
            addDotBodies(scene, reflRay, cameraRef, reflectedRayLength,
                calculateVisibleNormalLength(cameraRef, reflRay.getOrigin()),
                reflColor);
        }
        else {
            addNormalBody(scene, reflIntersectionRef,
                normalRayColors.get(i % normalRayColors.size()), cameraRef,
                thicknessScale);
        }
    }

    return scene;
}

SimpleBody* RayGizmo::buildRayBody(
    const Ray& ray, const Intersection* intersectionRef, const ColorRgb& color,
    double arrowTotalLength, double displayedLength,
    double thicknessScale) const
{
    double rayLength = displayedLength;
    if ( intersectionRef != nullptr ) {
        double hitT = intersectionRef->getT();
        if ( hitT > 1e-6 && arrowTotalLength > 1e-6 ) {
            rayLength = hitT;
        }
    }
    /// OWN: handed to the new body, which deletes it.
    Arrow* rayArrow = buildRayArrow(rayLength);
    /// OWN: returned to the caller.
    SimpleBody* rayBody = buildBody(rayArrow, ray.getOrigin(),
        rotationFromZToDirection(ray.getDirection()),
        Vector3Dd(thicknessScale, thicknessScale, 1.0), color);
    rayBody->setGeometry(rayArrow);
    return rayBody;
}

/**
Creates a ray arrow with a fixed-size head.  Only the shaft changes to
reach the requested length, so all non-normal ray tips retain both the
same length and the same shaft/head radius ratio.
*/
Arrow* RayGizmo::buildRayArrow(double requestedLength)
{
    double totalLength = java::Math::max(requestedLength, ARROW_HEAD_LENGTH);
    double shaftLength = java::Math::max(0.0, totalLength - ARROW_HEAD_LENGTH);
    return new Arrow(shaftLength, ARROW_HEAD_LENGTH, ARROW_BASE_RADIUS,
                     ARROW_HEAD_RADIUS);
}

void RayGizmo::addNormalBody(SimpleScene* sceneRef,
    const Intersection* intersectionRef, const ColorRgb& color,
    const Camera* cameraRef, double thicknessScale) const
{
    if ( intersectionRef == nullptr ) {
        return;
    }
    Vector3Dd hitPoint = intersectionRef->getPoint();
    double normalLength = calculateVisibleNormalLength(cameraRef, &hitPoint);
    double arrowTotalLength = ARROW_BASE_LENGTH + ARROW_HEAD_LENGTH;

    sceneRef->addBody(buildBody(arrow, hitPoint,
        rotationFromZToDirection(intersectionRef->getNormal()),
        Vector3Dd(0.5 * thicknessScale, 0.5 * thicknessScale,
                  normalLength / arrowTotalLength),
        color));
}

void RayGizmo::addDotBodies(SimpleScene* sceneRef, const Ray& ray,
    const Camera* cameraRef, double rayLength, double normalLength,
    const ColorRgb& rayColor) const
{
    double len = ray.getDirection().length();
    if ( len < VSDK::EPSILON ) {
        return;
    }
    Vector3Dd dir = ray.getDirection().multiply(1.0 / len);
    Vector3Dd origin = ray.getOrigin();
    double sphereRadius = (cameraRef == nullptr ?
        ARROW_BASE_RADIUS : normalLength * 0.05) / 3.0;
    double sphereScale = sphereRadius / ARROW_BASE_RADIUS;
    double firstDotOffset = cameraRef == nullptr ?
        rayLength * 0.25 : 2.5 * sphereRadius;
    double dotSpacing = cameraRef == nullptr ? rayLength * 0.25 : 3.0 * sphereRadius;

    for ( int i = 0; i < 3; i++ ) {
        double dotDistance = rayLength + firstDotOffset + i * dotSpacing;
        Vector3Dd dotPos = origin.add(dir.multiply(dotDistance));
        /// OWN: handed to list `simpleBodies`.
        SimpleBody* b = buildDotBody(dotSphere, dotPos, rayColor);
        b->setScale(Vector3Dd(sphereScale, sphereScale, sphereScale));
        sceneRef->addBody(b);
    }
}

SimpleBody* RayGizmo::buildBody(
    Arrow* geometryRef, const Vector3Dd& position, const Matrix4x4d& rotation,
    const Vector3Dd& scale, const ColorRgb& color)
{
    /// OWN: returned to the caller.
    SimpleBody* b = new SimpleBody();
    b->setGeometryReference(geometryRef);
    b->setPosition(position);
    b->setRotation(rotation);
    b->setScale(scale);
    b->setMaterial(materialFromColor(color));
    return b;
}

SimpleBody* RayGizmo::buildDotBody(Sphere* geometryRef, const Vector3Dd& position, const ColorRgb& color)
{
    /// OWN: returned to the caller.
    SimpleBody* b = new SimpleBody();
    // The sphere is owned by the gizmo, and shared by all the dots
    b->setGeometryReference(geometryRef);
    b->setPosition(position);
    b->setMaterial(materialFromColor(color));
    return b;
}

double RayGizmo::calculateViewThicknessScale(const Camera* cameraRef)
{
    if ( cameraRef == nullptr ) {
        return 1.0;
    }
    if ( cameraRef->getProjectionMode() == Camera::PROJECTION_MODE_ORTHOGONAL ) {
        return 1.0 / java::Math::max(cameraRef->getOrthogonalZoom(),
                                     VSDK::EPSILON);
    }

    double halfFovRadians = java::Math::toRadians(cameraRef->getFov()) / 2.0;
    double referenceHalfFovRadians =
        java::Math::toRadians(REFERENCE_VERTICAL_FOV_DEGREES) / 2.0;
    return java::Math::max(std::tan(halfFovRadians), VSDK::EPSILON) /
        std::tan(referenceHalfFovRadians);
}

double RayGizmo::calculateVisibleNormalLength(const Camera* cameraRef,
                                              const Vector3Dd* positionRef)
{
    double legacyLength = ARROW_BASE_LENGTH + ARROW_HEAD_LENGTH;
    if ( cameraRef == nullptr || positionRef == nullptr ) {
        return legacyLength;
    }

    double viewportHeight = java::Math::max(cameraRef->getViewportYSize(), 1.0);
    double targetPixels = NORMAL_VIEWPORT_HEIGHT_FRACTION * viewportHeight;
    double worldPerPixel;

    if ( cameraRef->getProjectionMode() == Camera::PROJECTION_MODE_ORTHOGONAL ) {
        double worldViewHeight = 2.0 / java::Math::max(
            std::fabs(cameraRef->getOrthogonalZoom()), VSDK::EPSILON);
        worldPerPixel = worldViewHeight / viewportHeight;
    }
    else {
        Vector3Dd toPoint = positionRef->subtract(cameraRef->getPosition());
        double depth = java::Math::max(
            std::fabs(toPoint.dotProduct(cameraRef->getFront())),
            cameraRef->getNearPlaneDistance());
        double halfFovRadians = java::Math::toRadians(cameraRef->getFov()) / 2.0;
        double worldViewHeight = 2.0 * depth * java::Math::max(
            std::tan(halfFovRadians), VSDK::EPSILON);
        worldPerPixel = worldViewHeight / viewportHeight;
    }
    return targetPixels * worldPerPixel;
}

double RayGizmo::calculateVisibleNormalLength(const Camera* cameraRef,
                                              const Vector3Dd& position)
{
    return calculateVisibleNormalLength(cameraRef, &position);
}

double RayGizmo::calculateMissingRayLength(const Camera* cameraRef,
                                           const Vector3Dd& origin)
{
    return 2.0 * calculateVisibleNormalLength(cameraRef, &origin);
}

Matrix4x4d RayGizmo::getRollIndicatorModelMatrix(const Camera* cameraRef) const
{
    double thicknessScale = calculateViewThicknessScale(cameraRef);
    Matrix4x4d thickness = Matrix4x4d().scale(thicknessScale, thicknessScale,
                                              1.0);
    return body->getTransformationMatrix().multiply(thickness);
}

Matrix4x4d RayGizmo::getRollIndicatorTransformation(const Camera* cameraRef) const
{
    return getRollIndicatorModelMatrix(cameraRef).multiply(
        Matrix4x4d().axisRotation(getRotationAngleInRadians(), 0, 0, 1));
}

SimpleMaterial RayGizmo::createRollIndicatorMaterial()
{
    SimpleMaterial m;
    m = m.withAmbient(ColorRgb(0.3, 0.3, 0.0));
    m = m.withDiffuse(ColorRgb(1.0, 0.9, 0.0));
    m = m.withSpecular(ColorRgb(1.0, 1.0, 0.8));
    m = m.withPhongExponent(64.0);
    return m;
}

RendererConfiguration RayGizmo::createSurfaceQuality()
{
    RendererConfiguration quality;
    quality.setSurfaces(true);
    quality.setWires(false);
    quality.setPoints(false);
    quality.setTexture(false);
    quality.setBumpMap(false);
    return quality;
}

java::ArrayList<Light*> RayGizmo::selectLights(
    const java::ArrayList<Light*>& lights, const Camera* cameraRef,
    PointLight* headLightRef)
{
    if ( lights.size() == 0 ) {
        java::ArrayList<Light*> selected;
        *headLightRef = PointLight(cameraRef->getPosition(), ColorRgb(1, 1, 1));
        selected.add(headLightRef);
        return selected;
    }
    return lights;
}

RayGizmo::RollIndicatorMesh RayGizmo::buildRollIndicatorMesh()
{
    RollIndicatorMesh mesh;
    // P0=tip, P1=base-left, P2=base-right.
    float positions[9] = {
        ROLL_INDICATOR_OUTER_RADIUS,  0.0f,                 ROLL_INDICATOR_TIP_Z,
        ROLL_INDICATOR_INNER_RADIUS, -ROLL_INDICATOR_HALF_WIDTH,  0.0f,
        ROLL_INDICATOR_INNER_RADIUS,  ROLL_INDICATOR_HALF_WIDTH,  0.0f
    };
    float uvs[6] = { 0.5f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f };
    float ax = ROLL_INDICATOR_INNER_RADIUS - ROLL_INDICATOR_OUTER_RADIUS;
    float ay = -ROLL_INDICATOR_HALF_WIDTH;
    float az = -ROLL_INDICATOR_TIP_Z;
    float bx = ROLL_INDICATOR_INNER_RADIUS - ROLL_INDICATOR_OUTER_RADIUS;
    float by = ROLL_INDICATOR_HALF_WIDTH;
    float bz = -ROLL_INDICATOR_TIP_Z;
    float nx = ay*bz - az*by;
    float ny = az*bx - ax*bz;
    float nz = ax*by - ay*bx;
    float normalLength = (float)std::sqrt(nx*nx + ny*ny + nz*nz);
    int i;

    nx /= normalLength;
    ny /= normalLength;
    nz /= normalLength;
    for ( i = 0; i < 9; i++ ) {
        mesh.getPositions()[i] = positions[i];
    }
    for ( i = 0; i < 3; i++ ) {
        mesh.getNormals()[3*i] = nx;
        mesh.getNormals()[3*i + 1] = ny;
        mesh.getNormals()[3*i + 2] = nz;
    }
    for ( i = 0; i < 6; i++ ) {
        mesh.getUvs()[i] = uvs[i];
    }
    return mesh;
}

SimpleMaterial* RayGizmo::materialFromColor(const ColorRgb& color)
{
    /// OWN: returned to the caller.
    SimpleMaterial* m = new SimpleMaterial();
    *m = m->withAmbient(ColorRgb(color.r() * 0.1, color.g() * 0.1, color.b() * 0.1));
    *m = m->withDiffuse(color);
    *m = m->withSpecular(ColorRgb(1.0, 1.0, 1.0));
    *m = m->withPhongExponent(32.0);
    return m;
}

ColorRgb RayGizmo::getSourceRayColor() const
{
    return sourceRayColor;
}

void RayGizmo::setSourceRayColor(const ColorRgb& sourceRayColor)
{
    this->sourceRayColor = sourceRayColor;
}

java::ArrayList<ColorRgb>& RayGizmo::getNormalRayColors()
{
    return normalRayColors;
}

void RayGizmo::setNormalRayColors(const java::ArrayList<ColorRgb>& normalRayColors)
{
    this->normalRayColors = normalRayColors;
}

java::ArrayList<ColorRgb>& RayGizmo::getReflectedRayColors()
{
    return reflectedRayColors;
}

void RayGizmo::setReflectedRayColors(const java::ArrayList<ColorRgb>& reflectedRayColors)
{
    this->reflectedRayColors = reflectedRayColors;
}

java::ArrayList<ColorRgb>& RayGizmo::getRefractedRayColors()
{
    return refractedRayColors;
}

void RayGizmo::setRefractedRayColors(const java::ArrayList<ColorRgb>& refractedRayColors)
{
    this->refractedRayColors = refractedRayColors;
}

void RayGizmo::recordDataArrival()
{
    previousDataTime = lastDataTime;
    lastDataTime = std::time(0);
}

bool RayGizmo::inactivityThresholdExceeded() const
{
    double elapsed = std::difftime(std::time(0), lastDataTime);
    return disableAfterElapsedSeconds > 0.0 && elapsed > disableAfterElapsedSeconds;
}

void RayGizmo::applyTransform(const Vector3Dd& position, const Vector3Dd& direction)
{
    currentPosition = position;
    currentDirection = direction;

    Matrix4x4d rotation = rotationFromZToDirection(direction);
    Matrix4x4d rotationInverse = rotation.invert();

    body->setPosition(position);
    body->setRotation(rotation);
    body->setRotationInverse(rotationInverse);
}

void RayGizmo::syncInputGizmo(const Vector3Dd& position, const Vector3Dd& direction)
{
    Vector3Dd d = direction.length() > VSDK::EPSILON ?
        direction.normalized() : Vector3Dd(0, 0, 1);
    double yaw = std::atan2(d.y(), d.x());
    double pitch = std::asin(java::Math::max(-1.0, java::Math::min(1.0, d.z())));

    inputGizmo.setValue(0, position.x());
    inputGizmo.setValue(1, position.y());
    inputGizmo.setValue(2, position.z());
    inputGizmo.setValue(3, yaw * 180.0 / M_PI);
    inputGizmo.setValue(4, pitch * 180.0 / M_PI);
}

Ray* RayGizmo::computeReflectedRay(const Ray& incomingRay, const Intersection* intersectionRef)
{
    if ( intersectionRef == 0 ) {
        return 0;
    }
    Vector3Dd hitPoint = intersectionRef->getPoint();
    Vector3Dd normal = intersectionRef->getNormal();
    double normalLen = normal.length();
    if ( normalLen < VSDK::EPSILON ) {
        return 0;
    }
    Vector3Dd n = normal.multiply(1.0 / normalLen);
    Vector3Dd d = incomingRay.getDirection();
    double dot = d.dotProduct(n);
    Vector3Dd r = d.subtract(n.multiply(2.0 * dot));
    if ( r.length() < VSDK::EPSILON ) {
        return 0;
    }
    Vector3Dd origin = hitPoint.add(n.multiply(1e-4));
    return new Ray(origin, r);
}

Matrix4x4d RayGizmo::rotationFromZToDirection(const Vector3Dd& direction)
{
    double len = direction.length();
    if ( len < VSDK::EPSILON ) {
        return Matrix4x4d();
    }

    Vector3Dd d = direction.multiply(1.0 / len);
    Vector3Dd z(0, 0, 1);
    double dot = z.dotProduct(d);

    if ( dot > 1.0 - VSDK::EPSILON ) {
        return Matrix4x4d();
    }
    if ( dot < -1.0 + VSDK::EPSILON ) {
        return Matrix4x4d().axisRotation(M_PI, 1, 0, 0);
    }

    Vector3Dd axis = z.crossProduct(d).normalized();
    double angle = std::acos(dot);
    return Matrix4x4d().axisRotation(angle, axis.x(), axis.y(), axis.z());
}
