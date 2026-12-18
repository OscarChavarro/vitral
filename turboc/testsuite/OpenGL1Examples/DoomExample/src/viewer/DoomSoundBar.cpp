#include "vsdk/toolkit/common/VSDK.h"
#include "DoomSoundBar.h"

#include "vsdk/toolkit/media/doom/DoomSoundLump.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"
#include "vsdk/toolkit/media/sound/PcmSoundPlayer.h"
#include "vsdk/toolkit/media/sound/SilentPcmSoundOutput.h"

DoomSoundBar::DoomSoundBar(LabelImageProvider* provider)
    : bar(), controller(bar), renderer(provider), sound(NULL), output(NULL), player(NULL)
{
}

DoomSoundBar::~DoomSoundBar()
{
    showSound(NULL);
}

void DoomSoundBar::showSound(const DoomSoundLump* inSound)
{
    if ( inSound == sound ) {
        return;
    }
    // The controller disposes the player before
    controller.showPlayer(NULL, "");
    delete player;
    delete output;
    player = NULL;
    output = NULL;
    sound = inSound;
    if ( sound != NULL ) {
        output = new SilentPcmSoundOutput(sound->getSound().getDuration());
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
    if ( sound == NULL ) {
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
