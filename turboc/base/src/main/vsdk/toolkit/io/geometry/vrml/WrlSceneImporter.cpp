#include "vsdk/toolkit/common/VSDK.h"
#include <math.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/background/CubemapBackground.h"
#include "vsdk/toolkit/environment/background/SimpleBackground.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/light/DirectionalLight.h"
#include "vsdk/toolkit/environment/light/PointLight.h"
#include "vsdk/toolkit/environment/light/SpotLight.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/io/geometry/vrml/ReaderWrl.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlCameraMapping.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlPrototypeExpander.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlSceneImporter.h"
#include "vsdk/toolkit/io/geometry/vrml/_WrlGeometryNodeImporter.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBAPixel.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"

WrlSceneImporter::WrlSceneImporter(
    SimpleScene *inSceneRef, ArrayList<WrlDiagnostic> *inDiagnosticsRef, WrlResourceProvider *inProviderRef,
    const String &inBaseUrl):
    sceneRef(inSceneRef),
    diagnosticsRef(inDiagnosticsRef),
    providerRef(inProviderRef),
    baseUrl(inBaseUrl),
    inlineUrls(),
    inlineDocuments(),
    inlineLine(0),
    geometries(),
    images(),
    backgroundFound(FALSE)
{
    inlineUrls.add(inBaseUrl);
}

WrlSceneImporter::~WrlSceneImporter()
{
    for ( long i = 0; i < inlineDocuments.size(); i++ ) {
        delete inlineDocuments.get(i);
    }
}

Matrix4x4d
WrlSceneImporter::getYUpToZUp()
{
    return Matrix4x4d().axisRotation(M_PI / 2.0, Vector3Dd(1, 0, 0));
}

void
WrlSceneImporter::importScene(
    const WrlDocument &document,
    const String &baseUrl,
    WrlResourceProvider *providerRef,
    SimpleScene *sceneRef,
    ArrayList<WrlDiagnostic> *diagnosticsRef)
{
    /// OWN: deleted in this function.
    WrlDocument *expanded = WrlPrototypeExpander::expand(document, baseUrl, providerRef, diagnosticsRef);
    WrlSceneImporter importer(sceneRef, diagnosticsRef, providerRef, baseUrl);
    ArrayList<const WrlNode *> roots = expanded->getRootNodes();
    for ( long i = 0; i < roots.size(); i++ ) {
        importer.importNode(roots.get(i), getYUpToZUp(), TRUE);
    }
    delete expanded;
}

/// Inside an Inline, on the line of the outermost Inline, with the file and line of the node
void
WrlSceneImporter::report(const WrlNode *nodeRef, const String &message)
{
    if ( diagnosticsRef == NULL ) {
        return;
    }
    if ( inlineUrls.size() > 1 ) {
        diagnosticsRef->add(WrlDiagnostic(WRL_WARNING, inlineLine, String("in \"") + baseUrl + "\", line " +
            String::valueOf(nodeRef->getLine()) + ": " + message));
    } else {
        diagnosticsRef->add(WrlDiagnostic(WRL_WARNING, nodeRef->getLine(), message));
    }
}

//= Field values ==============================================================

Vector3Dd
WrlSceneImporter::vectorOf(const WrlNode *nodeRef, const char *fieldRef)
{
    WrlFieldValue value = nodeRef->getValue(fieldRef);
    if ( value.getNumberCount() < 3 ) {
        return Vector3Dd(0, 0, 0);
    }
    return Vector3Dd(value.getNumber(0), value.getNumber(1), value.getNumber(2));
}

ColorRgb
WrlSceneImporter::colorOf(const WrlNode *nodeRef, const char *fieldRef, double factor)
{
    Vector3Dd color = vectorOf(nodeRef, fieldRef);
    return ColorRgb(color.x() * factor, color.y() * factor, color.z() * factor);
}

double
WrlSceneImporter::numberOf(const WrlNode *nodeRef, const char *fieldRef)
{
    WrlFieldValue value = nodeRef->getValue(fieldRef);
    return value.getNumberCount() > 0 ? value.getNumber(0) : 0.0;
}

const WrlNode *
WrlSceneImporter::nodeOf(const WrlNode *nodeRef, const char *fieldRef)
{
    WrlFieldValue value = nodeRef->getValue(fieldRef);
    return value.getNodeCount() > 0 ? value.getNode(0) : NULL;
}

/// The matrix of a Transform (6.52): T x C x R x SR x S x -SR x -C
Matrix4x4d
WrlSceneImporter::transformOf(const WrlNode *transformRef)
{
    WrlFieldValue rotation = transformRef->getValue("rotation");
    WrlFieldValue scaleOrientation = transformRef->getValue("scaleOrientation");
    Vector3Dd center = vectorOf(transformRef, "center");
    Matrix4x4d r = Matrix4x4d().axisRotation(rotation.getNumber(3),
        rotation.getNumber(0), rotation.getNumber(1), rotation.getNumber(2));
    Matrix4x4d sr = Matrix4x4d().axisRotation(scaleOrientation.getNumber(3),
        scaleOrientation.getNumber(0), scaleOrientation.getNumber(1), scaleOrientation.getNumber(2));
    return Matrix4x4d().translation(vectorOf(transformRef, "translation"))
        .multiply(Matrix4x4d().translation(center))
        .multiply(r)
        .multiply(sr)
        .multiply(Matrix4x4d().scale(vectorOf(transformRef, "scale")))
        .multiply(sr.transpose())
        .multiply(Matrix4x4d().translation(center.multiply(-1.0)));
}

//= Scene graph ===============================================================

void
WrlSceneImporter::importChildren(const WrlNode *nodeRef, const char *fieldRef, const Matrix4x4d &placement)
{
    WrlFieldValue children = nodeRef->getValue(fieldRef);
    for ( int i = 0; i < children.getNodeCount(); i++ ) {
        importNode(children.getNode(i), placement, FALSE);
    }
}

void
WrlSceneImporter::importNode(const WrlNode *nodeRef, const Matrix4x4d &placement, BOOLEAN topLevel)
{
    const String &type = nodeRef->getTypeName();
    if ( type.equals("Transform") ) {
        importChildren(nodeRef, "children", placement.multiply(transformOf(nodeRef)));
    } else if ( type.equals("Group") || type.equals("Anchor") || type.equals("Collision") ) {
        importChildren(nodeRef, "children", placement);
    } else if ( type.equals("Billboard") ) {
        report(nodeRef, String("Billboard keeps its children in their initial orientation"));
        importChildren(nodeRef, "children", placement);
    } else if ( type.equals("Switch") ) {
        WrlFieldValue choices = nodeRef->getValue("choice");
        int which = ((int)(numberOf(nodeRef, "whichChoice")));
        if ( which >= 0 && which < choices.getNodeCount() ) {
            importNode(choices.getNode(which), placement, FALSE);
        }
    } else if ( type.equals("LOD") ) {
        WrlFieldValue levels = nodeRef->getValue("level");
        if ( levels.getNodeCount() > 0 ) {
            importNode(levels.getNode(0), placement, FALSE);
        }
        if ( levels.getNodeCount() > 1 ) {
            report(nodeRef, String("LOD gives only its most detailed level"));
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
        report(nodeRef, String("Fog has no VITRAL equivalent and is left out"));
    } else if ( type.equals("Sound") ) {
        report(nodeRef, String("Sound is left out"));
    }
    // Sensors, interpolators, scripts, WorldInfo and NavigationInfo have no effect on the scene
}

BOOLEAN
WrlSceneImporter::isBeingInlined(const String &url) const
{
    for ( long i = 0; i < inlineUrls.size(); i++ ) {
        if ( inlineUrls.get(i).equals(url) ) {
            return TRUE;
        }
    }
    return FALSE;
}

/**
The first of the URLs that the provider opens is read, expanded and
imported in place of the Inline (6.25). Its problems are reported on the
line of the Inline, with their own line in the inlined file
*/
void
WrlSceneImporter::importInline(const WrlNode *nodeRef, const Matrix4x4d &placement)
{
    WrlFieldValue urls = nodeRef->getValue("url");
    if ( providerRef == NULL ) {
        report(nodeRef, String("Inline is left out: there is no resource provider"));
        return;
    }
    BOOLEAN unreadable = FALSE;
    for ( int i = 0; i < urls.getStringCount(); i++ ) {
        String url = WrlResourceProvider::resolve(urls.getString(i), baseUrl);
        if ( isBeingInlined(url) ) {
            report(nodeRef, String("Inline \"") + url + "\" includes itself and is left out");
            return;
        }
        if ( inlineUrls.size() > MAXIMUM_INLINE_DEPTH ) {
            report(nodeRef, String("Inline \"") + url + "\" is nested too deep and is left out");
            return;
        }
        /// OWN: closed and deleted in this function after the read.
        PersistenceElement *source = providerRef->open(url);
        if ( source == NULL ) {
            continue;
        }
        ArrayList<WrlDiagnostic> found;
        /// OWN: deleted in this function.
        WrlDocument *document = ReaderWrl::readDocument(source, &found);
        source->close();
        delete source;
        /// OWN: handed to list `inlineDocuments`.
        WrlDocument *expanded = NULL;
        if ( document != NULL && !ReaderWrl::hasErrors(found) ) {
            expanded = WrlPrototypeExpander::expand(*document, url, providerRef, &found);
        }
        delete document;
        if ( expanded == NULL ) {
            // As a missing file: the next URL is tried (4.5.2)
            String reason;
            for ( long j = 0; j < found.size() && reason.isEmpty(); j++ ) {
                if ( found.get(j).isError() ) {
                    reason = found.get(j).toString();
                }
            }
            report(nodeRef, String("Inline \"") + url + "\" is not read as VRML 97 (" + reason + ")");
            unreadable = TRUE;
            continue;
        }
        long j;
        for ( j = 0; j < found.size(); j++ ) {
            report(nodeRef, String("in Inline \"") + url + "\", " + found.get(j).toString());
        }
        inlineDocuments.add(expanded);
        if ( inlineUrls.size() == 1 ) {
            inlineLine = nodeRef->getLine();
        }
        String outerUrl = baseUrl;
        baseUrl = url;
        inlineUrls.add(url);
        ArrayList<const WrlNode *> roots = expanded->getRootNodes();
        for ( j = 0; j < roots.size(); j++ ) {
            importNode(roots.get(j), placement, FALSE);
        }
        inlineUrls.remove(inlineUrls.size() - 1);
        baseUrl = outerUrl;
        return;
    }
    report(nodeRef, String(unreadable ? "Inline is left out: none of its URLs can be read" :
        "Inline is left out: none of its URLs can be opened"));
}

//= Shapes ====================================================================

void
WrlSceneImporter::importShape(const WrlNode *shapeRef, const Matrix4x4d &placement)
{
    /// BORROW: result of `WrlSceneImporter::nodeOf`; valid in this function; never deleted here.
    const WrlNode *geometryNodeRef = nodeOf(shapeRef, "geometry");
    if ( geometryNodeRef == NULL ) {
        return;
    }
    Matrix4x4d local;
    /// BORROW: result of `importGeometry`; valid in this function; never deleted here.
    Geometry *geometryRef = importGeometry(geometryNodeRef, &local);
    if ( geometryRef == NULL ) {
        return;
    }
    /// BORROW: image owned by the scene, or null; never deleted here.
    Image *textureRef = importTexture(shapeRef);
    BOOLEAN faceSet = geometryNodeRef->getTypeName().equals("IndexedFaceSet");
    if ( textureRef != NULL && faceSet && nodeOf(geometryNodeRef, "texCoord") == NULL ) {
        report(geometryNodeRef, String("IndexedFaceSet without texCoord has no texture coordinates: "
            "VRML's default mapping is not generated yet"));
    } else if ( textureRef != NULL && (geometryNodeRef->getTypeName().equals("Box") ||
                geometryNodeRef->getTypeName().equals("Cone") || geometryNodeRef->getTypeName().equals("Cylinder")) ) {
        report(geometryNodeRef, geometryNodeRef->getTypeName() +
            " takes its texture with VITRAL's texture coordinates, which differ from VRML's");
    }

    /// OWN: handed to list `simpleBodies`, deleted in this function.
    SimpleBody *body = new SimpleBody();
    Matrix4x4d forward = placement.multiply(local);
    // A zero scale in VRML is legal, and makes the shape vanish
    if ( !forward.isInvertible() ||
         body->setAffinePlacement(forward, affineInverse(forward)) != AffinePlacementStatus::Valid ) {
        report(shapeRef, String("the Shape has a singular placement and is left out"));
        delete body;
        return;
    }
    body->setGeometryReference(geometryRef);
    body->setName(shapeRef->hasDefName() ? shapeRef->getDefName() : geometryNodeRef->getDefName());
    BOOLEAN unlit = geometryNodeRef->getTypeName().equals("IndexedLineSet") || geometryNodeRef->getTypeName().equals("PointSet");
    body->setMaterial(new SimpleMaterial(importMaterial(shapeRef, textureRef != NULL, unlit)));
    if ( textureRef != NULL ) {
        body->setTextureReference(textureRef);
    }
    sceneRef->addBody(body);
}

Matrix4x4d
WrlSceneImporter::affineInverse(const Matrix4x4d &forward)
{
    Matrix4x4d inverse = forward.inverse();
    double values[4][4];
    for ( int row = 0; row < 4; row++ ) {
        for ( int column = 0; column < 4; column++ ) {
            values[row][column] = row < 3 ? inverse.get(row, column) : (column < 3 ? 0.0 : 1.0);
        }
    }
    return Matrix4x4d(values);
}

/**
The geometry of a geometry node, given to the scene once per node; `localRef` takes it from the
VITRAL primitive to the VRML one (axis and texture conventions)
*/
Geometry *
WrlSceneImporter::importGeometry(const WrlNode *nodeRef, Matrix4x4d *localRef)
{
    const String &type = nodeRef->getTypeName();
    /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
    Geometry *const *knownRef = geometries.get(nodeRef);
    /// OWN: new geometry handed to the scene; or a known one, which the scene already owns.
    Geometry *geometry = knownRef == NULL ? NULL : *knownRef;
    if ( type.equals("Sphere") ) {
        // VITRAL's poles are on Z and VRML's on Y; VITRAL's meridians start at +X and VRML's at -Z,
        // which is a quarter turn about the poles
        Matrix4x4d polesToY = Matrix4x4d().axisRotation(-M_PI / 2.0, Vector3Dd(1, 0, 0));
        Matrix4x4d meridians = Matrix4x4d().axisRotation(M_PI / 2.0, Vector3Dd(0, 0, 1));
        *localRef = polesToY.multiply(meridians);
        if ( geometry == NULL ) {
            double radius = numberOf(nodeRef, "radius");
            geometry = new Sphere(radius);
        }
    } else if ( type.equals("Box") ) {
        *localRef = Matrix4x4d();
        if ( geometry == NULL ) {
            Vector3Dd size = vectorOf(nodeRef, "size");
            geometry = new Box(size);
        }
    } else if ( type.equals("Cylinder") || type.equals("Cone") ) {
        BOOLEAN cylinder = type.equals("Cylinder");
        double height = numberOf(nodeRef, "height");
        // VITRAL's Cone stands on z = 0 along +Z; VRML's is centred on the origin along +Y
        Matrix4x4d axisToY = Matrix4x4d().axisRotation(-M_PI / 2.0, Vector3Dd(1, 0, 0));
        Matrix4x4d centred = Matrix4x4d().translation(0, 0, -height / 2.0);
        *localRef = axisToY.multiply(centred);
        if ( geometry == NULL ) {
            // One value per statement: gcc 2.7.2 dies (internal compiler
            // error) on the String temporaries of conditions and arguments
            /// BORROW: string constant; valid in this function; never deleted here.
            const char *radiusNameRef = cylinder ? "radius" : "bottomRadius";
            double bottom = numberOf(nodeRef, radiusNameRef);
            double top = cylinder ? bottom : 0.0;
            BOOLEAN side = nodeRef->getValue("side").getBoolean();
            BOOLEAN bottomCap = nodeRef->getValue("bottom").getBoolean();
            BOOLEAN topCap = FALSE;
            if ( cylinder ) {
                topCap = nodeRef->getValue("top").getBoolean();
            }
            // VRML's bottom is at -h/2, which the placement takes to VITRAL's z = 0; a cone has no top
            geometry = new Cone(bottom, top, height, side, bottomCap, topCap);
        }
    } else if ( type.equals("IndexedFaceSet") || type.equals("ElevationGrid") || type.equals("Extrusion") ||
                type.equals("IndexedLineSet") || type.equals("PointSet") ) {
        *localRef = Matrix4x4d();
        if ( knownRef == NULL ) {
            ArrayList<String> losses;
            if ( type.equals("IndexedFaceSet") ) {
                geometry = _WrlGeometryNodeImporter::importFaceSet(nodeRef, &losses);
            } else if ( type.equals("ElevationGrid") ) {
                geometry = _WrlGeometryNodeImporter::importElevationGrid(nodeRef, &losses);
            } else if ( type.equals("IndexedLineSet") ) {
                geometry = _WrlGeometryNodeImporter::importLineSet(nodeRef, &losses);
            } else if ( type.equals("PointSet") ) {
                geometry = _WrlGeometryNodeImporter::importPointSet(nodeRef, &losses);
            } else {
                geometry = _WrlGeometryNodeImporter::importExtrusion(nodeRef, &losses);
            }
            for ( long i = 0; i < losses.size(); i++ ) {
                report(nodeRef, losses.get(i));
            }
            if ( geometry == NULL ) {
                geometries.put(nodeRef, (Geometry *)NULL);
                return NULL;
            }
        }
    } else {
        if ( knownRef == NULL ) {
            String message = type + " is not imported yet";
            report(nodeRef, message);
            geometries.put(nodeRef, (Geometry *)NULL);
        }
        return NULL;
    }
    if ( knownRef == NULL ) {
        sceneRef->addGeometry(geometry);
        geometries.put(nodeRef, geometry);
    }
    return geometry;
}

/**
Material of a Shape (6.27, 4.14): lit when it has a Material, else unlit white or textured. Lines and points
(`unlit`) are never lit: they take only the emissiveColor of their Material (4.14.2)
*/
SimpleMaterial
WrlSceneImporter::importMaterial(const WrlNode *shapeRef, BOOLEAN textured, BOOLEAN unlit)
{
    /// BORROW: result of `WrlSceneImporter::nodeOf`; valid in this function; never deleted here.
    const WrlNode *appearanceRef = nodeOf(shapeRef, "appearance");
    /// BORROW: result of `WrlSceneImporter::nodeOf`; valid in this function; never deleted here.
    const WrlNode *materialRef = appearanceRef == NULL ? NULL : nodeOf(appearanceRef, "material");
    if ( materialRef == NULL ) {
        if ( textured ) {
            report(shapeRef, String("an unlit texture is imported as a lit diffuse one"));
            return SimpleMaterial();
        }
        ColorRgb black(0, 0, 0);
        return SimpleMaterial().withAmbient(black).withDiffuse(black).withSpecular(black)
            .withEmission(ColorRgb(1, 1, 1));
    }
    double transparency = numberOf(materialRef, "transparency");
    if ( unlit ) {
        ColorRgb black(0, 0, 0);
        return SimpleMaterial().withName(materialRef->getDefName()).withAmbient(black).withDiffuse(black)
            .withSpecular(black).withEmission(colorOf(materialRef, "emissiveColor", 1.0))
            .withOpacity(1.0 - transparency);
    }
    return SimpleMaterial()
        .withName(materialRef->getDefName())
        .withAmbient(colorOf(materialRef, "diffuseColor", numberOf(materialRef, "ambientIntensity")))
        .withDiffuse(colorOf(materialRef, "diffuseColor", 1.0))
        .withSpecular(colorOf(materialRef, "specularColor", 1.0))
        .withEmission(colorOf(materialRef, "emissiveColor", 1.0))
        .withPhongExponent(numberOf(materialRef, "shininess") * 128.0)
        .withOpacity(1.0 - transparency);
}

/**
The texture of a Shape, once per texture node and owned by the scene;
NULL if none can be had. `images` also marks the TextureTransforms
already reported
*/
Image *
WrlSceneImporter::importTexture(const WrlNode *shapeRef)
{
    /// BORROW: result of `WrlSceneImporter::nodeOf`; valid in this function; never deleted here.
    const WrlNode *appearanceRef = nodeOf(shapeRef, "appearance");
    if ( appearanceRef == NULL ) {
        return NULL;
    }
    /// BORROW: result of `WrlSceneImporter::nodeOf`; valid in this function; never deleted here.
    const WrlNode *textureRef = nodeOf(appearanceRef, "texture");
    /// BORROW: result of `WrlSceneImporter::nodeOf`; valid in this function; never deleted here.
    const WrlNode *transformRef = nodeOf(appearanceRef, "textureTransform");
    if ( transformRef != NULL && !images.containsKey(transformRef) ) {
        images.put(transformRef, (Image *)NULL);
        report(transformRef, String("TextureTransform is not applied"));
    }
    if ( textureRef == NULL ) {
        return NULL;
    }
    /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
    Image *const *knownRef = images.get(textureRef);
    if ( knownRef != NULL ) {
        return *knownRef;
    }
    images.put(textureRef, (Image *)NULL);
    // One value per statement: gcc 2.7.2 dies (internal compiler error) on
    // the String temporaries of conditions and arguments
    BOOLEAN repeatS = textureRef->getValue("repeatS").getBoolean();
    BOOLEAN repeatT = textureRef->getValue("repeatT").getBoolean();
    if ( !repeatS || !repeatT ) {
        report(textureRef, String("texture clamping (repeatS or repeatT FALSE) is not applied"));
    }
    const String &typeName = textureRef->getTypeName();
    if ( typeName.equals("ImageTexture") ) {
        const WrlFieldValue &urls = textureRef->getValue("url");
        /// OWN: handed to list `images`, returned to the caller.
        Image *image = readImage(urls);
        if ( image == NULL ) {
            String message("the image of ImageTexture can not be read");
            if ( providerRef == NULL ) {
                message = message + ": there is no resource provider";
            }
            report(textureRef, message);
            return NULL;
        }
        // As decoded: VITRAL images have their top row first, and the
        // shaders sample row 0 at v = 1, the top of a VRML texture
        sceneRef->addImage(image);
        images.put(textureRef, image);
        return image;
    }
    if ( !typeName.equals("PixelTexture") ) {
        String message = typeName + " is not decoded";
        report(textureRef, message);
        return NULL;
    }

    // SFImage (5.5): width, height, components, then pixels from the lower
    // left corner, row by row; VITRAL images have their top row first
    WrlFieldValue value = textureRef->getValue("image");
    int width = ((int)(value.getNumber(0)));
    int height = ((int)(value.getNumber(1)));
    int components = ((int)(value.getNumber(2)));
    if ( width <= 0 || height <= 0 || components <= 0 ) {
        return NULL;
    }
    BOOLEAN alpha = components == 2 || components == 4;
    /// OWN: handed to list `images`, returned to the caller.
    RGBImageUncompressed *rgb = alpha ? NULL : new RGBImageUncompressed();
    /// OWN: handed to list `images`, returned to the caller.
    RGBAImageUncompressed *rgba = alpha ? new RGBAImageUncompressed() : NULL;
    /// OWN: handed to list `images`, returned to the caller.
    Image *image = alpha ? ((Image *)(rgba)) : ((Image *)(rgb));
    image->init(width, height);
    for ( int y = 0; y < height; y++ ) {
        for ( int x = 0; x < width; x++ ) {
            unsigned long pixel = ((unsigned long)(value.getNumber(3 + y * width + x)));
            int r, g, b, a = 255;
            if ( components <= 2 ) {
                r = g = b = ((int)((components == 1 ? pixel : pixel >> 8) & 0xFF));
                if ( components == 2 ) {
                    a = ((int)(pixel & 0xFF));
                }
            } else {
                int shift = components == 4 ? 8 : 0;
                r = ((int)((pixel >> (16 + shift)) & 0xFF));
                g = ((int)((pixel >> (8 + shift)) & 0xFF));
                b = ((int)((pixel >> shift) & 0xFF));
                if ( components == 4 ) {
                    a = ((int)(pixel & 0xFF));
                }
            }
            int row = height - 1 - y;
            if ( alpha ) {
                rgba->putPixel(x, row, ((char)(r)), ((char)(g)), ((char)(b)),
                    ((char)(a)));
            } else {
                rgb->putPixel(x, row, ((char)(r)), ((char)(g)), ((char)(b)));
            }
        }
    }
    sceneRef->addImage(image);
    images.put(textureRef, image);
    return image;
}

/// The first image that the provider gives for the URLs, as decoded; NULL when none
Image *
WrlSceneImporter::readImage(const WrlFieldValue &urls)
{
    if ( providerRef == NULL ) {
        return NULL;
    }
    for ( int i = 0; i < urls.getStringCount(); i++ ) {
        String url = WrlResourceProvider::resolve(urls.getString(i), baseUrl);
        /// OWN: deleted in this function, returned to the caller.
        Image *image = providerRef->readImage(url);
        if ( image != NULL && image->getXSize() > 0 && image->getYSize() > 0 ) {
            return image;
        }
        delete image;
    }
    return NULL;
}

RGBAImageUncompressed *
WrlSceneImporter::withAlpha(Image *image)
{
    /// OWN: the same image or its new copy; returned to the caller, which owns it.
    RGBAImageUncompressed *rgba = (image != NULL && image->instanceOf(RGBAImageUncompressed::CLASS) ? (RGBAImageUncompressed *)image : (RGBAImageUncompressed *)NULL);
    if ( rgba != NULL ) {
        return rgba;
    }
    rgba = new RGBAImageUncompressed();
    rgba->init(image->getXSize(), image->getYSize());
    RGBPixel pixel;
    for ( int y = 0; y < image->getYSize(); y++ ) {
        for ( int x = 0; x < image->getXSize(); x++ ) {
            image->getPixelRgb(x, y, &pixel);
            rgba->putPixel(x, y, pixel.getR(), pixel.getG(), pixel.getB(), ((char)(255)));
        }
    }
    delete image;
    return rgba;
}

/**
The six panorama images of a Background (6.5) as a cube map, or NULL
(reported) when it has none or not all of them can be had. With VRML's Y up
turned to VITRAL's Z up, the VRML faces fall on the VITRAL faces of the same
name: front (-Z) on front (+Y), top (+Y) on up (+Z), and so on
*/
Background *
WrlSceneImporter::importPanorama(const WrlNode *nodeRef)
{
    // In the order of the CubemapBackground constructor: front, right, back, left, down, up
    /// BORROW: string constant; never deleted.
    const char *const urlsRef[] = { "frontUrl", "rightUrl", "backUrl", "leftUrl", "bottomUrl", "topUrl" };
    int given = 0;
    int i;
    for ( i = 0; i < 6; i++ ) {
        WrlFieldValue value = nodeRef->getValue(urlsRef[i]);
        if ( value.getStringCount() > 0 ) {
            given++;
        }
    }
    if ( given == 0 ) {
        return NULL;
    }
    if ( given < 6 ) {
        report(nodeRef, String("a Background panorama with fewer than six images is left out"));
        return NULL;
    }
    /// OWN: ownership of the images passes to the scene with `addImage`; deleted here if one can
    /// not be read.
    RGBAImageUncompressed *faces[6];
    for ( i = 0; i < 6; i++ ) {
        WrlFieldValue value = nodeRef->getValue(urlsRef[i]);
        /// OWN: deleted in this function, returned to the caller.
        Image *image = readImage(value);
        if ( image == NULL ) {
            for ( int j = 0; j < i; j++ ) {
                delete faces[j];
            }
            // One step per statement: gcc 2.7.2 dies (internal compiler
            // error) on chains of String temporaries
            String message("the Background panorama is left out: its ");
            message = message + urlsRef[i];
            message = message + " image can not be read";
            if ( providerRef == NULL ) {
                message = message + " (there is no resource provider)";
            }
            report(nodeRef, message);
            return NULL;
        }
        faces[i] = withAlpha(image);
    }
    for ( i = 0; i < 6; i++ ) {
        sceneRef->addImage(faces[i]);
    }
    // The camera is only kept by the cube map; getActiveCamera does not check for an empty list
    /// BORROW: result of `SimpleScene::getActiveCamera`; valid in this function; never deleted
    /// here.
    Camera *cameraRef = sceneRef->getCameras().isEmpty() ? NULL : sceneRef->getActiveCamera();
    return new CubemapBackground(cameraRef, faces[0], faces[1], faces[2], faces[3], faces[4], faces[5]);
}

//= Lights, viewpoints, background ============================================

void
WrlSceneImporter::importLight(const WrlNode *nodeRef, const Matrix4x4d &placement, BOOLEAN topLevel)
{
    // Field values are kept in variables: gcc 2.7.2 dies (internal
    // compiler error) on temporaries in conditions
    WrlFieldValue on = nodeRef->getValue("on");
    if ( !on.getBoolean() ) {
        return;
    }
    ColorRgb emission = colorOf(nodeRef, "color", numberOf(nodeRef, "intensity"));
    if ( numberOf(nodeRef, "ambientIntensity") > 0.0 ) {
        report(nodeRef, String("the ambientIntensity of a light is left out"));
    }
    /// OWN: handed to list `lights`.
    Light *light = NULL;
    const String &type = nodeRef->getTypeName();
    if ( type.equals("DirectionalLight") ) {
        if ( !topLevel ) {
            report(nodeRef, String("DirectionalLight lights the whole scene, not only its siblings"));
        }
        Vector3Dd direction = placement.withoutTranslation().multiply(vectorOf(nodeRef, "direction")).normalized();
        light = new DirectionalLight(direction, emission);
    } else {
        Vector3Dd attenuation = vectorOf(nodeRef, "attenuation");
        if ( attenuation.x() != 1.0 || attenuation.y() != 0.0 || attenuation.z() != 0.0 ) {
            report(nodeRef, String("the attenuation of a light is left out"));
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
                cos(beam < cutOff ? beam : cutOff), cos(cutOff));
        }
    }
    light->setName(nodeRef->getDefName());
    light->setId(((int)(sceneRef->getLights().size())));
    sceneRef->addLight(light);
}

void
WrlSceneImporter::importViewpoint(const WrlNode *nodeRef, const Matrix4x4d &placement)
{
    WrlFieldValue orientation = nodeRef->getValue("orientation");
    /// OWN: handed to list `cameras`.
    Camera *camera = new Camera();
    WrlCameraMapping::applyViewpoint(vectorOf(nodeRef, "position"),
        Vector3Dd(orientation.getNumber(0), orientation.getNumber(1), orientation.getNumber(2)),
        orientation.getNumber(3), numberOf(nodeRef, "fieldOfView"), placement, camera);
    WrlFieldValue description = nodeRef->getValue("description");
    String cameraName;
    if ( nodeRef->hasDefName() ) {
        cameraName = nodeRef->getDefName();
    } else if ( description.getStringCount() > 0 ) {
        cameraName = description.getString(0);
    }
    camera->setName(cameraName);
    sceneRef->addCamera(camera);
}

/// The first Background is bound (4.6.10); VITRAL takes only one color
void
WrlSceneImporter::importBackground(const WrlNode *nodeRef)
{
    if ( backgroundFound ) {
        return;
    }
    backgroundFound = TRUE;
    WrlFieldValue sky = nodeRef->getValue("skyColor");
    WrlFieldValue ground = nodeRef->getValue("groundColor");
    if ( sky.getNumberCount() > 3 || ground.getNumberCount() > 0 ) {
        report(nodeRef, String("the sky and ground gradients of Background give only the first sky color"));
    }
    /// OWN: handed to list `backgrounds`.
    Background *background = importPanorama(nodeRef);
    if ( background == NULL ) {
        /// OWN: handed to list `backgrounds`.
        SimpleBackground *color = new SimpleBackground();
        color->setColor(sky.getNumber(0), sky.getNumber(1), sky.getNumber(2));
        background = color;
    }
    sceneRef->addBackground(background);
    sceneRef->setActiveBackgroundIndex(((int)(sceneRef->getBackgrounds().size())) - 1);
}
