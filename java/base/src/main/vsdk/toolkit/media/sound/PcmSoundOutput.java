package vsdk.toolkit.media.sound;

/**
Where one `PcmSound` is heard, from a position to its end: what a
`PcmSoundPlayer` needs from a platform. It knows nothing of pauses or
states, which are the player's.

- `StreamedPcmSoundOutput` (`base`) plays on a `SoundDevice`, which asks for
  the samples while they are heard: Java Sound, ALSA and Core Audio.
- `WebAudioPcmSoundOutput` (`@vitral/webgl`) gives the whole sound to the
  Web Audio API, which plays it.
*/
public interface PcmSoundOutput
{
    /**
    Starts to play from a position, in seconds, up to the end. False when the
    platform can not play it.
    */
    boolean start(double seconds);

    /**
    Stops playing; nothing happens when it does not play
    */
    void stop();

    /**
    Whether it plays: false once the end of the sound was heard, also before
    `stop`
    */
    boolean isPlaying();

    /**
    What is heard now, in seconds from the start of the sound, while it plays
    */
    double getPosition();

    /**
    Stops playing and frees the resources of the platform
    */
    void dispose();
}
