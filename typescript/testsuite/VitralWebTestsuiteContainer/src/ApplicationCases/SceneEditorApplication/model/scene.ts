import {
  ArrayList,
  Camera,
  ColorRgb,
  CubemapBackground,
  DepthBufferMode,
  FixedBackground,
  JavaMath,
  Matrix4x4d,
  RayHit,
  RendererConfiguration,
  SimpleBackground,
  SimpleBody,
  SimpleMaterial,
  SimpleScene,
  Vector3Dd,
  type Background,
  type CameraSnapshot,
  type Geometry,
  type Ray,
  type RGBAImageUncompressed,
  type RGBImageUncompressed,
  type SimpleBodyGroup,
  type SimpleSceneSnapshot,
  type ZBuffer,
} from '@vitral/base';
import { WebEnvironmentPersistence, WebReaderMitScene } from '@vitral/webgl';
import { createPlyWorker } from '../../../ply-mesh-worker';
import type { ChosenFile } from '../io/chosen-file';
import { ImageFiles, type ImageFileAccess } from '../io/image-files';
import { BodyPlacement } from './body-placement';
import { javaClassName } from './java-class-name';
import { SelectionSet } from './selection/selection-set';

/**
 * What a `Scene` needs from the platform to raytrace: Java's static
 * `ParallelRaytracer` shares the snapshot with its threads, while in a browser
 * the snapshot travels to Web Workers, whose modules only the application can
 * locate (see `render/scene-raytracing-backend.ts`).
 */
export interface SceneRaytracingBackend {
  /**
   * Java's `ParallelRaytracer.execute(image, depth, depthMode, quality,
   * snapshot, interactiveReport)`.
   */
  execute(
    image: RGBImageUncompressed,
    depth: ZBuffer | null,
    depthMode: DepthBufferMode,
    quality: RendererConfiguration,
    snapshot: SimpleSceneSnapshot,
    interactiveReport: boolean,
  ): Promise<void>;
}

/**
 * Port of `model.Scene`.
 *
 * The scene being edited, with its cameras, backgrounds, selections and the
 * raytracing of its images. Runtime boundaries (recorded here, next to the
 * code):
 *   - Java loads background images and writes `output.jpg` synchronously
 *     through `java.io.File`; here they go through the `ImageFiles` the
 *     application installs, so `buildCubemap`, `buildFixedmap`,
 *     `activateSelectedBackground` and `raytrace*` are asynchronous.
 *   - Java's static `ParallelRaytracer` becomes the `SceneRaytracingBackend`
 *     the application installs (Web Workers need bundler-located modules).
 *   - Java's `../../../../etc/...` paths, relative to the folder of the Java
 *     example, are `./etc/...` paths relative to the page, as served by the
 *     web container.
 */
export class Scene {
  /// Shared by all scenes: its workers (one per processor) are reused
  private static raytracer: SceneRaytracingBackend | null = null;
  private static readonly ETC_FOLDER = './etc';

  scene: SimpleScene;

  //- 1. Camera ----------------------------------------------------------
  camera: Camera;
  activeCamera: Camera;

  //- 3. Background ------------------------------------------------------
  simpleBackground: SimpleBackground;
  cubemapBackground: CubemapBackground | null;
  fixedBackground: FixedBackground | null;
  selectedBackground: number;

  //- 4. Objects ---------------------------------------------------------
  /// Test corridor is drawn by the rendering technology, not stored here
  showCorridor: boolean;
  debugThingGroups: ArrayList<SimpleBodyGroup>;

  selectedThings: SelectionSet;
  selectedLights: SelectionSet;
  selectedDebugThingGroups: SelectionSet;

  // Others
  qualityTemplate: RendererConfiguration;
  /** True when this scene was read from a MIT .ray file. */
  private importedMitScene: boolean;
  /** True while the background was supplied by an imported MIT .ray scene. */
  private importedSceneBackground: boolean;
  private acumObject = 1;
  /// Size factor of light gizmos, shared by rendering and picking
  private lightGizmoScale = 1.0;
  private readonly hiddenBodies = new Set<SimpleBody>();

  /**
   * @param raytracer how scenes are raytraced (the application installs it)
   */
  static setRaytracingBackend(raytracer: SceneRaytracingBackend | null): void {
    Scene.raytracer = raytracer;
  }

  constructor() {
    this.scene = new SimpleScene();

    //-----------------------------------------------------------------
    this.debugThingGroups = new ArrayList<SimpleBodyGroup>();

    let R: Matrix4x4d = new Matrix4x4d();
    this.camera = new Camera();

    R = R.eulerAnglesRotation(JavaMath.toRadians(45), JavaMath.toRadians(-35), 0);
    this.camera.setPosition(new Vector3Dd(-5, -5, 5));
    this.camera.setRotation(R);

    this.activeCamera = this.camera;
    this.selectedThings = new SelectionSet(
      this.scene.getSimpleBodies() as unknown as ArrayList<unknown>,
    );
    this.selectedLights = new SelectionSet(this.scene.getLights() as unknown as ArrayList<unknown>);
    this.selectedDebugThingGroups = new SelectionSet(
      this.debugThingGroups as unknown as ArrayList<unknown>,
    );

    //-----------------------------------------------------------------
    this.simpleBackground = new SimpleBackground();
    this.simpleBackground.setColor(0.49, 0.49, 0.49);

    this.cubemapBackground = null;
    this.fixedBackground = null;

    this.selectedBackground = 0;

    //-----------------------------------------------------------------
    this.showCorridor = false;

    this.qualityTemplate = new RendererConfiguration();
    this.qualityTemplate.setSurfaces(true);
    this.qualityTemplate.setWires(false);
    this.importedMitScene = false;
    this.importedSceneBackground = false;
  }

  /**
   * @return size factor of light gizmos, used both to draw and to pick them
   */
  getLightGizmoScale(): number {
    return this.lightGizmoScale;
  }

  /**
   * @param lightGizmoScale new size factor of light gizmos
   */
  setLightGizmoScale(lightGizmoScale: number): void {
    this.lightGizmoScale = lightGizmoScale;
  }

  async buildCubemap(): Promise<boolean> {
    const folder = Scene.ETC_FOLDER + '/cubemaps/dorise1/';

    try {
      const files: ImageFileAccess = ImageFiles.get();
      let progress = 'Loading background: 1';
      const front: RGBAImageUncompressed = await files.importRGBA(folder + 'entorno0.jpg');
      progress += '2';
      const right: RGBAImageUncompressed = await files.importRGBA(folder + 'entorno1.jpg');
      progress += '3';
      const back: RGBAImageUncompressed = await files.importRGBA(folder + 'entorno2.jpg');
      progress += '4';
      const left: RGBAImageUncompressed = await files.importRGBA(folder + 'entorno3.jpg');
      progress += '5';
      const down: RGBAImageUncompressed = await files.importRGBA(folder + 'entorno4.jpg');
      progress += '6';
      const up: RGBAImageUncompressed = await files.importRGBA(folder + 'entorno5.jpg');
      console.log(progress + ' OK!');

      this.cubemapBackground = new CubemapBackground(
        this.camera,
        front,
        right,
        back,
        left,
        down,
        up,
      );
    } catch (e) {
      console.error(e);
      return false;
    }
    return true;
  }

  async buildFixedmap(): Promise<boolean> {
    try {
      const img: RGBAImageUncompressed = await ImageFiles.get().importRGBA(
        Scene.ETC_FOLDER + '/cubemaps/dorise1/entorno0.jpg',
      );
      console.log('Loading background: OK!');

      this.fixedBackground = new FixedBackground(this.camera, img);
    } catch (e) {
      console.error(e);
      return false;
    }
    return true;
  }

  defaultMaterial(): SimpleMaterial {
    let m: SimpleMaterial = new SimpleMaterial();

    /*
        m = m.withAmbient(new ColorRgb(0.2, 0.2, 0.2));
        m = m.withDiffuse(new ColorRgb(0.5, 0.9, 0.5));
        m = m.withSpecular(new ColorRgb(1, 1, 1));
        m = m.withDoubleSided(false);
        m = m.withPhongExponent(100.0);
    */

    m = m.withAmbient(new ColorRgb(0, 0, 0));
    m = m.withDiffuse(new ColorRgb(1, 1, 1));
    m = m.withSpecular(new ColorRgb(1, 1, 1));
    m = m.withDoubleSided(false);
    m = m.withPhongExponent(40.0);

    return m;
  }

  addThing(g: Geometry): SimpleBody {
    const thing: SimpleBody = new SimpleBody();
    thing.setGeometry(g);
    thing.setPosition(new Vector3Dd());
    thing.setRotation(new Matrix4x4d());
    thing.setRotationInverse(new Matrix4x4d());
    thing.setMaterial(this.defaultMaterial());
    thing.setName('Geometric object ' + this.acumObject);
    this.scene.getSimpleBodies().add(thing);

    this.acumObject++;
    this.selectedThings.sync();
    return thing;
  }

  isHidden(body: SimpleBody): boolean {
    return this.hiddenBodies.has(body);
  }
  setHidden(body: SimpleBody, hidden: boolean): void {
    if (hidden) this.hiddenBodies.add(body);
    else this.hiddenBodies.delete(body);
  }

  doIntersectionFirstHit(r: Ray, info: RayHit): boolean {
    // Java's Float.MAX_VALUE
    let nearestDistance = 3.4028234663852886e38;
    const things = this.scene.getSimpleBodies();
    let intersected = false;
    const ii: RayHit = new RayHit();
    for (let i = 0; i < things.size(); i++) {
      const gi: SimpleBody = things.get(i);
      if (this.isHidden(gi)) continue;
      const hit: RayHit = new RayHit();
      if (gi.doIntersectionFirstHit(r, hit) && hit.getRay()!.getT() < nearestDistance) {
        ii.clone(hit);
        nearestDistance = hit.getRay()!.getT();
        r = hit.getRay()!;
        intersected = true;
      }
    }
    if (intersected) {
      r = r.withT(nearestDistance);
      info.clone(ii);
      return true;
    }
    return false;
  }

  /**
   * Selects the next background, cycling over the three available ones.
   */
  rotateBackground(): void {
    // An explicit background choice takes precedence over the .ray one.
    this.importedSceneBackground = false;
    this.selectedBackground++;
    if (this.selectedBackground > 2) {
      this.selectedBackground = 0;
    }
  }

  async activateSelectedBackground(): Promise<void> {
    if (this.importedSceneBackground && !this.scene.getBackgrounds().isEmpty()) {
      return;
    }

    let currentBackground: Background = this.simpleBackground;
    switch (this.selectedBackground) {
      case 2:
        if (this.cubemapBackground === null) {
          await this.buildCubemap();
        }
        if (this.cubemapBackground !== null) {
          this.cubemapBackground.setCamera(this.activeCamera);
          currentBackground = this.cubemapBackground;
        }
        break;
      case 1:
        if (this.fixedBackground === null) {
          await this.buildFixedmap();
        }
        if (this.fixedBackground !== null) {
          currentBackground = this.fixedBackground;
        }
        break;
    }

    const list = this.scene.getBackgrounds();
    if (list.size() < 1) {
      list.add(currentBackground);
    } else {
      list.remove(0);
      list.add(0, currentBackground);
    }
    this.scene.setActiveBackgroundIndex(0);
  }

  /**
   * Replaces the contents of this editor scene with the complete scene
   * described by a MIT raytracing file.  It deliberately keeps this `Scene`
   * instance: renderers and selection editors retain a reference to it, so
   * CPU and GPU always use exactly the same scene.
   *
   * Unlike the mesh importers, this preserves the camera, lights, materials
   * and background, which are all part of a .ray scene.
   *
   * Java reads a `File`; here a server file is read by its URL and a file of
   * the user's computer from its contents (see `WebReaderMitScene`).
   * @param file MIT scene description file
   * @throws Error if the scene cannot be read
   */
  async importMitScene(file: ChosenFile): Promise<void> {
    const imported: SimpleScene = new SimpleScene();
    if (file.getPath() !== null) {
      await WebReaderMitScene.importEnvironment(file.getPath()!, imported);
    } else {
      await WebReaderMitScene.importEnvironmentFromBytes(await file.readBytes(), imported);
    }

    // Do not assign `scene = imported`: the renderer owns this Scene
    // instance for its lifetime.  Replacing it makes CPU rendering use the
    // new scene while GPU rendering continues to draw the old (now empty)
    // one.
    this.scene.clearOwnedElements();
    const activeCameraIndex: number = imported.getActiveCameraIndex();
    const activeBackgroundIndex: number = imported.getActiveBackgroundIndex();
    // With the images and normal maps that textured, bump mapped and cube
    // map elements reference, as the C++ port does
    imported.transferOwnedElementsTo(this.scene);
    this.scene.setActiveCameraIndex(activeCameraIndex);
    this.scene.setActiveBackgroundIndex(activeBackgroundIndex);
    this.hiddenBodies.clear();

    this.camera = this.scene.getActiveCamera();
    this.activeCamera = this.camera;
    this.cubemapBackground = null;
    this.fixedBackground = null;
    this.importedMitScene = true;
    this.importedSceneBackground = !this.scene.getBackgrounds().isEmpty();
    this.selectedBackground = 0;
    this.debugThingGroups.clear();
    this.selectedThings.sync();
    this.selectedThings.unselectAll();
    this.selectedLights.sync();
    this.selectedLights.unselectAll();
    this.selectedDebugThingGroups.sync();
    this.selectedDebugThingGroups.unselectAll();
    this.acumObject = this.scene.getSimpleBodies().size() + 1;
    this.optimizeRendererConfigurationForImportedScene();
  }

  /**
   * Adds the contents of a scene file (obj, ply, VRML 97) to this scene. When
   * the file brings cameras (VRML `Viewpoint`s), the first one becomes the
   * active camera; when it brings a background, it is shown until another one
   * is chosen in the editor.
   *
   * Java reads a `File`; here a server file is read by its URL (with the
   * files and images it names beside it) and a file of the user's computer
   * from its contents (see `WebEnvironmentPersistence`).
   * @param messages receives the warnings (see
   * `EnvironmentPersistence.importEnvironment`)
   * @return true when the file brought a camera, for the viewports to use it
   * @throws IOException when the file can not be read or has an error (a
   * VRML one then leaves the scene as it was)
   * @throws Error from the readers of the other formats
   */
  async importEnvironment(file: ChosenFile, messages: ArrayList<string>): Promise<boolean> {
    const camerasBefore: number = this.scene.getCameras().size();
    const backgroundsBefore: number = this.scene.getBackgrounds().size();

    const bodiesBefore: number = this.scene.getSimpleBodies().size();
    if (file.getPath() !== null) {
      await WebEnvironmentPersistence.importEnvironment(
        file.getPath()!,
        this.scene,
        createPlyWorker,
        messages,
      );
    } else {
      await WebEnvironmentPersistence.importEnvironmentFromBytes(
        file.getName(),
        await file.readBytes(),
        this.scene,
        createPlyWorker,
        messages,
      );
    }
    // VRML shapes come with affine placements: the ones without a shear get
    // a rotation and a scale, for the gizmos
    for (let i = bodiesBefore; i < this.scene.getSimpleBodies().size(); i++) {
      const body: SimpleBody = this.scene.getSimpleBodies().get(i);
      BodyPlacement.decomposeIfPossible(body);
      // Show the textures the file brought
      if (body.getTexture() !== null) {
        this.qualityTemplate.setTexture(true);
      }
    }

    const withCamera: boolean = this.scene.getCameras().size() > camerasBefore;
    if (withCamera) {
      // VRML 97, 4.6.10: the first Viewpoint of the file is the bound one
      this.scene.setActiveCameraIndex(camerasBefore);
      this.activeCamera = this.scene.getActiveCamera();
    }
    if (this.scene.getBackgrounds().size() > backgroundsBefore) {
      // The importer made it the active one
      this.importedSceneBackground = true;
      const background = this.scene.getActiveBackground();
      if (background instanceof CubemapBackground) {
        background.setCamera(this.activeCamera);
      }
    }
    return withCamera;
  }

  /** Enables the material features that the offline MIT example enables. */
  private optimizeRendererConfigurationForImportedScene(): void {
    let hasTextures = false;
    let hasNormalMaps = false;

    for (const body of this.scene.getSimpleBodies()) {
      hasTextures ||= body.getTexture() !== null;
      hasNormalMaps ||= body.getNormalMap() !== null;
      if (hasTextures && hasNormalMaps) {
        break;
      }
    }
    this.qualityTemplate.setTexture(hasTextures);
    this.qualityTemplate.setBumpMap(hasNormalMaps);
    // As RaytracingOfflineExample: Gouraud shading does not perturb the
    // normals, Phong shading applies the bump maps
    if (hasNormalMaps) {
      this.qualityTemplate.setShadingType(RendererConfiguration.SHADING_TYPE_PHONG);
    }
  }

  print(): void {
    const things = this.scene.getSimpleBodies();

    console.log('= SCENE REPORT ============================================================');
    console.log('Current camera:\n' + this.activeCamera);
    console.log('Things in scene: ' + things.size());
    for (let i = 0; i < things.size(); i++) {
      // A CSG body (of an imported .ray scene) has no geometry
      const described: object = things.get(i).getGeometry() ?? things.get(i);
      console.log('  - Thing[' + i + ']: ' + javaClassName(described));
    }
    console.log('= END OF REPORT ===========================================================');
  }

  /**
   * Raytraces the scene from the active camera, reporting the progress and the
   * time in the console, and exports the result to `output.jpg`.
   * @param outViewport image to fill; its size gives the resolution
   */
  async raytrace(outViewport: RGBImageUncompressed): Promise<void> {
    await this.raytraceWith(outViewport, null, true);
  }

  /**
   * Raytraces the scene from the active camera, silently: used to present a
   * viewport in CPU render mode, once per frame. Java's two overloads (with
   * and without depth) are one method.
   * @param outViewport image to fill; its size gives the resolution
   * @param outDepth depth buffer of the size of the image to fill with window
   * space depth values in [0, 1], so the image can be composited with
   * rasterized elements (grid, gizmos...); or null
   */
  async raytraceViewport(
    outViewport: RGBImageUncompressed,
    outDepth: ZBuffer | null = null,
  ): Promise<void> {
    await this.raytraceWith(outViewport, outDepth, false);
  }

  /**
   * Raytraces with one worker per available processor (see
   * `ParallelRaytracer`).
   * @param outViewport image to fill
   * @param outDepth depth buffer to fill with OpenGL depth values, or null
   * @param interactiveReport true to report progress and time in the console
   * and export the result to `output.jpg`
   */
  private async raytraceWith(
    outViewport: RGBImageUncompressed,
    outDepth: ZBuffer | null,
    interactiveReport: boolean,
  ): Promise<void> {
    if (Scene.raytracer === null) {
      throw new Error('Scene raytracing backend is not installed (see Scene.setRaytracingBackend)');
    }
    const originalWidth: number = Math.trunc(this.activeCamera.getViewportXSize());
    const originalHeight: number = Math.trunc(this.activeCamera.getViewportYSize());
    if (this.importedMitScene) {
      // Match the offline MIT example: materials in a .ray file decide
      // whether texturing and normal maps participate in raytracing.
      this.optimizeRendererConfigurationForImportedScene();
    }
    const cameraSnapshot: CameraSnapshot = this.activeCamera.exportToCameraSnapshot(
      outViewport.getXSize(),
      outViewport.getYSize(),
    );

    //-----------------------------------------------------------------

    let activeBackground: Background;
    if (this.importedSceneBackground && !this.scene.getBackgrounds().isEmpty()) {
      activeBackground = this.scene.getActiveBackground();
    } else
      switch (this.selectedBackground) {
        case 2:
          if (this.cubemapBackground === null) {
            await this.buildCubemap();
          }
          activeBackground =
            this.cubemapBackground !== null ? this.cubemapBackground : this.simpleBackground;
          break;
        case 1:
          if (this.fixedBackground === null) {
            await this.buildFixedmap();
          }
          activeBackground =
            this.fixedBackground !== null ? this.fixedBackground : this.simpleBackground;
          break;
        case 0:
        default:
          activeBackground = this.simpleBackground;
          break;
      }

    const sceneSnapshot: SimpleSceneSnapshot = this.scene.exportToSimpleSceneSnapshot(
      cameraSnapshot,
      activeBackground,
    );
    const initialTime: number = Date.now();
    await Scene.raytracer.execute(
      outViewport,
      outDepth,
      outDepth !== null ? DepthBufferMode.OPENGL_DEPTH : DepthBufferMode.NONE,
      this.qualityTemplate,
      sceneSnapshot,
      interactiveReport,
    );
    const finalTime: number = Date.now();

    if (interactiveReport) {
      console.log('Image generated in ' + (finalTime - initialTime) + ' miliseconds.');

      console.log('Exporting result image to file: ');
      if (!(await ImageFiles.get().exportJPG('./output.jpg', outViewport))) {
        console.error('Error grabando la imagen!!');
        // Java ends the program here (System.exit); a page can not, and
        // keeps the scene as it is
        return;
      }
      console.log(' OK!');
      console.log('An image has been created in the file output.jpg');
    }

    //-----------------------------------------------------------------
    this.activeCamera.updateViewportResize(originalWidth, originalHeight);
  }
}
