package vsdk.toolkit.environment.scene;

import java.util.ArrayList;
import java.util.List;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.background.Background;
import vsdk.toolkit.environment.background.SimpleBackground;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.volume.Sphere;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.light.PointLight;
import vsdk.toolkit.media.image.NormalMap;
import vsdk.toolkit.media.image.RGBImageUncompressed;

import static org.assertj.core.api.Assertions.assertThat;

class SimpleSceneTest
{
    private static Light light()
    {
        return new PointLight(new Vector3Dd(0, 0, 1), new ColorRgb(1, 1, 1));
    }

    private static SimpleScene sceneWithTwoViews()
    {
        SimpleScene scene = new SimpleScene();
        scene.addCamera(new Camera());
        scene.addCamera(new Camera());
        scene.addBackground(new SimpleBackground());
        scene.addBackground(new SimpleBackground());
        return scene;
    }

    @Test
    void given_addedElements_when_listed_then_areKeptInOrderAndLightsAreNumbered()
    {
        // 1. Arrange
        SimpleScene scene = new SimpleScene();
        SimpleBody body = new SimpleBody();
        Light first = light();
        Light second = light();
        RGBImageUncompressed image = new RGBImageUncompressed();
        NormalMap normalMap = new NormalMap();

        // Action
        scene.addBody(body);
        scene.addLight(first);
        scene.addLight(second);
        scene.addImage(image);
        scene.addNormalMap(normalMap);

        // Assert
        assertThat(scene.getSimpleBodies()).containsExactly(body);
        assertThat(scene.getLights()).containsExactly(first, second);
        assertThat(first.getId()).isEqualTo(0);
        assertThat(second.getId()).isEqualTo(1);
        assertThat(scene.getImages()).containsExactly(image);
        assertThat(scene.getNormalMaps()).containsExactly(normalMap);
    }

    @Test
    void given_lists_when_set_then_replaceTheElementsAndLightsAreNumbered()
    {
        // 1. Arrange
        SimpleScene scene = new SimpleScene();
        ArrayList<SimpleBody> bodies = new ArrayList<SimpleBody>(List.of(new SimpleBody()));
        ArrayList<Light> lights = new ArrayList<Light>(List.of(light(), light()));
        lights.get(0).setId(8);
        lights.get(1).setId(8);
        ArrayList<Background> backgrounds = new ArrayList<Background>(List.of(new SimpleBackground()));
        ArrayList<Camera> cameras = new ArrayList<Camera>(List.of(new Camera()));

        // Action
        scene.setSimpleBodies(bodies);
        scene.setLights(lights);
        scene.setBackgrounds(backgrounds);
        scene.setCameras(cameras);

        // Assert
        assertThat(scene.getSimpleBodies()).isSameAs(bodies);
        assertThat(scene.getLights()).isSameAs(lights);
        assertThat(lights).extracting(Light::getId).containsExactly(0, 1);
        assertThat(scene.getBackgrounds()).isSameAs(backgrounds);
        assertThat(scene.getCameras()).isSameAs(cameras);
    }

    @Test
    void given_activeIndices_when_set_then_selectTheActiveCameraAndBackground()
    {
        // 1. Arrange
        SimpleScene scene = sceneWithTwoViews();

        // Action
        scene.setActiveCameraIndex(1);
        scene.setActiveBackgroundIndex(1);

        // Assert
        assertThat(scene.getActiveCameraIndex()).isEqualTo(1);
        assertThat(scene.getActiveBackgroundIndex()).isEqualTo(1);
        assertThat(scene.getActiveCamera()).isSameAs(scene.getCameras().get(1));
        assertThat(scene.getActiveBackground()).isSameAs(scene.getBackgrounds().get(1));
    }

    @Test
    void given_aScene_when_cleared_then_hasNoElementsAndItsIndicesAreReset()
    {
        // 1. Arrange
        SimpleScene scene = sceneWithTwoViews();
        scene.addBody(new SimpleBody());
        scene.addLight(light());
        scene.addImage(new RGBImageUncompressed());
        scene.addNormalMap(new NormalMap());
        scene.setActiveCameraIndex(1);
        scene.setActiveBackgroundIndex(1);

        // Action
        scene.clearOwnedElements();

        // Assert
        assertThat(scene.getSimpleBodies()).isEmpty();
        assertThat(scene.getLights()).isEmpty();
        assertThat(scene.getBackgrounds()).isEmpty();
        assertThat(scene.getCameras()).isEmpty();
        assertThat(scene.getImages()).isEmpty();
        assertThat(scene.getNormalMaps()).isEmpty();
        assertThat(scene.getActiveCameraIndex()).isZero();
        assertThat(scene.getActiveBackgroundIndex()).isZero();
    }

    @Test
    void given_aScene_when_aSnapshotIsTaken_then_laterAdditionsDoNotChangeIt()
    {
        // 1. Arrange
        SimpleScene scene = sceneWithTwoViews();
        SimpleBody body = new SimpleBody();
        Light light = light();
        scene.addBody(body);
        scene.addLight(light);
        scene.setActiveBackgroundIndex(1);
        double viewportXSize = scene.getActiveCamera().getViewportXSize();

        // Action
        SimpleSceneSnapshot snapshot = scene.exportToSimpleSceneSnapshot();
        SimpleSceneSnapshot sized = scene.exportToSimpleSceneSnapshot(64, 48);
        scene.addBody(new SimpleBody());
        scene.addLight(light());

        // Assert
        assertThat(snapshot.getSimpleBodies()).containsExactly(body);
        assertThat(snapshot.getLights()).containsExactly(light);
        assertThat(snapshot.getBackground()).isSameAs(scene.getBackgrounds().get(1));
        assertThat(snapshot.getCameraSnapshot().getViewportXSize())
            .isEqualTo(viewportXSize);
        assertThat(sized.getCameraSnapshot().getViewportXSize()).isEqualTo(64);
        assertThat(sized.getCameraSnapshot().getViewportYSize()).isEqualTo(48);
    }

    @Test
    void TransferGivesEveryOwnedElementAndTheSharedResources()
    {
        // 1. Arrange
        SimpleScene target = new SimpleScene();
        target.addCamera(new Camera());
        SimpleScene source = new SimpleScene();
        RGBImageUncompressed image = new RGBImageUncompressed();
        image.init(2, 2);
        NormalMap normalMap = new NormalMap();
        SimpleBody body = new SimpleBody();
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
        // not delete what it gave; Java has no deletion to check)
        source.transferOwnedElementsTo(target);

        // 3. Assert
        assertThat(target.getSimpleBodies()).containsExactly(body);
        assertThat(target.getLights()).hasSize(1);
        assertThat(target.getBackgrounds()).hasSize(1);
        assertThat(target.getCameras()).hasSize(3);
        assertThat(target.getActiveCameraIndex()).isEqualTo(0);
        assertThat(target.getImages()).containsExactly(image);
        assertThat(target.getNormalMaps()).containsExactly(normalMap);
        assertThat(body.getTexture()).isSameAs(image);
        assertThat(image.getXSize()).isEqualTo(2);
        assertThat(body.getNormalMap()).isSameAs(normalMap);
    }
}
