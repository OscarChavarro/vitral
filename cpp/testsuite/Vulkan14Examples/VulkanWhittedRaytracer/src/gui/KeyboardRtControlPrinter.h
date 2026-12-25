#ifndef __KEYBOARD_RT_CONTROL_PRINTER__
#define __KEYBOARD_RT_CONTROL_PRINTER__

class KeyboardRtControlPrinter {
  public:
    static const char *beerPresetName(int preset);

    static void printRtControlsState(int refractionBounces,
        int refractionBouncesLimit, bool beerLambertEnabled,
        float beerLambertDensity, int beerLambertPreset,
        bool parametricGeometry);
};

#endif
