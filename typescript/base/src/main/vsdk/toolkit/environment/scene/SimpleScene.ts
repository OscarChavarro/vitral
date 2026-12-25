// Java basic classes
import type { Geometry } from "../geometry/Geometry.js";
import { ArrayList } from "../../../../java/util/ArrayList.js";

// VSDK Classes
import { Entity } from "../../common/Entity.js";
import type { Background } from "../background/Background.js";
import type { Camera } from "../camera/Camera.js";
import type { CameraSnapshot } from "../camera/CameraSnapshot.js";
import type { Light } from "../light/Light.js";
import type { Image } from "../../media/image/Image.js";
import type { NormalMap } from "../../media/image/NormalMap.js";
import type { SimpleBody } from "./SimpleBody.js";
import { SimpleSceneSnapshot } from "./SimpleSceneSnapshot.js";

export class SimpleScene extends Entity {
    /// OWN: elements are part of this object until `SimpleScene.clearOwnedElements` or `SimpleScene.setSimpleBodies`
    private simpleBodies: ArrayList<SimpleBody>;
    /// OWN: elements are part of this object until `SimpleScene.clearOwnedElements` or `SimpleScene.setLights`
    private lights: ArrayList<Light>;
    /// OWN: elements are part of this object until `SimpleScene.clearOwnedElements` or `SimpleScene.setBackgrounds`
    private backgrounds: ArrayList<Background>;
    /// OWN: elements are part of this object until `SimpleScene.clearOwnedElements` or `SimpleScene.setCameras`
    private cameras: ArrayList<Camera>;
    // Resources shared by reference among bodies and backgrounds.
    /// OWN: elements are part of this object until `SimpleScene.clearOwnedElements`
    private geometries: ArrayList<Geometry>;
    /// OWN: elements are part of this object until `SimpleScene.clearOwnedElements`
    private images: ArrayList<Image>;
    /// OWN: elements are part of this object until `SimpleScene.clearOwnedElements`
    private normalMaps: ArrayList<NormalMap>;
    private activeCameraIndex = 0;
    private activeBackgroundIndex = 0;

    public constructor() {
        super();
        this.simpleBodies = new ArrayList<SimpleBody>();
        this.lights = new ArrayList<Light>();
        this.backgrounds = new ArrayList<Background>();
        this.cameras = new ArrayList<Camera>();
        this.geometries = new ArrayList<Geometry>();
        this.images = new ArrayList<Image>();
        this.normalMaps = new ArrayList<NormalMap>();
    }

    /**
    Removes the bodies, lights, backgrounds, cameras, geometries, images and normal maps of
    the scene and resets the active indices (cpp `clearOwnedElements`, which
    also releases them).
    */
    public clearOwnedElements(): void {
        this.simpleBodies.clear();
        this.lights.clear();
        this.backgrounds.clear();
        this.cameras.clear();
        this.geometries.clear();
        this.images.clear();
        this.normalMaps.clear();

        this.activeCameraIndex = 0;
        this.activeBackgroundIndex = 0;
    }

    /**
    Gives every element this scene owns (bodies, lights, backgrounds,
    cameras, and the geometries, images and normal maps they reference) to `targetRef`,
    after the ones it has; this scene is left empty, as
    `clearOwnedElements` leaves it. The active camera and background
    indexes of `targetRef` are not changed.
    */
    /// BORROW: `targetRef`: valid during the call
    public transferOwnedElementsTo(targetRef: SimpleScene): void {
        targetRef.simpleBodies.addAll(this.simpleBodies);
        targetRef.lights.addAll(this.lights);
        targetRef.backgrounds.addAll(this.backgrounds);
        targetRef.cameras.addAll(this.cameras);
        targetRef.geometries.addAll(this.geometries);
        targetRef.images.addAll(this.images);
        targetRef.normalMaps.addAll(this.normalMaps);

        this.simpleBodies.clear();
        this.lights.clear();
        this.backgrounds.clear();
        this.cameras.clear();
        this.geometries.clear();
        this.images.clear();
        this.normalMaps.clear();

        this.activeCameraIndex = 0;
        this.activeBackgroundIndex = 0;
    }

    public getActiveCameraIndex(): number {
        return this.activeCameraIndex;
    }

    public getActiveBackgroundIndex(): number {
        return this.activeBackgroundIndex;
    }

    public setActiveCameraIndex(i: number): void {
        this.activeCameraIndex = i;
    }

    public setActiveBackgroundIndex(i: number): void {
        this.activeBackgroundIndex = i;
    }

    /// OWN: `b`: ownership passes to `simpleBodies`; held until `SimpleScene.clearOwnedElements`
    public addBody(b: SimpleBody): void {
        this.simpleBodies.add(b);
    }

    /// OWN: `c`: ownership passes to `cameras`; held until `SimpleScene.clearOwnedElements`
    public addCamera(c: Camera): void {
        this.cameras.add(c);
    }

    /**
    Takes ownership of a geometry that several bodies can reference
    (`SimpleBody.setGeometryReference`); it is held with the scene's other
    elements.
    */
    /// OWN: `geometry`: ownership passes to `geometries`; held until `SimpleScene.clearOwnedElements`
    public addGeometry(geometry: Geometry): void {
        this.geometries.add(geometry);
    }

    /**
    Takes ownership of an image that bodies (`SimpleBody.setTextureReference`)
    or backgrounds reference.
    */
    /// OWN: `image`: ownership passes to `images`; held until `SimpleScene.clearOwnedElements`
    public addImage(image: Image): void {
        this.images.add(image);
    }

    /**
    Takes ownership of a normal map that bodies reference
    (`SimpleBody.setNormalMapReference`).
    */
    /// OWN: `normalMap`: ownership passes to `normalMaps`; held until `SimpleScene.clearOwnedElements`
    public addNormalMap(normalMap: NormalMap): void {
        this.normalMaps.add(normalMap);
    }

    public getGeometries(): ArrayList<Geometry> {
        return this.geometries;
    }

    public getImages(): ArrayList<Image> {
        return this.images;
    }

    public getNormalMaps(): ArrayList<NormalMap> {
        return this.normalMaps;
    }

    /// OWN: `b`: ownership passes to `backgrounds`; held until `SimpleScene.clearOwnedElements`
    public addBackground(b: Background): void {
        this.backgrounds.add(b);
    }

    /// OWN: `l`: ownership passes to `lights`; held until `SimpleScene.clearOwnedElements`
    public addLight(l: Light): void {
        l.setId(this.lights.size());
        this.lights.add(l);
    }

    public getSimpleBodies(): ArrayList<SimpleBody> {
        return this.simpleBodies;
    }

    public getLights(): ArrayList<Light> {
        return this.lights;
    }

    public getBackgrounds(): ArrayList<Background> {
        return this.backgrounds;
    }

    public getCameras(): ArrayList<Camera> {
        return this.cameras;
    }

    public setSimpleBodies(simpleBodies: ArrayList<SimpleBody>): void {
        this.simpleBodies = simpleBodies;
    }

    public setLights(lights: ArrayList<Light>): void {
        this.lights = lights;
        for (let i = 0; i < this.lights.size(); i++) {
            this.lights.get(i).setId(i);
        }
    }

    public setBackgrounds(backgrounds: ArrayList<Background>): void {
        this.backgrounds = backgrounds;
    }

    /// BORROW (return): element of `backgrounds`
    public getActiveBackground(): Background {
        return this.backgrounds.get(this.activeBackgroundIndex);
    }

    /// BORROW (return): element of `cameras`
    public getActiveCamera(): Camera {
        return this.cameras.get(this.activeCameraIndex);
    }

    public setCameras(cameras: ArrayList<Camera>): void {
        this.cameras = cameras;
    }

    /// OWN (return): new object; the caller owns it
    public exportToSimpleSceneSnapshot(): SimpleSceneSnapshot;
    /// OWN (return): new object; the caller owns it
    public exportToSimpleSceneSnapshot(viewportXSize: number, viewportYSize: number): SimpleSceneSnapshot;
    /// OWN: `cameraSnapshot`: ownership passes to the new snapshot; released with this object
    /// BORROW: `backgroundRef`: kept in attribute `backgroundRef`
    /// OWN (return): new object; the caller owns it
    public exportToSimpleSceneSnapshot(cameraSnapshot: CameraSnapshot, backgroundRef: Background): SimpleSceneSnapshot;
    public exportToSimpleSceneSnapshot(a?: number | CameraSnapshot, b?: number | Background): SimpleSceneSnapshot {
        if (a === undefined) {
            return this.exportToSimpleSceneSnapshot(
                this.getActiveCamera().exportToCameraSnapshot(),
                this.getActiveBackground(),
            );
        }
        if (typeof a === "number") {
            return this.exportToSimpleSceneSnapshot(
                this.getActiveCamera().exportToCameraSnapshot(a, b as number),
                this.getActiveBackground(),
            );
        }
        return new SimpleSceneSnapshot(this.simpleBodies, this.lights, b as Background, a);
    }
}
