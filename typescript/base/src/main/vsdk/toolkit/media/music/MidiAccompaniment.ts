import type { MidiPlayer } from "./MidiPlayer.js";
import { MidiPlayerState } from "./MidiPlayerState.js";

/**
Port of `vsdk.toolkit.media.music.MidiAccompaniment`.

A music that goes with something that has its own time, such as the recording of
a game: it starts where the other one is, is paused with it, and starts again
each time it ends.
*/
export class MidiAccompaniment {
    /// OWN: part of this object; released with it
    private readonly player: MidiPlayer;

    /// Whether it goes with the other one, though nothing could play it
    private going: boolean;

    /**
    The player is of this accompaniment, which disposes it
    */
    /// OWN: `inPlayer`: ownership passes to this object; released with it
    public constructor(inPlayer: MidiPlayer) {
        this.player = inPlayer;
        this.going = false;
    }

    /**
    Goes with what it accompanies: to be called in each frame of what shows it.
    While both play, the music keeps its own pace.
    @param seconds the time of the other one when it starts or goes on
    */
    public follow(seconds: number): void {
        if (this.player.getDuration() <= 0.0) {
            return;
        }
        if (!this.going) {
            this.going = true;
            this.player.seek(seconds % this.player.getDuration());
            this.player.play();
        } else if (
            this.player.getState() === MidiPlayerState.PLAYING &&
            this.player.getPosition() >= this.player.getDuration()
        ) {
            this.player.seek(0.0);
        }
    }

    /**
    Silence until it follows again
    */
    public pause(): void {
        this.going = false;
        this.player.pause();
    }

    public dispose(): void {
        this.going = false;
        this.player.dispose();
    }
}
