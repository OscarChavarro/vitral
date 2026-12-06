// Port of java/base/src/test/vsdk/toolkit/render/stereo/StereoWiggleScheduleTest.java
import { describe, expect, it } from "vitest";
import { StereoWiggleSchedule } from "vsdk/toolkit/render/stereo/StereoWiggleSchedule.js";

/**
Exercises the alternation of the wiggle stereo strategy.
*/
describe("StereoWiggleScheduleTest", () => {
    it("given_frame_when_channelsAsked_then_onlyTheScheduledOneOnce", () => {
        // 1. Arrange
        const schedule = new StereoWiggleSchedule(1.0e9);

        // Action
        schedule.beginFrame();
        const right = schedule.showChannel(StereoWiggleSchedule.RIGHT_CHANNEL);
        const left = schedule.showChannel(StereoWiggleSchedule.LEFT_CHANNEL);
        const leftAgain = schedule.showChannel(StereoWiggleSchedule.LEFT_CHANNEL);

        // Assert
        expect(right).toBe(false);
        expect(left).toBe(true);
        expect(leftAgain).toBe(false);
        expect(schedule.isInFrame()).toBe(false);
        expect(schedule.getChannelToShow()).toBe(StereoWiggleSchedule.LEFT_CHANNEL);
    });

    it("given_expiredTime_when_channelShown_then_nextFrameShowsTheOther", () => {
        // 1. Arrange
        const schedule = new StereoWiggleSchedule(-1.0);

        // Action
        schedule.beginFrame();
        const first = schedule.showChannel(StereoWiggleSchedule.LEFT_CHANNEL);
        schedule.endFrame();
        schedule.beginFrame();
        const second = schedule.showChannel(StereoWiggleSchedule.RIGHT_CHANNEL);

        // Assert
        expect(first).toBe(true);
        expect(second).toBe(true);
        expect(schedule.getChannelToShow()).toBe(StereoWiggleSchedule.LEFT_CHANNEL);
    });

    it("given_noFrame_when_channelAsked_then_notShown", () => {
        // 1. Arrange
        const schedule = new StereoWiggleSchedule(1.0);

        // Action
        const shown = schedule.showChannel(StereoWiggleSchedule.LEFT_CHANNEL);

        // Assert
        expect(shown).toBe(false);
    });
});
