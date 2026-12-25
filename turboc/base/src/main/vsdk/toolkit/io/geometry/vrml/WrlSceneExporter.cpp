#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/Cpp98Support.h"
#include <math.h>
#include "java/lang/StringBuilder.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/background/SimpleBackground.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/curve/PolylineSet.h"
#include "vsdk/toolkit/environment/geometry/point/PointCloud.h"
#include "vsdk/toolkit/environment/light/DirectionalLight.h"
#include "vsdk/toolkit/environment/light/PointLight.h"
#include "vsdk/toolkit/environment/light/SpotLight.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlCameraMapping.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlSceneExporter.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlStatement.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlTransformDecomposition.h"
#include "vsdk/toolkit/io/geometry/vrml/_WrlNodeBuilder.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBAPixel.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"

const double WrlSceneExporter::PROPORTION_TOLERANCE = 1e-12;

/// The keywords of Annex A.2, which an identifier cannot be
const char *const WrlSceneExporter::KEYWORDS[] = {
    "DEF", "EXTERNPROTO", "FALSE", "IS", "NULL", "PROTO", "ROUTE", "TO", "TRUE", "USE",
    "eventIn", "eventOut", "exposedField", "field", NULL
};

WrlSceneExporter::WrlSceneExporter(const WrlExportConfiguration &inConfiguration,
    ArrayList<WrlDiagnostic> *inDiagnosticsRef):
    configuration(inConfiguration),
    diagnosticsRef(inDiagnosticsRef),
    nodes(),
    statements(),
    geometryExporter(inConfiguration.isOmittingDefaults(), &nodes),
    geometryNodes(),
    geometryLocals(),
    materialNodes(),
    textureNodes()
{
}

WrlDocument *
WrlSceneExporter::exportScene(
    const SimpleScene &scene,
    const WrlExportConfiguration &configuration,
    ArrayList<WrlDiagnostic> *diagnosticsRef)
{
    WrlSceneExporter exporter(configuration, diagnosticsRef);
    exporter.exportWorldInfo();
    exporter.exportNavigationInfo();
    // The active elements of the scene, if their indexes are in range
    const ArrayList<Background *> &backgrounds = scene.getBackgrounds();
    int background = scene.getActiveBackgroundIndex();
    if ( background >= 0 && background < backgrounds.size() ) {
        exporter.exportBackground(backgrounds.get(background));
    }

    // The first Viewpoint is the bound one (4.6.10)
    const ArrayList<Camera *> &cameras = scene.getCameras();
    int camera = scene.getActiveCameraIndex();
    /// BORROW: element of `cameras`; valid in this function; never deleted here.
    Camera *activeRef = camera >= 0 && camera < cameras.size() ? cameras.get(camera) : NULL;
    if ( activeRef != NULL ) {
        exporter.exportViewpoint(activeRef);
    }
    long i;
    for ( i = 0; i < cameras.size(); i++ ) {
        if ( cameras.get(i) != activeRef ) {
            exporter.exportViewpoint(cameras.get(i));
        }
    }
    for ( i = 0; i < scene.getLights().size(); i++ ) {
        exporter.exportLight(scene.getLights().get(i));
    }
    for ( i = 0; i < scene.getSimpleBodies().size(); i++ ) {
        exporter.exportBody(scene.getSimpleBodies().get(i));
    }
    return new WrlDocument(String(), exporter.statements, exporter.nodes,
        ArrayList<WrlPrototype *>(), ArrayList<WrlRoute *>());
}

Matrix4x4d
WrlSceneExporter::getZUpToYUp()
{
    double values[4][4] = {
        { 1, 0, 0, 0 },
        { 0, 0, 1, 0 },
        { 0, -1, 0, 0 },
        { 0, 0, 0, 1 }
    };
    return Matrix4x4d(values);
}

Matrix4x4d
WrlSceneExporter::getToFile() const
{
    if ( configuration.isZUpToYUp() ) {
        return getZUpToYUp();
    }
    return Matrix4x4d();
}

void
WrlSceneExporter::report(const String &message)
{
    if ( diagnosticsRef != NULL ) {
        diagnosticsRef->add(WrlDiagnostic(WRL_WARNING, 0, message));
    }
}

void
WrlSceneExporter::addRoot(const WrlNode *nodeRef)
{
    if ( nodeRef != NULL ) {
        statements.add(WrlStatement::ofNode(nodeRef));
    }
}

//= Names =====================================================================

/// IdRestChars of Annex A.3: any character but 0x00-0x20 " # ' , . [ \ ] { } and 0x7f
BOOLEAN
WrlSceneExporter::isIdCharacter(char c)
{
    unsigned char byte = ((unsigned char)(c));
    if ( byte <= 0x20 || byte == 0x7f ) {
        return FALSE;
    }
    switch ( c ) {
      case '"': case '#': case '\'': case ',': case '.':
      case '[': case '\\': case ']': case '{': case '}':
        return FALSE;
      default:
        return TRUE;
    }
}

String
WrlSceneExporter::identifierOf(const String &name)
{
    if ( name.isEmpty() ) {
        return name;
    }
    StringBuilder text;
    char first = name.charAt(0);
    if ( (first >= '0' && first <= '9') || first == '+' || first == '-' ) {
        text.append('_');
    }
    int i;
    for ( i = 0; i < name.length(); i++ ) {
        char c = name.charAt(i);
        text.append(isIdCharacter(c) ? c : '_');
    }
    String identifier = text.toString();
    for ( i = 0; KEYWORDS[i] != NULL; i++ ) {
        if ( identifier.equals(KEYWORDS[i]) ) {
            return identifier + "_";
        }
    }
    return identifier;
}

//= Bindable nodes ============================================================

void
WrlSceneExporter::exportWorldInfo()
{
    if ( configuration.getTitle().isEmpty() && configuration.getInfo().size() == 0 ) {
        return;
    }
    _WrlNodeBuilder builder("WorldInfo", configuration.isOmittingDefaults());
    builder.addStrings("info", configuration.getInfo());
    builder.addString("title", configuration.getTitle());
    addRoot(builder.build(&nodes));
}

void
WrlSceneExporter::exportNavigationInfo()
{
    if ( configuration.getNavigationTypes().size() == 0 ) {
        return;
    }
    _WrlNodeBuilder builder("NavigationInfo", configuration.isOmittingDefaults());
    builder.addBoolean("headlight", configuration.isHeadlight());
    builder.addStrings("type", configuration.getNavigationTypes());
    addRoot(builder.build(&nodes));
}

void
WrlSceneExporter::exportBackground(Background *backgroundRef)
{
    if ( backgroundRef == NULL ) {
        return;
    }
    /// BORROW: parameter `backgroundRef`; valid in this function; never deleted here.
    SimpleBackground *simpleRef = (backgroundRef != NULL && backgroundRef->instanceOf(SimpleBackground::CLASS) ? (SimpleBackground *)backgroundRef : (SimpleBackground *)NULL);
    if ( simpleRef == NULL ) {
        report(String("only a SimpleBackground is written: the active background is left out"));
        return;
    }
    ColorRgb color = simpleRef->colorInDireccion(Vector3Dd(0, 0, 1));
    _WrlNodeBuilder builder("Background", configuration.isOmittingDefaults());
    builder.addVector("skyColor", Vector3Dd(color.r(), color.g(), color.b()));
    addRoot(builder.build(&nodes));
}

void
WrlSceneExporter::exportViewpoint(const Camera *cameraRef)
{
    if ( cameraRef->getProjectionMode() == Camera::PROJECTION_MODE_ORTHOGONAL ) {
        report(String("VRML 97 has no orthographic Viewpoint: camera ") + cameraRef->getName() +
            " is written as a perspective one");
    }
    Vector3Dd position;
    Vector3Dd axis;
    double angle;
    double fieldOfView;
    WrlCameraMapping::computeViewpoint(*cameraRef, getToFile(), &position, &axis, &angle, &fieldOfView);
    _WrlNodeBuilder builder("Viewpoint", configuration.isOmittingDefaults());
    builder.addString("description", cameraRef->getName());
    builder.addNumber("fieldOfView", fieldOfView);
    builder.addRotation("orientation", axis, angle);
    builder.addVector("position", position);
    addRoot(builder.build(&nodes));
}

//= Lights ====================================================================

/// A VRML light has a color and an intensity (6.33): the intensity is the largest component of the emission
void
WrlSceneExporter::splitEmission(const ColorRgb &emission, ColorRgb *colorRef, double *intensityRef)
{
    double largest = Cpp98Support::fmax(emission.r(), Cpp98Support::fmax(emission.g(), emission.b()));
    if ( largest > 0.0 ) {
        *colorRef = ColorRgb(emission.r() / largest, emission.g() / largest, emission.b() / largest);
        *intensityRef = largest;
    } else {
        *colorRef = ColorRgb(1, 1, 1);
        *intensityRef = 0.0;
    }
}

void
WrlSceneExporter::exportLight(const Light *lightRef)
{
    /// BORROW: parameter `lightRef`; valid in this function; never deleted here.
    const DirectionalLight *directionalRef = (lightRef != NULL && lightRef->instanceOf(DirectionalLight::CLASS) ? (const DirectionalLight *)lightRef : (const DirectionalLight *)NULL);
    /// BORROW: parameter `lightRef`; valid in this function; never deleted here.
    const PointLight *pointRef = (lightRef != NULL && lightRef->instanceOf(PointLight::CLASS) ? (const PointLight *)lightRef : (const PointLight *)NULL);
    /// BORROW: parameter `lightRef`; valid in this function; never deleted here.
    const SpotLight *spotRef = (lightRef != NULL && lightRef->instanceOf(SpotLight::CLASS) ? (const SpotLight *)lightRef : (const SpotLight *)NULL);
    if ( directionalRef == NULL && pointRef == NULL && spotRef == NULL ) {
        report(String("light ") + lightRef->getName() + " has no VRML node and is left out");
        return;
    }
    ColorRgb color;
    double intensity;
    splitEmission(lightRef->getEmission(), &color, &intensity);
    if ( intensity > 1.0 ) {
        report(String("light ") + lightRef->getName() + " has an intensity above 1, outside the VRML range");
    }
    Matrix4x4d toFile = getToFile();
    _WrlNodeBuilder builder(directionalRef != NULL ? "DirectionalLight" : (pointRef != NULL ? "PointLight" :
        "SpotLight"), configuration.isOmittingDefaults());
    builder.setDefName(identifierOf(lightRef->getName()));
    builder.addVector("color", Vector3Dd(color.r(), color.g(), color.b()));
    builder.addNumber("intensity", intensity);
    if ( directionalRef != NULL ) {
        // A DirectionalLight keeps its direction as its position
        builder.addVector("direction", toFile.withoutTranslation().multiply(lightRef->getPosition()));
    } else {
        builder.addVector("location", toFile.multiply(lightRef->getPosition()));
    }
    if ( spotRef != NULL ) {
        // As WrlSceneImporter: the radius is the cosine of the beam width, the falloff the one of the cut off angle
        if ( spotRef->getCoefficient() != 0.0 ) {
            report(String("the exponent of SpotLight ") + lightRef->getName() + " is left out");
        }
        double radius = Cpp98Support::fmax(-1.0, Cpp98Support::fmin(1.0, spotRef->getRadius()));
        double falloff = Cpp98Support::fmax(-1.0, Cpp98Support::fmin(1.0, spotRef->getFalloff()));
        builder.addNumber("beamWidth", acos(radius));
        builder.addNumber("cutOffAngle", acos(falloff));
        builder.addVector("direction",
            toFile.withoutTranslation().multiply(spotRef->getPointsAt().subtract(spotRef->getPosition())));
    }
    addRoot(builder.build(&nodes));
}

//= Bodies ====================================================================

void
WrlSceneExporter::exportBody(SimpleBody *bodyRef)
{
    /// BORROW: result of `SceneSolid::getGeometry`; valid in this function; never deleted here.
    Geometry *geometryRef = bodyRef->getGeometry();
    String name = bodyRef->getName();
    if ( geometryRef == NULL ) {
        report(String("body ") + name + " has no geometry and is left out");
        return;
    }
    Matrix4x4d forward;
    Matrix4x4d inverse;
    if ( bodyRef->queryAffinePlacement(forward, inverse) != AffinePlacementStatus::Valid ) {
        report(String("body ") + name + " has no valid placement and is left out");
        return;
    }
    Matrix4x4d placement = getToFile().multiply(forward);

    /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
    const WrlNode *const *knownRef = geometryNodes.get(geometryRef);
    /// ARENA: node of the `nodes` list; deleted with the exported document; may be null.
    const WrlNode *geometryNodeRef = knownRef == NULL ? NULL : *knownRef;
    Matrix4x4d local;
    if ( knownRef == NULL ) {
        ArrayList<String> losses;
        geometryNodeRef = geometryExporter.exportGeometry(geometryRef, &local, &losses);
        for ( long i = 0; i < losses.size(); i++ ) {
            report(String("body ") + name + ": " + losses.get(i));
        }
        geometryNodes.put(geometryRef, geometryNodeRef);
        geometryLocals.put(geometryRef, local);
    } else {
        local = *geometryLocals.get(geometryRef);
    }
    if ( geometryNodeRef == NULL ) {
        return;
    }

    // The Shape is placed by the body placement after the inverse of the convention map of its node
    WrlTransformDecomposition transform(placement.multiply(local.inverse()));
    if ( !transform.isWritable() ) {
        report(String("body ") + name + " has a placement with a reflection, which a Transform cannot " +
            "give: its geometry is written already placed");
        geometryNodeRef = geometryExporter.exportPlaced(geometryRef, placement);
        if ( geometryNodeRef == NULL ) {
            return;
        }
    }

    BOOLEAN linesOrPoints = (geometryRef != NULL && geometryRef->instanceOf(PolylineSet::CLASS)) ||
        (geometryRef != NULL && geometryRef->instanceOf(PointCloud::CLASS));
    _WrlNodeBuilder shape("Shape", configuration.isOmittingDefaults());
    shape.setDefName(identifierOf(name));
    shape.addNode("appearance", appearanceOf(bodyRef, linesOrPoints));
    shape.addNode("geometry", geometryNodeRef);
    /// ARENA: node of the `nodes` list; deleted with the exported document.
    const WrlNode *shapeNodeRef = shape.build(&nodes);
    if ( !transform.isWritable() ) {
        addRoot(shapeNodeRef);
        return;
    }
    ArrayList<const WrlNode *> children;
    children.add(shapeNodeRef);
    _WrlNodeBuilder builder("Transform", configuration.isOmittingDefaults());
    builder.addNodes("children", children);
    builder.addRotation("rotation", transform.getRotationAxis(), transform.getRotationAngle());
    builder.addVector("scale", transform.getScale());
    builder.addRotation("scaleOrientation", transform.getScaleOrientationAxis(),
        transform.getScaleOrientationAngle());
    builder.addVector("translation", transform.getTranslation());
    addRoot(builder.build(&nodes));
}

const WrlNode *
WrlSceneExporter::appearanceOf(SimpleBody *bodyRef, BOOLEAN linesOrPoints)
{
    /// ARENA: node of the `nodes` list; deleted with the exported document; may be null.
    const WrlNode *materialRef = materialOf(bodyRef->getMaterial(), linesOrPoints);
    /// ARENA: node of the `nodes` list; deleted with the exported document; may be null.
    const WrlNode *textureRef = bodyRef->getTexture() == NULL ? NULL : textureOf(bodyRef->getTexture());
    if ( materialRef == NULL && textureRef == NULL ) {
        return NULL;
    }
    _WrlNodeBuilder builder("Appearance", configuration.isOmittingDefaults());
    builder.addNode("material", materialRef);
    builder.addNode("texture", textureRef);
    return builder.build(&nodes);
}

/**
The inverse of `WrlSceneImporter::importMaterial`. The material that a
Shape without Material gives (unlit white: black but for its emission)
is written as no Material. Lines and points take only the emission.
*/
const WrlNode *
WrlSceneExporter::materialOf(const SimpleMaterial *materialRef, BOOLEAN linesOrPoints)
{
    if ( materialRef == NULL ) {
        return NULL;
    }
    /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
    const WrlNode *const *knownRef = materialNodes.get(materialRef);
    if ( knownRef != NULL ) {
        return *knownRef;
    }
    ColorRgb ambient = materialRef->getAmbient();
    ColorRgb diffuse = materialRef->getDiffuse();
    ColorRgb specular = materialRef->getSpecular();
    ColorRgb emission = materialRef->getEmission();
    String name = materialRef->getName();
    BOOLEAN black = ambient.r() == 0.0 && ambient.g() == 0.0 && ambient.b() == 0.0 &&
        diffuse.r() == 0.0 && diffuse.g() == 0.0 && diffuse.b() == 0.0 &&
        specular.r() == 0.0 && specular.g() == 0.0 && specular.b() == 0.0;
    if ( black && emission.r() == 1.0 && emission.g() == 1.0 && emission.b() == 1.0 &&
         materialRef->getOpacity() == 1.0 ) {
        materialNodes.put(materialRef, (const WrlNode *)NULL);
        return NULL;
    }

    _WrlNodeBuilder builder("Material", configuration.isOmittingDefaults());
    builder.setDefName(identifierOf(name));
    builder.addVector("emissiveColor", Vector3Dd(emission.r(), emission.g(), emission.b()));
    builder.addNumber("transparency", 1.0 - materialRef->getOpacity());
    if ( !linesOrPoints ) {
        // ambient = ambientIntensity x diffuseColor (4.14.4)
        double diffuseSum = diffuse.r() + diffuse.g() + diffuse.b();
        double ratio = diffuseSum > 0.0 ? (ambient.r() + ambient.g() + ambient.b()) / diffuseSum : 0.0;
        double tolerance = PROPORTION_TOLERANCE * Cpp98Support::fmax(1.0, diffuseSum);
        if ( fabs(ambient.r() - ratio * diffuse.r()) > tolerance ||
             fabs(ambient.g() - ratio * diffuse.g()) > tolerance ||
             fabs(ambient.b() - ratio * diffuse.b()) > tolerance ) {
            report(String("material ") + name + ": the ambient color is not a multiple of the diffuse "
                "color, so ambientIntensity is their mean ratio");
        }
        if ( ratio > 1.0 ) {
            report(String("material ") + name + ": ambientIntensity above 1 is written as 1");
            ratio = 1.0;
        }
        double shininess = materialRef->getPhongExponent() / 128.0;
        if ( shininess > 1.0 ) {
            report(String("material ") + name + ": a Phong exponent above 128 is written as 128");
            shininess = 1.0;
        }
        builder.addNumber("ambientIntensity", ratio);
        builder.addVector("diffuseColor", Vector3Dd(diffuse.r(), diffuse.g(), diffuse.b()));
        builder.addNumber("shininess", shininess);
        builder.addVector("specularColor", Vector3Dd(specular.r(), specular.g(), specular.b()));
        ColorRgb transmittance = materialRef->getTransmittance();
        if ( materialRef->getReflectionCoefficient() != 0.0 || materialRef->getRefractionCoefficient() != 0.0 ||
             transmittance.r() != 0.0 || transmittance.g() != 0.0 || transmittance.b() != 0.0 ) {
            report(String("material ") + name + ": reflection, refraction and transmittance are left out");
        }
    }
    /// ARENA: node of the `nodes` list; deleted with the exported document.
    const WrlNode *nodeRef = builder.build(&nodes);
    materialNodes.put(materialRef, nodeRef);
    return nodeRef;
}

/// A PixelTexture (6.33, 5.5): its rows from the bottom one (the last row of a VITRAL image), as `WrlSceneImporter::importTexture` reads them
const WrlNode *
WrlSceneExporter::textureOf(Image *imageRef)
{
    /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
    const WrlNode *const *knownRef = textureNodes.get(imageRef);
    if ( knownRef != NULL ) {
        return *knownRef;
    }
    /// BORROW: parameter `imageRef`; valid in this function; never deleted here.
    RGBAImageUncompressed *rgbaRef = (imageRef != NULL && imageRef->instanceOf(RGBAImageUncompressed::CLASS) ? (RGBAImageUncompressed *)imageRef : (RGBAImageUncompressed *)NULL);
    int width = imageRef->getXSize();
    int height = imageRef->getYSize();
    ArrayList<double> values;
    values.add(width);
    values.add(height);
    values.add(rgbaRef != NULL ? 4 : 3);
    for ( int y = height - 1; y >= 0; y-- ) {
        for ( int x = 0; x < width; x++ ) {
            double r, g, b, a = 0;
            if ( rgbaRef != NULL ) {
                RGBAPixel pixel;
                rgbaRef->getPixelRgba(x, y, &pixel);
                r = ((unsigned char)(pixel.getR()));
                g = ((unsigned char)(pixel.getG()));
                b = ((unsigned char)(pixel.getB()));
                a = ((unsigned char)(pixel.getA()));
                values.add(((r * 256.0 + g) * 256.0 + b) * 256.0 + a);
            } else {
                RGBPixel pixel;
                imageRef->getPixelRgb(x, y, &pixel);
                r = ((unsigned char)(pixel.getR()));
                g = ((unsigned char)(pixel.getG()));
                b = ((unsigned char)(pixel.getB()));
                values.add((r * 256.0 + g) * 256.0 + b);
            }
        }
    }
    _WrlNodeBuilder builder("PixelTexture", configuration.isOmittingDefaults());
    builder.addValue("image", WrlFieldValue::ofNumbers(WRL_SFIMAGE, values));
    /// ARENA: node of the `nodes` list; deleted with the exported document.
    const WrlNode *nodeRef = builder.build(&nodes);
    textureNodes.put(imageRef, nodeRef);
    return nodeRef;
}
