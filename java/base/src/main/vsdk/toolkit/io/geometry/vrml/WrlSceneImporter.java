//= Field values ==============================================================
//= Scene graph ===============================================================
//= Shapes ====================================================================
//= Lights, viewpoints, background ============================================

package vsdk.toolkit.io.geometry.vrml;

import java.io.IOException;
import java.util.ArrayList;
import java.util.IdentityHashMap;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.background.Background;
import vsdk.toolkit.environment.background.CubeMapBackground;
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
Background the background: a `CubeMapBackground` when its six panorama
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

    /// BORROW: scene of the caller, which owns what is imported; must outlive this importer.
    private SimpleScene sceneRef;

    /// BORROW: list of the caller, where the problems are added; may be null.
    private ArrayList<WrlDiagnostic> diagnosticsRef;

    /// BORROW: provider of the caller, or null; must outlive this importer.
    private WrlResourceProvider providerRef;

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
    /// OWN: the elements belong to this object; released with it.
    private ArrayList<WrlDocument> inlineDocuments;

    /**
    The line of the outermost Inline being imported, where what happens inside it is reported
    */
    private int inlineLine;

    /// BORROW: elements owned by the scene; null for a geometry that is not imported.
    private IdentityHashMap<WrlNode, Geometry> geometries;

    /// BORROW: elements owned by the scene; null for an image that is not imported.
    private IdentityHashMap<WrlNode, Image> images;

    private boolean backgroundFound;

    /// BORROW: `inSceneRef`: scene of the caller, which owns what is imported; must outlive this
    /// importer.
    /// BORROW: `inDiagnosticsRef`: list of the caller, where the problems are added; may be null.
    /// BORROW: `inProviderRef`: provider of the caller, or null; must outlive this importer.
    private WrlSceneImporter(SimpleScene inSceneRef, ArrayList<WrlDiagnostic> inDiagnosticsRef, WrlResourceProvider inProviderRef, String inBaseUrl)
    {
        this.sceneRef = inSceneRef;
        this.diagnosticsRef = inDiagnosticsRef;
        this.providerRef = inProviderRef;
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
    /// BORROW: `nodeRef`: valid during the call.
    private void report(WrlNode nodeRef, String message)
    {
        if ( diagnosticsRef == null ) {
            return;
        }
        if ( inlineUrls.size() > 1 ) {
            diagnosticsRef.add(new WrlDiagnostic(WrlDiagnosticSeverity.WRL_WARNING, inlineLine, String.valueOf("in \"") + baseUrl + "\", line " +
                String.valueOf(nodeRef.getLine()) + ": " + message));
        } else {
            diagnosticsRef.add(new WrlDiagnostic(WrlDiagnosticSeverity.WRL_WARNING, nodeRef.getLine(), message));
        }
    }

    /// BORROW: `nodeRef`: valid during the call.
    private void importNode(WrlNode nodeRef, Matrix4x4d placement, boolean topLevel)
    {
        String type = nodeRef.getTypeName();
        if ( type.equals("Transform") ) {
            importChildren(nodeRef, "children", placement.multiply(transformOf(nodeRef)));
        } else if ( type.equals("Group") || type.equals("Anchor") || type.equals("Collision") ) {
            importChildren(nodeRef, "children", placement);
        } else if ( type.equals("Billboard") ) {
            report(nodeRef, String.valueOf("Billboard keeps its children in their initial orientation"));
            importChildren(nodeRef, "children", placement);
        } else if ( type.equals("Switch") ) {
            WrlFieldValue choices = nodeRef.getValue("choice");
            int which = (int)(numberOf(nodeRef, "whichChoice"));
            if ( which >= 0 && which < choices.getNodeCount() ) {
                importNode(choices.getNode(which), placement, false);
            }
        } else if ( type.equals("LOD") ) {
            WrlFieldValue levels = nodeRef.getValue("level");
            if ( levels.getNodeCount() > 0 ) {
                importNode(levels.getNode(0), placement, false);
            }
            if ( levels.getNodeCount() > 1 ) {
                report(nodeRef, String.valueOf("LOD gives only its most detailed level"));
            }
        } else if ( type.equals("Shape") ) {
            importShape(nodeRef, placement);
        } else if ( type.equals("PointLight") || type.equals("SpotLight") || type.equals("DirectionalLight") ) {
            importLight(nodeRef, placement, topLevel);
        } else if ( type.equals("Viewpoint") ) {
            importViewpoint(nodeRef, placement);
        } else if ( type.equals("Background") ) {
            importBackground(nodeRef);
        } else if ( type.equals("Inline") ) {
            importInline(nodeRef, placement);
        } else if ( type.equals("Fog") ) {
            report(nodeRef, String.valueOf("Fog has no VITRAL equivalent and is left out"));
        } else if ( type.equals("Sound") ) {
            report(nodeRef, String.valueOf("Sound is left out"));
        }
        // Sensors, interpolators, scripts, WorldInfo and NavigationInfo have no effect on the scene
    }

    /// BORROW: `nodeRef`: valid during the call.
    private void importChildren(WrlNode nodeRef, String field, Matrix4x4d placement)
    {
        WrlFieldValue children = nodeRef.getValue(field);
        for ( int i = 0; i < children.getNodeCount(); i++ ) {
            importNode(children.getNode(i), placement, false);
        }
    }

    /**
    The first of the URLs that the provider opens is read, expanded and
    imported in place of the Inline (6.25). Its problems are reported on the
    line of the Inline, with their own line in the inlined file
    */
    /// BORROW: `nodeRef`: valid during the call.
    private void importInline(WrlNode nodeRef, Matrix4x4d placement)
    {
        WrlFieldValue urls = nodeRef.getValue("url");
        if ( providerRef == null ) {
            report(nodeRef, String.valueOf("Inline is left out: there is no resource provider"));
            return;
        }
        boolean unreadable = false;
        for ( int i = 0; i < urls.getStringCount(); i++ ) {
            String url = WrlResourceProvider.resolve(urls.getString(i), baseUrl);
            if ( isBeingInlined(url) ) {
                report(nodeRef, String.valueOf("Inline \"") + url + "\" includes itself and is left out");
                return;
            }
            if ( inlineUrls.size() > MAXIMUM_INLINE_DEPTH ) {
                report(nodeRef, String.valueOf("Inline \"") + url + "\" is nested too deep and is left out");
                return;
            }
            /// OWN: closed and used only in this method after the read.
            PersistenceElement source = providerRef.open(url);
            if ( source == null ) {
                continue;
            }
            ArrayList<WrlDiagnostic> found = new ArrayList<WrlDiagnostic>();
            /// OWN: used only in this method; released at its end.
            WrlDocument document = ReaderWrl.readDocument(source, found);
            try {
                source.close();
            }
            catch ( IOException e ) {
                // The document is read already
            }
            /// OWN: handed to list `inlineDocuments`.
            WrlDocument expanded = null;
            if ( document != null && !ReaderWrl.hasErrors(found) ) {
                expanded = WrlPrototypeExpander.expand(document, url, providerRef, found);
            }
            if ( expanded == null ) {
                // As a missing file: the next URL is tried (4.5.2)
                String reason = "";
                for ( int j = 0; j < found.size() && reason.isEmpty(); j++ ) {
                    if ( found.get(j).isError() ) {
                        reason = found.get(j).toString();
                    }
                }
                report(nodeRef, String.valueOf("Inline \"") + url + "\" is not read as VRML 97 (" + reason + ")");
                unreadable = true;
                continue;
            }
            for ( int j = 0; j < found.size(); j++ ) {
                report(nodeRef, String.valueOf("in Inline \"") + url + "\", " + found.get(j).toString());
            }
            inlineDocuments.add(expanded);
            if ( inlineUrls.size() == 1 ) {
                inlineLine = nodeRef.getLine();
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
        report(nodeRef, String.valueOf(unreadable ? "Inline is left out: none of its URLs can be read" :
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

    /// BORROW: `shapeRef`: valid during the call.
    private void importShape(WrlNode shapeRef, Matrix4x4d placement)
    {
        /// BORROW: result of `WrlSceneImporter.nodeOf`; valid in this method.
        WrlNode geometryNodeRef = nodeOf(shapeRef, "geometry");
        if ( geometryNodeRef == null ) {
            return;
        }
        Matrix4x4d[] localOut = {new Matrix4x4d()};
        /// BORROW: result of `importGeometry`; valid in this method.
        Geometry geometryRef = importGeometry(geometryNodeRef, localOut);
        Matrix4x4d local = localOut[0];
        if ( geometryRef == null ) {
            return;
        }
        /// BORROW: image owned by the scene, or null.
        Image textureRef = importTexture(shapeRef);
        boolean faceSet = geometryNodeRef.getTypeName().equals("IndexedFaceSet");
        if ( textureRef != null && faceSet && nodeOf(geometryNodeRef, "texCoord") == null ) {
            report(geometryNodeRef, String.valueOf("IndexedFaceSet without texCoord has no texture coordinates: "
                + "VRML's default mapping is not generated yet"));
        } else if ( textureRef != null && (geometryNodeRef.getTypeName().equals("Box") ||
                    geometryNodeRef.getTypeName().equals("Cone") || geometryNodeRef.getTypeName().equals("Cylinder")) ) {
            report(geometryNodeRef, geometryNodeRef.getTypeName() +
                " takes its texture with VITRAL's texture coordinates, which differ from VRML's");
        }

        /// OWN: handed to list `simpleBodies`, used only in this method.
        SimpleBody body = new SimpleBody();
        Matrix4x4d forward = placement.multiply(local);
        // A zero scale in VRML is legal, and makes the shape vanish
        if ( !forward.isInvertible() ||
             body.setAffinePlacement(forward, affineInverse(forward)) != AffinePlacementStatus.Valid ) {
            report(shapeRef, String.valueOf("the Shape has a singular placement and is left out"));
            return;
        }
        body.setGeometryReference(geometryRef);
        body.setName(shapeRef.hasDefName() ? shapeRef.getDefName() : geometryNodeRef.getDefName());
        boolean unlit = geometryNodeRef.getTypeName().equals("IndexedLineSet") || geometryNodeRef.getTypeName().equals("PointSet");
        body.setMaterial(new SimpleMaterial(importMaterial(shapeRef, textureRef != null, unlit)));
        if ( textureRef != null ) {
            body.setTextureReference(textureRef);
        }
        sceneRef.addBody(body);
    }

    /**
    The geometry of a geometry node, given to the scene once per node; `localRef` takes it from the
    VITRAL primitive to the VRML one (axis and texture conventions)
    */
    /// ARENA: `nodeRef`: node of the expanded document; also a key of the geometry map during the
    /// import.
    /// BORROW: `localRef`: valid during the call.
    /// BORROW (return): geometry of the scene, the same for each call with a node; may be null.
    private Geometry importGeometry(WrlNode nodeRef, Matrix4x4d[] localRef)
    {
        String type = nodeRef.getTypeName();
        // Java port note: a node whose geometry is not imported maps to null,
        // so the key, not the value, tells it was already seen
        boolean known = geometries.containsKey(nodeRef);
        /// OWN: new geometry handed to the scene, or a known one, which the scene holds already.
        Geometry geometry = geometries.get(nodeRef);
        if ( type.equals("Sphere") ) {
            // VITRAL's poles are on Z and VRML's on Y; VITRAL's meridians start at +X and VRML's at -Z,
            // which is a quarter turn about the poles
            localRef[0] = new Matrix4x4d().axisRotation(-Math.PI / 2.0, new Vector3Dd(1, 0, 0))
                .multiply(new Matrix4x4d().axisRotation(Math.PI / 2.0, new Vector3Dd(0, 0, 1)));
            if ( geometry == null ) {
                geometry = new Sphere(numberOf(nodeRef, "radius"));
            }
        } else if ( type.equals("Box") ) {
            localRef[0] = new Matrix4x4d();
            if ( geometry == null ) {
                geometry = new Box(vectorOf(nodeRef, "size"));
            }
        } else if ( type.equals("Cylinder") || type.equals("Cone") ) {
            boolean cylinder = type.equals("Cylinder");
            double height = numberOf(nodeRef, "height");
            // VITRAL's Cone stands on z = 0 along +Z; VRML's is centred on the origin along +Y
            localRef[0] = new Matrix4x4d().axisRotation(-Math.PI / 2.0, new Vector3Dd(1, 0, 0))
                .multiply(new Matrix4x4d().translation(0, 0, -height / 2.0));
            if ( geometry == null ) {
                double bottom = numberOf(nodeRef, cylinder ? "radius" : "bottomRadius");
                // VRML's bottom is at -h/2, which the placement takes to VITRAL's z = 0; a cone has no top
                geometry = new Cone(bottom, cylinder ? bottom : 0.0, height, nodeRef.getValue("side").getBoolean(),
                    nodeRef.getValue("bottom").getBoolean(), cylinder && nodeRef.getValue("top").getBoolean());
            }
        } else if ( type.equals("IndexedFaceSet") || type.equals("ElevationGrid") || type.equals("Extrusion") ||
                    type.equals("IndexedLineSet") || type.equals("PointSet") ) {
            localRef[0] = new Matrix4x4d();
            if ( !known ) {
                ArrayList<String> losses = new ArrayList<String>();
                if ( type.equals("IndexedFaceSet") ) {
                    geometry = _WrlGeometryNodeImporter.importFaceSet(nodeRef, losses);
                } else if ( type.equals("ElevationGrid") ) {
                    geometry = _WrlGeometryNodeImporter.importElevationGrid(nodeRef, losses);
                } else if ( type.equals("IndexedLineSet") ) {
                    geometry = _WrlGeometryNodeImporter.importLineSet(nodeRef, losses);
                } else if ( type.equals("PointSet") ) {
                    geometry = _WrlGeometryNodeImporter.importPointSet(nodeRef, losses);
                } else {
                    geometry = _WrlGeometryNodeImporter.importExtrusion(nodeRef, losses);
                }
                for ( int i = 0; i < losses.size(); i++ ) {
                    report(nodeRef, losses.get(i));
                }
                if ( geometry == null ) {
                    geometries.put(nodeRef, null);
                    return null;
                }
            }
        } else {
            if ( !known ) {
                report(nodeRef, type + " is not imported yet");
                geometries.put(nodeRef, null);
            }
            return null;
        }
        if ( !known ) {
            sceneRef.addGeometry(geometry);
            geometries.put(nodeRef, geometry);
        }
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
    /// BORROW: `shapeRef`: valid during the call.
    private SimpleMaterial importMaterial(WrlNode shapeRef, boolean textured, boolean unlit)
    {
        /// BORROW: result of `WrlSceneImporter.nodeOf`; valid in this method.
        WrlNode appearanceRef = nodeOf(shapeRef, "appearance");
        /// BORROW: result of `WrlSceneImporter.nodeOf`; valid in this method.
        WrlNode materialRef = appearanceRef == null ? null : nodeOf(appearanceRef, "material");
        if ( materialRef == null ) {
            if ( textured ) {
                report(shapeRef, String.valueOf("an unlit texture is imported as a lit diffuse one"));
                return new SimpleMaterial();
            }
            ColorRgb black = new ColorRgb(0, 0, 0);
            return new SimpleMaterial().withAmbient(black).withDiffuse(black).withSpecular(black)
                .withEmission(new ColorRgb(1, 1, 1));
        }
        double transparency = numberOf(materialRef, "transparency");
        if ( unlit ) {
            ColorRgb black = new ColorRgb(0, 0, 0);
            return new SimpleMaterial().withName(materialRef.getDefName()).withAmbient(black).withDiffuse(black)
                .withSpecular(black).withEmission(colorOf(materialRef, "emissiveColor", 1.0))
                .withOpacity(1.0 - transparency);
        }
        return new SimpleMaterial()
            .withName(materialRef.getDefName())
            .withAmbient(colorOf(materialRef, "diffuseColor", numberOf(materialRef, "ambientIntensity")))
            .withDiffuse(colorOf(materialRef, "diffuseColor", 1.0))
            .withSpecular(colorOf(materialRef, "specularColor", 1.0))
            .withEmission(colorOf(materialRef, "emissiveColor", 1.0))
            .withPhongExponent(numberOf(materialRef, "shininess") * 128.0)
            .withOpacity(1.0 - transparency);
    }

    /**
    The texture of a Shape, once per texture node and owned by the scene;
    nullptr if none can be had. `images` also marks the TextureTransforms
    already reported
    */
    /// BORROW: `shapeRef`: valid during the call.
    /// BORROW (return): image owned by the scene, or null.
    private Image importTexture(WrlNode shapeRef)
    {
        /// BORROW: result of `WrlSceneImporter.nodeOf`; valid in this method.
        WrlNode appearanceRef = nodeOf(shapeRef, "appearance");
        if ( appearanceRef == null ) {
            return null;
        }
        /// BORROW: result of `WrlSceneImporter.nodeOf`; valid in this method.
        WrlNode textureRef = nodeOf(appearanceRef, "texture");
        /// BORROW: result of `WrlSceneImporter.nodeOf`; valid in this method.
        WrlNode transformRef = nodeOf(appearanceRef, "textureTransform");
        if ( transformRef != null && !images.containsKey(transformRef) ) {
            images.put(transformRef, null);
            report(transformRef, String.valueOf("TextureTransform is not applied"));
        }
        if ( textureRef == null ) {
            return null;
        }
        if ( images.containsKey(textureRef) ) {
            return images.get(textureRef);
        }
        images.put(textureRef, null);
        if ( !textureRef.getValue("repeatS").getBoolean() || !textureRef.getValue("repeatT").getBoolean() ) {
            report(textureRef, String.valueOf("texture clamping (repeatS or repeatT FALSE) is not applied"));
        }
        if ( textureRef.getTypeName().equals("ImageTexture") ) {
            /// OWN: handed to list `images`, returned to the caller.
            Image image = readImage(textureRef.getValue("url"));
            if ( image == null ) {
                report(textureRef, String.valueOf("the image of ImageTexture can not be read") +
                    (providerRef == null ? String.valueOf(": there is no resource provider") : ""));
                return null;
            }
            // As decoded: VITRAL images have their top row first, and the
            // shaders sample row 0 at v = 1, the top of a VRML texture
            sceneRef.addImage(image);
            images.put(textureRef, image);
            return image;
        }
        if ( !textureRef.getTypeName().equals("PixelTexture") ) {
            report(textureRef, textureRef.getTypeName() + " is not decoded");
            return null;
        }

        // SFImage (5.5): width, height, components, then pixels from the lower
        // left corner, row by row; VITRAL images have their top row first
        WrlFieldValue value = textureRef.getValue("image");
        int width = (int)(value.getNumber(0));
        int height = (int)(value.getNumber(1));
        int components = (int)(value.getNumber(2));
        if ( width <= 0 || height <= 0 || components <= 0 ) {
            return null;
        }
        boolean alpha = components == 2 || components == 4;
        /// OWN: handed to list `images`, returned to the caller.
        RGBImageUncompressed rgb = alpha ? null : new RGBImageUncompressed();
        /// OWN: handed to list `images`, returned to the caller.
        RGBAImageUncompressed rgba = alpha ? new RGBAImageUncompressed() : null;
        /// OWN: handed to list `images`, returned to the caller.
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
        sceneRef.addImage(image);
        images.put(textureRef, image);
        return image;
    }

    /**
    The first image that the provider gives for the URLs, as decoded; nullptr when none
    */
    /// OWN (return): new image, or null when none can be read; the caller holds it.
    private Image readImage(WrlFieldValue urls)
    {
        if ( providerRef == null ) {
            return null;
        }
        for ( int i = 0; i < urls.getStringCount(); i++ ) {
            /// OWN: used only in this method, returned to the caller.
            Image image = providerRef.readImage(WrlResourceProvider.resolve(urls.getString(i), baseUrl));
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
    /// BORROW: `nodeRef`: valid during the call.
    /// OWN (return): new background, or null; the caller gives it to the scene; its images belong
    /// to the scene.
    private Background importPanorama(WrlNode nodeRef)
    {
        // In the order of the CubeMapBackground constructor: front, right, back, left, down, up
        /// BORROW: constant.
        String[] urlsRef = { "frontUrl", "rightUrl", "backUrl", "leftUrl", "bottomUrl", "topUrl" };
        int given = 0;
        for ( int i = 0; i < 6; i++ ) {
            given += nodeRef.getValue(urlsRef[i]).getStringCount() > 0 ? 1 : 0;
        }
        if ( given == 0 ) {
            return null;
        }
        if ( given < 6 ) {
            report(nodeRef, String.valueOf("a Background panorama with fewer than six images is left out"));
            return null;
        }
        /// OWN: ownership of the images passes to the scene with `addImage`; released here if one
        /// can not be read.
        RGBAImageUncompressed[] faces = new RGBAImageUncompressed[6];
        for ( int i = 0; i < 6; i++ ) {
            /// OWN: used only in this method, returned to the caller.
            Image image = readImage(nodeRef.getValue(urlsRef[i]));
            if ( image == null ) {
                report(nodeRef, String.valueOf("the Background panorama is left out: its ") + urlsRef[i] +
                    " image can not be read" +
                    (providerRef == null ? String.valueOf(" (there is no resource provider)") : ""));
                return null;
            }
            faces[i] = withAlpha(image);
        }
        for ( int i = 0; i < 6; i++ ) {
            sceneRef.addImage(faces[i]);
        }
        // The camera is only kept by the cube map; getActiveCamera does not check for an empty list
        /// BORROW: result of `SimpleScene.getActiveCamera`; valid in this method.
        Camera cameraRef = sceneRef.getCameras().isEmpty() ? null : sceneRef.getActiveCamera();
        return new CubeMapBackground(cameraRef, faces[0], faces[1], faces[2], faces[3], faces[4], faces[5]);
    }

    /**
    The image with an alpha channel: itself, or an opaque copy that replaces it (deleted)
    */
    /// OWN: `image`: ownership passes to this method, which returns it or releases it after the
    /// copy.
    /// OWN (return): the image given or its new copy; the caller owns it.
    private static RGBAImageUncompressed withAlpha(Image image)
    {
        /// OWN: the same image or its new copy; returned to the caller, which owns it.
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
                rgba.putPixel(x, y, pixel.getR(), pixel.getG(), pixel.getB(), (byte)(255));
            }
        }
        return rgba;
    }

    /// BORROW: `nodeRef`: valid during the call.
    private void importLight(WrlNode nodeRef, Matrix4x4d placement, boolean topLevel)
    {
        if ( !nodeRef.getValue("on").getBoolean() ) {
            return;
        }
        ColorRgb emission = colorOf(nodeRef, "color", numberOf(nodeRef, "intensity"));
        if ( numberOf(nodeRef, "ambientIntensity") > 0.0 ) {
            report(nodeRef, String.valueOf("the ambientIntensity of a light is left out"));
        }
        /// OWN: handed to list `lights`.
        Light light = null;
        String type = nodeRef.getTypeName();
        if ( type.equals("DirectionalLight") ) {
            if ( !topLevel ) {
                report(nodeRef, String.valueOf("DirectionalLight lights the whole scene, not only its siblings"));
            }
            Vector3Dd direction = placement.withoutTranslation().multiply(vectorOf(nodeRef, "direction")).normalized();
            light = new DirectionalLight(direction, emission);
        } else {
            Vector3Dd attenuation = vectorOf(nodeRef, "attenuation");
            if ( attenuation.x() != 1.0 || attenuation.y() != 0.0 || attenuation.z() != 0.0 ) {
                report(nodeRef, String.valueOf("the attenuation of a light is left out"));
            }
            Vector3Dd position = placement.multiply(vectorOf(nodeRef, "location"));
            if ( type.equals("PointLight") ) {
                light = new PointLight(position, emission);
            } else {
                // Full light inside beamWidth, none outside cutOffAngle; VITRAL blends the two with a smooth step
                Vector3Dd direction = placement.withoutTranslation().multiply(vectorOf(nodeRef, "direction"));
                double cutOff = numberOf(nodeRef, "cutOffAngle");
                double beam = numberOf(nodeRef, "beamWidth");
                light = new SpotLight(position, position.add(direction), emission, 0.0,
                    Math.cos(beam < cutOff ? beam : cutOff), Math.cos(cutOff));
            }
        }
        light.setName(nodeRef.getDefName());
        light.setId((int)(sceneRef.getLights().size()));
        sceneRef.addLight(light);
    }

    /// BORROW: `nodeRef`: valid during the call.
    private void importViewpoint(WrlNode nodeRef, Matrix4x4d placement)
    {
        WrlFieldValue orientation = nodeRef.getValue("orientation");
        /// OWN: handed to list `cameras`.
        Camera camera = new Camera();
        WrlCameraMapping.applyViewpoint(vectorOf(nodeRef, "position"),
            new Vector3Dd(orientation.getNumber(0), orientation.getNumber(1), orientation.getNumber(2)),
            orientation.getNumber(3), numberOf(nodeRef, "fieldOfView"), placement, camera);
        WrlFieldValue description = nodeRef.getValue("description");
        camera.setName(nodeRef.hasDefName() ? nodeRef.getDefName() :
            (description.getStringCount() > 0 ? description.getString(0) : ""));
        sceneRef.addCamera(camera);
    }

    /**
    The first Background is bound (4.6.10); VITRAL takes only one color
    */
    /// BORROW: `nodeRef`: valid during the call.
    private void importBackground(WrlNode nodeRef)
    {
        if ( backgroundFound ) {
            return;
        }
        backgroundFound = true;
        WrlFieldValue sky = nodeRef.getValue("skyColor");
        if ( sky.getNumberCount() > 3 || nodeRef.getValue("groundColor").getNumberCount() > 0 ) {
            report(nodeRef, String.valueOf("the sky and ground gradients of Background give only the first sky color"));
        }
        /// OWN: handed to list `backgrounds`.
        Background background = importPanorama(nodeRef);
        if ( background == null ) {
            /// OWN: handed to list `backgrounds`.
            SimpleBackground color = new SimpleBackground();
            color.setColor(sky.getNumber(0), sky.getNumber(1), sky.getNumber(2));
            background = color;
        }
        sceneRef.addBackground(background);
        sceneRef.setActiveBackgroundIndex((int)(sceneRef.getBackgrounds().size()) - 1);
    }

    /**
    The matrix of a Transform (6.52): T x C x R x SR x S x -SR x -C
    */
    /// BORROW: `transformRef`: valid during the call.
    private static Matrix4x4d transformOf(WrlNode transformRef)
    {
        WrlFieldValue rotation = transformRef.getValue("rotation");
        WrlFieldValue scaleOrientation = transformRef.getValue("scaleOrientation");
        Vector3Dd center = vectorOf(transformRef, "center");
        Matrix4x4d r = new Matrix4x4d().axisRotation(rotation.getNumber(3),
            rotation.getNumber(0), rotation.getNumber(1), rotation.getNumber(2));
        Matrix4x4d sr = new Matrix4x4d().axisRotation(scaleOrientation.getNumber(3),
            scaleOrientation.getNumber(0), scaleOrientation.getNumber(1), scaleOrientation.getNumber(2));
        return new Matrix4x4d().translation(vectorOf(transformRef, "translation"))
            .multiply(new Matrix4x4d().translation(center))
            .multiply(r)
            .multiply(sr)
            .multiply(new Matrix4x4d().scale(vectorOf(transformRef, "scale")))
            .multiply(sr.transpose())
            .multiply(new Matrix4x4d().translation(center.multiply(-1.0)));
    }

    /// BORROW: `nodeRef`: valid during the call.
    private static Vector3Dd vectorOf(WrlNode nodeRef, String field)
    {
        WrlFieldValue value = nodeRef.getValue(field);
        if ( value.getNumberCount() < 3 ) {
            return new Vector3Dd(0, 0, 0);
        }
        return new Vector3Dd(value.getNumber(0), value.getNumber(1), value.getNumber(2));
    }

    /// BORROW: `nodeRef`: valid during the call.
    private static ColorRgb colorOf(WrlNode nodeRef, String field, double factor)
    {
        Vector3Dd color = vectorOf(nodeRef, field);
        return new ColorRgb(color.x() * factor, color.y() * factor, color.z() * factor);
    }

    /// BORROW: `nodeRef`: valid during the call.
    private static double numberOf(WrlNode nodeRef, String field)
    {
        WrlFieldValue value = nodeRef.getValue(field);
        return value.getNumberCount() > 0 ? value.getNumber(0) : 0.0;
    }

    /// BORROW: `nodeRef`: valid during the call.
    /// ARENA (return): node of the document tables; released with its `WrlDocument`; may be null.
    private static WrlNode nodeOf(WrlNode nodeRef, String field)
    {
        WrlFieldValue value = nodeRef.getValue(field);
        return value.getNodeCount() > 0 ? value.getNode(0) : null;
    }

    /**
    Adds the bodies, lights, cameras, background and images of the
    document to the scene, which owns them.
    @param baseUrl the URL of the document, for the URLs it names
    @param providerRef gives the files and images the document names; may be
    nullptr: then they are reported and left out
    @param diagnosticsRef where losses and problems are added; may be nullptr
    */
    /// BORROW: `providerRef`: provider of the caller, or null; valid during the import.
    /// BORROW: `sceneRef`: scene of the caller, which receives the imported elements; valid during
    /// the import.
    /// BORROW: `diagnosticsRef`: list of the caller, where the problems are added; may be null.
    public static void importScene(WrlDocument document, String baseUrl, WrlResourceProvider providerRef, SimpleScene sceneRef, ArrayList<WrlDiagnostic> diagnosticsRef)
    {
        /// OWN: used only in this method; released at its end.
        WrlDocument expanded = WrlPrototypeExpander.expand(document, baseUrl, providerRef, diagnosticsRef);
        WrlSceneImporter importer = new WrlSceneImporter(sceneRef, diagnosticsRef, providerRef, baseUrl);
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
