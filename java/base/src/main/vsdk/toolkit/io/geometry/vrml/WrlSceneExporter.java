//= Names =====================================================================
//= Bindable nodes ============================================================
//= Lights ====================================================================
//= Bodies ====================================================================

package vsdk.toolkit.io.geometry.vrml;

import java.util.ArrayList;
import java.util.IdentityHashMap;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.background.Background;
import vsdk.toolkit.environment.background.SimpleBackground;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.curve.PolylineSet;
import vsdk.toolkit.environment.geometry.point.PointCloud;
import vsdk.toolkit.environment.light.DirectionalLight;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.light.PointLight;
import vsdk.toolkit.environment.light.SpotLight;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.environment.scene.AffinePlacementStatus;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.environment.scene.SimpleScene;
import vsdk.toolkit.media.image.Image;
import vsdk.toolkit.media.image.RGBAImageUncompressed;
import vsdk.toolkit.media.image.RGBAPixel;
import vsdk.toolkit.media.image.RGBPixel;

/**
`SimpleScene` to `WrlDocument`, the inverse of `WrlSceneImporter`
(VRML 97 clause 6; plan section 7):

- a `WorldInfo` and a `NavigationInfo` when the configuration has them;
- the active background as a `Background`;
- the cameras as `Viewpoint`s, the active one first (it is the bound one);
- the lights as `PointLight`, `SpotLight` and `DirectionalLight`;
- one `Transform` per body, with a `Shape` of its geometry
(`_WrlGeometryNodeExporter`), its material and its texture. A geometry,
material or texture of several bodies is written once and then used
again (`USE`).

The placement of a body becomes the fields of its Transform
(`WrlTransformDecomposition`). A placement with a reflection cannot be
written that way: the geometry is written already placed.

What the document cannot keep is reported as warnings, without a line.
*/
public class WrlSceneExporter {
    private static final double PROPORTION_TOLERANCE = 1e-12;

    private static final String[] KEYWORDS = {
    "DEF", "EXTERNPROTO", "FALSE", "IS", "NULL", "PROTO", "ROUTE", "TO", "TRUE", "USE",
    "eventIn", "eventOut", "exposedField", "field", null
};

    private WrlExportConfiguration configuration;

    private ArrayList<WrlDiagnostic> diagnostics;

    private ArrayList<WrlNode> nodes;

    private ArrayList<WrlStatement> statements;

    private _WrlGeometryNodeExporter geometryExporter;

    private IdentityHashMap<Geometry, WrlNode> geometryNodes;

    private IdentityHashMap<Geometry, Matrix4x4d> geometryLocals;

    private IdentityHashMap<SimpleMaterial, WrlNode> materialNodes;

    private IdentityHashMap<Image, WrlNode> textureNodes;

    private WrlSceneExporter(WrlExportConfiguration inConfiguration, ArrayList<WrlDiagnostic> inDiagnostics)
    {
        this.configuration = inConfiguration;
        this.diagnostics = inDiagnostics;
        this.nodes = new ArrayList<WrlNode>();
        this.statements = new ArrayList<WrlStatement>();
        this.geometryExporter = new _WrlGeometryNodeExporter(inConfiguration.isOmittingDefaults(), nodes);
        this.geometryNodes = new IdentityHashMap<Geometry, WrlNode>();
        this.geometryLocals = new IdentityHashMap<Geometry, Matrix4x4d>();
        this.materialNodes = new IdentityHashMap<SimpleMaterial, WrlNode>();
        this.textureNodes = new IdentityHashMap<Image, WrlNode>();
        
    }

    private void report(String message)
    {
        if ( diagnostics != null ) {
            diagnostics.add(new WrlDiagnostic(WrlDiagnosticSeverity.WRL_WARNING, 0, message));
        }
    }

    private void addRoot(WrlNode node)
    {
        if ( node != null ) {
            statements.add(WrlStatement.ofNode(node));
        }
    }

    private Matrix4x4d getToFile()
    {
        return configuration.isZUpToYUp() ? getZUpToYUp() : new Matrix4x4d();
    }

    private void exportWorldInfo()
    {
        if ( configuration.getTitle().isEmpty() && configuration.getInfo().size() == 0 ) {
            return;
        }
        _WrlNodeBuilder builder = new _WrlNodeBuilder("WorldInfo", configuration.isOmittingDefaults());
        builder.addStrings("info", configuration.getInfo());
        builder.addString("title", configuration.getTitle());
        addRoot(builder.build(nodes));
    }

    private void exportNavigationInfo()
    {
        if ( configuration.getNavigationTypes().size() == 0 ) {
            return;
        }
        _WrlNodeBuilder builder = new _WrlNodeBuilder("NavigationInfo", configuration.isOmittingDefaults());
        builder.addBoolean("headlight", configuration.isHeadlight());
        builder.addStrings("type", configuration.getNavigationTypes());
        addRoot(builder.build(nodes));
    }

    private void exportBackground(Background background)
    {
        if ( background == null ) {
            return;
        }
        SimpleBackground simple = (background instanceof SimpleBackground ? (SimpleBackground)(background) : null);
        if ( simple == null ) {
            report(String.valueOf("only a SimpleBackground is written: the active background is left out"));
            return;
        }
        ColorRgb color = simple.colorInDireccion(new Vector3Dd(0, 0, 1));
        _WrlNodeBuilder builder = new _WrlNodeBuilder("Background", configuration.isOmittingDefaults());
        builder.addVector("skyColor", new Vector3Dd(color.r(), color.g(), color.b()));
        addRoot(builder.build(nodes));
    }

    private void exportViewpoint(Camera camera)
    {
        if ( camera.getProjectionMode() == Camera.PROJECTION_MODE_ORTHOGONAL ) {
            report(String.valueOf("VRML 97 has no orthographic Viewpoint: camera ") + camera.getName() +
                " is written as a perspective one");
        }
        Vector3Dd[] position = {new Vector3Dd()};
        Vector3Dd[] axis = {new Vector3Dd()};
        double[] angle = {0};
        double[] fieldOfView = {0};
        WrlCameraMapping.computeViewpoint(camera, getToFile(), position, axis, angle, fieldOfView);
        _WrlNodeBuilder builder = new _WrlNodeBuilder("Viewpoint", configuration.isOmittingDefaults());
        builder.addString("description", camera.getName());
        builder.addNumber("fieldOfView", fieldOfView[0]);
        builder.addRotation("orientation", axis[0], angle[0]);
        builder.addVector("position", position[0]);
        addRoot(builder.build(nodes));
    }

    private void exportLight(Light light)
    {
        DirectionalLight directional = (light instanceof DirectionalLight ? (DirectionalLight)(light) : null);
        PointLight point = (light instanceof PointLight ? (PointLight)(light) : null);
        SpotLight spot = (light instanceof SpotLight ? (SpotLight)(light) : null);
        if ( directional == null && point == null && spot == null ) {
            report(String.valueOf("light ") + light.getName() + " has no VRML node and is left out");
            return;
        }
        ColorRgb[] colorOut = {new ColorRgb()};
        double[] intensityOut = {0};
        splitEmission(light.getEmission(), colorOut, intensityOut);
        ColorRgb color = colorOut[0];
        double intensity = intensityOut[0];
        if ( intensity > 1.0 ) {
            report(String.valueOf("light ") + light.getName() + " has an intensity above 1, outside the VRML range");
        }
        Matrix4x4d toFile = getToFile();
        _WrlNodeBuilder builder = new _WrlNodeBuilder(directional != null ? "DirectionalLight" : (point != null ? "PointLight" : "SpotLight"), configuration.isOmittingDefaults());
        builder.setDefName(identifierOf(light.getName()));
        builder.addVector("color", new Vector3Dd(color.r(), color.g(), color.b()));
        builder.addNumber("intensity", intensity);
        if ( directional != null ) {
            // A DirectionalLight keeps its direction as its position
            builder.addVector("direction", toFile.withoutTranslation().multiply(light.getPosition()));
        } else {
            builder.addVector("location", toFile.multiply(light.getPosition()));
        }
        if ( spot != null ) {
            // As WrlSceneImporter: the radius is the cosine of the beam width, the falloff the one of the cut off angle
            if ( spot.getCoefficient() != 0.0 ) {
                report(String.valueOf("the exponent of SpotLight ") + light.getName() + " is left out");
            }
            double radius = Math.max(-1.0, Math.min(1.0, spot.getRadius()));
            double falloff = Math.max(-1.0, Math.min(1.0, spot.getFalloff()));
            builder.addNumber("beamWidth", Math.acos(radius));
            builder.addNumber("cutOffAngle", Math.acos(falloff));
            builder.addVector("direction",
                toFile.withoutTranslation().multiply(spot.getPointsAt().subtract(spot.getPosition())));
        }
        addRoot(builder.build(nodes));
    }

    private void exportBody(SimpleBody body)
    {
        Geometry geometry = body.getGeometry();
        String name = body.getName();
        if ( geometry == null ) {
            report(String.valueOf("body ") + name + " has no geometry and is left out");
            return;
        }
        Matrix4x4d[] forward = {new Matrix4x4d()};
        Matrix4x4d[] inverse = {new Matrix4x4d()};
        if ( body.queryAffinePlacement(forward, inverse) != AffinePlacementStatus.Valid ) {
            report(String.valueOf("body ") + name + " has no valid placement and is left out");
            return;
        }
        Matrix4x4d placement = getToFile().multiply(forward[0]);

        boolean known = geometryNodes.containsKey(geometry);
        WrlNode geometryNode = geometryNodes.get(geometry);
        Matrix4x4d local = new Matrix4x4d();
        if ( !known ) {
            ArrayList<String> losses = new ArrayList<String>();
            Matrix4x4d[] localOut = {local};
            geometryNode = geometryExporter.exportGeometry(geometry, localOut, losses);
            local = localOut[0];
            for ( int i = 0; i < losses.size(); i++ ) {
                report(String.valueOf("body ") + name + ": " + losses.get(i));
            }
            geometryNodes.put(geometry, geometryNode);
            geometryLocals.put(geometry, local);
        } else {
            local = geometryLocals.get(geometry);
        }
        if ( geometryNode == null ) {
            return;
        }

        // The Shape is placed by the body placement after the inverse of the convention map of its node
        WrlTransformDecomposition transform = new WrlTransformDecomposition(placement.multiply(local.inverse()));
        if ( !transform.isWritable() ) {
            report(String.valueOf("body ") + name + " has a placement with a reflection, which a Transform cannot " +
                "give: its geometry is written already placed");
            geometryNode = geometryExporter.exportPlaced(geometry, placement);
            if ( geometryNode == null ) {
                return;
            }
        }

        boolean linesOrPoints = (geometry instanceof PolylineSet ? (PolylineSet)(geometry) : null) != null ||
            (geometry instanceof PointCloud ? (PointCloud)(geometry) : null) != null;
        _WrlNodeBuilder shape = new _WrlNodeBuilder("Shape", configuration.isOmittingDefaults());
        shape.setDefName(identifierOf(name));
        shape.addNode("appearance", appearanceOf(body, linesOrPoints));
        shape.addNode("geometry", geometryNode);
        WrlNode shapeNode = shape.build(nodes);
        if ( !transform.isWritable() ) {
            addRoot(shapeNode);
            return;
        }
        ArrayList<WrlNode> children = new ArrayList<WrlNode>();
        children.add(shapeNode);
        _WrlNodeBuilder builder = new _WrlNodeBuilder("Transform", configuration.isOmittingDefaults());
        builder.addNodes("children", children);
        builder.addRotation("rotation", transform.getRotationAxis(), transform.getRotationAngle());
        builder.addVector("scale", transform.getScale());
        builder.addRotation("scaleOrientation", transform.getScaleOrientationAxis(),
            transform.getScaleOrientationAngle());
        builder.addVector("translation", transform.getTranslation());
        addRoot(builder.build(nodes));
    }

    private WrlNode appearanceOf(SimpleBody body, boolean linesOrPoints)
    {
        WrlNode material = materialOf(body.getMaterial(), linesOrPoints);
        WrlNode texture = body.getTexture() == null ? null : textureOf(body.getTexture());
        if ( material == null && texture == null ) {
            return null;
        }
        _WrlNodeBuilder builder = new _WrlNodeBuilder("Appearance", configuration.isOmittingDefaults());
        builder.addNode("material", material);
        builder.addNode("texture", texture);
        return builder.build(nodes);
    }

    /**
    The inverse of `WrlSceneImporter.importMaterial`. The material that a
    Shape without Material gives (unlit white: black but for its emission)
    is written as no Material. Lines and points take only the emission.
    */
    private WrlNode materialOf(SimpleMaterial material, boolean linesOrPoints)
    {
        if ( material == null ) {
            return null;
        }
        if ( materialNodes.containsKey(material) ) {
            return materialNodes.get(material);
        }
        ColorRgb ambient = material.getAmbient();
        ColorRgb diffuse = material.getDiffuse();
        ColorRgb specular = material.getSpecular();
        ColorRgb emission = material.getEmission();
        String name = material.getName();
        boolean black = ambient.r() == 0.0 && ambient.g() == 0.0 && ambient.b() == 0.0 &&
            diffuse.r() == 0.0 && diffuse.g() == 0.0 && diffuse.b() == 0.0 &&
            specular.r() == 0.0 && specular.g() == 0.0 && specular.b() == 0.0;
        if ( black && emission.r() == 1.0 && emission.g() == 1.0 && emission.b() == 1.0 &&
             material.getOpacity() == 1.0 ) {
            materialNodes.put(material, null);
            return null;
        }

        _WrlNodeBuilder builder = new _WrlNodeBuilder("Material", configuration.isOmittingDefaults());
        builder.setDefName(identifierOf(name));
        builder.addVector("emissiveColor", new Vector3Dd(emission.r(), emission.g(), emission.b()));
        builder.addNumber("transparency", 1.0 - material.getOpacity());
        if ( !linesOrPoints ) {
            // ambient = ambientIntensity x diffuseColor (4.14.4)
            double diffuseSum = diffuse.r() + diffuse.g() + diffuse.b();
            double ratio = diffuseSum > 0.0 ? (ambient.r() + ambient.g() + ambient.b()) / diffuseSum : 0.0;
            double tolerance = PROPORTION_TOLERANCE * Math.max(1.0, diffuseSum);
            if ( Math.abs(ambient.r() - ratio * diffuse.r()) > tolerance ||
                 Math.abs(ambient.g() - ratio * diffuse.g()) > tolerance ||
                 Math.abs(ambient.b() - ratio * diffuse.b()) > tolerance ) {
                report(String.valueOf("material ") + name + ": the ambient color is not a multiple of the diffuse "
                    + "color, so ambientIntensity is their mean ratio");
            }
            if ( ratio > 1.0 ) {
                report(String.valueOf("material ") + name + ": ambientIntensity above 1 is written as 1");
                ratio = 1.0;
            }
            double shininess = material.getPhongExponent() / 128.0;
            if ( shininess > 1.0 ) {
                report(String.valueOf("material ") + name + ": a Phong exponent above 128 is written as 128");
                shininess = 1.0;
            }
            builder.addNumber("ambientIntensity", ratio);
            builder.addVector("diffuseColor", new Vector3Dd(diffuse.r(), diffuse.g(), diffuse.b()));
            builder.addNumber("shininess", shininess);
            builder.addVector("specularColor", new Vector3Dd(specular.r(), specular.g(), specular.b()));
            ColorRgb transmittance = material.getTransmittance();
            if ( material.getReflectionCoefficient() != 0.0 || material.getRefractionCoefficient() != 0.0 ||
                 transmittance.r() != 0.0 || transmittance.g() != 0.0 || transmittance.b() != 0.0 ) {
                report(String.valueOf("material ") + name + ": reflection, refraction and transmittance are left out");
            }
        }
        WrlNode node = builder.build(nodes);
        materialNodes.put(material, node);
        return node;
    }

    /**
    A PixelTexture (6.33, 5.5): its rows from the bottom one (the last row of a VITRAL image), as `WrlSceneImporter::importTexture` reads them
    */
    private WrlNode textureOf(Image image)
    {
        if ( textureNodes.containsKey(image) ) {
            return textureNodes.get(image);
        }
        RGBAImageUncompressed rgba = (image instanceof RGBAImageUncompressed ? (RGBAImageUncompressed)(image) : null);
        int width = image.getXSize();
        int height = image.getYSize();
        ArrayList<Double> values = new ArrayList<Double>();
        values.add((double)width);
        values.add((double)height);
        values.add(rgba != null ? 4.0 : 3.0);
        for ( int y = height - 1; y >= 0; y-- ) {
            for ( int x = 0; x < width; x++ ) {
                double r, g, b, a = 0;
                if ( rgba != null ) {
                    RGBAPixel pixel = new RGBAPixel();
                    rgba.getPixelRgba(x, y, pixel);
                    r = pixel.r & 0xFF;
                    g = pixel.g & 0xFF;
                    b = pixel.b & 0xFF;
                    a = pixel.a & 0xFF;
                    values.add(((r * 256.0 + g) * 256.0 + b) * 256.0 + a);
                } else {
                    RGBPixel pixel = new RGBPixel();
                    image.getPixelRgb(x, y, pixel);
                    r = pixel.r & 0xFF;
                    g = pixel.g & 0xFF;
                    b = pixel.b & 0xFF;
                    values.add((r * 256.0 + g) * 256.0 + b);
                }
            }
        }
        _WrlNodeBuilder builder = new _WrlNodeBuilder("PixelTexture", configuration.isOmittingDefaults());
        builder.addValue("image", WrlFieldValue.ofNumbers(WrlFieldTypeId.WRL_SFIMAGE, values));
        WrlNode node = builder.build(nodes);
        textureNodes.put(image, node);
        return node;
    }

    /**
    A VRML light has a color and an intensity (6.33): the intensity is the largest component of the emission
    */
    private static void splitEmission(ColorRgb emission, ColorRgb[] color, double[] intensity)
    {
        double largest = Math.max(emission.r(), Math.max(emission.g(), emission.b()));
        if ( largest > 0.0 ) {
            color[0] = new ColorRgb(emission.r() / largest, emission.g() / largest, emission.b() / largest);
            intensity[0] = largest;
        } else {
            color[0] = new ColorRgb(1, 1, 1);
            intensity[0] = 0.0;
        }
    }

    /**
    IdRestChars of Annex A.3: any character but 0x00-0x20 " # ' , . [ \ ] { } and 0x7f
    */
    private static boolean isIdCharacter(char c)
    {
        // A Java char is never negative: the C++ port reads its UTF-8 bytes
        // as unsigned
        int code = c;
        if ( code <= 0x20 || code == 0x7f ) {
            return false;
        }
        switch ( c ) {
          case '"': case '#': case '\'': case ',': case '.':
          case '[': case '\\': case ']': case '{': case '}':
            return false;
          default:
            return true;
        }
    }

    /**
    @param diagnostics where losses are added; may be nullptr
    @return a new document, owned by the caller
    */
    public static WrlDocument exportScene(SimpleScene scene, WrlExportConfiguration configuration, ArrayList<WrlDiagnostic> diagnostics)
    {
        WrlSceneExporter exporter = new WrlSceneExporter(configuration, diagnostics);
        exporter.exportWorldInfo();
        exporter.exportNavigationInfo();
        // The active elements of the scene, if their indexes are in range
        ArrayList<Background> backgrounds = scene.getBackgrounds();
        int background = scene.getActiveBackgroundIndex();
        if ( background >= 0 && background < backgrounds.size() ) {
            exporter.exportBackground(backgrounds.get(background));
        }

        // The first Viewpoint is the bound one (4.6.10)
        ArrayList<Camera> cameras = scene.getCameras();
        int camera = scene.getActiveCameraIndex();
        Camera active = camera >= 0 && camera < cameras.size() ? cameras.get(camera) : null;
        if ( active != null ) {
            exporter.exportViewpoint(active);
        }
        for ( int i = 0; i < cameras.size(); i++ ) {
            if ( cameras.get(i) != active ) {
                exporter.exportViewpoint(cameras.get(i));
            }
        }
        for ( int i = 0; i < scene.getLights().size(); i++ ) {
            exporter.exportLight(scene.getLights().get(i));
        }
        for ( int i = 0; i < scene.getSimpleBodies().size(); i++ ) {
            exporter.exportBody(scene.getSimpleBodies().get(i));
        }
        return new WrlDocument("", exporter.statements, exporter.nodes,
            new ArrayList<WrlPrototype>(), new ArrayList<WrlRoute>());
    }

    /**
    From VITRAL coordinates (Z up) to VRML ones (Y up): -90 degrees about X, exactly
    */
    public static Matrix4x4d getZUpToYUp()
    {
        double[][] values = {
            { 1, 0, 0, 0 },
            { 0, 0, 1, 0 },
            { 0, -1, 0, 0 },
            { 0, 0, 0, 1 }
        };
        return new Matrix4x4d(values);
    }

    /**
    A name as a VRML identifier (Annex A.3): characters that cannot be in
    one become '_', a leading digit, '+' or '-' gets a '_' before it, and
    a keyword one after it.
    */
    public static String identifierOf(String name)
    {
        if ( name.isEmpty() ) {
            return name;
        }
        StringBuilder text = new StringBuilder();
        char first = name.charAt(0);
        if ( (first >= '0' && first <= '9') || first == '+' || first == '-' ) {
            text.append('_');
        }
        for ( int i = 0; i < name.length(); i++ ) {
            char c = name.charAt(i);
            text.append(isIdCharacter(c) ? c : '_');
        }
        String identifier = text.toString();
        for ( int i = 0; KEYWORDS[i] != null; i++ ) {
            if ( identifier.equals(KEYWORDS[i]) ) {
                return identifier + "_";
            }
        }
        return identifier;
    }
}
