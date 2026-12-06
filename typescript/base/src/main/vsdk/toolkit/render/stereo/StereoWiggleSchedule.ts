import { StopWatch } from "../../processing/StopWatch.js";

/**
Port of `vsdk.toolkit.render.stereo.StereoWiggleSchedule`.

Schedule of the wiggle stereo strategy: each frame shows only one channel,
and the channel shown alternates (1, 2, 1...) once more than `timeLimit`
seconds have passed since the last change.
*/
export class StereoWiggleSchedule {
    public static readonly LEFT_CHANNEL: number = 1;
    public static readonly RIGHT_CHANNEL: number = 2;

    private readonly clock: StopWatch;
    private readonly timeLimit: number;
    private channelToShow: number;
    private inFrame: boolean;

    /**
    @param timeLimit seconds each channel is shown
    */
    public constructor(timeLimit: number) {
        this.timeLimit = timeLimit;
        this.clock = new StopWatch();
        this.clock.start();
        this.channelToShow = StereoWiggleSchedule.LEFT_CHANNEL;
        this.inFrame = false;
    }

    public getTimeLimit(): number {
        return this.timeLimit;
    }

    public getChannelToShow(): number {
        return this.channelToShow;
    }

    public isInFrame(): boolean {
        return this.inFrame;
    }

    /** Starts a frame: one channel may be shown */
    public beginFrame(): void {
        this.inFrame = true;
    }

    /** Ends a frame */
    public endFrame(): void {
        this.inFrame = false;
    }

    /**
    @param channel `LEFT_CHANNEL` or `RIGHT_CHANNEL`
    @return true if the channel is drawn in the current frame; then the frame
    shows no other channel, and the channel to show alternates if its time is
    over
    */
    public showChannel(channel: number): boolean {
        if (!this.inFrame || this.channelToShow !== channel) {
            return false;
        }
        this.inFrame = false;
        this.checkTime();
        return true;
    }

    private checkTime(): void {
        this.clock.stop();
        if (this.clock.getElapsedRealTime() > this.timeLimit) {
            this.clock.start();
            this.channelToShow =
                this.channelToShow === StereoWiggleSchedule.LEFT_CHANNEL
                    ? StereoWiggleSchedule.RIGHT_CHANNEL
                    : StereoWiggleSchedule.LEFT_CHANNEL;
        }
    }
}
