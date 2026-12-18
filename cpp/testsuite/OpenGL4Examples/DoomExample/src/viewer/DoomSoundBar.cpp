#include "DoomSoundBar.h"

#include "vsdk/toolkit/media/doom/DoomSoundLump.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"
#include "vsdk/toolkit/media/sound/PcmSoundPlayer.h"
#include "vsdk/toolkit/media/sound/SoundDevice.h"
#ifdef VITRAL_DOOM_EXAMPLE_HAS_AUDIO
    #include "vsdk/toolkit/media/sound/NativeSoundDevice.h"
    #include "vsdk/toolkit/media/sound/StreamedPcmSoundOutput.h"
#else
    #include "vsdk/toolkit/media/sound/SilentPcmSoundOutput.h"
#endif

DoomSoundBar::DoomSoundBar(LabelImageProvider* provider)
    : bar(), controller(bar), renderer(provider), sound(nullptr), device(nullptr), output(nullptr), player(nullptr)
{
}

DoomSoundBar::~DoomSoundBar()
{
    showSound(nullptr);
}

PcmSoundOutput* DoomSoundBar::createOutput()
{
#ifdef VITRAL_DOOM_EXAMPLE_HAS_AUDIO
    device = NativeSoundDevice::create();
    return new StreamedPcmSoundOutput(sound->getSound(), *device);
#else
    return new SilentPcmSoundOutput(sound->getSound().getDuration());
#endif
}

void DoomSoundBar::showSound(const DoomSoundLump* inSound)
{
    if ( inSound == sound ) {
        return;
    }
    // The controller disposes the player before, which stops the device
    controller.showPlayer(nullptr, "");
    delete player;
    delete output;
    delete device;
    player = nullptr;
    output = nullptr;
    device = nullptr;
    sound = inSound;
    if ( sound != nullptr ) {
        output = createOutput();
        player = new PcmSoundPlayer(sound->getSound(), *output);
        controller.showPlayer(player, sound->describe());
    }
}

MediaPlayerBarController* DoomSoundBar::getController()
{
    return &controller;
}

void DoomSoundBar::draw(int surfaceWidth, int surfaceHeight)
{
    if ( sound == nullptr ) {
        return;
    }
    bar.reshape(surfaceWidth, surfaceHeight);
    controller.update();
    renderer.draw(bar, surfaceWidth, surfaceHeight);
}

void DoomSoundBar::disposeGlResources()
{
    renderer.disposeGlResources();
}
