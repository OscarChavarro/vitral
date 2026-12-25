#include "animation/AnimationController.h"

#include <math.h>
#include "java/lang/System.h"

void
AnimationController::setOrbitParameters(float orbitRadius,
    float orbitPeriodSeconds, float orbitHeight, float initialAngleRadians)
{
    m_orbitRadius = orbitRadius;
    m_orbitPeriodSeconds = orbitPeriodSeconds;
    m_orbitHeight = orbitHeight;
    m_orbitAngleRadians = initialAngleRadians;
}

bool
AnimationController::toggleAnimationState()
{
    m_animationState = !m_animationState;
    if (m_animationState) {
        m_lastTickNanoseconds = java::System::nanoTime();
        m_hasTimer = true;
    }
    return m_animationState;
}

bool
AnimationController::updateOrbitTransform(
    const Vector3Df &centerPosition, Matrix4x4f &orbitingTransform)
{
    if (!m_animationState) {
        return false;
    }

    const long long now = java::System::nanoTime();
    if (!m_hasTimer) {
        m_lastTickNanoseconds = now;
        m_hasTimer = true;
        return false;
    }

    const float dt =
        static_cast<float>(static_cast<double>(now - m_lastTickNanoseconds) * 1.0e-9);
    m_lastTickNanoseconds = now;

    constexpr float twoPi = 6.28318530718f;
    const float angularSpeed = twoPi / m_orbitPeriodSeconds;
    m_orbitAngleRadians = fmodf(m_orbitAngleRadians - dt * angularSpeed, twoPi);
    if (m_orbitAngleRadians < 0.0f) {
        m_orbitAngleRadians += twoPi;
    }

    const Vector3Df orbitPosition(
        centerPosition.x() + m_orbitRadius * cosf(m_orbitAngleRadians),
        centerPosition.y() + m_orbitRadius * sinf(m_orbitAngleRadians),
        m_orbitHeight);

    orbitingTransform = Matrix4x4f().translation(orbitPosition);
    return true;
}
