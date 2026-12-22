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
    SimpleScene *inScene, ArrayList<WrlDiagnostic> *inDiagnostics, WrlResourceProvider *inProvider,
    const String &inBaseUrl):
    scene(inScene),
    diagnostics(inDiagnostics),
    provider(inProvider),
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
    WrlResourceProvider *provider,
    SimpleScene *scene,
    ArrayList<WrlDiagnostic> *diagnostics)
{
    WrlDocument *expanded = WrlPrototypeExpander::expand(document, baseUrl, provider, diagnostics);
    WrlSceneImporter importer(scene, diagnostics, provider, baseUrl);
    ArrayList<const WrlNode *> roots = expanded->getRootNodes();
    for ( long i = 0; i < roots.size(); i++ ) {
        importer.importNode(roots.get(i), getYUpToZUp(), TRUE);
    }
    delete expanded;
}

/// Inside an Inline, on the line of the outermost Inline, with the file and line of the node
void
WrlSceneImporter::report(const WrlNode *node, const String &message)
{
    if ( diagnostics == NULL ) {
        return;
    }
    if ( inlineUrls.size() > 1 ) {
        diagnostics->add(WrlDiagnostic(WRL_WARNING, inlineLine, String("in \"") + baseUrl + "\", line " +
            String::valueOf(node->getLine()) + ": " + message));
    } else {
        diagnostics->add(WrlDiagnostic(WRL_WARNING, node->getLine(), message));
    }
}

//= Field values ==============================================================

Vector3Dd
WrlSceneImporter::vectorOf(const WrlNode *node, const char *field)
{
    WrlFieldValue value = node->getValue(field);
    if ( value.getNumberCount() < 3 ) {
        return Vector3Dd(0, 0, 0);
    }
    return Vector3Dd(value.getNumber(0), value.getNumber(1), value.getNumber(2));
}

ColorRgb
WrlSceneImporter::colorOf(const WrlNode *node, const char *field, double factor)
{
    Vector3Dd color = vectorOf(node, field);
    return ColorRgb(color.x() * factor, color.y() * factor, color.z() * factor);
}

double
WrlSceneImporter::numberOf(const WrlNode *node, const char *field)
{
    WrlFieldValue value = node->getValue(field);
    return value.getNumberCount() > 0 ? value.getNumber(0) : 0.0;
}

const WrlNode *
WrlSceneImporter::nodeOf(const WrlNode *node, const char *field)
{
    WrlFieldValue value = node->getValue(field);
    return value.getNodeCount() > 0 ? value.getNode(0) : NULL;
}

/// The matrix of a Transform (6.52): T x C x R x SR x S x -SR x -C
Matrix4x4d
WrlSceneImporter::transformOf(const WrlNode *transform)
{
    WrlFieldValue rotation = transform->getValue("rotation");
    WrlFieldValue scaleOrientation = transform->getValue("scaleOrientation");
    Vector3Dd center = vectorOf(transform, "center");
    Matrix4x4d r = Matrix4x4d().axisRotation(rotation.getNumber(3),
        rotation.getNumber(0), rotation.getNumber(1), rotation.getNumber(2));
    Matrix4x4d sr = Matrix4x4d().axisRotation(scaleOrientation.getNumber(3),
        scaleOrientation.getNumber(0), scaleOrientation.getNumber(1), scaleOrientation.getNumber(2));
    return Matrix4x4d().translation(vectorOf(transform, "translation"))
        .multiply(Matrix4x4d().translation(center))
        .multiply(r)
        .multiply(sr)
        .multiply(Matrix4x4d().scale(vectorOf(transform, "scale")))
        .multiply(sr.transpose())
        .multiply(Matrix4x4d().translation(center.multiply(-1.0)));
}

//= Scene graph ===============================================================

void
WrlSceneImporter::importChildren(const WrlNode *node, const char *field, const Matrix4x4d &placement)
{
    WrlFieldValue children = node->getValue(field);
    for ( int i = 0; i < children.getNodeCount(); i++ ) {
        importNode(children.getNode(i), placement, FALSE);
    }
}

void
WrlSceneImporter::importNode(const WrlNode *node, const Matrix4x4d &placement, BOOLEAN topLevel)
{
    const String &type = node->getTypeName();
    if ( type.equals("Transform") ) {
        importChildren(node, "children", placement.multiply(transformOf(node)));
    } else if ( type.equals("Group") || type.equals("Anchor") || type.equals("Collision") ) {
        importChildren(node, "children", placement);
    } else if ( type.equals("Billboard") ) {
        report(node, String("Billboard keeps its children in their initial orientation"));
        importChildren(node, "children", placement);
    } else if ( type.equals("Switch") ) {
        WrlFieldValue choices = node->getValue("choice");
        int which = ((int)(numberOf(node, "whichChoice")));
        if ( which >= 0 && which < choices.getNodeCount() ) {
            importNode(choices.getNode(which), placement, FALSE);
        }
    } else if ( type.equals("LOD") ) {
        WrlFieldValue levels = node->getValue("level");
        if ( levels.getNodeCount() > 0 ) {
            importNode(levels.getNode(0), placement, FALSE);
        }
        if ( levels.getNodeCount() > 1 ) {
            report(node, String("LOD gives only its most detailed level"));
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
        report(node, String("Fog has no VITRAL equivalent and is left out"));
    } else if ( type.equals("Sound") ) {
        report(node, String("Sound is left out"));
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
WrlSceneImporter::importInline(const WrlNode *node, const Matrix4x4d &placement)
{
    WrlFieldValue urls = node->getValue("url");
    if ( provider == NULL ) {
        report(node, String("Inline is left out: there is no resource provider"));
        return;
    }
    BOOLEAN unreadable = FALSE;
    for ( int i = 0; i < urls.getStringCount(); i++ ) {
        String url = WrlResourceProvider::resolve(urls.getString(i), baseUrl);
        if ( isBeingInlined(url) ) {
            report(node, String("Inline \"") + url + "\" includes itself and is left out");
            return;
        }
        if ( inlineUrls.size() > MAXIMUM_INLINE_DEPTH ) {
            report(node, String("Inline \"") + url + "\" is nested too deep and is left out");
            return;
        }
        PersistenceElement *source = provider->open(url);
        if ( source == NULL ) {
            continue;
        }
        ArrayList<WrlDiagnostic> found;
        WrlDocument *document = ReaderWrl::readDocument(source, &found);
        source->close();
        delete source;
        WrlDocument *expanded = NULL;
        if ( document != NULL && !ReaderWrl::hasErrors(found) ) {
            expanded = WrlPrototypeExpander::expand(*document, url, provider, &found);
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
            report(node, String("Inline \"") + url + "\" is not read as VRML 97 (" + reason + ")");
            unreadable = TRUE;
            continue;
        }
        long j;
        for ( j = 0; j < found.size(); j++ ) {
            report(node, String("in Inline \"") + url + "\", " + found.get(j).toString());
        }
        inlineDocuments.add(expanded);
        if ( inlineUrls.size() == 1 ) {
            inlineLine = node->getLine();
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
    report(node, String(unreadable ? "Inline is left out: none of its URLs can be read" :
        "Inline is left out: none of its URLs can be opened"));
}

//= Shapes ====================================================================

void
WrlSceneImporter::importShape(const WrlNode *shape, const Matrix4x4d &placement)
{
    const WrlNode *geometryNode = nodeOf(shape, "geometry");
    if ( geometryNode == NULL ) {
        return;
    }
    Matrix4x4d local;
    BOOLEAN shared = geometries.containsKey(geometryNode);
    Geometry *geometry = importGeometry(geometryNode, &local);
    if ( geometry == NULL ) {
        return;
    }
    Image *texture = importTexture(shape);
    BOOLEAN faceSet = geometryNode->getTypeName().equals("IndexedFaceSet");
    if ( texture != NULL && faceSet && nodeOf(geometryNode, "texCoord") == NULL ) {
        report(geometryNode, String("IndexedFaceSet without texCoord has no texture coordinates: "
            "VRML's default mapping is not generated yet"));
    } else if ( texture != NULL && (geometryNode->getTypeName().equals("Box") ||
                geometryNode->getTypeName().equals("Cone") || geometryNode->getTypeName().equals("Cylinder")) ) {
        report(geometryNode, geometryNode->getTypeName() +
            " takes its texture with VITRAL's texture coordinates, which differ from VRML's");
    }

    SimpleBody *body = new SimpleBody();
    if ( shared ) {
        body->setGeometryReference(geometry);
    } else {
        body->setGeometry(geometry);
    }
    Matrix4x4d forward = placement.multiply(local);
    // A zero scale in VRML is legal, and makes the shape vanish
    if ( !forward.isInvertible() ||
         body->setAffinePlacement(forward, affineInverse(forward)) != AffinePlacementStatus::Valid ) {
        report(shape, String("the Shape has a singular placement and is left out"));
        delete body;
        return;
    }
    body->setName(shape->hasDefName() ? shape->getDefName() : geometryNode->getDefName());
    BOOLEAN unlit = geometryNode->getTypeName().equals("IndexedLineSet") || geometryNode->getTypeName().equals("PointSet");
    body->setMaterial(new SimpleMaterial(importMaterial(shape, texture != NULL, unlit)));
    if ( texture != NULL ) {
        body->setTextureReference(texture);
    }
    scene->addBody(body);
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
The geometry of a geometry node, once per node; `local` takes it from the
VITRAL primitive to the VRML one (axis and texture conventions)
*/
Geometry *
WrlSceneImporter::importGeometry(const WrlNode *node, Matrix4x4d *local)
{
    const String &type = node->getTypeName();
    Geometry *const *known = geometries.get(node);
    Geometry *geometry = known == NULL ? NULL : *known;
    if ( type.equals("Sphere") ) {
        // VITRAL's poles are on Z and VRML's on Y; VITRAL's meridians start at +X and VRML's at -Z,
        // which is a quarter turn about the poles
        Matrix4x4d polesToY = Matrix4x4d().axisRotation(-M_PI / 2.0, Vector3Dd(1, 0, 0));
        Matrix4x4d meridians = Matrix4x4d().axisRotation(M_PI / 2.0, Vector3Dd(0, 0, 1));
        *local = polesToY.multiply(meridians);
        if ( geometry == NULL ) {
            double radius = numberOf(node, "radius");
            geometry = new Sphere(radius);
        }
    } else if ( type.equals("Box") ) {
        *local = Matrix4x4d();
        if ( geometry == NULL ) {
            Vector3Dd size = vectorOf(node, "size");
            geometry = new Box(size);
        }
    } else if ( type.equals("Cylinder") || type.equals("Cone") ) {
        BOOLEAN cylinder = type.equals("Cylinder");
        double height = numberOf(node, "height");
        // VITRAL's Cone stands on z = 0 along +Z; VRML's is centred on the origin along +Y
        Matrix4x4d axisToY = Matrix4x4d().axisRotation(-M_PI / 2.0, Vector3Dd(1, 0, 0));
        Matrix4x4d centred = Matrix4x4d().translation(0, 0, -height / 2.0);
        *local = axisToY.multiply(centred);
        if ( geometry == NULL ) {
            // One value per statement: gcc 2.7.2 dies (internal compiler
            // error) on the String temporaries of conditions and arguments
            const char *radiusName = cylinder ? "radius" : "bottomRadius";
            double bottom = numberOf(node, radiusName);
            double top = cylinder ? bottom : 0.0;
            BOOLEAN side = node->getValue("side").getBoolean();
            BOOLEAN bottomCap = node->getValue("bottom").getBoolean();
            BOOLEAN topCap = FALSE;
            if ( cylinder ) {
                topCap = node->getValue("top").getBoolean();
            }
            // VRML's bottom is at -h/2, which the placement takes to VITRAL's z = 0; a cone has no top
            geometry = new Cone(bottom, top, height, side, bottomCap, topCap);
        }
    } else if ( type.equals("IndexedFaceSet") || type.equals("ElevationGrid") || type.equals("Extrusion") ||
                type.equals("IndexedLineSet") || type.equals("PointSet") ) {
        *local = Matrix4x4d();
        if ( known == NULL ) {
            ArrayList<String> losses;
            if ( type.equals("IndexedFaceSet") ) {
                geometry = _WrlGeometryNodeImporter::importFaceSet(node, &losses);
            } else if ( type.equals("ElevationGrid") ) {
                geometry = _WrlGeometryNodeImporter::importElevationGrid(node, &losses);
            } else if ( type.equals("IndexedLineSet") ) {
                geometry = _WrlGeometryNodeImporter::importLineSet(node, &losses);
            } else if ( type.equals("PointSet") ) {
                geometry = _WrlGeometryNodeImporter::importPointSet(node, &losses);
            } else {
                geometry = _WrlGeometryNodeImporter::importExtrusion(node, &losses);
            }
            for ( long i = 0; i < losses.size(); i++ ) {
                report(node, losses.get(i));
            }
            if ( geometry == NULL ) {
                geometries.put(node, (Geometry *)NULL);
                return NULL;
            }
        }
    } else {
        if ( known == NULL ) {
            String message = type + " is not imported yet";
            report(node, message);
            geometries.put(node, (Geometry *)NULL);
        }
        return NULL;
    }
    geometries.put(node, geometry);
    return geometry;
}

/**
Material of a Shape (6.27, 4.14): lit when it has a Material, else unlit white or textured. Lines and points
(`unlit`) are never lit: they take only the emissiveColor of their Material (4.14.2)
*/
SimpleMaterial
WrlSceneImporter::importMaterial(const WrlNode *shape, BOOLEAN textured, BOOLEAN unlit)
{
    const WrlNode *appearance = nodeOf(shape, "appearance");
    const WrlNode *material = appearance == NULL ? NULL : nodeOf(appearance, "material");
    if ( material == NULL ) {
        if ( textured ) {
            report(shape, String("an unlit texture is imported as a lit diffuse one"));
            return SimpleMaterial();
        }
        ColorRgb black(0, 0, 0);
        return SimpleMaterial().withAmbient(black).withDiffuse(black).withSpecular(black)
            .withEmission(ColorRgb(1, 1, 1));
    }
    double transparency = numberOf(material, "transparency");
    if ( unlit ) {
        ColorRgb black(0, 0, 0);
        return SimpleMaterial().withName(material->getDefName()).withAmbient(black).withDiffuse(black)
            .withSpecular(black).withEmission(colorOf(material, "emissiveColor", 1.0))
            .withOpacity(1.0 - transparency);
    }
    return SimpleMaterial()
        .withName(material->getDefName())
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
Image *
WrlSceneImporter::importTexture(const WrlNode *shape)
{
    const WrlNode *appearance = nodeOf(shape, "appearance");
    if ( appearance == NULL ) {
        return NULL;
    }
    const WrlNode *texture = nodeOf(appearance, "texture");
    const WrlNode *transform = nodeOf(appearance, "textureTransform");
    if ( transform != NULL && !images.containsKey(transform) ) {
        images.put(transform, (Image *)NULL);
        report(transform, String("TextureTransform is not applied"));
    }
    if ( texture == NULL ) {
        return NULL;
    }
    Image *const *known = images.get(texture);
    if ( known != NULL ) {
        return *known;
    }
    images.put(texture, (Image *)NULL);
    // One value per statement: gcc 2.7.2 dies (internal compiler error) on
    // the String temporaries of conditions and arguments
    BOOLEAN repeatS = texture->getValue("repeatS").getBoolean();
    BOOLEAN repeatT = texture->getValue("repeatT").getBoolean();
    if ( !repeatS || !repeatT ) {
        report(texture, String("texture clamping (repeatS or repeatT FALSE) is not applied"));
    }
    const String &typeName = texture->getTypeName();
    if ( typeName.equals("ImageTexture") ) {
        const WrlFieldValue &urls = texture->getValue("url");
        Image *image = readImage(urls);
        if ( image == NULL ) {
            String message("the image of ImageTexture can not be read");
            if ( provider == NULL ) {
                message = message + ": there is no resource provider";
            }
            report(texture, message);
            return NULL;
        }
        // As decoded: VITRAL images have their top row first, and the
        // shaders sample row 0 at v = 1, the top of a VRML texture
        scene->addImage(image);
        images.put(texture, image);
        return image;
    }
    if ( !typeName.equals("PixelTexture") ) {
        String message = typeName + " is not decoded";
        report(texture, message);
        return NULL;
    }

    // SFImage (5.5): width, height, components, then pixels from the lower
    // left corner, row by row; VITRAL images have their top row first
    WrlFieldValue value = texture->getValue("image");
    int width = ((int)(value.getNumber(0)));
    int height = ((int)(value.getNumber(1)));
    int components = ((int)(value.getNumber(2)));
    if ( width <= 0 || height <= 0 || components <= 0 ) {
        return NULL;
    }
    BOOLEAN alpha = components == 2 || components == 4;
    RGBImageUncompressed *rgb = alpha ? NULL : new RGBImageUncompressed();
    RGBAImageUncompressed *rgba = alpha ? new RGBAImageUncompressed() : NULL;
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
    scene->addImage(image);
    images.put(texture, image);
    return image;
}

/// The first image that the provider gives for the URLs, as decoded; nullptr when none
Image *
WrlSceneImporter::readImage(const WrlFieldValue &urls)
{
    if ( provider == NULL ) {
        return NULL;
    }
    for ( int i = 0; i < urls.getStringCount(); i++ ) {
        String url = WrlResourceProvider::resolve(urls.getString(i), baseUrl);
        Image *image = provider->readImage(url);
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
            rgba->putPixel(x, y, pixel.r, pixel.g, pixel.b, ((char)(255)));
        }
    }
    delete image;
    return rgba;
}

/**
The six panorama images of a Background (6.5) as a cube map, or nullptr
(reported) when it has none or not all of them can be had. With VRML's Y up
turned to VITRAL's Z up, the VRML faces fall on the VITRAL faces of the same
name: front (-Z) on front (+Y), top (+Y) on up (+Z), and so on
*/
Background *
WrlSceneImporter::importPanorama(const WrlNode *node)
{
    // In the order of the CubemapBackground constructor: front, right, back, left, down, up
    const char *const urls[] = { "frontUrl", "rightUrl", "backUrl", "leftUrl", "bottomUrl", "topUrl" };
    int given = 0;
    int i;
    for ( i = 0; i < 6; i++ ) {
        WrlFieldValue value = node->getValue(urls[i]);
        if ( value.getStringCount() > 0 ) {
            given++;
        }
    }
    if ( given == 0 ) {
        return NULL;
    }
    if ( given < 6 ) {
        report(node, String("a Background panorama with fewer than six images is left out"));
        return NULL;
    }
    RGBAImageUncompressed *faces[6];
    for ( i = 0; i < 6; i++ ) {
        WrlFieldValue value = node->getValue(urls[i]);
        Image *image = readImage(value);
        if ( image == NULL ) {
            for ( int j = 0; j < i; j++ ) {
                delete faces[j];
            }
            // One step per statement: gcc 2.7.2 dies (internal compiler
            // error) on chains of String temporaries
            String message("the Background panorama is left out: its ");
            message = message + urls[i];
            message = message + " image can not be read";
            if ( provider == NULL ) {
                message = message + " (there is no resource provider)";
            }
            report(node, message);
            return NULL;
        }
        faces[i] = withAlpha(image);
    }
    for ( i = 0; i < 6; i++ ) {
        scene->addImage(faces[i]);
    }
    // The camera is only kept by the cube map; getActiveCamera does not check for an empty list
    Camera *camera = scene->getCameras().isEmpty() ? NULL : scene->getActiveCamera();
    return new CubemapBackground(camera, faces[0], faces[1], faces[2], faces[3], faces[4], faces[5]);
}

//= Lights, viewpoints, background ============================================

void
WrlSceneImporter::importLight(const WrlNode *node, const Matrix4x4d &placement, BOOLEAN topLevel)
{
    // Field values are kept in variables: gcc 2.7.2 dies (internal
    // compiler error) on temporaries in conditions
    WrlFieldValue on = node->getValue("on");
    if ( !on.getBoolean() ) {
        return;
    }
    ColorRgb emission = colorOf(node, "color", numberOf(node, "intensity"));
    if ( numberOf(node, "ambientIntensity") > 0.0 ) {
        report(node, String("the ambientIntensity of a light is left out"));
    }
    Light *light = NULL;
    const String &type = node->getTypeName();
    if ( type.equals("DirectionalLight") ) {
        if ( !topLevel ) {
            report(node, String("DirectionalLight lights the whole scene, not only its siblings"));
        }
        Vector3Dd direction = placement.withoutTranslation().multiply(vectorOf(node, "direction")).normalized();
        light = new DirectionalLight(direction, emission);
    } else {
        Vector3Dd attenuation = vectorOf(node, "attenuation");
        if ( attenuation.x() != 1.0 || attenuation.y() != 0.0 || attenuation.z() != 0.0 ) {
            report(node, String("the attenuation of a light is left out"));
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
                cos(beam < cutOff ? beam : cutOff), cos(cutOff));
        }
    }
    light->setName(node->getDefName());
    light->setId(((int)(scene->getLights().size())));
    scene->addLight(light);
}

void
WrlSceneImporter::importViewpoint(const WrlNode *node, const Matrix4x4d &placement)
{
    WrlFieldValue orientation = node->getValue("orientation");
    Camera *camera = new Camera();
    WrlCameraMapping::applyViewpoint(vectorOf(node, "position"),
        Vector3Dd(orientation.getNumber(0), orientation.getNumber(1), orientation.getNumber(2)),
        orientation.getNumber(3), numberOf(node, "fieldOfView"), placement, camera);
    WrlFieldValue description = node->getValue("description");
    String cameraName;
    if ( node->hasDefName() ) {
        cameraName = node->getDefName();
    } else if ( description.getStringCount() > 0 ) {
        cameraName = description.getString(0);
    }
    camera->setName(cameraName);
    scene->addCamera(camera);
}

/// The first Background is bound (4.6.10); VITRAL takes only one color
void
WrlSceneImporter::importBackground(const WrlNode *node)
{
    if ( backgroundFound ) {
        return;
    }
    backgroundFound = TRUE;
    WrlFieldValue sky = node->getValue("skyColor");
    WrlFieldValue ground = node->getValue("groundColor");
    if ( sky.getNumberCount() > 3 || ground.getNumberCount() > 0 ) {
        report(node, String("the sky and ground gradients of Background give only the first sky color"));
    }
    Background *background = importPanorama(node);
    if ( background == NULL ) {
        SimpleBackground *color = new SimpleBackground();
        color->setColor(sky.getNumber(0), sky.getNumber(1), sky.getNumber(2));
        background = color;
    }
    scene->addBackground(background);
    scene->setActiveBackgroundIndex(((int)(scene->getBackgrounds().size())) - 1);
}
