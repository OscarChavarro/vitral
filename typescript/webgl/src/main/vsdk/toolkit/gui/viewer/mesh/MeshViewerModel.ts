import {
    Camera,
    ColorRgb,
    Intersection,
    JavaMath,
    PointLight,
    Ray,
    RayGizmo,
    RayHit,
    RendererConfiguration,
    SimpleBodyGroup,
    SimpleScene,
    Vector3Dd,
    type Light,
} from "@vitral/base";
import type { MeshViewerSelectionGeometry } from "./MeshViewerSelectionGeometry.js";

/**
The state of `MeshAssetViewer`, from the `MeshModel` of
`java/testsuite/Jogl4Examples/MeshExample`: the scene, the camera, two point
lights, the renderer configuration and a ray gizmo (hidden until the `r` key
shows it) that intersects the bodies of the scene.
*/
export class MeshViewerModel {
    private static readonly INITIAL_RAY_ORIGIN = new Vector3Dd(0, -7, 3);
    private static readonly INITIAL_RAY_YAW_IN_DEGREES = 80.0;
    private static readonly INITIAL_RAY_PITCH_IN_DEGREES = -26.0;

    private readonly camera = new Camera();
    private readonly lights: Light[] = [];
    private readonly qualitySelection = new RendererConfiguration();
    private readonly rayGizmo: RayGizmo;
    private scene = new SimpleScene();
    private selectionGeometry: MeshViewerSelectionGeometry | null = null;

    public constructor() {
        this.rayGizmo = new RayGizmo((ray) => this.closestIntersection(ray), 1);
        this.rayGizmo.setRay(new Ray(MeshViewerModel.INITIAL_RAY_ORIGIN, MeshViewerModel.initialRayDirection()), 0.0);
        this.rayGizmo.acquireSnapshot();
        this.rayGizmo.setVisible(false);
        const light0: Light = new PointLight(new Vector3Dd(10, -20, 50), new ColorRgb(1, 1, 1));
        light0.setId(0);
        const light1: Light = new PointLight(new Vector3Dd(-10, 20, 50), new ColorRgb(1, 1, 1));
        light1.setId(1);
        this.lights.push(light0, light1);
    }

    public getCamera(): Camera {
        return this.camera;
    }

    public getLights(): Light[] {
        return this.lights;
    }

    public getScene(): SimpleScene {
        return this.scene;
    }

    public setScene(scene: SimpleScene): void {
        this.scene = scene;
    }

    /** What is drawn for the element the host selected, or null. */
    public getSelectionGeometry(): MeshViewerSelectionGeometry | null {
        return this.selectionGeometry;
    }

    public setSelectionGeometry(selectionGeometry: MeshViewerSelectionGeometry | null): void {
        this.selectionGeometry = selectionGeometry;
    }

    public getQualitySelection(): RendererConfiguration {
        return this.qualitySelection;
    }

    public getRayGizmo(): RayGizmo {
        return this.rayGizmo;
    }

    /**
    Places the camera in front of the scene, looking at the center of its
    bounding box from a distance where the whole box fits, and the lights
    above it on both sides.
    @return the center the camera looks at, or null for an empty scene
    */
    public configureInitialViewAndLightToScene(): Vector3Dd | null {
        const bodies = this.scene.getSimpleBodies();
        if (bodies.isEmpty()) {
            return null;
        }
        const group = new SimpleBodyGroup();
        for (let i = 0; i < bodies.size(); i++) {
            group.getBodies().add(bodies.get(i));
        }
        const minmax = group.getMinMax();
        if (minmax.length < 6) {
            return null;
        }
        const min = new Vector3Dd(minmax[0]!, minmax[1]!, minmax[2]!);
        const max = new Vector3Dd(minmax[3]!, minmax[4]!, minmax[5]!);
        const center = min.add(max).multiply(0.5);
        let radius = max.subtract(min).length() * 0.5;
        if (radius < 0.001) {
            radius = 1.0;
        }

        const fovRad = (this.camera.getFov() * Math.PI) / 180.0;
        const viewDistance = Math.max((radius / Math.tan(fovRad * 0.5)) * 1.35, radius * 1.5);
        const eyeDirection = new Vector3Dd(0, -1, 0.35).normalized();
        this.camera.setPosition(center.add(eyeDirection.multiply(viewDistance)));
        this.camera.setUpMaintainingOrthogonality(new Vector3Dd(0, 0, 1));
        this.camera.setFocusedPositionMaintainingOrthogonality(center);
        const nearPlane = Math.max(0.01, viewDistance - radius * 2.2);
        this.camera.setNearPlaneDistance(nearPlane);
        this.camera.setFarPlaneDistance(Math.max(nearPlane + 1.0, viewDistance + radius * 4.0));
        this.camera.updateVectors();

        const lightDirection = new Vector3Dd(1, -1, 1).normalized();
        this.lights[0]!.setPosition(center.add(lightDirection.multiply(radius * 3.0)));
        this.lights[1]!.setPosition(
            center.add(
                new Vector3Dd(-lightDirection.x(), -lightDirection.y(), lightDirection.z())
                    .normalized()
                    .multiply(radius * 3.0),
            ),
        );
        return center;
    }

    private static initialRayDirection(): Vector3Dd {
        const yaw = JavaMath.toRadians(MeshViewerModel.INITIAL_RAY_YAW_IN_DEGREES);
        const pitch = JavaMath.toRadians(MeshViewerModel.INITIAL_RAY_PITCH_IN_DEGREES);
        const cp = Math.cos(pitch);
        return new Vector3Dd(cp * Math.cos(yaw), cp * Math.sin(yaw), Math.sin(pitch));
    }

    /** The closest intersection of a world-space ray with the bodies of the scene, or null. */
    private closestIntersection(ray: Ray): Intersection | null {
        let closest: Intersection | null = null;
        let closestT = Number.MAX_VALUE;
        const bodies = this.scene.getSimpleBodies();
        for (let i = 0; i < bodies.size(); i++) {
            const hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL);
            if (bodies.get(i).doIntersectionFirstHit(ray, hit) && hit.hasHitDistance()) {
                const t = hit.getHitDistance();
                if (t > 1e-6 && t < closestT) {
                    closestT = t;
                    closest = new Intersection(t, hit.getPoint(), hit.getNormal());
                }
            }
        }
        return closest;
    }
}
