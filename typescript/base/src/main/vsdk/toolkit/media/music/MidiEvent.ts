import { GeneralMidi } from "./GeneralMidi.js";
import { MidiEventCommand } from "./MidiEventCommand.js";
import { MidiEventController } from "./MidiEventController.js";
import { MidiEventMetaType } from "./MidiEventMetaType.js";
import { MidiTempoMap } from "./MidiTempoMap.js";

/**
Port of `vsdk.toolkit.media.music.MidiEvent`.

One event of a MIDI track (Standard MIDI Files 1.0), at a tick counted from
the start of the track. It is one of:
- a message of a channel: its status has the command in the high four bits
  (`MidiEventCommand`) and the channel, from 0 to 15, in the low
  ones, and it has one or two data numbers, from 0 to 127;
- a system exclusive message (`SYSTEM_EXCLUSIVE`, or `SYSTEM_EXCLUSIVE_REST`
  for what follows it), whose data are its bytes;
- a meta event (`META`), only of files, with its type and its bytes: the
  tempo, the name of a track, its end...

It does not change once it is made. `GeneralMidi` gives the names of what its
numbers mean.
*/
export class MidiEvent {
    private readonly tick: number;
    private readonly command: MidiEventCommand;
    private readonly channel: number;
    private readonly metaNumber: number;
    private readonly data: number[];

    private constructor(
        inTick: number,
        inCommand: MidiEventCommand,
        inChannel: number,
        inMetaNumber: number,
        inData: number[],
    ) {
        this.tick = inTick;
        this.command = inCommand;
        this.channel = inChannel;
        this.metaNumber = inMetaNumber;
        this.data = inData.slice();
    }

    /**
    A message of a channel with two data numbers; the second one is ignored
    for the commands that have only one
    */
    public static ofChannel(
        tick: number,
        command: MidiEventCommand,
        channel: number,
        first: number,
        second: number,
    ): MidiEvent {
        const numbers: number[] = command.getNumberCount() === 1 ? [first] : [first, second];
        return new MidiEvent(tick, command, channel, -1, numbers);
    }

    /**
    A CONTROL_CHANGE
    */
    public static ofController(
        tick: number,
        channel: number,
        controller: MidiEventController,
        value: number,
    ): MidiEvent {
        return MidiEvent.ofChannel(tick, MidiEventCommand.CONTROL_CHANGE, channel, controller.getNumber(), value);
    }

    public static ofMeta(tick: number, type: MidiEventMetaType, bytes: number[]): MidiEvent {
        return MidiEvent.ofMetaNumber(tick, type.getNumber(), bytes);
    }

    /**
    A meta event with the number of its type in a file, which may be OTHER
    */
    public static ofMetaNumber(tick: number, number: number, bytes: number[]): MidiEvent {
        return new MidiEvent(tick, MidiEventCommand.META, -1, number, bytes);
    }

    /**
    command is SYSTEM_EXCLUSIVE or SYSTEM_EXCLUSIVE_REST
    */
    public static ofSystemExclusive(tick: number, command: MidiEventCommand, bytes: number[]): MidiEvent {
        return new MidiEvent(tick, command, -1, -1, bytes);
    }

    public getTick(): number {
        return this.tick;
    }

    /**
    The status byte, as the files have it
    */
    public getStatus(): number {
        return this.isOfChannel() ? this.command.getStatus() | this.channel : this.command.getStatus();
    }

    public isOfChannel(): boolean {
        return this.command.isOfChannel();
    }

    public getCommand(): MidiEventCommand {
        return this.command;
    }

    /**
    The channel, from 0 to 15, of a message of a channel; -1 for the others
    */
    public getChannel(): number {
        return this.channel;
    }

    /**
    The type of a meta event, or NONE
    */
    public getMetaType(): MidiEventMetaType {
        return this.command === MidiEventCommand.META
            ? MidiEventMetaType.ofNumber(this.metaNumber)
            : MidiEventMetaType.NONE;
    }

    /**
    The number of the type of a meta event in a file, or -1
    */
    public getMetaNumber(): number {
        return this.metaNumber;
    }

    /**
    The controller that a CONTROL_CHANGE changes, or NONE
    */
    public getController(): MidiEventController {
        return this.command === MidiEventCommand.CONTROL_CHANGE
            ? MidiEventController.ofNumber(this.data[0]!)
            : MidiEventController.NONE;
    }

    public getDataCount(): number {
        return this.data.length;
    }

    /**
    A data number, from 0: the key and the velocity of a note, the number and
    the value of a controller, the program...
    */
    public getData(index: number): number {
        return this.data[index]!;
    }

    /**
    Whether a key is pressed: a NOTE_ON with the velocity 0 releases it
    */
    public isKeyPress(): boolean {
        return this.command === MidiEventCommand.NOTE_ON && this.data[1]! > 0;
    }

    public isKeyRelease(): boolean {
        return (
            this.command === MidiEventCommand.NOTE_OFF ||
            (this.command === MidiEventCommand.NOTE_ON && this.data[1]! === 0)
        );
    }

    /**
    The position of the wheel of a PITCH_BEND, from 0 to 16383
    */
    public getBend(): number {
        return this.data[0]! | (this.data[1]! << 7);
    }

    /**
    The microseconds of a quarter note of a TEMPO
    */
    public getTempo(): number {
        return this.data.length < 3
            ? MidiTempoMap.DEFAULT_TEMPO
            : (this.data[0]! << 16) | (this.data[1]! << 8) | this.data[2]!;
    }

    /**
    The bytes of a meta event as a text
    */
    public getText(): string {
        let text = "";
        for (let i = 0; i < this.data.length; i++) {
            text += String.fromCharCode(this.data[i]!);
        }
        return text;
    }

    /**
    What the event does, in words: `channel 2: note on E2, velocity 120`. The
    channel is counted from 1, as the lists of General MIDI do.
    */
    public describe(): string {
        if (this.isOfChannel()) {
            return "channel " + (this.channel + 1) + ": " + this.describeMessage();
        }
        if (this.command !== MidiEventCommand.META) {
            return "system exclusive, " + this.data.length + " bytes";
        }
        switch (this.getMetaType()) {
            case MidiEventMetaType.TRACK_NAME:
                return "track name " + this.getText();
            case MidiEventMetaType.END_OF_TRACK:
                return "end of track";
            case MidiEventMetaType.TEMPO:
                return "tempo " + this.getTempo() + " microseconds per quarter note";
            default:
                return "meta event " + this.metaNumber + ", " + this.data.length + " bytes";
        }
    }

    private describeMessage(): string {
        switch (this.command) {
            case MidiEventCommand.NOTE_OFF:
                return "note off " + GeneralMidi.getKeyName(this.channel, this.data[0]!);
            case MidiEventCommand.NOTE_ON:
                return "note on " + GeneralMidi.getKeyName(this.channel, this.data[0]!) + ", velocity " + this.data[1]!;
            case MidiEventCommand.KEY_PRESSURE:
                return "key pressure " + GeneralMidi.getKeyName(this.channel, this.data[0]!) + ", " + this.data[1]!;
            case MidiEventCommand.CONTROL_CHANGE:
                return this.describeController() + " " + this.data[1]!;
            case MidiEventCommand.PROGRAM_CHANGE:
                return "program " + this.data[0]! + " " + GeneralMidi.getProgramName(this.data[0]!);
            case MidiEventCommand.CHANNEL_PRESSURE:
                return "channel pressure " + this.data[0]!;
            default:
                return "pitch bend " + (this.getBend() - GeneralMidi.CENTERED_BEND);
        }
    }

    private describeController(): string {
        const controller = this.getController();
        return controller === MidiEventController.OTHER
            ? controller.getLabel() + " " + this.data[0]!
            : controller.getLabel();
    }
}
