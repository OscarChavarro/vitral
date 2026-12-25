#ifndef __KEYBOARD_INTERACTION__
#define __KEYBOARD_INTERACTION__

class AnimationController;
class RaytracingSettings;

/**
Application keys (GLFW key codes): space toggles the animation, `.` asks for
a screenshot, 1 / 2 change the bounces, 3 toggles Beer-Lambert absorption,
4 / 5 change its density, 6 cycles its color preset, 7 resets it and P
toggles between meshes and parametric primitives.
*/
class KeyboardInteraction {
  public:
    /** @return true when the key asked for a screenshot */
    static bool onKeyPressed(int key, bool repeated,
        AnimationController &animationController, RaytracingSettings &settings);
    static void printUsage();
    /** Keys of this class that the camera controller must not see (it uses
    `p` for its projection mode) */
    static bool isReservedKey(int key);

  private:
    static void printState(const RaytracingSettings &settings);
};

#endif
