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

A sprite (a lump between S_START and S_END) is named by its sprite, its frame and its angle (TROOA2: the sprite TROO,
frame A, seen from the angle 2; angle 0 for every angle), and maybe by a second frame and angle that the engine draws
with the same picture mirrored (TROOA2A8: the frame A from the angle 8). Its frames are those of its sprite seen from
its angle (the angle 1, from the front, for a lump of angle 0), in the order of their letters, each one the lump that
the engine draws from that angle (the one of angle 0, or the one of that angle, mirrored when it is the second of its
name), so that they go through all the poses of the thing as it would be seen from there.

A picture of the HUD (a lump whose name starts with ST: the status bar, its digits, keys and faces), a picture of the
GUI (M_ for the menus, WI for the screens between two maps, END for the ones of the end of the game, AMMNUM for the
small digits, BRDR for the border of the view, and the title and the other screens, as DoomLumpKinds names them) and a
character of the font of the messages (STCFN and its code in ASCII) have only themselves: which one is shown, and when,
is in the code of the game.
*/
export class DoomTextureLump {
    public static readonly FLAT = 0;
    public static readonly WALL_PATCH = 1;
    public static readonly SPRITE = 2;
    public static readonly HUD = 3;
    public static readonly GUI = 4;
    public static readonly FONT = 5;

    private readonly name: string;
    private readonly kind: number;
    private readonly byteSize: number;
    private readonly animationName: string;
    private readonly frameNames: ArrayList<string>;
    private readonly frameTextures: ArrayList<string>;
    private readonly frames: ArrayList<DoomPicture>;
    private readonly ownFrame: number;
    private readonly angle: number;
    private readonly frameMirrored: ArrayList<boolean>;

    /**
    @param inName the name of the lump
    @param inKind FLAT, WALL_PATCH, SPRITE, HUD, GUI or FONT
    @param inByteSize the size of the lump, in bytes
    @param inAnimationName the name of the animation (DoomPictureAnimationRange.name()), the name of the sprite (TROO)
    for a sprite, or "" for none
    @param inFrameNames the name of the lump of each frame; its own name alone without an animation
    @param inFrameTextures the wall texture of each frame, for a patch of an animation of the walls; empty otherwise
    @param inFrames the picture of each frame, as many as inFrameNames, already mirrored where inFrameMirrored says so
    @param inOwnFrame the frame of the lump itself
    @param inAngle the angle a sprite is seen from in its frames, from 1 to 8; 0 for a flat or a patch
    @param inFrameMirrored whether the picture of each frame of a sprite is its lump mirrored; empty otherwise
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
        inAngle = 0,
        inFrameMirrored: ArrayList<boolean> = new ArrayList<boolean>(),
    ) {
        this.name = inName;
        this.kind = inKind;
        this.byteSize = inByteSize;
        this.animationName = inAnimationName;
        this.frameNames = new ArrayList<string>(inFrameNames);
        this.frameTextures = new ArrayList<string>(inFrameTextures);
        this.frames = new ArrayList<DoomPicture>(inFrames);
        this.ownFrame = inOwnFrame;
        this.angle = inAngle;
        this.frameMirrored = new ArrayList<boolean>(inFrameMirrored);
    }

    public getName(): string {
        return this.name;
    }

    public getKind(): number {
        return this.kind;
    }

    /**
    The kind as the HUD tells it: "FLAT", "WALL PATCH", "SPRITE", "HUD", "GUI" or "FONT"
    */
    public getKindName(): string {
        if (this.kind === DoomTextureLump.FLAT) {
            return "FLAT";
        }
        if (this.kind === DoomTextureLump.WALL_PATCH) {
            return "WALL PATCH";
        }
        if (this.kind === DoomTextureLump.SPRITE) {
            return "SPRITE";
        }
        if (this.kind === DoomTextureLump.HUD) {
            return "HUD";
        }
        return this.kind === DoomTextureLump.GUI ? "GUI" : "FONT";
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
    The angle a sprite is seen from in its frames, from 1 to 8; 0 for a flat or a patch
    */
    public getAngle(): number {
        return this.angle;
    }

    /**
    Whether the picture of a frame of a sprite is its lump mirrored (TROOA2A8 seen from the angle 8)
    */
    public isFrameMirrored(frame: number): boolean {
        return frame < this.frameMirrored.size() && this.frameMirrored.get(frame);
    }

    /**
    The letter of the frame of a sprite (A for TROOA2A8, or for TROOA2A8 mirrored), or "" for a flat, a patch or a
    lump whose name does not tell it
    */
    public getFrameLetter(frame: number): string {
        const frameName = this.frameNames.get(frame);
        const place = this.isFrameMirrored(frame) ? 6 : 4;
        return this.kind === DoomTextureLump.SPRITE && frameName.length > place
            ? frameName.substring(place, place + 1)
            : "";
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
