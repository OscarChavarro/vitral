package model;

import java.util.ArrayList;
import java.util.List;

import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.element.Vertex2D;
import vsdk.toolkit.environment.geometry.surface.Md2Mesh;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.light.PointLight;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.scene.SimpleScene;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.gui.viewer.md2.Md2ViewerSelection;

/**
The state of `Md2AssetViewer`: the MD2 mesh, the camera looking at it from a
hundred units along -Y, three white point lights, the renderer configuration
the quality keys edit, the index of the object the XYZ keys move (-1 for the
camera), and the element of the model the host selected (null for none).
*/
public class DebuggerModel {
    public Camera camera;
    public List<Light> lights;
    public RendererConfiguration qualitySelection;
    public SimpleScene scene;
    public Md2Mesh md2Mesh;

    public double x;
    public Vertex2D point0;
    public Vertex2D point1;
    public Vertex2D point2;
    public int selectedObject;
    public Md2ViewerSelection selection;

    public DebuggerModel() {
        scene = new SimpleScene();
        md2Mesh = new Md2Mesh();
        camera = new Camera();
        camera.setPosition(new Vector3Dd(0, -100, 0));
        camera.setFarPlaneDistance(4000);
        qualitySelection = new RendererConfiguration();

        lights = new ArrayList<Light>();

        Light lightOne = new PointLight(new Vector3Dd(65, 20, 20), new ColorRgb(1, 1, 1));
        lightOne.setId(0);
        lights.add(lightOne);

        Light lightTwo = new PointLight(new Vector3Dd(20, 20, 10), new ColorRgb(1, 1, 1));
        lightTwo.setId(1);
        lights.add(lightTwo);

        Light lightThree = new PointLight(new Vector3Dd(0, -20, 20), new ColorRgb(1, 1, 1));
        lightThree.setId(2);
        lights.add(lightThree);

        selectedObject = -1;
        selection = null;
    }
}
