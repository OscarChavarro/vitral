#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/gui/gizmo/CameraControlGizmoAnimation.h"

constexpr double CameraControlGizmoAnimation::DEFAULT_DURATION_IN_SECONDS;

CameraControlGizmoAnimation::CameraControlGizmoAnimation(Camera* cameraRef,
    const Matrix4x4d& targetRotation, double durationInSeconds)
{
    long long duration = (long long)(durationInSeconds * 1.0e9);

    this->cameraRef = cameraRef;
    this->pivot = cameraRef->getFocusedPosition();
    this->distance = cameraRef->getFocusedPosition().subtract(
        cameraRef->getPosition()).length();
    this->startRotation = cameraRef->getRotation().withoutTranslation();
    this->targetRotation = Matrix4x4d(targetRotation).withoutTranslation();
    this->durationInNanoseconds = duration > 0 ? duration : 0;

    double axisAngle[4];
    extractAxisAngle(
        this->targetRotation.multiply(startRotation.transpose()), axisAngle);
    this->axis = Vector3Dd(axisAngle[0], axisAngle[1], axisAngle[2]);
    this->angle = axisAngle[3];
    this->startTime = 0;
    this->started = false;
    this->running = true;
}

bool
CameraControlGizmoAnimation::isRunning() const
{
    return running;
}

Camera*
CameraControlGizmoAnimation::getCamera() const
{
    return cameraRef;
}

double
CameraControlGizmoAnimation::getAngle() const
{
    return angle;
}

bool
CameraControlGizmoAnimation::advance(long long nanoTime)
{
    if ( !running ) {
        return false;
    }
    if ( !started ) {
        started = true;
        startTime = nanoTime;
    }
    double s = 1.0;
    if ( durationInNanoseconds > 0 ) {
        s = (double)(nanoTime - startTime) / (double)durationInNanoseconds;
    }
    if ( s >= 1.0 ) {
        finish();
        return true;
    }
    applyFraction(easeInOut(java::Math::max(0.0, s)));
    return true;
}

void
CameraControlGizmoAnimation::finish()
{
    running = false;
    applyRotation(targetRotation);
}

void
CameraControlGizmoAnimation::cancel()
{
    running = false;
}

double
CameraControlGizmoAnimation::easeInOut(double s)
{
    return s * s * (3 - 2 * s);
}

void
CameraControlGizmoAnimation::applyFraction(double fraction)
{
    if ( angle == 0.0 ) {
        applyRotation(targetRotation);
        return;
    }
    Matrix4x4d partial = Matrix4x4d().axisRotation(angle * fraction, axis);
    applyRotation(partial.multiply(startRotation));
}

void
CameraControlGizmoAnimation::applyRotation(const Matrix4x4d& rotation)
{
    Vector3Dd front = Vector3Dd(rotation.get(0, 0), rotation.get(1, 0),
        rotation.get(2, 0)).normalized();

    cameraRef->setRotation(rotation);
    cameraRef->setPosition(pivot.subtract(front.multiply(distance)));
    cameraRef->updateVectors();
}

void
CameraControlGizmoAnimation::extractAxisAngle(const Matrix4x4d& r,
    double outRef[4])
{
    double trace = r.get(0, 0) + r.get(1, 1) + r.get(2, 2);
    double cosine = java::Math::max(-1.0,
        java::Math::min(1.0, (trace - 1.0) / 2.0));
    double angle = java::Math::acos(cosine);
    double x = r.get(2, 1) - r.get(1, 2);
    double y = r.get(0, 2) - r.get(2, 0);
    double z = r.get(1, 0) - r.get(0, 1);
    double length = java::Math::sqrt(x * x + y * y + z * z);

    if ( angle < 1e-9 ) {
        outRef[0] = 0;
        outRef[1] = 0;
        outRef[2] = 1;
        outRef[3] = 0;
        return;
    }
    if ( length > 1e-6 ) {
        outRef[0] = x / length;
        outRef[1] = y / length;
        outRef[2] = z / length;
        outRef[3] = angle;
        return;
    }

    // Half turn: R = 2 a a^T - I, the axis comes from the diagonal
    double xx = java::Math::sqrt(java::Math::max(0.0, (r.get(0, 0) + 1) / 2));
    double yy = java::Math::sqrt(java::Math::max(0.0, (r.get(1, 1) + 1) / 2));
    double zz = java::Math::sqrt(java::Math::max(0.0, (r.get(2, 2) + 1) / 2));
    if ( xx >= yy && xx >= zz ) {
        yy = (r.get(0, 1) + r.get(1, 0)) / (4 * xx);
        zz = (r.get(0, 2) + r.get(2, 0)) / (4 * xx);
    }
    else if ( yy >= zz ) {
        xx = (r.get(0, 1) + r.get(1, 0)) / (4 * yy);
        zz = (r.get(1, 2) + r.get(2, 1)) / (4 * yy);
    }
    else {
        xx = (r.get(0, 2) + r.get(2, 0)) / (4 * zz);
        yy = (r.get(1, 2) + r.get(2, 1)) / (4 * zz);
    }
    double l = java::Math::sqrt(xx * xx + yy * yy + zz * zz);
    outRef[0] = xx / l;
    outRef[1] = yy / l;
    outRef[2] = zz / l;
    outRef[3] = java::Math::PI;
}
