#ifndef __DOOM_SOUND_BAR__
#define __DOOM_SOUND_BAR__

#include "vsdk/toolkit/gui/media/MediaPlayerBar.h"
#include "vsdk/toolkit/gui/media/MediaPlayerBarController.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4MediaPlayerBarRenderer.h"

class DoomSoundLump;
class LabelImageProvider;
class PcmSoundOutput;
class SoundDevice;

/**
The sound that the host selects: its player, heard through the sound library
of the platform (`NativeSoundDevice`), or in silence when the program is built
without one (`VITRAL_DOOM_EXAMPLE_HAS_AUDIO`), and the 3D bar that shows it
and takes the pointer (`MediaPlayerBar`).
*/
class DoomSoundBar {
public:
    explicit DoomSoundBar(LabelImageProvider* provider);
    ~DoomSoundBar();

    /**
    Shows the bar of a sound, stopped; null removes the bar and stops the
    sound, and the sound shown goes on when it is given again.
    @param inSound not owned: it must live while it is shown
    */
    void showSound(const DoomSoundLump* inSound);

    /// Takes the mouse events, in pixels of the surface, and tells if there is another frame to draw
    MediaPlayerBarController* getController();

    /// Draws the bar at the bottom of the surface, if there is a sound. PRE: its OpenGL context is current
    void draw(int surfaceWidth, int surfaceHeight);

    /// PRE: the OpenGL context that drew the bar is current
    void disposeGlResources();

private:
    MediaPlayerBar bar;
    MediaPlayerBarController controller;
    OpenGL4MediaPlayerBarRenderer renderer;
    const DoomSoundLump* sound;
    SoundDevice* device;
    PcmSoundOutput* output;
    PcmSoundPlayer* player;

    PcmSoundOutput* createOutput();

    DoomSoundBar(const DoomSoundBar& other);
    DoomSoundBar& operator=(const DoomSoundBar& other);
};

#endif
