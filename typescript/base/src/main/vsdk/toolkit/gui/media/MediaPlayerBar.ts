import { ArrayList } from "../../../../java/util/ArrayList.js";
import { ColorRgb } from "../../common/color/ColorRgb.js";
import { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
import { Camera } from "../../environment/camera/Camera.js";
import { CameraRaySampler } from "../../environment/camera/CameraRaySampler.js";
import { Ray } from "../../environment/geometry/element/Ray.js";
import { RayHit } from "../../environment/geometry/element/RayHit.js";
import { InfinitePlane } from "../../environment/geometry/surface/InfinitePlane.js";
import type { PolyhedralBoundedSolid } from "../../environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidEulerConstructions } from "../../environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerConstructions.js";
import { PointLight } from "../../environment/light/PointLight.js";
import { RendererConfiguration } from "../../environment/material/RendererConfiguration.js";
import { SimpleMaterial } from "../../environment/material/SimpleMaterial.js";
import { SimpleBody } from "../../environment/scene/SimpleBody.js";
import { SimpleScene } from "../../environment/scene/SimpleScene.js";
import { PcmSoundPlayer } from "../../media/sound/PcmSoundPlayer.js";

/**
Port of `vsdk.toolkit.gui.media.MediaPlayerBar`.

The control bar of a media player, made in 3D: a small SimpleScene with a base plate and, from left to right, the
button that plays and pauses, a timeline (a track, the part of it already played and a knob at the position) and
the button that stops, each one a PolyhedralBoundedSolid made with the Euler operators of VITRAL (`mvfs`, `smev`,
`smef`, [MANT1988] 12.2) and a translational sweep of its face ([MANT1988] 12.3.1). The scene lies on the plane
z = 0, the bar along +X. The button that plays shows a triangle while the player does not play, and two bars, the
button that pauses, while it plays.

It is seen from its front with an orthogonal camera a little over it (VIEW_ELEVATION), so that the fronts of its
blocks show that it is made in 3D; the view does not turn. It is drawn over the surface, without a background of
its own, in a view at the bottom of the surface, with its texts at its right (`MediaPlayerBarPainter`).

The parts under the pointer are found with the ray of the pointer against the bodies of the scene that are shown
(`SimpleBody.doIntersectionFirstHit`), the nearest one winning; out of the bodies there is no part, so that the
pointer there belongs to what the surface shows under the bar. While the knob or the track is dragged, the position
follows the point where the ray of the pointer meets the plane of the top of the track (`InfinitePlane`), also out
of the track. The pressed button sinks, the part under the pointer is lighter, and the triangle is amber while the
player is paused.

This class is the model of the bar: it shows the state of a player, but plays nothing. `MediaPlayerBarController`
joins it with a `PcmSoundPlayer` and with the mouse events of the toolkit. The backends that draw it are the
`MediaPlayerBarRenderer`s of each adapter (`WebGLMediaPlayerBarRenderer`...), with the texts of
`MediaPlayerBarPainter`.
*/
export class MediaPlayerBar {
    public static readonly STOPPED = PcmSoundPlayer.STOPPED;
    public static readonly PLAYING = PcmSoundPlayer.PLAYING;
    public static readonly PAUSED = PcmSoundPlayer.PAUSED;

    public static readonly NONE = 0;
    /** The button that plays, or pauses while the player plays */
    public static readonly PLAY_PAUSE = 1;
    public static readonly STOP = 2;
    public static readonly TRACK = 3;
    public static readonly KNOB = 4;
    public static readonly BASE = 5;

    /** The angle of the view over the bar, in radians, seen from its front */
    public static readonly VIEW_ELEVATION = (70.0 * Math.PI) / 180.0;

    /** The view of the scene: its height in the surface, at most a part of the height of the surface, and the space at its right for the texts, centered with them at the bottom of the surface */
    public static readonly PANEL_HEIGHT = 96;
    public static readonly PANEL_HEIGHT_PART = 0.2;
    public static readonly TEXT_SPACE = 280;
    public static readonly MARGIN = 12;
    /** The part of the view of the scene that the scene takes */
    public static readonly FILL = 0.95;

    /** The scene, in its units: the plate, the buttons, the track and the knob, from left to right */
    public static readonly PLATE_LENGTH = 18.7;
    public static readonly PLATE_DEPTH = 2.4;
    public static readonly PLATE_THICKNESS = 0.4;
    public static readonly BUTTON_HEIGHT = 0.5;
    public static readonly PRESSED_DEPTH = 0.3;
    public static readonly PLAY_PAUSE_CENTER = 1.5;
    /** Half the width of the part of the plate that a button takes, around its middle */
    public static readonly BUTTON_HALF_WIDTH = 0.8;
    public static readonly TRACK_START = 3.5;
    public static readonly TRACK_END = 15.5;
    public static readonly TRACK_WIDTH = 0.5;
    public static readonly TRACK_HEIGHT = 0.2;
    public static readonly PLAYED_HEIGHT = 0.25;
    public static readonly KNOB_RADIUS = 0.45;
    public static readonly KNOB_HEIGHT = 0.6;
    public static readonly STOP_CENTER = 17.2;
    private static readonly KNOB_SIDES = 12;
    private static readonly CAMERA_DISTANCE = 50.0;

    /// OWN: part of this object; released with it
    private readonly scene: SimpleScene;
    /// BORROW: camera in the `cameras` list of `scene`; released with the scene
    private readonly cameraRef: Camera;
    /// BORROW: light in the `lightsRef` list of `scene`; released with the scene
    private readonly lightRef: PointLight;
    private readonly quality: RendererConfiguration;
    /// ARENA: bodies in the `simpleBodies` list of `scene`; released with the scene
    private readonly bodies = new ArrayList<SimpleBody>();
    private readonly parts = new ArrayList<number>();
    /// ARENA: body in the `simpleBodies` list of `scene`; released with the scene
    private readonly playBodyRef: SimpleBody;
    /// ARENA: bodies in the `simpleBodies` list of `scene`; released with the scene
    private readonly pauseBodies = new ArrayList<SimpleBody>();
    /// ARENA: body in the `simpleBodies` list of `scene`; released with the scene
    private readonly playedBodyRef: SimpleBody;
    /// ARENA: body in the `simpleBodies` list of `scene`; released with the scene
    private readonly knobBodyRef: SimpleBody;

    private title = "";
    private duration = 0.0;
    private position = 0.0;
    private state = MediaPlayerBar.STOPPED;
    private hoveredPart = MediaPlayerBar.NONE;
    private pressedPart = MediaPlayerBar.NONE;
    private scrubbing = false;

    private surfaceWidth = 1;
    private surfaceHeight = 1;
    private panelX = 0;
    private panelY = 0;
    private panelWidth = 1;
    private panelHeight = 1;

    public constructor() {
        this.scene = new SimpleScene();
        this.cameraRef = new Camera();
        this.cameraRef.setProjectionMode(Camera.PROJECTION_MODE_ORTHOGONAL);
        this.scene.addCamera(this.cameraRef);
        this.scene.setActiveCameraIndex(0);
        this.lightRef = new PointLight(new Vector3Dd(), new ColorRgb(1.0, 1.0, 1.0));
        this.scene.addLight(this.lightRef);
        this.quality = new RendererConfiguration();
        this.quality.setShadingType(RendererConfiguration.SHADING_TYPE_FLAT);
        this.quality.setSurfaces(true);
        this.quality.setWires(false);
        this.quality.setTexture(false);

        const bar = MediaPlayerBar;
        this.addBody(
            bar.box(
                0.0,
                -bar.PLATE_DEPTH / 2.0,
                -bar.PLATE_THICKNESS,
                bar.PLATE_LENGTH,
                bar.PLATE_DEPTH,
                bar.PLATE_THICKNESS,
            ),
            bar.BASE,
        );
        const triangle = new ArrayList<Vector3Dd>();
        triangle.add(new Vector3Dd(bar.PLAY_PAUSE_CENTER - 0.7, -0.8, 0.0));
        triangle.add(new Vector3Dd(bar.PLAY_PAUSE_CENTER + 0.7, 0.0, 0.0));
        triangle.add(new Vector3Dd(bar.PLAY_PAUSE_CENTER - 0.7, 0.8, 0.0));
        this.playBodyRef = this.addBody(
            PolyhedralBoundedSolidEulerConstructions.createExtrudedLamina(triangle, bar.BUTTON_HEIGHT),
            bar.PLAY_PAUSE,
        );
        this.pauseBodies.add(
            this.addBody(
                bar.box(bar.PLAY_PAUSE_CENTER - 0.65, -0.8, 0.0, 0.45, 1.6, bar.BUTTON_HEIGHT),
                bar.PLAY_PAUSE,
            ),
        );
        this.pauseBodies.add(
            this.addBody(bar.box(bar.PLAY_PAUSE_CENTER + 0.2, -0.8, 0.0, 0.45, 1.6, bar.BUTTON_HEIGHT), bar.PLAY_PAUSE),
        );
        this.addBody(
            bar.box(
                bar.TRACK_START,
                -bar.TRACK_WIDTH / 2.0,
                0.0,
                bar.TRACK_END - bar.TRACK_START,
                bar.TRACK_WIDTH,
                bar.TRACK_HEIGHT,
            ),
            bar.TRACK,
        );
        this.playedBodyRef = this.addBody(
            bar.box(0.0, -bar.TRACK_WIDTH / 2.0, 0.0, 1.0, bar.TRACK_WIDTH, bar.PLAYED_HEIGHT),
            bar.TRACK,
        );
        this.knobBodyRef = this.addBody(
            PolyhedralBoundedSolidEulerConstructions.createExtrudedLamina(
                bar.circle(bar.KNOB_RADIUS, bar.KNOB_SIDES),
                bar.KNOB_HEIGHT,
            ),
            bar.KNOB,
        );
        this.addBody(bar.box(bar.STOP_CENTER - 0.7, -0.7, 0.0, 1.4, 1.4, bar.BUTTON_HEIGHT), bar.STOP);
        this.reshape(640, 480);
        this.updateScene();
    }

    /// OWN: `solid`: ownership passes to the new body; released with the scene
    /// ARENA (return): new body in the `simpleBodies` list of `scene`; released with the scene
    private addBody(solid: PolyhedralBoundedSolid, part: number): SimpleBody {
        /// OWN: handed to list `bodies`, handed to `SimpleScene.addBody`, returned to the caller
        const body = new SimpleBody();
        body.setGeometryReference(solid);
        this.bodies.add(body);
        this.parts.add(part);
        this.scene.addBody(body);
        return body;
    }

    /** A box from a corner, as the block of a rectangle */
    /// OWN (return): new object; the caller owns it
    public static box(
        x: number,
        y: number,
        z: number,
        length: number,
        depth: number,
        height: number,
    ): PolyhedralBoundedSolid {
        const outline = new ArrayList<Vector3Dd>();
        outline.add(new Vector3Dd(x, y, z));
        outline.add(new Vector3Dd(x + length, y, z));
        outline.add(new Vector3Dd(x + length, y + depth, z));
        outline.add(new Vector3Dd(x, y + depth, z));
        return PolyhedralBoundedSolidEulerConstructions.createExtrudedLamina(outline, height);
    }

    /** A regular polygon of some sides around the origin, counterclockwise on the plane z = 0 */
    public static circle(radius: number, sides: number): ArrayList<Vector3Dd> {
        const outline = new ArrayList<Vector3Dd>();
        for (let i = 0; i < sides; i++) {
            const angle = (2.0 * Math.PI * i) / sides;
            outline.add(new Vector3Dd(radius * Math.cos(angle), radius * Math.sin(angle), 0.0));
        }
        return outline;
    }

    /// BORROW (return): attribute `scene`
    public getScene(): SimpleScene {
        return this.scene;
    }

    /// BORROW (return): attribute `cameraRef`
    public getCamera(): Camera {
        return this.cameraRef;
    }

    /// BORROW (return): attribute `lightRef`
    public getLight(): PointLight {
        return this.lightRef;
    }

    /** Flat faces, each with one color, so that the top and the sides of a block look different */
    public getQuality(): RendererConfiguration {
        return this.quality;
    }

    public getBodyCount(): number {
        return this.bodies.size();
    }

    /// BORROW (return): element of `bodies`
    public getBody(index: number): SimpleBody {
        return this.bodies.get(index);
    }

    /** The bodies to draw now, each one a PolyhedralBoundedSolid with its material and its placement */
    public getVisibleBodies(): ArrayList<SimpleBody> {
        const visible = new ArrayList<SimpleBody>();
        for (let i = 0; i < this.bodies.size(); i++) {
            if (this.isBodyVisible(i)) {
                visible.add(this.bodies.get(i));
            }
        }
        return visible;
    }

    /** The part that a body of the scene is (PLAY_PAUSE, STOP, TRACK, KNOB or BASE) */
    public getPartOf(index: number): number {
        return this.parts.get(index);
    }

    /**
    Whether a body of the scene is shown: the triangle of the button that plays while the player does not play, and
    its two bars while it plays; the other bodies always
    */
    public isBodyVisible(index: number): boolean {
        /// BORROW: element of `bodies`; valid in this function
        const bodyRef = this.bodies.get(index);
        if (bodyRef === this.playBodyRef) {
            return this.state !== MediaPlayerBar.PLAYING;
        }
        if (this.pauseBodies.contains(bodyRef)) {
            return this.state === MediaPlayerBar.PLAYING;
        }
        return true;
    }

    public getTitle(): string {
        return this.title;
    }

    public setTitle(inTitle: string | null): void {
        this.title = inTitle ?? "";
    }

    public getDuration(): number {
        return this.duration;
    }

    /** The length of what is played, in seconds; the position is kept inside it */
    public setDuration(inDuration: number): void {
        this.duration = Math.max(0.0, inDuration);
        this.setPosition(this.position);
    }

    public getPosition(): number {
        return this.position;
    }

    /** The position shown by the knob, in seconds from the start, kept between 0 and the duration */
    public setPosition(inPosition: number): void {
        this.position = Math.max(0.0, Math.min(this.duration, inPosition));
        this.updateScene();
    }

    public getState(): number {
        return this.state;
    }

    /** STOPPED, PLAYING or PAUSED */
    public setState(inState: number): void {
        this.state = inState;
        this.updateScene();
    }

    public getHoveredPart(): number {
        return this.hoveredPart;
    }

    public getPressedPart(): number {
        return this.pressedPart;
    }

    /** Whether the knob is being dragged */
    public isScrubbing(): boolean {
        return this.scrubbing;
    }

    /**
    Places the view of the scene at the bottom of a surface, centered with the space of its texts at its right, as
    wide as the scene needs at its height, and frames the scene in it
    */
    public reshape(inSurfaceWidth: number, inSurfaceHeight: number): void {
        const bar = MediaPlayerBar;
        this.surfaceWidth = Math.max(1, inSurfaceWidth);
        this.surfaceHeight = Math.max(1, inSurfaceHeight);
        this.placeCamera();
        const extent = this.sceneExtent();
        this.panelHeight = Math.trunc(
            Math.max(1, Math.min(bar.PANEL_HEIGHT, this.surfaceHeight * bar.PANEL_HEIGHT_PART)),
        );
        this.panelWidth = Math.trunc(
            Math.max(
                1,
                Math.min(
                    this.surfaceWidth - 2 * bar.MARGIN - bar.TEXT_SPACE,
                    Math.round((this.panelHeight * extent[0]!) / extent[1]!),
                ),
            ),
        );
        this.panelX = Math.max(0, Math.trunc((this.surfaceWidth - this.panelWidth - bar.TEXT_SPACE) / 2));
        this.panelY = this.surfaceHeight - bar.MARGIN - this.panelHeight;
        this.cameraRef.updateViewportResize(this.panelWidth, this.panelHeight);
        const aspect = this.panelWidth / this.panelHeight;
        this.cameraRef.setOrthogonalZoom(bar.FILL / Math.max(extent[1]!, extent[0]! / aspect));
    }

    /** The view of the scene, from the upper left corner of the surface, in pixels: its left side */
    public getPanelX(): number {
        return this.panelX;
    }

    /** The view of the scene, from the upper left corner of the surface, in pixels: its top */
    public getPanelY(): number {
        return this.panelY;
    }

    public getPanelWidth(): number {
        return this.panelWidth;
    }

    public getPanelHeight(): number {
        return this.panelHeight;
    }

    /**
    The bottom of the view of the scene, from the lower left corner of the surface (as the viewports of OpenGL), in
    pixels
    */
    public getViewportY(): number {
        return this.surfaceHeight - this.panelY - this.panelHeight;
    }

    /** Whether a point of the surface, from its upper left corner, in pixels, is in the view of the scene */
    public contains(x: number, y: number): boolean {
        return (
            x >= this.panelX &&
            x < this.panelX + this.panelWidth &&
            y >= this.panelY &&
            y < this.panelY + this.panelHeight
        );
    }

    /** Puts the camera in front of the bar and a little over it, looking at the middle of the plate */
    private placeCamera(): void {
        const bar = MediaPlayerBar;
        const center = new Vector3Dd(bar.PLATE_LENGTH / 2.0, 0.0, 0.0);
        const towardsCamera = new Vector3Dd(0.0, -Math.cos(bar.VIEW_ELEVATION), Math.sin(bar.VIEW_ELEVATION));
        this.cameraRef.setPosition(center.add(towardsCamera.multiply(bar.CAMERA_DISTANCE)));
        this.cameraRef.setUpDirect(new Vector3Dd(0.0, 0.0, 1.0));
        this.cameraRef.setFocusedPositionMaintainingOrthogonality(center);
        this.cameraRef.setNearPlaneDistance(1.0);
        this.cameraRef.setFarPlaneDistance(2.0 * bar.CAMERA_DISTANCE);
        this.lightRef.setPosition(
            center.add(new Vector3Dd(-bar.CAMERA_DISTANCE / 2.0, -bar.CAMERA_DISTANCE, bar.CAMERA_DISTANCE * 2.0)),
        );
    }

    /**
    The half width and the half height of the box of the plate and the knob, seen by the camera, in the units of
    the scene
    */
    private sceneExtent(): number[] {
        const bar = MediaPlayerBar;
        const center = new Vector3Dd(bar.PLATE_LENGTH / 2.0, 0.0, 0.0);
        const left = this.cameraRef.getLeft();
        const up = this.cameraRef.getUp();
        let halfWidth = 0.0;
        let halfHeight = 0.0;
        for (let i = 0; i < 8; i++) {
            const corner = new Vector3Dd(
                (i & 1) === 0 ? 0.0 : bar.PLATE_LENGTH,
                (i & 2) === 0 ? -bar.PLATE_DEPTH / 2.0 : bar.PLATE_DEPTH / 2.0,
                (i & 4) === 0 ? -bar.PLATE_THICKNESS : bar.KNOB_HEIGHT,
            ).subtract(center);
            halfWidth = Math.max(halfWidth, Math.abs(corner.dotProduct(left)));
            halfHeight = Math.max(halfHeight, Math.abs(corner.dotProduct(up)));
        }
        return [halfWidth, halfHeight];
    }

    /** The ray of the pointer at a point of the surface, from its upper left corner, in pixels */
    public rayAt(x: number, y: number): Ray {
        const viewX = x - this.panelX;
        const viewY = y - this.panelY;
        return new CameraRaySampler(this.cameraRef).generateRayThroughPosition(viewX, viewY);
    }

    /**
    The part under a point of the surface, from its upper left corner, in pixels: the nearest body shown that the
    ray of the pointer hits, NONE out of the bodies. The plate under a control, its top and its front, is that
    control (`controlOfPlateAt`), so that the gap between the bars of pause, the corners of the triangle and the
    plate around the thin track act as the control does.
    */
    public pickPart(x: number, y: number): number {
        if (!this.contains(x, y)) {
            return MediaPlayerBar.NONE;
        }
        const ray = this.rayAt(x, y);
        let nearestPart = MediaPlayerBar.NONE;
        let nearest = Number.MAX_VALUE;
        for (let i = 0; i < this.bodies.size(); i++) {
            if (!this.isBodyVisible(i)) {
                continue;
            }
            const hit = new RayHit(RayHit.DETAIL_NONE, true);
            if (this.bodies.get(i).doIntersectionFirstHit(new Ray(ray), hit) && hit.getHitDistance() < nearest) {
                nearest = hit.getHitDistance();
                nearestPart = this.parts.get(i);
            }
        }
        if (nearestPart === MediaPlayerBar.BASE) {
            return MediaPlayerBar.controlOfPlateAt(ray.getOrigin().x() + ray.getDirection().x() * nearest);
        }
        return nearestPart;
    }

    /**
    The control over a point of the plate, along the bar: the button that plays and pauses and the one that stops
    over BUTTON_HALF_WIDTH around their middles, the track over its length and the radius of the knob at its ends,
    BASE between them
    */
    public static controlOfPlateAt(x: number): number {
        const bar = MediaPlayerBar;
        if (Math.abs(x - bar.PLAY_PAUSE_CENTER) <= bar.BUTTON_HALF_WIDTH) {
            return bar.PLAY_PAUSE;
        }
        if (Math.abs(x - bar.STOP_CENTER) <= bar.BUTTON_HALF_WIDTH) {
            return bar.STOP;
        }
        if (x >= bar.TRACK_START - bar.KNOB_RADIUS && x <= bar.TRACK_END + bar.KNOB_RADIUS) {
            return bar.TRACK;
        }
        return bar.BASE;
    }

    /**
    The position of the timeline under a point of the surface, from its upper left corner, in pixels: where the ray
    of the pointer meets the plane of the top of the track, along the track, in seconds; -1 when it does not meet it
    */
    public positionAt(x: number, y: number): number {
        const bar = MediaPlayerBar;
        const top = new InfinitePlane(new Vector3Dd(0.0, 0.0, 1.0), new Vector3Dd(0.0, 0.0, bar.TRACK_HEIGHT));
        const hit = new RayHit(RayHit.DETAIL_NONE, true);
        const ray = this.rayAt(x, y);
        if (!top.doIntersectionFirstHit(ray, hit)) {
            return -1.0;
        }
        const along = ray.getOrigin().x() + ray.getDirection().x() * hit.getHitDistance();
        const fraction = Math.max(0.0, Math.min(1.0, (along - bar.TRACK_START) / (bar.TRACK_END - bar.TRACK_START)));
        return fraction * this.duration;
    }

    /**
    The pointer is pressed at a point of the surface, from its upper left corner, in pixels. A button is pressed;
    on the track or the knob the knob goes there and is dragged; the plate takes the pointer and does nothing. Gives
    the part pressed, NONE out of the bodies, where the pointer is not for the bar.
    */
    public press(x: number, y: number): number {
        this.pressedPart = this.pickPart(x, y);
        this.scrubbing = this.pressedPart === MediaPlayerBar.TRACK || this.pressedPart === MediaPlayerBar.KNOB;
        if (this.scrubbing) {
            this.scrub(x, y);
        }
        this.updateScene();
        return this.pressedPart;
    }

    /** The pressed pointer moves to a point of the surface: the knob follows it. Gives whether the bar changed. */
    public drag(x: number, y: number): boolean {
        return this.scrubbing && this.scrub(x, y);
    }

    private scrub(x: number, y: number): boolean {
        const at = this.positionAt(x, y);
        if (at < 0.0 || at === this.position) {
            return false;
        }
        this.setPosition(at);
        return true;
    }

    /**
    The pointer is released at a point of the surface. Gives the button clicked (PLAY_PAUSE or STOP, when it is
    released on the button where it was pressed), TRACK or KNOB when the knob was dragged, or NONE.
    */
    public release(x: number, y: number): number {
        const bar = MediaPlayerBar;
        const pressed = this.pressedPart;
        const wasScrubbing = this.scrubbing;
        this.pressedPart = bar.NONE;
        this.scrubbing = false;
        // The button rises before the pointer is checked against it
        this.updateScene();
        this.hoveredPart = this.pickPart(x, y);
        this.updateScene();
        if (wasScrubbing) {
            return pressed;
        }
        if ((pressed === bar.PLAY_PAUSE || pressed === bar.STOP) && this.hoveredPart === pressed) {
            return pressed;
        }
        return bar.NONE;
    }

    /** The pointer moves, not pressed, to a point of the surface. Gives whether the part under it changed. */
    public hover(x: number, y: number): boolean {
        const part = this.pickPart(x, y);
        if (part === this.hoveredPart) {
            return false;
        }
        this.hoveredPart = part;
        this.updateScene();
        return true;
    }

    /** The color of a part, from the state of the player, the part under the pointer and the part pressed */
    public getColor(part: number): ColorRgb {
        const bar = MediaPlayerBar;
        let color: ColorRgb;
        switch (part) {
            case bar.PLAY_PAUSE:
                color = this.state === bar.PAUSED ? new ColorRgb(1.0, 0.7, 0.1) : new ColorRgb(0.8, 0.8, 0.83);
                break;
            case bar.STOP:
                color = new ColorRgb(0.85, 0.25, 0.2);
                break;
            case bar.TRACK:
                color = new ColorRgb(0.25, 0.25, 0.3);
                break;
            case bar.KNOB:
                color = new ColorRgb(1.0, 1.0, 1.0);
                break;
            default:
                color = new ColorRgb(0.12, 0.12, 0.15);
                break;
        }
        if (part !== bar.BASE && (part === this.hoveredPart || part === this.pressedPart)) {
            color = new ColorRgb(
                Math.min(1.0, color.r() * 0.6 + 0.4),
                Math.min(1.0, color.g() * 0.6 + 0.4),
                Math.min(1.0, color.b() * 0.6 + 0.4),
            );
        }
        return color;
    }

    /// OWN (return): new object; the caller owns it
    private static materialOf(color: ColorRgb): SimpleMaterial {
        return new SimpleMaterial(
            "mediaPlayerBar",
            color.multiply(0.45),
            color,
            new ColorRgb(0.0, 0.0, 0.0),
            false,
            0.0,
            0.0,
            1.0,
            1.0,
        );
    }

    /** Moves the knob and the played part of the track to the position, sinks the pressed button and colors the parts */
    private updateScene(): void {
        const bar = MediaPlayerBar;
        if (this.knobBodyRef === undefined) {
            return;
        }
        const fraction = this.duration > 0.0 ? this.position / this.duration : 0.0;
        const knobX = bar.TRACK_START + fraction * (bar.TRACK_END - bar.TRACK_START);
        this.knobBodyRef.setPosition(new Vector3Dd(knobX, 0.0, 0.0));
        this.playedBodyRef.setPosition(new Vector3Dd(bar.TRACK_START, 0.0, 0.0));
        this.playedBodyRef.setScale(new Vector3Dd(Math.max(1.0e-3, knobX - bar.TRACK_START), 1.0, 1.0));
        for (let i = 0; i < this.bodies.size(); i++) {
            const part = this.parts.get(i);
            /// BORROW: element of `bodies`; valid in this function
            const bodyRef = this.bodies.get(i);
            if (part === bar.PLAY_PAUSE || part === bar.STOP) {
                bodyRef.setPosition(new Vector3Dd(0.0, 0.0, part === this.pressedPart ? -bar.PRESSED_DEPTH : 0.0));
            }
            let color = this.getColor(part);
            if (bodyRef === this.playedBodyRef) {
                color = new ColorRgb(0.0, 0.8, 1.0);
            }
            bodyRef.setMaterial(MediaPlayerBar.materialOf(color));
        }
    }

    /** A time in seconds as minutes, seconds and hundredths: 0:01.25 */
    public static formatTime(seconds: number): string {
        const hundredths = Math.round(Math.max(0.0, seconds) * 100.0);
        const minutes = Math.floor(hundredths / 6000);
        const rest = hundredths % 6000;
        const wholeSeconds = Math.floor(rest / 100);
        const fraction = rest % 100;
        return (
            minutes + ":" + (wholeSeconds < 10 ? "0" : "") + wholeSeconds + "." + (fraction < 10 ? "0" : "") + fraction
        );
    }
}
