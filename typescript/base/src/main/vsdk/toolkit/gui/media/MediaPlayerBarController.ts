import { PcmSoundPlayer } from "../../media/sound/PcmSoundPlayer.js";
import { Controller } from "../Controller.js";
import { MouseEvent } from "../MouseEvent.js";
import { MediaPlayerBar } from "./MediaPlayerBar.js";

/**
Port of `vsdk.toolkit.gui.media.MediaPlayerBarController`.

Joins a `MediaPlayerBar` with the `PcmSoundPlayer` that it shows: it takes the
mouse events of the toolkit, in pixels of the surface, and plays, pauses,
stops or moves the sound as the part of the bar that they touch. The program
that has the surface only converts its events, asks this controller first
(each method gives whether the event was for the bar), and draws the bar.

The sound pauses while its knob is dragged, and goes on from there when it is
released if it played.

Before each frame, `update` takes the position and the state of the player to
the bar, and while `isAnimated` is true there is another frame to draw.
*/
export class MediaPlayerBarController extends Controller {
    private readonly bar: MediaPlayerBar;
    /// BORROW: player of the caller, may be null; disposed here when replaced, but the caller owns it after that
    private playerRef: PcmSoundPlayer | null = null;
    /** Whether the pointer was pressed on the bar and not released yet */
    private pressed = false;
    private resumeAfterScrub = false;

    public constructor(inBar: MediaPlayerBar) {
        super();
        this.bar = inBar;
    }

    public getBar(): MediaPlayerBar {
        return this.bar;
    }

    /** The player of the bar, or null when there is nothing to play, and so no bar to draw */
    /// BORROW (return): attribute `playerRef`
    public getPlayer(): PcmSoundPlayer | null {
        return this.playerRef;
    }

    /** Shows a player with a title, and disposes the one before; null leaves nothing to play */
    /// BORROW: `inPlayerRef`: kept in attribute `playerRef`
    public showPlayer(inPlayerRef: PcmSoundPlayer | null, title: string): void {
        if (this.playerRef !== null && this.playerRef !== inPlayerRef) {
            this.playerRef.dispose();
        }
        this.playerRef = inPlayerRef;
        this.pressed = false;
        this.resumeAfterScrub = false;
        this.bar.setTitle(title);
        this.bar.setDuration(this.playerRef === null ? 0.0 : this.playerRef.getDuration());
        this.update();
    }

    /** Takes the position and the state of the player to the bar */
    public update(): void {
        if (this.playerRef === null) {
            this.bar.setPosition(0.0);
            this.bar.setState(PcmSoundPlayer.STOPPED);
            return;
        }
        if (!this.bar.isScrubbing()) {
            this.bar.setPosition(this.playerRef.getPosition());
        }
        this.bar.setState(this.playerRef.getState());
    }

    /** Whether the bar changes by itself: the sound plays, or it ended and the bar does not show it yet */
    public isAnimated(): boolean {
        return (
            this.playerRef !== null &&
            (this.playerRef.getState() === PcmSoundPlayer.PLAYING || this.bar.getState() !== this.playerRef.getState())
        );
    }

    /** A button sinks, or the knob is taken */
    public processMousePressedEvent(e: MouseEvent): boolean {
        if (
            this.playerRef === null ||
            e.getButton() !== MouseEvent.BUTTON1 ||
            this.bar.press(e.getX(), e.getY()) === MediaPlayerBar.NONE
        ) {
            return false;
        }
        this.pressed = true;
        if (this.bar.isScrubbing()) {
            this.resumeAfterScrub = this.playerRef.getState() === PcmSoundPlayer.PLAYING;
            this.playerRef.pause();
            this.playerRef.seek(this.bar.getPosition());
        }
        return true;
    }

    /**
    The knob follows the pointer, also out of the bar. Every event is for the
    bar while the pointer is pressed on it.
    */
    public processMouseDraggedEvent(e: MouseEvent): boolean {
        if (!this.pressed || this.playerRef === null) {
            return false;
        }
        if (this.bar.drag(e.getX(), e.getY())) {
            this.playerRef.seek(this.bar.getPosition());
        }
        return true;
    }

    /** The button clicked acts, or the sound goes on from the knob */
    public processMouseReleasedEvent(e: MouseEvent): boolean {
        /// BORROW: attribute `playerRef`; valid in this function
        const playerRef = this.playerRef;
        if (!this.pressed || playerRef === null) {
            return false;
        }
        this.pressed = false;
        switch (this.bar.release(e.getX(), e.getY())) {
            case MediaPlayerBar.PLAY_PAUSE:
                if (playerRef.getState() === PcmSoundPlayer.PLAYING) {
                    playerRef.pause();
                } else {
                    playerRef.play();
                }
                break;
            case MediaPlayerBar.STOP:
                playerRef.stop();
                break;
            case MediaPlayerBar.TRACK:
            case MediaPlayerBar.KNOB:
                playerRef.seek(this.bar.getPosition());
                if (this.resumeAfterScrub) {
                    playerRef.play();
                }
                break;
            default:
                break;
        }
        this.resumeAfterScrub = false;
        this.update();
        return true;
    }

    /** The part under the pointer, not pressed, is lighter */
    public processMouseMovedEvent(e: MouseEvent): boolean {
        if (this.playerRef === null) {
            return false;
        }
        this.bar.hover(e.getX(), e.getY());
        return this.bar.getHoveredPart() !== MediaPlayerBar.NONE;
    }
}
