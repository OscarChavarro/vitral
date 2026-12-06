import { Camera, ColorRgb, Md2Mesh, PointLight, RendererConfiguration, Vector3Dd, type Light } from "@vitral/base";
import type { Md2ViewerSelection } from "./Md2ViewerSelection.js";

/**
The state of `Md2AssetViewer`: the MD2 mesh, the camera looking at it from a
hundred units along -Y, three white point lights, the renderer configuration
the quality keys edit, the index of the object the XYZ keys move (-1 for
the camera), and the element of the model the host selected.

It comes from the model of `java/testsuite/Jogl4Examples/MD2Example`
(`DebuggerModel`), without the fields that program keeps unused.
*/
export class Md2ViewerModel {
    private readonly camera: Camera;
    private readonly lights: Light[];
    private readonly qualitySelection: RendererConfiguration;
    private readonly md2Mesh: Md2Mesh;
    private selectedObject = -1;
    private selection: Md2ViewerSelection | null = null;

    public constructor() {
        this.md2Mesh = new Md2Mesh();
        this.camera = new Camera();
        this.camera.setPosition(new Vector3Dd(0, -100, 0));
        this.camera.setFarPlaneDistance(4000);
        this.qualitySelection = new RendererConfiguration();
        this.lights = [
            new PointLight(new Vector3Dd(65, 20, 20), new ColorRgb(1, 1, 1)),
            new PointLight(new Vector3Dd(20, 20, 10), new ColorRgb(1, 1, 1)),
            new PointLight(new Vector3Dd(0, -20, 20), new ColorRgb(1, 1, 1)),
        ];
        this.lights.forEach((light, i) => light.setId(i));
    }

    public getCamera(): Camera {
        return this.camera;
    }

    public getLights(): Light[] {
        return this.lights;
    }

    public getQualitySelection(): RendererConfiguration {
        return this.qualitySelection;
    }

    public getMd2Mesh(): Md2Mesh {
        return this.md2Mesh;
    }

    public getSelectedObject(): number {
        return this.selectedObject;
    }

    public setSelectedObject(selectedObject: number): void {
        this.selectedObject = selectedObject;
    }

    public getSelection(): Md2ViewerSelection | null {
        return this.selection;
    }

    public setSelection(selection: Md2ViewerSelection | null): void {
        this.selection = selection;
    }
}
