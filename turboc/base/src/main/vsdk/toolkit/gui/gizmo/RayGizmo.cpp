#include <math.h>
#include <stddef.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/volume/Arrow.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/gui/gizmo/RayGizmo.h"
#include "java/lang/Math.h"
#include "java/lang/RuntimeException.h"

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
// Colors of the boxes of the input gizmo: x, y, z, yaw and pitch. C++ port
// note: red, green and blue, as Turbo C++ 3.0 mistakes an array of ColorRgb
// for the element type of the ArrayList<ColorRgb> of this file
static const double INPUT_FIELD_COLORS[RayGizmo::NUMBER_OF_INPUT_FIELDS][3] = {
    { 1, 0, 0 },
    { 0, 1, 0 },
    { 0, 0, 1 },
    { 1, 1, 0 },
    { 0, 1, 1 }
};

RayGizmo::RaySnapshot::RaySnapshot()
    : rotationAngleInRadians(0.0)
{
}

RayGizmo::RaySnapshot::RaySnapshot(
    double rotationAngleInRadians,
    const ArrayList<Ray>& rays,
    const ArrayList<Intersection*>& intersections)
    : rotationAngleInRadians(rotationAngleInRadians)
{
    if ( rays.size() != intersections.size() ) {
        throw RuntimeException("rays and intersections must be the same size");
    }
    for ( long i = 0; i < rays.size(); i++ ) {
        this->rays.add(rays.get(i));
        Intersection* p = intersections.get(i);
        this->intersections.add(p == 0 ? 0 : new Intersection(*p));
    }
}

RayGizmo::RaySnapshot::RaySnapshot(const RaySnapshot& other)
    : rotationAngleInRadians(other.rotationAngleInRadians)
{
    for ( long i = 0; i < other.rays.size(); i++ ) {
        rays.add(other.rays.get(i));
        Intersection* p = other.intersections.get(i);
        intersections.add(p == 0 ? 0 : new Intersection(*p));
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
        Intersection* p = other.intersections.get(i);
        intersections.add(p == 0 ? 0 : new Intersection(*p));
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

RayGizmo::RayGizmo(Function<const Ray&, Intersection*>* intersectionCallback, int maxNumOfReflections)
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
      lastDataTime(time(0)),
      previousDataTime(time(0)),
      visible(TRUE),
      rollIndicatorEnabled(FALSE),
      disableAfterElapsedSeconds(DEFAULT_DISABLE_TIME),
      sourceRayColor(DEFAULT_RAY_COLOR)
{
    pthread_mutex_init(&pendingMutex, 0);

    // The arrow is owned by the gizmo, and shared with the normal bodies
    body->setGeometryReference(arrow);

    SimpleMaterial* mat = new SimpleMaterial();
    *mat = mat->withAmbient(ColorRgb(0.1, 0.0, 0.0));
    *mat = mat->withDiffuse(ColorRgb(0.9, 0.2, 0.1));
    *mat = mat->withSpecular(ColorRgb(1.0, 1.0, 1.0));
    *mat = mat->withPhongExponent(32.0);
    body->setMaterial(mat);

    for ( int i = 0; i < NUMBER_OF_INPUT_FIELDS; i++ ) {
        inputGizmo.setFieldColor(i, ColorRgb(INPUT_FIELD_COLORS[i][0],
            INPUT_FIELD_COLORS[i][1], INPUT_FIELD_COLORS[i][2]));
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
    clearSceneArrows();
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
    ArrayList<Ray> rays;
    ArrayList<Intersection*> intersections;

    Intersection* primaryIntersection = intersectionCallback != NULL ? intersectionCallback->apply(ray) : 0;
    rays.add(ray);
    intersections.add(primaryIntersection);

    if ( intersectionCallback != NULL && primaryIntersection != 0 ) {
        Ray currentRay = ray;
        Intersection* currentIntersection = primaryIntersection;
        for ( int i = 0; i < maxNumOfReflections; i++ ) {
            Ray* reflectedRay = computeReflectedRay(currentRay, currentIntersection);
            if ( reflectedRay == 0 ) {
                break;
            }
            Intersection* reflectedIntersection = intersectionCallback->apply(*reflectedRay);
            rays.add(*reflectedRay);
            intersections.add(reflectedIntersection);
            delete reflectedRay;
            if ( reflectedIntersection == 0 ) {
                break;
            }
            currentRay = rays.get(rays.size() - 1);
            currentIntersection = reflectedIntersection;
        }
    }

    RaySnapshot* snap = new RaySnapshot(rotationAngleInRadians, rays, intersections);
    for ( long i = 0; i < intersections.size(); i++ ) {
        delete intersections.get(i);
    }

    pthread_mutex_lock(&pendingMutex);
    delete pendingSnapshot;
    pendingSnapshot = snap;
    pthread_mutex_unlock(&pendingMutex);

    syncInputGizmo(ray.getOrigin(), ray.getDirection());
    visible = TRUE;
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
        visible = FALSE;
    }
    previousDataTime = lastDataTime;
}

BOOLEAN RayGizmo::isVisible() const
{
    return visible;
}

void RayGizmo::setVisible(BOOLEAN visible)
{
    this->visible = visible;
}

BOOLEAN RayGizmo::isRollIndicatorEnabled() const
{
    return rollIndicatorEnabled;
}

void RayGizmo::setRollIndicatorEnabled(BOOLEAN enabled)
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

time_t RayGizmo::getLastDataTime() const
{
    return lastDataTime;
}

time_t RayGizmo::getPreviousDataTime() const
{
    return previousDataTime;
}

RayGizmo::RaySnapshot* RayGizmo::acquireSnapshot()
{
    pthread_mutex_lock(&pendingMutex);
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
    return buildScene(NULL);
}

SimpleScene* RayGizmo::buildScene(const Camera* camera) const
{
    SimpleScene* scene = new SimpleScene();
    double arrowTotalLength = ARROW_BASE_LENGTH + ARROW_HEAD_LENGTH;
    double thicknessScale = calculateViewThicknessScale(camera);

    clearSceneArrows();
    if ( currentSnapshot == NULL || currentSnapshot->getRays().size() == 0 ) {
        double missingRayLength = calculateMissingRayLength(camera,
                                                            currentPosition);
        scene->addBody(buildRayBody(
            Ray(currentPosition, currentDirection), NULL,
            sourceRayColor, arrowTotalLength, missingRayLength,
            thicknessScale));
        return scene;
    }

    // Source ray (index 0)
    Ray sourceRay = currentSnapshot->getRays().get(0);
    Intersection* sourceIntersection = currentSnapshot->getIntersections().get(0);
    double sourceRayLength = sourceIntersection == NULL ?
        calculateMissingRayLength(camera, sourceRay.getOrigin()) :
        arrowTotalLength;
    scene->addBody(buildRayBody(sourceRay, sourceIntersection, sourceRayColor,
        arrowTotalLength, sourceRayLength, thicknessScale));

    if ( sourceIntersection == NULL ) {
        addDotBodies(scene, sourceRay, camera, sourceRayLength,
            calculateVisibleNormalLength(camera, sourceRay.getOrigin()),
            sourceRayColor);
    }
    else {
        addNormalBody(scene, sourceIntersection,
            normalRayColors.get(0 % normalRayColors.size()), camera,
            thicknessScale);
    }

    // Reflection bounces (index 1+)
    for ( long i = 1; i < currentSnapshot->getRays().size(); i++ ) {
        Ray reflRay = currentSnapshot->getRays().get(i);
        Intersection* reflIntersection = currentSnapshot->getIntersections().get(i);
        ColorRgb reflColor =
            reflectedRayColors.get((i - 1) % reflectedRayColors.size());
        double reflectedRayLength = reflIntersection == NULL ?
            calculateMissingRayLength(camera, reflRay.getOrigin()) :
            arrowTotalLength;
        scene->addBody(buildRayBody(reflRay, reflIntersection, reflColor,
            arrowTotalLength, reflectedRayLength, thicknessScale));

        if ( reflIntersection == NULL ) {
            addDotBodies(scene, reflRay, camera, reflectedRayLength,
                calculateVisibleNormalLength(camera, reflRay.getOrigin()),
                reflColor);
        }
        else {
            addNormalBody(scene, reflIntersection,
                normalRayColors.get(i % normalRayColors.size()), camera,
                thicknessScale);
        }
    }

    return scene;
}

void RayGizmo::clearSceneArrows() const
{
    for ( long i = 0; i < sceneArrows.size(); i++ ) {
        delete sceneArrows.get(i);
    }
    sceneArrows.clear();
}

SimpleBody* RayGizmo::buildRayBody(
    const Ray& ray, const Intersection* intersection, const ColorRgb& color,
    double arrowTotalLength, double displayedLength,
    double thicknessScale) const
{
    double rayLength = displayedLength;
    if ( intersection != NULL ) {
        double hitT = intersection->getT();
        if ( hitT > 1e-6 && arrowTotalLength > 1e-6 ) {
            rayLength = hitT;
        }
    }
    Arrow* rayArrow = buildRayArrow(rayLength);
    sceneArrows.add(rayArrow);
    return buildBody(rayArrow, ray.getOrigin(),
        rotationFromZToDirection(ray.getDirection()),
        Vector3Dd(thicknessScale, thicknessScale, 1.0), color);
}

/**
Creates a ray arrow with a fixed-size head.  Only the shaft changes to
reach the requested length, so all non-normal ray tips retain both the
same length and the same shaft/head radius ratio.
*/
Arrow* RayGizmo::buildRayArrow(double requestedLength)
{
    double totalLength = Math::max(requestedLength, ARROW_HEAD_LENGTH);
    double shaftLength = Math::max(0.0, totalLength - ARROW_HEAD_LENGTH);
    return new Arrow(shaftLength, ARROW_HEAD_LENGTH, ARROW_BASE_RADIUS,
                     ARROW_HEAD_RADIUS);
}

void RayGizmo::addNormalBody(SimpleScene* scene,
    const Intersection* intersection, const ColorRgb& color,
    const Camera* camera, double thicknessScale) const
{
    if ( intersection == NULL ) {
        return;
    }
    Vector3Dd hitPoint = intersection->getPoint();
    double normalLength = calculateVisibleNormalLength(camera, &hitPoint);
    double arrowTotalLength = ARROW_BASE_LENGTH + ARROW_HEAD_LENGTH;

    scene->addBody(buildBody(arrow, hitPoint,
        rotationFromZToDirection(intersection->getNormal()),
        Vector3Dd(0.5 * thicknessScale, 0.5 * thicknessScale,
                  normalLength / arrowTotalLength),
        color));
}

void RayGizmo::addDotBodies(SimpleScene* scene, const Ray& ray,
    const Camera* camera, double rayLength, double normalLength,
    const ColorRgb& rayColor) const
{
    double len = ray.getDirection().length();
    if ( len < VSDK::EPSILON ) {
        return;
    }
    Vector3Dd dir = ray.getDirection().multiply(1.0 / len);
    Vector3Dd origin = ray.getOrigin();
    double sphereRadius = (camera == NULL ?
        ARROW_BASE_RADIUS : normalLength * 0.05) / 3.0;
    double sphereScale = sphereRadius / ARROW_BASE_RADIUS;
    double firstDotOffset = camera == NULL ?
        rayLength * 0.25 : 2.5 * sphereRadius;
    double dotSpacing = camera == NULL ? rayLength * 0.25 : 3.0 * sphereRadius;

    for ( int i = 0; i < 3; i++ ) {
        double dotDistance = rayLength + firstDotOffset + i * dotSpacing;
        Vector3Dd dotPos = origin.add(dir.multiply(dotDistance));
        SimpleBody* b = buildDotBody(dotSphere, dotPos, rayColor);
        b->setScale(Vector3Dd(sphereScale, sphereScale, sphereScale));
        scene->addBody(b);
    }
}

SimpleBody* RayGizmo::buildBody(
    Arrow* geometry, const Vector3Dd& position, const Matrix4x4d& rotation,
    const Vector3Dd& scale, const ColorRgb& color)
{
    SimpleBody* b = new SimpleBody();
    // The geometries are owned by the gizmo (see `buildScene`)
    b->setGeometryReference(geometry);
    b->setPosition(position);
    b->setRotation(rotation);
    b->setScale(scale);
    b->setMaterial(materialFromColor(color));
    return b;
}

SimpleBody* RayGizmo::buildDotBody(Sphere* geometry, const Vector3Dd& position, const ColorRgb& color)
{
    SimpleBody* b = new SimpleBody();
    // The sphere is owned by the gizmo, and shared by all the dots
    b->setGeometryReference(geometry);
    b->setPosition(position);
    b->setMaterial(materialFromColor(color));
    return b;
}

double RayGizmo::calculateViewThicknessScale(const Camera* camera)
{
    if ( camera == NULL ) {
        return 1.0;
    }
    if ( camera->getProjectionMode() == Camera::PROJECTION_MODE_ORTHOGONAL ) {
        return 1.0 / Math::max(camera->getOrthogonalZoom(),
                                     VSDK::EPSILON);
    }

    double halfFovRadians = Math::toRadians(camera->getFov()) / 2.0;
    double referenceHalfFovRadians =
        Math::toRadians(REFERENCE_VERTICAL_FOV_DEGREES) / 2.0;
    return Math::max(tan(halfFovRadians), VSDK::EPSILON) /
        tan(referenceHalfFovRadians);
}

double RayGizmo::calculateVisibleNormalLength(const Camera* camera,
                                              const Vector3Dd* position)
{
    double legacyLength = ARROW_BASE_LENGTH + ARROW_HEAD_LENGTH;
    if ( camera == NULL || position == NULL ) {
        return legacyLength;
    }

    double viewportHeight = Math::max(camera->getViewportYSize(), 1.0);
    double targetPixels = NORMAL_VIEWPORT_HEIGHT_FRACTION * viewportHeight;
    double worldPerPixel;

    if ( camera->getProjectionMode() == Camera::PROJECTION_MODE_ORTHOGONAL ) {
        double worldViewHeight = 2.0 / Math::max(
            fabs(camera->getOrthogonalZoom()), VSDK::EPSILON);
        worldPerPixel = worldViewHeight / viewportHeight;
    }
    else {
        Vector3Dd toPoint = position->subtract(camera->getPosition());
        double depth = Math::max(
            fabs(toPoint.dotProduct(camera->getFront())),
            camera->getNearPlaneDistance());
        double halfFovRadians = Math::toRadians(camera->getFov()) / 2.0;
        double worldViewHeight = 2.0 * depth * Math::max(
            tan(halfFovRadians), VSDK::EPSILON);
        worldPerPixel = worldViewHeight / viewportHeight;
    }
    return targetPixels * worldPerPixel;
}

double RayGizmo::calculateVisibleNormalLength(const Camera* camera,
                                              const Vector3Dd& position)
{
    return calculateVisibleNormalLength(camera, &position);
}

double RayGizmo::calculateMissingRayLength(const Camera* camera,
                                           const Vector3Dd& origin)
{
    return 2.0 * calculateVisibleNormalLength(camera, &origin);
}

Matrix4x4d RayGizmo::getRollIndicatorModelMatrix(const Camera* camera) const
{
    double thicknessScale = calculateViewThicknessScale(camera);
    Matrix4x4d thickness = Matrix4x4d().scale(thicknessScale, thicknessScale,
                                              1.0);
    return body->getTransformationMatrix().multiply(thickness);
}

Matrix4x4d RayGizmo::getRollIndicatorTransformation(const Camera* camera) const
{
    return getRollIndicatorModelMatrix(camera).multiply(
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
    quality.setSurfaces(TRUE);
    quality.setWires(FALSE);
    quality.setPoints(FALSE);
    quality.setTexture(FALSE);
    quality.setBumpMap(FALSE);
    return quality;
}

ArrayList<Light*> RayGizmo::selectLights(
    const ArrayList<Light*>& lights, const Camera* camera,
    PointLight* headLight)
{
    if ( lights.size() == 0 ) {
        ArrayList<Light*> selected;
        *headLight = PointLight(camera->getPosition(), ColorRgb(1, 1, 1));
        selected.add(headLight);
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
    float normalLength = (float)sqrt(nx*nx + ny*ny + nz*nz);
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

ArrayList<ColorRgb>& RayGizmo::getNormalRayColors()
{
    return normalRayColors;
}

void RayGizmo::setNormalRayColors(const ArrayList<ColorRgb>& normalRayColors)
{
    this->normalRayColors = normalRayColors;
}

ArrayList<ColorRgb>& RayGizmo::getReflectedRayColors()
{
    return reflectedRayColors;
}

void RayGizmo::setReflectedRayColors(const ArrayList<ColorRgb>& reflectedRayColors)
{
    this->reflectedRayColors = reflectedRayColors;
}

ArrayList<ColorRgb>& RayGizmo::getRefractedRayColors()
{
    return refractedRayColors;
}

void RayGizmo::setRefractedRayColors(const ArrayList<ColorRgb>& refractedRayColors)
{
    this->refractedRayColors = refractedRayColors;
}

void RayGizmo::recordDataArrival()
{
    previousDataTime = lastDataTime;
    lastDataTime = time(0);
}

BOOLEAN RayGizmo::inactivityThresholdExceeded() const
{
    double elapsed = difftime(time(0), lastDataTime);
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
    double yaw = atan2(d.y(), d.x());
    double pitch = asin(Math::max(-1.0, Math::min(1.0, d.z())));

    inputGizmo.setValue(0, position.x());
    inputGizmo.setValue(1, position.y());
    inputGizmo.setValue(2, position.z());
    inputGizmo.setValue(3, yaw * 180.0 / M_PI);
    inputGizmo.setValue(4, pitch * 180.0 / M_PI);
}

Ray* RayGizmo::computeReflectedRay(const Ray& incomingRay, const Intersection* intersection)
{
    if ( intersection == 0 ) {
        return 0;
    }
    Vector3Dd hitPoint = intersection->getPoint();
    Vector3Dd normal = intersection->getNormal();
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
    double angle = acos(dot);
    return Matrix4x4d().axisRotation(angle, axis.x(), axis.y(), axis.z());
}

// Integral constants bound to references (i.e. by `?:`) need a
// definition out of the class in C++98
