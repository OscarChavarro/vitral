import { describe, expect, it } from "vitest";
import { ArrayList } from "java/util/ArrayList.js";
import { ColorRgb } from "vsdk/toolkit/common/color/ColorRgb.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import type { Background } from "vsdk/toolkit/environment/background/Background.js";
import { SimpleBackground } from "vsdk/toolkit/environment/background/SimpleBackground.js";
import { Camera } from "vsdk/toolkit/environment/camera/Camera.js";
import { Sphere } from "vsdk/toolkit/environment/geometry/volume/Sphere.js";
import type { Light } from "vsdk/toolkit/environment/light/Light.js";
import { PointLight } from "vsdk/toolkit/environment/light/PointLight.js";
import { SimpleBody } from "vsdk/toolkit/environment/scene/SimpleBody.js";
import { SimpleScene } from "vsdk/toolkit/environment/scene/SimpleScene.js";
import { NormalMap } from "vsdk/toolkit/media/image/NormalMap.js";
import { RGBImageUncompressed } from "vsdk/toolkit/media/image/RGBImageUncompressed.js";

/**
Translation of `java/base/src/test/vsdk/toolkit/environment/scene/SimpleSceneTest.java`.
*/
describe("SimpleSceneTest", () => {
    function light(): Light {
        return new PointLight(new Vector3Dd(0, 0, 1), new ColorRgb(1, 1, 1));
    }

    function sceneWithTwoViews(): SimpleScene {
        const scene = new SimpleScene();
        scene.addCamera(new Camera());
        scene.addCamera(new Camera());
        scene.addBackground(new SimpleBackground());
        scene.addBackground(new SimpleBackground());
        return scene;
    }

    it("given_addedElements_when_listed_then_areKeptInOrderAndLightsAreNumbered", () => {
        // 1. Arrange
        const scene = new SimpleScene();
        const body = new SimpleBody();
        const first = light();
        const second = light();
        const image = new RGBImageUncompressed();
        const normalMap = new NormalMap();

        // Action
        scene.addBody(body);
        scene.addLight(first);
        scene.addLight(second);
        scene.addImage(image);
        scene.addNormalMap(normalMap);

        // Assert
        expect(scene.getSimpleBodies().toArray()).toStrictEqual([body]);
        expect(scene.getLights().toArray()).toStrictEqual([first, second]);
        expect(first.getId()).toBe(0);
        expect(second.getId()).toBe(1);
        expect(scene.getImages().toArray()).toStrictEqual([image]);
        expect(scene.getNormalMaps().toArray()).toStrictEqual([normalMap]);
    });

    it("given_lists_when_set_then_replaceTheElementsAndLightsAreNumbered", () => {
        // 1. Arrange
        const scene = new SimpleScene();
        const bodies = new ArrayList<SimpleBody>([new SimpleBody()]);
        const lights = new ArrayList<Light>([light(), light()]);
        lights.get(0).setId(8);
        lights.get(1).setId(8);
        const backgrounds = new ArrayList<Background>([new SimpleBackground()]);
        const cameras = new ArrayList<Camera>([new Camera()]);

        // Action
        scene.setSimpleBodies(bodies);
        scene.setLights(lights);
        scene.setBackgrounds(backgrounds);
        scene.setCameras(cameras);

        // Assert
        expect(scene.getSimpleBodies()).toBe(bodies);
        expect(scene.getLights()).toBe(lights);
        expect(lights.toArray().map((l) => l.getId())).toStrictEqual([0, 1]);
        expect(scene.getBackgrounds()).toBe(backgrounds);
        expect(scene.getCameras()).toBe(cameras);
    });

    it("given_activeIndices_when_set_then_selectTheActiveCameraAndBackground", () => {
        // 1. Arrange
        const scene = sceneWithTwoViews();

        // Action
        scene.setActiveCameraIndex(1);
        scene.setActiveBackgroundIndex(1);

        // Assert
        expect(scene.getActiveCameraIndex()).toBe(1);
        expect(scene.getActiveBackgroundIndex()).toBe(1);
        expect(scene.getActiveCamera()).toBe(scene.getCameras().get(1));
        expect(scene.getActiveBackground()).toBe(scene.getBackgrounds().get(1));
    });

    it("given_aScene_when_cleared_then_hasNoElementsAndItsIndicesAreReset", () => {
        // 1. Arrange
        const scene = sceneWithTwoViews();
        scene.addBody(new SimpleBody());
        scene.addLight(light());
        scene.addImage(new RGBImageUncompressed());
        scene.addNormalMap(new NormalMap());
        scene.setActiveCameraIndex(1);
        scene.setActiveBackgroundIndex(1);

        // Action
        scene.clearOwnedElements();

        // Assert
        expect(scene.getSimpleBodies().size()).toBe(0);
        expect(scene.getLights().size()).toBe(0);
        expect(scene.getBackgrounds().size()).toBe(0);
        expect(scene.getCameras().size()).toBe(0);
        expect(scene.getImages().size()).toBe(0);
        expect(scene.getNormalMaps().size()).toBe(0);
        expect(scene.getActiveCameraIndex()).toBe(0);
        expect(scene.getActiveBackgroundIndex()).toBe(0);
    });

    it("given_aScene_when_aSnapshotIsTaken_then_laterAdditionsDoNotChangeIt", () => {
        // 1. Arrange
        const scene = sceneWithTwoViews();
        const body = new SimpleBody();
        const theLight = light();
        scene.addBody(body);
        scene.addLight(theLight);
        scene.setActiveBackgroundIndex(1);
        const viewportXSize = scene.getActiveCamera().getViewportXSize();

        // Action
        const snapshot = scene.exportToSimpleSceneSnapshot();
        const sized = scene.exportToSimpleSceneSnapshot(64, 48);
        scene.addBody(new SimpleBody());
        scene.addLight(light());

        // Assert
        expect([...snapshot.getSimpleBodies()]).toStrictEqual([body]);
        expect([...snapshot.getLights()]).toStrictEqual([theLight]);
        expect(snapshot.getBackground()).toBe(scene.getBackgrounds().get(1));
        expect(snapshot.getCameraSnapshot().getViewportXSize()).toBe(viewportXSize);
        expect(sized.getCameraSnapshot().getViewportXSize()).toBe(64);
        expect(sized.getCameraSnapshot().getViewportYSize()).toBe(48);
    });

    it("TransferGivesEveryOwnedElementAndTheSharedResources", () => {
        // 1. Arrange
        const target = new SimpleScene();
        target.addCamera(new Camera());
        const source = new SimpleScene();
        const image = new RGBImageUncompressed();
        image.init(2, 2);
        const normalMap = new NormalMap();
        const body = new SimpleBody();
        body.setGeometry(new Sphere(1.0));
        body.setTextureReference(image);
        body.setNormalMapReference(normalMap);
        source.addBody(body);
        source.addImage(image);
        source.addNormalMap(normalMap);
        source.addLight(light());
        source.addBackground(new SimpleBackground());
        source.addCamera(new Camera());
        source.addCamera(new Camera());
        source.setActiveCameraIndex(1);

        // 2. Act (C++ port note: there the source is deleted next, which must
        // not delete what it gave; TypeScript has no deletion to check)
        source.transferOwnedElementsTo(target);

        // 3. Assert
        expect(target.getSimpleBodies().toArray()).toStrictEqual([body]);
        expect(target.getLights().size()).toBe(1);
        expect(target.getBackgrounds().size()).toBe(1);
        expect(target.getCameras().size()).toBe(3);
        expect(target.getActiveCameraIndex()).toBe(0);
        expect(target.getImages().toArray()).toStrictEqual([image]);
        expect(target.getNormalMaps().toArray()).toStrictEqual([normalMap]);
        expect(body.getTexture()).toBe(image);
        expect(image.getXSize()).toBe(2);
        expect(body.getNormalMap()).toBe(normalMap);
    });
});
