import { ArrayList } from "../../../../java/util/ArrayList.js";
import { DoomPicture } from "./DoomPicture.js";
import { DoomPictureAnimationRange } from "./DoomPictureAnimationRange.js";

/**
Port of `vsdk.toolkit.media.doom.DoomTextureLump`.

A texture of a WAD file of the Doom engine seen as its lump: a flat (a lump between F_START and F_END) or a patch of the
walls (a lump between P_START and P_END, a piece of the wall textures that TEXTURE1 and TEXTURE2 put together), with
its name, its size in bytes and its picture. When it takes part in an animation of the engine
(DoomPictureAnimationRange), it also has the pictures of all the frames of the animation, in their order, and the place
of its own among them: a flat is a frame of the animations of the flats, and a patch is the patch at the same place of
each wall texture of an animation of the walls (WALL57_2 of SLADRIP1, WALL57_3 of SLADRIP2, WALL57_4 of SLADRIP3).
*/
export class DoomTextureLump {
    public static readonly FLAT = 0;
    public static readonly WALL_PATCH = 1;

    private readonly name: string;
    private readonly kind: number;
    private readonly byteSize: number;
    private readonly animationName: string;
    private readonly frameNames: ArrayList<string>;
    private readonly frameTextures: ArrayList<string>;
    private readonly frames: ArrayList<DoomPicture>;
    private readonly ownFrame: number;

    /**
    @param inName the name of the lump
    @param inKind FLAT or WALL_PATCH
    @param inByteSize the size of the lump, in bytes
    @param inAnimationName the name of the animation (DoomPictureAnimationRange.name()), or "" for none
    @param inFrameNames the name of the lump of each frame; its own name alone without an animation
    @param inFrameTextures the wall texture of each frame, for a patch of an animation of the walls; empty otherwise
    @param inFrames the picture of each frame, as many as inFrameNames
    @param inOwnFrame the frame of the lump itself
    */
    public constructor(
        inName: string,
        inKind: number,
        inByteSize: number,
        inAnimationName: string,
        inFrameNames: ArrayList<string>,
        inFrameTextures: ArrayList<string>,
        inFrames: ArrayList<DoomPicture>,
        inOwnFrame: number,
    ) {
        this.name = inName;
        this.kind = inKind;
        this.byteSize = inByteSize;
        this.animationName = inAnimationName;
        this.frameNames = new ArrayList<string>(inFrameNames);
        this.frameTextures = new ArrayList<string>(inFrameTextures);
        this.frames = new ArrayList<DoomPicture>(inFrames);
        this.ownFrame = inOwnFrame;
    }

    public getName(): string {
        return this.name;
    }

    public getKind(): number {
        return this.kind;
    }

    /**
    The kind as the HUD tells it: "FLAT" or "WALL PATCH"
    */
    public getKindName(): string {
        return this.kind === DoomTextureLump.FLAT ? "FLAT" : "WALL PATCH";
    }

    public getByteSize(): number {
        return this.byteSize;
    }

    /**
    The picture of the lump itself
    */
    public getPicture(): DoomPicture {
        return this.ownFrame >= 0 && this.ownFrame < this.frames.size()
            ? this.frames.get(this.ownFrame)
            : new DoomPicture();
    }

    public getWidth(): number {
        return this.getPicture().getWidth();
    }

    public getHeight(): number {
        return this.getPicture().getHeight();
    }

    /**
    Whether it takes part in an animation of more than one frame
    */
    public isAnimated(): boolean {
        return this.animationName.length > 0 && this.frames.size() > 1;
    }

    public getAnimationName(): string {
        return this.animationName;
    }

    public getFrameCount(): number {
        return this.frames.size();
    }

    public getOwnFrame(): number {
        return this.ownFrame;
    }

    public getFrame(frame: number): DoomPicture {
        return this.frames.get(frame);
    }

    public getFrameName(frame: number): string {
        return this.frameNames.get(frame);
    }

    /**
    The wall texture of a frame, for a patch of an animation of the walls, or ""
    */
    public getFrameTexture(frame: number): string {
        return frame < this.frameTextures.size() ? this.frameTextures.get(frame) : "";
    }

    /**
    The frame shown at a tic of the animation, from 0: the animation starts at the lump itself and goes to the next
    frame every DoomPictureAnimationRange.TICS_PER_FRAME tics, as the engine does in each place that shows the lump
    */
    public getFrameAt(tic: number): number {
        const count = this.frames.size();
        if (count <= 1) {
            return this.ownFrame;
        }
        const steps = Math.trunc(Math.max(0, tic) / DoomPictureAnimationRange.TICS_PER_FRAME);
        return (this.ownFrame + steps) % count;
    }
}
