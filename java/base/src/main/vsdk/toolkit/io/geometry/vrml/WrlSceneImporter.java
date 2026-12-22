//= Field values ==============================================================
//= Scene graph ===============================================================
//= Shapes ====================================================================
//= Lights, viewpoints, background ============================================

package vsdk.toolkit.io.geometry.vrml;

import java.io.IOException;
import java.util.ArrayList;
import java.util.IdentityHashMap;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.background.Background;
import vsdk.toolkit.environment.background.CubemapBackground;
import vsdk.toolkit.environment.background.SimpleBackground;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.volume.Box;
import vsdk.toolkit.environment.geometry.volume.Cone;
import vsdk.toolkit.environment.geometry.volume.Sphere;
import vsdk.toolkit.environment.light.DirectionalLight;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.light.PointLight;
import vsdk.toolkit.environment.light.SpotLight;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.environment.scene.AffinePlacementStatus;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.environment.scene.SimpleScene;
import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.media.image.Image;
import vsdk.toolkit.media.image.RGBAImageUncompressed;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.media.image.RGBPixel;

/**
Import of a VRML 97 document into a `SimpleScene`, keeping the primitives
as VITRAL primitives: a `Sphere` node gives a `Sphere`, never a mesh. The
document is expanded first (`WrlPrototypeExpander`).

- Axes: VRML is Y up and VITRAL Z up; the whole scene is turned +90
degrees about X.
- Grouping nodes give the placement of their children, which goes to each
body as its affine placement. A geometry node used by several shapes
gives one geometry, owned by the first body.
- Materials and lights map as the plan of the package says (6.4, 6.5);
each Viewpoint gives a camera, the first one active, and the first
Background the background: a `CubemapBackground` when its six panorama
images can be had, else a `SimpleBackground`.
- `Inline` files, `ImageTexture` images and the panorama come from the
`WrlResourceProvider`, by URLs resolved against the file that names
them. An Inline document is read, expanded and imported in place, with
its URLs resolved against its own URL; one that includes itself is
reported and left out.
- Behaviour (sensors, interpolators, scripts, sound) has no effect.

What can not be represented, or only approximately, is reported as a
warning on the line of its node.
*/
public class WrlSceneImporter {
    private static final int MAXIMUM_INLINE_DEPTH = 32;

    private SimpleScene scene;

    private ArrayList<WrlDiagnostic> diagnostics;

    private WrlResourceProvider provider;

    /**
    The URL of the document whose nodes are being imported
    */
    private String baseUrl;

    /**
    The URLs of the documents being imported: the given one, then the Inline documents inside it
    */
    private ArrayList<String> inlineUrls;

    /**
    The expanded Inline documents, kept until the end: their nodes are keys of `geometries` and `images`
    */
    private ArrayList<WrlDocument> inlineDocuments;

    /**
    The line of the outermost Inline being imported, where what happens inside it is reported
    */
    private int inlineLine;

    private IdentityHashMap<WrlNode, Geometry> geometries;

    private IdentityHashMap<WrlNode, Image> images;

    private boolean backgroundFound;

    private WrlSceneImporter(SimpleScene inScene, ArrayList<WrlDiagnostic> inDiagnostics, WrlResourceProvider inProvider, String inBaseUrl)
    {
        this.scene = inScene;
        this.diagnostics = inDiagnostics;
        this.provider = inProvider;
        this.baseUrl = inBaseUrl;
        this.inlineUrls = new ArrayList<String>();
        this.inlineDocuments = new ArrayList<WrlDocument>();
        this.inlineLine = 0;
        this.geometries = new IdentityHashMap<WrlNode, Geometry>();
        this.images = new IdentityHashMap<WrlNode, Image>();
        this.backgroundFound = false;
        inlineUrls.add(inBaseUrl);
    }


    /**
    Inside an Inline, on the line of the outermost Inline, with the file and line of the node
    */
    private void report(WrlNode node, String message)
    {
        if ( diagnostics == null ) {
            return;
        }
        if ( inlineUrls.size() > 1 ) {
            diagnostics.add(new WrlDiagnostic(WrlDiagnosticSeverity.WRL_WARNING, inlineLine, String.valueOf("in \"") + baseUrl + "\", line " +
                String.valueOf(node.getLine()) + ": " + message));
        } else {
            diagnostics.add(new WrlDiagnostic(WrlDiagnosticSeverity.WRL_WARNING, node.getLine(), message));
        }
    }

    private void importNode(WrlNode node, Matrix4x4d placement, boolean topLevel)
    {
        String type = node.getTypeName();
        if ( type.equals("Transform") ) {
            importChildren(node, "children", placement.multiply(transformOf(node)));
        } else if ( type.equals("Group") || type.equals("Anchor") || type.equals("Collision") ) {
            importChildren(node, "children", placement);
        } else if ( type.equals("Billboard") ) {
            report(node, String.valueOf("Billboard keeps its children in their initial orientation"));
            importChildren(node, "children", placement);
        } else if ( type.equals("Switch") ) {
            WrlFieldValue choices = node.getValue("choice");
            int which = (int)(numberOf(node, "whichChoice"));
            if ( which >= 0 && which < choices.getNodeCount() ) {
                importNode(choices.getNode(which), placement, false);
            }
        } else if ( type.equals("LOD") ) {
            WrlFieldValue levels = node.getValue("level");
            if ( levels.getNodeCount() > 0 ) {
                importNode(levels.getNode(0), placement, false);
            }
            if ( levels.getNodeCount() > 1 ) {
                report(node, String.valueOf("LOD gives only its most detailed level"));
            }
        } else if ( type.equals("Shape") ) {
            importShape(node, placement);
        } else if ( type.equals("PointLight") || type.equals("SpotLight") || type.equals("DirectionalLight") ) {
            importLight(node, placement, topLevel);
        } else if ( type.equals("Viewpoint") ) {
            importViewpoint(node, placement);
        } else if ( type.equals("Background") ) {
            importBackground(node);
        } else if ( type.equals("Inline") ) {
            importInline(node, placement);
        } else if ( type.equals("Fog") ) {
            report(node, String.valueOf("Fog has no VITRAL equivalent and is left out"));
        } else if ( type.equals("Sound") ) {
            report(node, String.valueOf("Sound is left out"));
        }
        // Sensors, interpolators, scripts, WorldInfo and NavigationInfo have no effect on the scene
    }

    private void importChildren(WrlNode node, String field, Matrix4x4d placement)
    {
        WrlFieldValue children = node.getValue(field);
        for ( int i = 0; i < children.getNodeCount(); i++ ) {
            importNode(children.getNode(i), placement, false);
        }
    }

    /**
    The first of the URLs that the provider opens is read, expanded and
    imported in place of the Inline (6.25). Its problems are reported on the
    line of the Inline, with their own line in the inlined file
    */
    private void importInline(WrlNode node, Matrix4x4d placement)
    {
        WrlFieldValue urls = node.getValue("url");
        if ( provider == null ) {
            report(node, String.valueOf("Inline is left out: there is no resource provider"));
            return;
        }
        boolean unreadable = false;
        for ( int i = 0; i < urls.getStringCount(); i++ ) {
            String url = WrlResourceProvider.resolve(urls.getString(i), baseUrl);
            if ( isBeingInlined(url) ) {
                report(node, String.valueOf("Inline \"") + url + "\" includes itself and is left out");
                return;
            }
            if ( inlineUrls.size() > MAXIMUM_INLINE_DEPTH ) {
                report(node, String.valueOf("Inline \"") + url + "\" is nested too deep and is left out");
                return;
            }
            PersistenceElement source = provider.open(url);
            if ( source == null ) {
                continue;
            }
            ArrayList<WrlDiagnostic> found = new ArrayList<WrlDiagnostic>();
            WrlDocument document = ReaderWrl.readDocument(source, found);
            try {
                source.close();
            }
            catch ( IOException e ) {
                // The document is read already
            }
            WrlDocument expanded = null;
            if ( document != null && !ReaderWrl.hasErrors(found) ) {
                expanded = WrlPrototypeExpander.expand(document, url, provider, found);
            }
            if ( expanded == null ) {
                // As a missing file: the next URL is tried (4.5.2)
                String reason = "";
                for ( int j = 0; j < found.size() && reason.isEmpty(); j++ ) {
                    if ( found.get(j).isError() ) {
                        reason = found.get(j).toString();
                    }
                }
                report(node, String.valueOf("Inline \"") + url + "\" is not read as VRML 97 (" + reason + ")");
                unreadable = true;
                continue;
            }
            for ( int j = 0; j < found.size(); j++ ) {
                report(node, String.valueOf("in Inline \"") + url + "\", " + found.get(j).toString());
            }
            inlineDocuments.add(expanded);
            if ( inlineUrls.size() == 1 ) {
                inlineLine = node.getLine();
            }
            String outerUrl = baseUrl;
            baseUrl = url;
            inlineUrls.add(url);
            ArrayList<WrlNode> roots = expanded.getRootNodes();
            for ( int j = 0; j < roots.size(); j++ ) {
                importNode(roots.get(j), placement, false);
            }
            inlineUrls.remove(inlineUrls.size() - 1);
            baseUrl = outerUrl;
            return;
        }
        report(node, String.valueOf(unreadable ? "Inline is left out: none of its URLs can be read" :
            "Inline is left out: none of its URLs can be opened"));
    }

    private boolean isBeingInlined(String url)
    {
        for ( int i = 0; i < inlineUrls.size(); i++ ) {
            if ( inlineUrls.get(i).equals(url) ) {
                return true;
            }
        }
        return false;
    }

    private void importShape(WrlNode shape, Matrix4x4d placement)
    {
        WrlNode geometryNode = nodeOf(shape, "geometry");
        if ( geometryNode == null ) {
            return;
        }
        Matrix4x4d[] localOut = {new Matrix4x4d()};
        boolean shared = geometries.containsKey(geometryNode);
        Geometry geometry = importGeometry(geometryNode, localOut);
        Matrix4x4d local = localOut[0];
        if ( geometry == null ) {
            return;
        }
        Image texture = importTexture(shape);
        boolean faceSet = geometryNode.getTypeName().equals("IndexedFaceSet");
        if ( texture != null && faceSet && nodeOf(geometryNode, "texCoord") == null ) {
            report(geometryNode, String.valueOf("IndexedFaceSet without texCoord has no texture coordinates: "
                + "VRML's default mapping is not generated yet"));
        } else if ( texture != null && (geometryNode.getTypeName().equals("Box") ||
                    geometryNode.getTypeName().equals("Cone") || geometryNode.getTypeName().equals("Cylinder")) ) {
            report(geometryNode, geometryNode.getTypeName() +
                " takes its texture with VITRAL's texture coordinates, which differ from VRML's");
        }

        SimpleBody body = new SimpleBody();
        if ( shared ) {
            body.setGeometryReference(geometry);
        } else {
            body.setGeometry(geometry);
        }
        Matrix4x4d forward = placement.multiply(local);
        // A zero scale in VRML is legal, and makes the shape vanish
        if ( !forward.isInvertible() ||
             body.setAffinePlacement(forward, affineInverse(forward)) != AffinePlacementStatus.Valid ) {
            report(shape, String.valueOf("the Shape has a singular placement and is left out"));
            return;
        }
        body.setName(shape.hasDefName() ? shape.getDefName() : geometryNode.getDefName());
        boolean unlit = geometryNode.getTypeName().equals("IndexedLineSet") || geometryNode.getTypeName().equals("PointSet");
        body.setMaterial(new SimpleMaterial(importMaterial(shape, texture != null, unlit)));
        if ( texture != null ) {
            body.setTextureReference(texture);
        }
        scene.addBody(body);
    }

    /**
    The geometry of a geometry node, once per node; `local` takes it from the
    VITRAL primitive to the VRML one (axis and texture conventions)
    */
    private Geometry importGeometry(WrlNode node, Matrix4x4d[] local)
    {
        String type = node.getTypeName();
        // Java port note: a node whose geometry is not imported maps to null,
        // so the key, not the value, tells it was already seen
        boolean known = geometries.containsKey(node);
        Geometry geometry = geometries.get(node);
        if ( type.equals("Sphere") ) {
            // VITRAL's poles are on Z and VRML's on Y; VITRAL's meridians start at +X and VRML's at -Z,
            // which is a quarter turn about the poles
            local[0] = new Matrix4x4d().axisRotation(-Math.PI / 2.0, new Vector3Dd(1, 0, 0))
                .multiply(new Matrix4x4d().axisRotation(Math.PI / 2.0, new Vector3Dd(0, 0, 1)));
            if ( geometry == null ) {
                geometry = new Sphere(numberOf(node, "radius"));
            }
        } else if ( type.equals("Box") ) {
            local[0] = new Matrix4x4d();
            if ( geometry == null ) {
                geometry = new Box(vectorOf(node, "size"));
            }
        } else if ( type.equals("Cylinder") || type.equals("Cone") ) {
            boolean cylinder = type.equals("Cylinder");
            double height = numberOf(node, "height");
            // VITRAL's Cone stands on z = 0 along +Z; VRML's is centred on the origin along +Y
            local[0] = new Matrix4x4d().axisRotation(-Math.PI / 2.0, new Vector3Dd(1, 0, 0))
                .multiply(new Matrix4x4d().translation(0, 0, -height / 2.0));
            if ( geometry == null ) {
                double bottom = numberOf(node, cylinder ? "radius" : "bottomRadius");
                // VRML's bottom is at -h/2, which the placement takes to VITRAL's z = 0; a cone has no top
                geometry = new Cone(bottom, cylinder ? bottom : 0.0, height, node.getValue("side").getBoolean(),
                    node.getValue("bottom").getBoolean(), cylinder && node.getValue("top").getBoolean());
            }
        } else if ( type.equals("IndexedFaceSet") || type.equals("ElevationGrid") || type.equals("Extrusion") ||
                    type.equals("IndexedLineSet") || type.equals("PointSet") ) {
            local[0] = new Matrix4x4d();
            if ( !known ) {
                ArrayList<String> losses = new ArrayList<String>();
                if ( type.equals("IndexedFaceSet") ) {
                    geometry = _WrlGeometryNodeImporter.importFaceSet(node, losses);
                } else if ( type.equals("ElevationGrid") ) {
                    geometry = _WrlGeometryNodeImporter.importElevationGrid(node, losses);
                } else if ( type.equals("IndexedLineSet") ) {
                    geometry = _WrlGeometryNodeImporter.importLineSet(node, losses);
                } else if ( type.equals("PointSet") ) {
                    geometry = _WrlGeometryNodeImporter.importPointSet(node, losses);
                } else {
                    geometry = _WrlGeometryNodeImporter.importExtrusion(node, losses);
                }
                for ( int i = 0; i < losses.size(); i++ ) {
                    report(node, losses.get(i));
                }
                if ( geometry == null ) {
                    geometries.put(node, null);
                    return null;
                }
            }
        } else {
            if ( !known ) {
                report(node, type + " is not imported yet");
                geometries.put(node, null);
            }
            return null;
        }
        geometries.put(node, geometry);
        return geometry;
    }

    /**
    The inverse of an affine matrix, also affine: `Matrix4x4d.inverse` may
    leave the last row a rounding off [0 0 0 1] (as with a non-uniform
    scale), which an affine placement does not accept
    */
    private static Matrix4x4d affineInverse(Matrix4x4d forward)
    {
        Matrix4x4d inverse = forward.inverse();
        double[][] values = new double[4][4];
        for ( int row = 0; row < 4; row++ ) {
            for ( int column = 0; column < 4; column++ ) {
                values[row][column] = row < 3 ? inverse.get(row, column) : (column < 3 ? 0.0 : 1.0);
            }
        }
        return new Matrix4x4d(values);
    }

    /**
    Material of a Shape (6.27, 4.14): lit when it has a Material, else unlit white or textured. Lines and points
    (`unlit`) are never lit: they take only the emissiveColor of their Material (4.14.2)
    */
    private SimpleMaterial importMaterial(WrlNode shape, boolean textured, boolean unlit)
    {
        WrlNode appearance = nodeOf(shape, "appearance");
        WrlNode material = appearance == null ? null : nodeOf(appearance, "material");
        if ( material == null ) {
            if ( textured ) {
                report(shape, String.valueOf("an unlit texture is imported as a lit diffuse one"));
                return new SimpleMaterial();
            }
            ColorRgb black = new ColorRgb(0, 0, 0);
            return new SimpleMaterial().withAmbient(black).withDiffuse(black).withSpecular(black)
                .withEmission(new ColorRgb(1, 1, 1));
        }
        double transparency = numberOf(material, "transparency");
        if ( unlit ) {
            ColorRgb black = new ColorRgb(0, 0, 0);
            return new SimpleMaterial().withName(material.getDefName()).withAmbient(black).withDiffuse(black)
                .withSpecular(black).withEmission(colorOf(material, "emissiveColor", 1.0))
                .withOpacity(1.0 - transparency);
        }
        return new SimpleMaterial()
            .withName(material.getDefName())
            .withAmbient(colorOf(material, "diffuseColor", numberOf(material, "ambientIntensity")))
            .withDiffuse(colorOf(material, "diffuseColor", 1.0))
            .withSpecular(colorOf(material, "specularColor", 1.0))
            .withEmission(colorOf(material, "emissiveColor", 1.0))
            .withPhongExponent(numberOf(material, "shininess") * 128.0)
            .withOpacity(1.0 - transparency);
    }

    /**
    The texture of a Shape, once per texture node and owned by the scene;
    nullptr if none can be had. `images` also marks the TextureTransforms
    already reported
    */
    private Image importTexture(WrlNode shape)
    {
        WrlNode appearance = nodeOf(shape, "appearance");
        if ( appearance == null ) {
            return null;
        }
        WrlNode texture = nodeOf(appearance, "texture");
        WrlNode transform = nodeOf(appearance, "textureTransform");
        if ( transform != null && !images.containsKey(transform) ) {
            images.put(transform, null);
            report(transform, String.valueOf("TextureTransform is not applied"));
        }
        if ( texture == null ) {
            return null;
        }
        if ( images.containsKey(texture) ) {
            return images.get(texture);
        }
        images.put(texture, null);
        if ( !texture.getValue("repeatS").getBoolean() || !texture.getValue("repeatT").getBoolean() ) {
            report(texture, String.valueOf("texture clamping (repeatS or repeatT FALSE) is not applied"));
        }
        if ( texture.getTypeName().equals("ImageTexture") ) {
            Image image = readImage(texture.getValue("url"));
            if ( image == null ) {
                report(texture, String.valueOf("the image of ImageTexture can not be read") +
                    (provider == null ? String.valueOf(": there is no resource provider") : ""));
                return null;
            }
            // As decoded: VITRAL images have their top row first, and the
            // shaders sample row 0 at v = 1, the top of a VRML texture
            scene.addImage(image);
            images.put(texture, image);
            return image;
        }
        if ( !texture.getTypeName().equals("PixelTexture") ) {
            report(texture, texture.getTypeName() + " is not decoded");
            return null;
        }

        // SFImage (5.5): width, height, components, then pixels from the lower
        // left corner, row by row; VITRAL images have their top row first
        WrlFieldValue value = texture.getValue("image");
        int width = (int)(value.getNumber(0));
        int height = (int)(value.getNumber(1));
        int components = (int)(value.getNumber(2));
        if ( width <= 0 || height <= 0 || components <= 0 ) {
            return null;
        }
        boolean alpha = components == 2 || components == 4;
        RGBImageUncompressed rgb = alpha ? null : new RGBImageUncompressed();
        RGBAImageUncompressed rgba = alpha ? new RGBAImageUncompressed() : null;
        Image image = alpha ? (Image)(rgba) : (Image)(rgb);
        image.init(width, height);
        for ( int y = 0; y < height; y++ ) {
            for ( int x = 0; x < width; x++ ) {
                long pixel = (long)(value.getNumber(3 + y * width + x));
                int r, g, b, a = 255;
                if ( components <= 2 ) {
                    r = g = b = (int)((components == 1 ? pixel : pixel >> 8) & 0xFF);
                    if ( components == 2 ) {
                        a = (int)(pixel & 0xFF);
                    }
                } else {
                    int shift = components == 4 ? 8 : 0;
                    r = (int)((pixel >> (16 + shift)) & 0xFF);
                    g = (int)((pixel >> (8 + shift)) & 0xFF);
                    b = (int)((pixel >> shift) & 0xFF);
                    if ( components == 4 ) {
                        a = (int)(pixel & 0xFF);
                    }
                }
                int row = height - 1 - y;
                if ( alpha ) {
                    rgba.putPixel(x, row, (byte)(r), (byte)(g), (byte)(b),
                        (byte)(a));
                } else {
                    rgb.putPixel(x, row, (byte)(r), (byte)(g), (byte)(b));
                }
            }
        }
        scene.addImage(image);
        images.put(texture, image);
        return image;
    }

    /**
    The first image that the provider gives for the URLs, as decoded; nullptr when none
    */
    private Image readImage(WrlFieldValue urls)
    {
        if ( provider == null ) {
            return null;
        }
        for ( int i = 0; i < urls.getStringCount(); i++ ) {
            Image image = provider.readImage(WrlResourceProvider.resolve(urls.getString(i), baseUrl));
            if ( image != null && image.getXSize() > 0 && image.getYSize() > 0 ) {
                return image;
            }
        }
        return null;
    }

    /**
    The six panorama images of a Background (6.5) as a cube map, or nullptr
    (reported) when it has none or not all of them can be had. With VRML's Y up
    turned to VITRAL's Z up, the VRML faces fall on the VITRAL faces of the same
    name: front (-Z) on front (+Y), top (+Y) on up (+Z), and so on
    */
    private Background importPanorama(WrlNode node)
    {
        // In the order of the CubemapBackground constructor: front, right, back, left, down, up
        String[] urls = { "frontUrl", "rightUrl", "backUrl", "leftUrl", "bottomUrl", "topUrl" };
        int given = 0;
        for ( int i = 0; i < 6; i++ ) {
            given += node.getValue(urls[i]).getStringCount() > 0 ? 1 : 0;
        }
        if ( given == 0 ) {
            return null;
        }
        if ( given < 6 ) {
            report(node, String.valueOf("a Background panorama with fewer than six images is left out"));
            return null;
        }
        RGBAImageUncompressed[] faces = new RGBAImageUncompressed[6];
        for ( int i = 0; i < 6; i++ ) {
            Image image = readImage(node.getValue(urls[i]));
            if ( image == null ) {
                report(node, String.valueOf("the Background panorama is left out: its ") + urls[i] +
                    " image can not be read" +
                    (provider == null ? String.valueOf(" (there is no resource provider)") : ""));
                return null;
            }
            faces[i] = withAlpha(image);
        }
        for ( int i = 0; i < 6; i++ ) {
            scene.addImage(faces[i]);
        }
        // The camera is only kept by the cube map; getActiveCamera does not check for an empty list
        Camera camera = scene.getCameras().isEmpty() ? null : scene.getActiveCamera();
        return new CubemapBackground(camera, faces[0], faces[1], faces[2], faces[3], faces[4], faces[5]);
    }

    /**
    The image with an alpha channel: itself, or an opaque copy that replaces it (deleted)
    */
    private static RGBAImageUncompressed withAlpha(Image image)
    {
        RGBAImageUncompressed rgba = (image instanceof RGBAImageUncompressed ? (RGBAImageUncompressed)(image) : null);
        if ( rgba != null ) {
            return rgba;
        }
        rgba = new RGBAImageUncompressed();
        rgba.init(image.getXSize(), image.getYSize());
        RGBPixel pixel = new RGBPixel();
        for ( int y = 0; y < image.getYSize(); y++ ) {
            for ( int x = 0; x < image.getXSize(); x++ ) {
                image.getPixelRgb(x, y, pixel);
                rgba.putPixel(x, y, pixel.r, pixel.g, pixel.b, (byte)(255));
            }
        }
        return rgba;
    }

    private void importLight(WrlNode node, Matrix4x4d placement, boolean topLevel)
    {
        if ( !node.getValue("on").getBoolean() ) {
            return;
        }
        ColorRgb emission = colorOf(node, "color", numberOf(node, "intensity"));
        if ( numberOf(node, "ambientIntensity") > 0.0 ) {
            report(node, String.valueOf("the ambientIntensity of a light is left out"));
        }
        Light light = null;
        String type = node.getTypeName();
        if ( type.equals("DirectionalLight") ) {
            if ( !topLevel ) {
                report(node, String.valueOf("DirectionalLight lights the whole scene, not only its siblings"));
            }
            Vector3Dd direction = placement.withoutTranslation().multiply(vectorOf(node, "direction")).normalized();
            light = new DirectionalLight(direction, emission);
        } else {
            Vector3Dd attenuation = vectorOf(node, "attenuation");
            if ( attenuation.x() != 1.0 || attenuation.y() != 0.0 || attenuation.z() != 0.0 ) {
                report(node, String.valueOf("the attenuation of a light is left out"));
            }
            Vector3Dd position = placement.multiply(vectorOf(node, "location"));
            if ( type.equals("PointLight") ) {
                light = new PointLight(position, emission);
            } else {
                // Full light inside beamWidth, none outside cutOffAngle; VITRAL blends the two with a smooth step
                Vector3Dd direction = placement.withoutTranslation().multiply(vectorOf(node, "direction"));
                double cutOff = numberOf(node, "cutOffAngle");
                double beam = numberOf(node, "beamWidth");
                light = new SpotLight(position, position.add(direction), emission, 0.0,
                    Math.cos(beam < cutOff ? beam : cutOff), Math.cos(cutOff));
            }
        }
        light.setName(node.getDefName());
        light.setId((int)(scene.getLights().size()));
        scene.addLight(light);
    }

    private void importViewpoint(WrlNode node, Matrix4x4d placement)
    {
        WrlFieldValue orientation = node.getValue("orientation");
        Camera camera = new Camera();
        WrlCameraMapping.applyViewpoint(vectorOf(node, "position"),
            new Vector3Dd(orientation.getNumber(0), orientation.getNumber(1), orientation.getNumber(2)),
            orientation.getNumber(3), numberOf(node, "fieldOfView"), placement, camera);
        WrlFieldValue description = node.getValue("description");
        camera.setName(node.hasDefName() ? node.getDefName() :
            (description.getStringCount() > 0 ? description.getString(0) : ""));
        scene.addCamera(camera);
    }

    /**
    The first Background is bound (4.6.10); VITRAL takes only one color
    */
    private void importBackground(WrlNode node)
    {
        if ( backgroundFound ) {
            return;
        }
        backgroundFound = true;
        WrlFieldValue sky = node.getValue("skyColor");
        if ( sky.getNumberCount() > 3 || node.getValue("groundColor").getNumberCount() > 0 ) {
            report(node, String.valueOf("the sky and ground gradients of Background give only the first sky color"));
        }
        Background background = importPanorama(node);
        if ( background == null ) {
            SimpleBackground color = new SimpleBackground();
            color.setColor(sky.getNumber(0), sky.getNumber(1), sky.getNumber(2));
            background = color;
        }
        scene.addBackground(background);
        scene.setActiveBackgroundIndex((int)(scene.getBackgrounds().size()) - 1);
    }

    /**
    The matrix of a Transform (6.52): T x C x R x SR x S x -SR x -C
    */
    private static Matrix4x4d transformOf(WrlNode transform)
    {
        WrlFieldValue rotation = transform.getValue("rotation");
        WrlFieldValue scaleOrientation = transform.getValue("scaleOrientation");
        Vector3Dd center = vectorOf(transform, "center");
        Matrix4x4d r = new Matrix4x4d().axisRotation(rotation.getNumber(3),
            rotation.getNumber(0), rotation.getNumber(1), rotation.getNumber(2));
        Matrix4x4d sr = new Matrix4x4d().axisRotation(scaleOrientation.getNumber(3),
            scaleOrientation.getNumber(0), scaleOrientation.getNumber(1), scaleOrientation.getNumber(2));
        return new Matrix4x4d().translation(vectorOf(transform, "translation"))
            .multiply(new Matrix4x4d().translation(center))
            .multiply(r)
            .multiply(sr)
            .multiply(new Matrix4x4d().scale(vectorOf(transform, "scale")))
            .multiply(sr.transpose())
            .multiply(new Matrix4x4d().translation(center.multiply(-1.0)));
    }

    private static Vector3Dd vectorOf(WrlNode node, String field)
    {
        WrlFieldValue value = node.getValue(field);
        if ( value.getNumberCount() < 3 ) {
            return new Vector3Dd(0, 0, 0);
        }
        return new Vector3Dd(value.getNumber(0), value.getNumber(1), value.getNumber(2));
    }

    private static ColorRgb colorOf(WrlNode node, String field, double factor)
    {
        Vector3Dd color = vectorOf(node, field);
        return new ColorRgb(color.x() * factor, color.y() * factor, color.z() * factor);
    }

    private static double numberOf(WrlNode node, String field)
    {
        WrlFieldValue value = node.getValue(field);
        return value.getNumberCount() > 0 ? value.getNumber(0) : 0.0;
    }

    private static WrlNode nodeOf(WrlNode node, String field)
    {
        WrlFieldValue value = node.getValue(field);
        return value.getNodeCount() > 0 ? value.getNode(0) : null;
    }

    /**
    Adds the bodies, lights, cameras, background and images of the
    document to the scene, which owns them.
    @param baseUrl the URL of the document, for the URLs it names
    @param provider gives the files and images the document names; may be
    nullptr: then they are reported and left out
    @param diagnostics where losses and problems are added; may be nullptr
    */
    public static void importScene(WrlDocument document, String baseUrl, WrlResourceProvider provider, SimpleScene scene, ArrayList<WrlDiagnostic> diagnostics)
    {
        WrlDocument expanded = WrlPrototypeExpander.expand(document, baseUrl, provider, diagnostics);
        WrlSceneImporter importer = new WrlSceneImporter(scene, diagnostics, provider, baseUrl);
        ArrayList<WrlNode> roots = expanded.getRootNodes();
        for ( int i = 0; i < roots.size(); i++ ) {
            importer.importNode(roots.get(i), getYUpToZUp(), true);
        }
    }

    /**
    From VRML coordinates (Y up) to VITRAL ones (Z up): +90 degrees about X
    */
    public static Matrix4x4d getYUpToZUp()
    {
        return new Matrix4x4d().axisRotation(Math.PI / 2.0, new Vector3Dd(1, 0, 0));
    }


}
