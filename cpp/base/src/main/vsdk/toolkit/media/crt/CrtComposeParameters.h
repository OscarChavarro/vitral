#ifndef __CRT_COMPOSE_PARAMETERS__
#define __CRT_COMPOSE_PARAMETERS__

/** Parameters of the tube optics, as the push constants of `crtCompose.frag`:
80 bytes (five vec4) */
class CrtComposeParameters {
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

    CrtComposeParameters()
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
