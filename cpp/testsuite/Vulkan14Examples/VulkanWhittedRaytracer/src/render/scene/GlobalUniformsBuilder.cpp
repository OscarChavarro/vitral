#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "render/scene/GlobalUniformsBuilder.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Df.h"
#include "vsdk/toolkit/environment/camera/Camera.h"

void
GlobalUniformsBuilder::identity(float *m)
{
    for (int i = 0; i < 16; i++) {
        m[i] = 0.0f;
    }
    m[0] = m[5] = m[10] = m[15] = 1.0f;
}

void
GlobalUniformsBuilder::multiply(const float *a, const float *b, float *c)
{
    for (int i = 0; i < 16; i++) {
        c[i] = 0.0f;
    }
    for (int col = 0; col < 4; col++) {
        for (int row = 0; row < 4; row++) {
            for (int k = 0; k < 4; k++) {
                c[col * 4 + row] += a[k * 4 + row] * b[col * 4 + k];
            }
        }
    }
}

void
GlobalUniformsBuilder::lookAtRh(
    const float *eyeData, const float *centerData, const float *upData, float *m)
{
    const Vector3Df eye(eyeData[0], eyeData[1], eyeData[2]);
    const Vector3Df center(centerData[0], centerData[1], centerData[2]);
    const Vector3Df up(upData[0], upData[1], upData[2]);
    const Vector3Df f = center.subtract(eye).normalized();
    const Vector3Df s = f.crossProduct(up).normalized();
    const Vector3Df u = s.crossProduct(f);
    identity(m);
    m[0] = s.x();
    m[1] = u.x();
    m[2] = -f.x();
    m[4] = s.y();
    m[5] = u.y();
    m[6] = -f.y();
    m[8] = s.z();
    m[9] = u.z();
    m[10] = -f.z();
    m[12] = -s.dotProduct(eye);
    m[13] = -u.dotProduct(eye);
    m[14] = f.dotProduct(eye);
}

void
GlobalUniformsBuilder::perspectiveRhZo(
    float fovRad, float aspectRatio, float zNear, float zFar, float *m)
{
    const float tanHalfFovy = java::Math::tan(fovRad / 2.0f);
    for (int i = 0; i < 16; i++) {
        m[i] = 0.0f;
    }
    m[0] = 1.0f / (aspectRatio * tanHalfFovy);
    m[5] = -(1.0f / tanHalfFovy);
    m[10] = zFar / (zNear - zFar);
    m[11] = -1.0f;
    m[14] = -(zFar * zNear) / (zFar - zNear);
}

bool
GlobalUniformsBuilder::invert(const float *m, float *out)
{
    float inv[16];
    inv[0] = m[5] * m[10] * m[15] - m[5] * m[11] * m[14] - m[9] * m[6] * m[15] +
        m[9] * m[7] * m[14] + m[13] * m[6] * m[11] - m[13] * m[7] * m[10];
    inv[4] = -m[4] * m[10] * m[15] + m[4] * m[11] * m[14] + m[8] * m[6] * m[15] -
        m[8] * m[7] * m[14] - m[12] * m[6] * m[11] + m[12] * m[7] * m[10];
    inv[8] = m[4] * m[9] * m[15] - m[4] * m[11] * m[13] - m[8] * m[5] * m[15] +
        m[8] * m[7] * m[13] + m[12] * m[5] * m[11] - m[12] * m[7] * m[9];
    inv[12] = -m[4] * m[9] * m[14] + m[4] * m[10] * m[13] + m[8] * m[5] * m[14] -
        m[8] * m[6] * m[13] - m[12] * m[5] * m[10] + m[12] * m[6] * m[9];
    inv[1] = -m[1] * m[10] * m[15] + m[1] * m[11] * m[14] + m[9] * m[2] * m[15] -
        m[9] * m[3] * m[14] - m[13] * m[2] * m[11] + m[13] * m[3] * m[10];
    inv[5] = m[0] * m[10] * m[15] - m[0] * m[11] * m[14] - m[8] * m[2] * m[15] +
        m[8] * m[3] * m[14] + m[12] * m[2] * m[11] - m[12] * m[3] * m[10];
    inv[9] = -m[0] * m[9] * m[15] + m[0] * m[11] * m[13] + m[8] * m[1] * m[15] -
        m[8] * m[3] * m[13] - m[12] * m[1] * m[11] + m[12] * m[3] * m[9];
    inv[13] = m[0] * m[9] * m[14] - m[0] * m[10] * m[13] - m[8] * m[1] * m[14] +
        m[8] * m[2] * m[13] + m[12] * m[1] * m[10] - m[12] * m[2] * m[9];
    inv[2] = m[1] * m[6] * m[15] - m[1] * m[7] * m[14] - m[5] * m[2] * m[15] +
        m[5] * m[3] * m[14] + m[13] * m[2] * m[7] - m[13] * m[3] * m[6];
    inv[6] = -m[0] * m[6] * m[15] + m[0] * m[7] * m[14] + m[4] * m[2] * m[15] -
        m[4] * m[3] * m[14] - m[12] * m[2] * m[7] + m[12] * m[3] * m[6];
    inv[10] = m[0] * m[5] * m[15] - m[0] * m[7] * m[13] - m[4] * m[1] * m[15] +
        m[4] * m[3] * m[13] + m[12] * m[1] * m[7] - m[12] * m[3] * m[5];
    inv[14] = -m[0] * m[5] * m[14] + m[0] * m[6] * m[13] + m[4] * m[1] * m[14] -
        m[4] * m[2] * m[13] - m[12] * m[1] * m[6] + m[12] * m[2] * m[5];
    inv[3] = -m[1] * m[6] * m[11] + m[1] * m[7] * m[10] + m[5] * m[2] * m[11] -
        m[5] * m[3] * m[10] - m[9] * m[2] * m[7] + m[9] * m[3] * m[6];
    inv[7] = m[0] * m[6] * m[11] - m[0] * m[7] * m[10] - m[4] * m[2] * m[11] +
        m[4] * m[3] * m[10] + m[8] * m[2] * m[7] - m[8] * m[3] * m[6];
    inv[11] = -m[0] * m[5] * m[11] + m[0] * m[7] * m[9] + m[4] * m[1] * m[11] -
        m[4] * m[3] * m[9] - m[8] * m[1] * m[7] + m[8] * m[3] * m[5];
    inv[15] = m[0] * m[5] * m[10] - m[0] * m[6] * m[9] - m[4] * m[1] * m[10] +
        m[4] * m[2] * m[9] + m[8] * m[1] * m[6] - m[8] * m[2] * m[5];
    float det = m[0] * inv[0] + m[1] * inv[4] + m[2] * inv[8] + m[3] * inv[12];
    if (det == 0.0f) {
        return false;
    }
    det = 1.0f / det;
    for (int i = 0; i < 16; i++) {
        out[i] = inv[i] * det;
    }
    return true;
}

GlobalUniforms
GlobalUniformsBuilder::fromCamera(const Camera &camera, float aspectRatio)
{
    const Vector3Dd eye = camera.getPosition();
    const Vector3Dd center = camera.getFocusedPosition();
    const Vector3Dd up = camera.getUp();
    const float eyeData[3] = {static_cast<float>(eye.x()),
        static_cast<float>(eye.y()), static_cast<float>(eye.z())};
    const float centerData[3] = {static_cast<float>(center.x()),
        static_cast<float>(center.y()), static_cast<float>(center.z())};
    const float upData[3] = {static_cast<float>(up.x()),
        static_cast<float>(up.y()), static_cast<float>(up.z())};
    const float zNear = 0.1f;
    const float zFar = 1000.0f;
    const float fovRad =
        static_cast<float>(camera.getFov() * (java::Math::PI / 180.0));

    float view[16];
    float proj[16];
    float viewProj[16];
    float inverse[16];
    lookAtRh(eyeData, centerData, upData, view);
    perspectiveRhZo(fovRad, aspectRatio, zNear, zFar, proj);
    multiply(proj, view, viewProj);

    GlobalUniforms uniforms;
    for (int i = 0; i < 16; i++) {
        uniforms.viewProj.set(i, viewProj[i]);
    }
    if (invert(view, inverse)) {
        for (int i = 0; i < 16; i++) {
            uniforms.viewInverse.set(i, inverse[i]);
        }
    }
    if (invert(proj, inverse)) {
        for (int i = 0; i < 16; i++) {
            uniforms.projInverse.set(i, inverse[i]);
        }
    }
    return uniforms;
}
