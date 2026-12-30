#ifndef __ANIMATION_CONTROLLER__
#define __ANIMATION_CONTROLLER__

#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4f.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Df.h"

class AnimationController {
  public:
    void setOrbitParameters(float orbitRadius, float orbitPeriodSeconds,
        float orbitHeight, float initialAngleRadians = 0.0f);
    bool toggleAnimationState();
    bool
    isPlaying() const
    {
        return m_animationState;
    }

    bool updateOrbitTransform(
        const Vector3Df &centerPosition, Matrix4x4f &orbitingTransform);

  private:
    bool m_animationState{false};
    bool m_hasTimer{false};

    float m_orbitRadius{2.5f};
    float m_orbitPeriodSeconds{8.0f};
    float m_orbitHeight{1.0f};
    float m_orbitAngleRadians{0.0f};

    long long m_lastTickNanoseconds{0};
};

#endif
