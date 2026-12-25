#ifndef __PUSH_CONSTANT_COMPOSE__
#define __PUSH_CONSTANT_COMPOSE__

/** Push constants of crtCompose.frag, 80 bytes (five vec4) */
class PushConstantCompose {
  public:
    /** rgb: fast component color, a: exposure */
    float fastColor[4];
    /** rgb: slow component color, a: slow luminance scale */
    float slowColor[4];
    /** rgb: burnt phosphor color, a: burn efficiency loss */
    float ghostColor[4];
    /** curvature, erase flash, time (seconds), storage mode (0 / 1) */
    float tube[4];
    /** halation, face glow, store level, unused */
    float optics[4];

    PushConstantCompose()
    {
        for (int i = 0; i < 4; i++) {
            fastColor[i] = 0.0f;
            slowColor[i] = 0.0f;
            ghostColor[i] = 0.0f;
            tube[i] = 0.0f;
            optics[i] = 0.0f;
        }
    }
};

#endif
