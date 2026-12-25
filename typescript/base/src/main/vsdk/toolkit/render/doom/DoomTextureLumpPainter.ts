import { ArrayList } from "../../../../java/util/ArrayList.js";
import { ColorRgb } from "../../common/color/ColorRgb.js";
import type { DoomPicture } from "../../media/doom/DoomPicture.js";
import { DoomPictureAnimationRange } from "../../media/doom/DoomPictureAnimationRange.js";
import { DoomTextureLump } from "../../media/doom/DoomTextureLump.js";
import { Gizmo2DDrawList } from "../gizmo/Gizmo2DDrawList.js";
import type { InputGizmo2DPainter } from "../gizmo/InputGizmo2DPainter.js";

/**
Port of `vsdk.toolkit.render.doom.DoomTextureLumpPainter`.

Places a DoomTextureLump in the HUD of a viewport, over what the viewport shows:

- MINI: its picture at its own size (a texel is a pixel), in the upper right corner, under the white lines that tell
  its name, its kind, its size in pixels and in bytes and, when it is animated, its frame in its animation;
- ANIMATION: only when it is animated, its animation under MINI, in the same column, at its own size, playing from the
  picture of the lump as the engine does, under the lines that tell the animation and the frame shown;
- BIG: the same picture, enlarged by the largest whole factor that fits in the room at the left of that column (the
  upper left corner stays free for what the viewport writes there), with that factor under it.

The pictures and the lines of the column are aligned at its right side. A sprite also has a cyan cross at its origin
in BIG and in ANIMATION (the point of the thing on the floor, where the offsets of the picture put it), and the frames
of its animation are placed by their origins, which stays still, as the engine places them over the thing.

An adapter draws the pictures as textured rectangles, without interpolation, at calculateRectangle (the frame of
ANIMATION is the one of getFrameAt of the lump), and then the list of paint: the white frame of each picture and the
labels over black.
*/
export class DoomTextureLumpPainter {
    public static readonly MINI = 0;
    public static readonly BIG = 1;
    public static readonly ANIMATION = 2;
    /** The distance from the pictures and the labels to the sides of the viewport, in pixels */
    public static readonly MARGIN = 24;
    /** The distance between the columns of the corners and the enlarged picture, in pixels */
    public static readonly GAP = 24;
    public static readonly FONT_SIZE = 18;
    public static readonly LINE_HEIGHT = 26;
    public static readonly FRAME_WIDTH = 2.0;
    private static readonly WHITE = new ColorRgb(1.0, 1.0, 1.0);
    private static readonly BLACK = new ColorRgb(0.0, 0.0, 0.0);
    private static readonly CYAN = new ColorRgb(0.0, 1.0, 1.0);
    /** Half the length of the arms of the cross at the origin of a sprite, in pixels */
    public static readonly ORIGIN_ARM = 8.0;

    private constructor() {}

    /**
    The lines over the picture at its own size, such as "NUKAGE2", "Type: FLAT", "64 x 64 pixels, 4096 bytes" and
    "Frame 2 of 3 of the animation NUKAGE"; for a sprite, such as "TROOA2A8", "Type: SPRITE",
    "41 x 57 pixels, 1432 bytes", "Sprite TROO, frame A, angle 2 and angle 8 mirrored", "Offsets: left 19, top 52" and
    "Frame 1 of 21 of TROO from the angle 2"; for a picture of the HUD, the GUI or the font, such as
    "STFST01", "Type: HUD", "24 x 29 pixels, 808 bytes" and "Offsets: left -5, top -2", which the game takes from the
    place where it draws it
    */
    public static getLabels(texture: DoomTextureLump): ArrayList<string> {
        const labels = new ArrayList<string>();
        labels.add(texture.getName());
        labels.add("Type: " + texture.getKindName());
        labels.add(texture.getWidth() + " x " + texture.getHeight() + " pixels, " + texture.getByteSize() + " bytes");
        if (texture.getKind() === DoomTextureLump.SPRITE) {
            DoomTextureLumpPainter.addSpriteLabels(labels, texture);
            return labels;
        }
        const kind = texture.getKind();
        if (kind === DoomTextureLump.HUD || kind === DoomTextureLump.GUI || kind === DoomTextureLump.FONT) {
            labels.add(DoomTextureLumpPainter.getOffsetsLabel(texture));
        }
        if (texture.isAnimated()) {
            labels.add(
                "Frame " +
                    (texture.getOwnFrame() + 1) +
                    " of " +
                    texture.getFrameCount() +
                    " of the animation " +
                    texture.getAnimationName(),
            );
            const wallTexture = texture.getFrameTexture(texture.getOwnFrame());
            if (wallTexture.length > 0) {
                labels.add("Patch of the wall texture " + wallTexture);
            }
        }
        return labels;
    }

    private static getOffsetsLabel(texture: DoomTextureLump): string {
        const picture = texture.getPicture();
        return "Offsets: left " + picture.getLeftOffset() + ", top " + picture.getTopOffset();
    }

    /**
    The lines of a sprite after its size
    */
    private static addSpriteLabels(labels: ArrayList<string>, texture: DoomTextureLump): void {
        const name = texture.getName();
        const offsets = DoomTextureLumpPainter.getOffsetsLabel(texture);
        if (texture.getAnimationName().length === 0) {
            labels.add(offsets);
            return;
        }
        const angle = name.charAt(5) === "0" ? "every angle" : "angle " + name.charAt(5);
        const mirror =
            name.length < 8
                ? ""
                : (name.charAt(6) === name.charAt(4) ? "" : "frame " + name.charAt(6) + ", ") +
                  "angle " +
                  name.charAt(7) +
                  " mirrored";
        labels.add(
            "Sprite " +
                texture.getAnimationName() +
                ", frame " +
                name.charAt(4) +
                ", " +
                angle +
                (mirror.length === 0 ? "" : " and " + mirror),
        );
        labels.add(offsets);
        if (texture.isAnimated()) {
            labels.add(
                "Frame " +
                    (texture.getOwnFrame() + 1) +
                    " of " +
                    texture.getFrameCount() +
                    " of " +
                    texture.getAnimationName() +
                    " from the angle " +
                    texture.getAngle(),
            );
        }
    }

    /**
    The lines over a frame of the animation, such as "Animation NUKAGE: 3 frames of 8 tics" and "Frame 3: NUKAGE3"
    (and "of SLADRIP3", the wall texture of the frame, for a patch); for a sprite, such as
    "Sprite TROO from the angle 2: 21 frames of 8 tics" and "Frame C: TROOC2C8" (and " mirrored")
    @param frame the frame shown
    */
    public static getAnimationLabels(texture: DoomTextureLump, frame: number): ArrayList<string> {
        const labels = new ArrayList<string>();
        if (texture.getKind() === DoomTextureLump.SPRITE) {
            labels.add(
                "Sprite " +
                    texture.getAnimationName() +
                    " from the angle " +
                    texture.getAngle() +
                    ": " +
                    texture.getFrameCount() +
                    " frames of " +
                    DoomPictureAnimationRange.TICS_PER_FRAME +
                    " tics",
            );
            labels.add(
                "Frame " +
                    texture.getFrameLetter(frame) +
                    ": " +
                    texture.getFrameName(frame) +
                    (texture.isFrameMirrored(frame) ? " mirrored" : ""),
            );
            return labels;
        }
        labels.add(
            "Animation " +
                texture.getAnimationName() +
                ": " +
                texture.getFrameCount() +
                " frames of " +
                DoomPictureAnimationRange.TICS_PER_FRAME +
                " tics",
        );
        const wallTexture = texture.getFrameTexture(frame);
        labels.add(
            "Frame " +
                (frame + 1) +
                ": " +
                texture.getFrameName(frame) +
                (wallTexture.length > 0 ? " of " + wallTexture : ""),
        );
        return labels;
    }

    /**
    The label under the enlarged picture, such as "Scale 12:1"
    */
    public static getScaleLabel(scale: number): string {
        return "Scale " + scale + ":1";
    }

    /// BORROW: `measurerRef`: valid during the call
    private static widestLabel(labels: ArrayList<string>, measurerRef: InputGizmo2DPainter.TextMeasurer): number {
        let width = 0.0;
        for (let i = 0; i < labels.size(); i++) {
            width = Math.max(width, measurerRef.getTextWidth(labels.get(i), DoomTextureLumpPainter.FONT_SIZE));
        }
        return width;
    }

    /**
    The width of MINI and its lines: the picture at its own size or its widest line
    */
    /// BORROW: `measurerRef`: valid during the call
    private static getMiniWidth(texture: DoomTextureLump, measurerRef: InputGizmo2DPainter.TextMeasurer): number {
        return Math.ceil(
            Math.max(
                texture.getWidth(),
                DoomTextureLumpPainter.widestLabel(DoomTextureLumpPainter.getLabels(texture), measurerRef),
            ),
        );
    }

    /**
    The width of ANIMATION and its lines: its widest frame or line, over all the frames, so that it does not change
    while the animation plays; 0 without an animation
    */
    /// BORROW: `measurerRef`: valid during the call
    private static getAnimationWidth(texture: DoomTextureLump, measurerRef: InputGizmo2DPainter.TextMeasurer): number {
        if (!texture.isAnimated()) {
            return 0;
        }
        let width =
            texture.getKind() === DoomTextureLump.SPRITE ? DoomTextureLumpPainter.getSpriteBounds(texture)[2] : 0.0;
        for (let frame = 0; frame < texture.getFrameCount(); frame++) {
            width = Math.max(
                width,
                texture.getFrame(frame).getWidth(),
                DoomTextureLumpPainter.widestLabel(
                    DoomTextureLumpPainter.getAnimationLabels(texture, frame),
                    measurerRef,
                ),
            );
        }
        return Math.ceil(width);
    }

    /**
    The box of all the frames of a sprite placed by their origins: the distance from its left side to the origin and
    from its top to the origin, its width and its height
    */
    private static getSpriteBounds(texture: DoomTextureLump): [number, number, number, number] {
        let left = 0;
        let right = 0;
        let top = 0;
        let bottom = 0;
        for (let frame = 0; frame < texture.getFrameCount(); frame++) {
            const picture: DoomPicture = texture.getFrame(frame);
            left = Math.max(left, picture.getLeftOffset());
            right = Math.max(right, picture.getWidth() - picture.getLeftOffset());
            top = Math.max(top, picture.getTopOffset());
            bottom = Math.max(bottom, picture.getHeight() - picture.getTopOffset());
        }
        return [left, top, left + right, top + bottom];
    }

    /**
    The width of the column at the right: MINI and ANIMATION with their lines
    */
    /// BORROW: `measurerRef`: valid during the call
    private static getColumnWidth(texture: DoomTextureLump, measurerRef: InputGizmo2DPainter.TextMeasurer): number {
        return Math.max(
            DoomTextureLumpPainter.getMiniWidth(texture, measurerRef),
            DoomTextureLumpPainter.getAnimationWidth(texture, measurerRef),
        );
    }

    /**
    The top of the lines of ANIMATION, under MINI
    */
    private static getAnimationTop(texture: DoomTextureLump): number {
        return (
            DoomTextureLumpPainter.MARGIN +
            DoomTextureLumpPainter.getLabels(texture).size() * DoomTextureLumpPainter.LINE_HEIGHT +
            texture.getHeight() +
            DoomTextureLumpPainter.GAP
        );
    }

    /**
    The whole factor that the enlarged picture has: the largest one that fits in the room at the left of the column, at
    least 1
    */
    /// BORROW: `measurerRef`: valid during the call
    public static getScale(
        texture: DoomTextureLump,
        viewportWidth: number,
        viewportHeight: number,
        measurerRef: InputGizmo2DPainter.TextMeasurer,
    ): number {
        const room = DoomTextureLumpPainter.getRoom(texture, viewportWidth, viewportHeight, measurerRef);
        if (texture.getWidth() <= 0 || texture.getHeight() <= 0) {
            return 1;
        }
        const scale = Math.floor(
            Math.min((room[2] - room[0]) / texture.getWidth(), (room[3] - room[1]) / texture.getHeight()),
        );
        return Math.max(1, scale);
    }

    /**
    The room of the enlarged picture: left, top, right and bottom, in pixels from the upper left corner of the viewport
    */
    /// BORROW: `measurerRef`: valid during the call
    private static getRoom(
        texture: DoomTextureLump,
        viewportWidth: number,
        viewportHeight: number,
        measurerRef: InputGizmo2DPainter.TextMeasurer,
    ): [number, number, number, number] {
        const margin = DoomTextureLumpPainter.MARGIN;
        const gap = DoomTextureLumpPainter.GAP;
        const left = margin;
        const right = viewportWidth - margin - DoomTextureLumpPainter.getColumnWidth(texture, measurerRef) - gap;
        const bottom = viewportHeight - margin - DoomTextureLumpPainter.LINE_HEIGHT;
        return [left, margin, Math.max(left, right), Math.max(margin, bottom)];
    }

    /**
    The place of a picture in the viewport: left, top, right and bottom, in whole pixels from its upper left corner
    @param image MINI, BIG or ANIMATION
    @param tic the tic of the animation, from 0
    */
    /// BORROW: `measurerRef`: valid during the call
    public static calculateRectangle(
        texture: DoomTextureLump,
        image: number,
        tic: number,
        viewportWidth: number,
        viewportHeight: number,
        measurerRef: InputGizmo2DPainter.TextMeasurer,
    ): [number, number, number, number] {
        const margin = DoomTextureLumpPainter.MARGIN;
        const lineHeight = DoomTextureLumpPainter.LINE_HEIGHT;
        const width = texture.getWidth();
        const height = texture.getHeight();
        const right = viewportWidth - margin;
        if (image === DoomTextureLumpPainter.MINI) {
            const top = margin + DoomTextureLumpPainter.getLabels(texture).size() * lineHeight;
            return [right - width, top, right, top + height];
        }
        if (image === DoomTextureLumpPainter.ANIMATION && texture.getKind() === DoomTextureLump.SPRITE) {
            const picture = texture.getFrame(texture.getFrameAt(tic));
            const origin = DoomTextureLumpPainter.getAnimationOrigin(texture, viewportWidth);
            const left = origin[0] - picture.getLeftOffset();
            const top = origin[1] - picture.getTopOffset();
            return [left, top, left + picture.getWidth(), top + picture.getHeight()];
        }
        if (image === DoomTextureLumpPainter.ANIMATION) {
            const frame = texture.getFrame(texture.getFrameAt(tic));
            const top = DoomTextureLumpPainter.getAnimationTop(texture) + 2 * lineHeight;
            return [right - frame.getWidth(), top, right, top + frame.getHeight()];
        }
        const room = DoomTextureLumpPainter.getRoom(texture, viewportWidth, viewportHeight, measurerRef);
        const scale = DoomTextureLumpPainter.getScale(texture, viewportWidth, viewportHeight, measurerRef);
        const left = Math.round(room[0] + Math.max(0, room[2] - room[0] - scale * width) / 2.0);
        const top = Math.round(room[1] + Math.max(0, room[3] - room[1] - scale * height) / 2.0);
        return [left, top, left + scale * width, top + scale * height];
    }

    /**
    The origin of the frames of the animation of a sprite in the viewport, so that the box of all its frames is at the
    right side of the column, under the lines of ANIMATION
    */
    private static getAnimationOrigin(texture: DoomTextureLump, viewportWidth: number): [number, number] {
        const bounds = DoomTextureLumpPainter.getSpriteBounds(texture);
        const right = viewportWidth - DoomTextureLumpPainter.MARGIN;
        return [
            right - bounds[2] + bounds[0],
            DoomTextureLumpPainter.getAnimationTop(texture) + 2 * DoomTextureLumpPainter.LINE_HEIGHT + bounds[1],
        ];
    }

    /**
    Adds a cyan cross at a point
    */
    /// BORROW: `outRef`: valid during the call
    private static addOrigin(outRef: Gizmo2DDrawList, x: number, y: number): void {
        const self = DoomTextureLumpPainter;
        outRef.addOverlayLine(x - self.ORIGIN_ARM, y, x + self.ORIGIN_ARM, y, self.CYAN, self.FRAME_WIDTH);
        outRef.addOverlayLine(x, y - self.ORIGIN_ARM, x, y + self.ORIGIN_ARM, self.CYAN, self.FRAME_WIDTH);
    }

    /**
    Adds a line of text over black, at its left or right side
    */
    /// BORROW: `outRef`, `measurerRef`: valid during the call
    private static addLabel(
        outRef: Gizmo2DDrawList,
        text: string,
        x: number,
        top: number,
        alignRight: boolean,
        measurerRef: InputGizmo2DPainter.TextMeasurer,
    ): void {
        const width = measurerRef.getTextWidth(text, DoomTextureLumpPainter.FONT_SIZE);
        const left = alignRight ? x - width : x;
        const lineHeight = DoomTextureLumpPainter.LINE_HEIGHT;
        outRef.addOverlayRectangle(left - 4.0, top + 2.0, width + 8.0, lineHeight - 4.0, DoomTextureLumpPainter.BLACK);
        outRef.addOverlayLabel(
            left + width / 2.0,
            top + lineHeight / 2.0,
            text,
            DoomTextureLumpPainter.WHITE,
            DoomTextureLumpPainter.FONT_SIZE,
            Gizmo2DDrawList.Alignment.CENTER,
        );
    }

    /**
    Adds a white frame just outside a rectangle
    */
    /// BORROW: `outRef`, `rRef`: valid during the call
    private static addFrame(outRef: Gizmo2DDrawList, rRef: [number, number, number, number]): void {
        const d = DoomTextureLumpPainter.FRAME_WIDTH / 2.0;
        const color = DoomTextureLumpPainter.WHITE;
        const width = DoomTextureLumpPainter.FRAME_WIDTH;
        outRef.addOverlayLine(rRef[0] - d, rRef[1] - d, rRef[2] + d, rRef[1] - d, color, width);
        outRef.addOverlayLine(rRef[2] + d, rRef[1] - d, rRef[2] + d, rRef[3] + d, color, width);
        outRef.addOverlayLine(rRef[2] + d, rRef[3] + d, rRef[0] - d, rRef[3] + d, color, width);
        outRef.addOverlayLine(rRef[0] - d, rRef[3] + d, rRef[0] - d, rRef[1] - d, color, width);
    }

    /**
    Adds the frames of the pictures and the labels
    @param tic the tic of the animation, from 0
    @param measurerRef measures the text as the backend draws it, to put it over black
    */
    /// BORROW: `outRef`, `measurerRef`: valid during the call
    public static paint(
        outRef: Gizmo2DDrawList,
        texture: DoomTextureLump,
        tic: number,
        viewportWidth: number,
        viewportHeight: number,
        measurerRef: InputGizmo2DPainter.TextMeasurer,
    ): void {
        const margin = DoomTextureLumpPainter.MARGIN;
        const lineHeight = DoomTextureLumpPainter.LINE_HEIGHT;
        const labels = DoomTextureLumpPainter.getLabels(texture);
        for (let i = 0; i < labels.size(); i++) {
            DoomTextureLumpPainter.addLabel(
                outRef,
                labels.get(i),
                viewportWidth - margin,
                margin + i * lineHeight,
                true,
                measurerRef,
            );
        }
        if (texture.getWidth() <= 0 || texture.getHeight() <= 0) {
            return;
        }
        DoomTextureLumpPainter.addFrame(
            outRef,
            DoomTextureLumpPainter.calculateRectangle(
                texture,
                DoomTextureLumpPainter.MINI,
                tic,
                viewportWidth,
                viewportHeight,
                measurerRef,
            ),
        );
        const big = DoomTextureLumpPainter.calculateRectangle(
            texture,
            DoomTextureLumpPainter.BIG,
            tic,
            viewportWidth,
            viewportHeight,
            measurerRef,
        );
        DoomTextureLumpPainter.addFrame(outRef, big);
        const scaleLabel = DoomTextureLumpPainter.getScaleLabel(
            DoomTextureLumpPainter.getScale(texture, viewportWidth, viewportHeight, measurerRef),
        );
        const scaleWidth = measurerRef.getTextWidth(scaleLabel, DoomTextureLumpPainter.FONT_SIZE);
        DoomTextureLumpPainter.addLabel(
            outRef,
            scaleLabel,
            (big[0] + big[2] - scaleWidth) / 2.0,
            big[3] + 4.0,
            false,
            measurerRef,
        );
        const sprite = texture.getKind() === DoomTextureLump.SPRITE;
        if (sprite) {
            const scale = DoomTextureLumpPainter.getScale(texture, viewportWidth, viewportHeight, measurerRef);
            DoomTextureLumpPainter.addOrigin(
                outRef,
                big[0] + scale * texture.getPicture().getLeftOffset(),
                big[1] + scale * texture.getPicture().getTopOffset(),
            );
        }
        if (!texture.isAnimated()) {
            return;
        }
        const frame = texture.getFrameAt(tic);
        const animationLabels = DoomTextureLumpPainter.getAnimationLabels(texture, frame);
        const animationTop = DoomTextureLumpPainter.getAnimationTop(texture);
        for (let i = 0; i < animationLabels.size(); i++) {
            DoomTextureLumpPainter.addLabel(
                outRef,
                animationLabels.get(i),
                viewportWidth - margin,
                animationTop + i * lineHeight,
                true,
                measurerRef,
            );
        }
        if (texture.getFrame(frame).getWidth() > 0) {
            DoomTextureLumpPainter.addFrame(
                outRef,
                DoomTextureLumpPainter.calculateRectangle(
                    texture,
                    DoomTextureLumpPainter.ANIMATION,
                    tic,
                    viewportWidth,
                    viewportHeight,
                    measurerRef,
                ),
            );
        }
        if (sprite) {
            const origin = DoomTextureLumpPainter.getAnimationOrigin(texture, viewportWidth);
            DoomTextureLumpPainter.addOrigin(outRef, origin[0], origin[1]);
        }
    }
}
