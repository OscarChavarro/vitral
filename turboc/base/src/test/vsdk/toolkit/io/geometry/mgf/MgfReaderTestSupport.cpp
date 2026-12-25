#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/Cie.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfReader.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfReaderTestSupport.h"

static void
copyColor(const ColorRgb &color, double *out) {
    out[0] = color.getR();
    out[1] = color.getG();
    out[2] = color.getB();
}

MgfMaterialRecord::MgfMaterialRecord():
    name(),
    mgf(),
    hasEmission(FALSE),
    hasReflection(FALSE),
    hasTransmission(FALSE),
    reflectionExponent(0.0),
    transmissionExponent(0.0),
    refractionIndexReal(1.0),
    refractionIndexImaginary(0.0),
    sided(FALSE)
{
    int i;
    for ( i = 0; i < 3; i++ ) {
        emissionDiffuse[i] = 0.0;
        reflectionDiffuse[i] = 0.0;
        reflectionSpecular[i] = 0.0;
        transmissionDiffuse[i] = 0.0;
        transmissionSpecular[i] = 0.0;
    }
}

MgfFaceRecord::MgfFaceRecord():
    points(),
    normals(),
    hasNormal(),
    reversed(FALSE),
    withBackFace(FALSE),
    material(-1)
{
}

MgfSceneRecord::MgfSceneRecord():
    converter(),
    selectedMaterial(-1),
    facesInSurface(0),
    currentLevel(),
    openLevels(),
    handlePoints(),
    handleNormals(),
    handleHasNormal(),
    materials(),
    faces(),
    addedVertices(0),
    keptSurfaces(0),
    openedObjects(0),
    closedObjects(0)
{
}

int
MgfSceneRecord::defineMaterial(const MgfMaterialDefinition *definition, MgfWarningReporter * /*warnings*/) {
    MgfMaterialRecord record;
    record.name = definition->getName();
    record.mgf = definition->getMaterial();
    const PhongMaterial *material = converter.convert(definition, NULL);
    if ( material->getEmission() != NULL ) {
        record.hasEmission = TRUE;
        copyColor(material->getEmission()->getDiffuse(), record.emissionDiffuse);
    }
    if ( material->getReflection() != NULL ) {
        record.hasReflection = TRUE;
        copyColor(material->getReflection()->getDiffuse(), record.reflectionDiffuse);
        copyColor(material->getReflection()->getNonDiffuse(), record.reflectionSpecular);
        record.reflectionExponent = material->getReflection()->getExponent();
    }
    if ( material->getTransmission() != NULL ) {
        record.hasTransmission = TRUE;
        copyColor(material->getTransmission()->getDiffuse(), record.transmissionDiffuse);
        copyColor(material->getTransmission()->getNonDiffuse(), record.transmissionSpecular);
        record.transmissionExponent = material->getTransmission()->getExponent();
    }
    record.refractionIndexReal = material->getStoredRefractionIndexReal();
    record.refractionIndexImaginary = material->getStoredRefractionIndexImaginary();
    record.sided = definition->isSided();
    delete material;
    materials.add(record);
    return (int)(materials.size()) - 1;
}

void
MgfSceneRecord::selectMaterial(int materialHandle) {
    selectedMaterial = materialHandle;
}

void
MgfSceneRecord::beginSurface() {
    facesInSurface = 0;
}

BOOLEAN
MgfSceneRecord::endSurface(const String &objectName) {
    currentLevel.hasList = TRUE;
    const BOOLEAN kept = facesInSurface > 0;
    facesInSurface = 0;
    if ( kept ) {
        currentLevel.geometries++;
        keptSurfaces++;
        keptSurfaceNames.add(objectName);
    }
    return kept;
}

BOOLEAN
MgfSceneRecord::beginObject() {
    openedObjects++;
    if ( (int)(openLevels.size()) >= MAXIMUM_OBJECT_DEPTH ) {
        return FALSE;
    }
    openLevels.add(currentLevel);
    currentLevel = MgfSceneRecordLevel();
    return TRUE;
}

int
MgfSceneRecord::endObject() {
    closedObjects++;
    const BOOLEAN withGeometry = currentLevel.hasList && currentLevel.geometries > 0;
    if ( openLevels.isEmpty() ) {
        currentLevel = MgfSceneRecordLevel();
        return OBJECT_STACK_UNDERFLOW;
    }
    currentLevel = openLevels.get(openLevels.size() - 1);
    openLevels.remove(openLevels.size() - 1);
    if ( withGeometry && currentLevel.hasList ) {
        currentLevel.geometries++;
        return OBJECT_CLOSED_WITH_GEOMETRY;
    }
    return OBJECT_CLOSED_EMPTY;
}

void
MgfSceneRecord::beginScene() {
    currentLevel = MgfSceneRecordLevel();
    currentLevel.hasList = TRUE;
    openLevels.clear();
}

void
MgfSceneRecord::endScene() {
}

int
MgfSceneRecord::addVertex(const Vector3Dd &point, const Vector3Dd *normal) {
    addedVertices++;
    handlePoints.add(point);
    if ( normal != NULL ) {
        handleNormals.add(*normal);
    } else {
        handleNormals.add(Vector3Dd(0.0, 0.0, 0.0));
    }
    handleHasNormal.add(normal != NULL);
    return (int)(handlePoints.size()) - 1;
}

void
MgfSceneRecord::addBackVertex(int /*vertexHandle*/) {
}

void
MgfSceneRecord::addFace(int numberOfVertices, const int *vertexHandles, BOOLEAN reversed, BOOLEAN withBackFace) {
    MgfFaceRecord face;
    int i;
    for ( i = 0; i < numberOfVertices; i++ ) {
        face.points.add(handlePoints.get(vertexHandles[i]));
        face.normals.add(handleNormals.get(vertexHandles[i]));
        face.hasNormal.add(handleHasNormal.get(vertexHandles[i]));
    }
    face.reversed = reversed;
    face.withBackFace = withBackFace;
    face.material = selectedMaterial;
    faces.add(face);
    facesInSurface++;
}

ArrayList<Vector3Dd>
MgfSceneRecord::facePoints(const MgfFaceRecord &face) const {
    // A mirrored face is built with its orientation reversed
    ArrayList<Vector3Dd> out(face.points);
    if ( face.reversed ) {
        ArrayList<Vector3Dd> reversedPoints;
        long i;
        for ( i = out.size() - 1; i >= 0; i-- ) {
            reversedPoints.add(out.get(i));
        }
        return reversedPoints;
    }
    return out;
}

Vector3Dd
MgfSceneRecord::faceNormal(const MgfFaceRecord &face) const {
    const ArrayList<Vector3Dd> p = facePoints(face);
    Vector3Dd sum(0.0, 0.0, 0.0);
    long i;
    for ( i = 1; i + 1 < p.size(); i++ ) {
        sum = sum.add(p.get(i).subtract(p.get(0)).crossProduct(p.get(i + 1).subtract(p.get(0))));
    }
    return sum.multiply(1.0 / sum.length());
}

double
MgfSceneRecord::faceArea(const MgfFaceRecord &face) const {
    const ArrayList<Vector3Dd> p = facePoints(face);
    Vector3Dd sum(0.0, 0.0, 0.0);
    long i;
    for ( i = 1; i + 1 < p.size(); i++ ) {
        sum = sum.add(p.get(i).subtract(p.get(0)).crossProduct(p.get(i + 1).subtract(p.get(0))));
    }
    return 0.5 * sum.length();
}

double
MgfSceneRecord::totalArea() const {
    double area = 0.0;
    long i;
    for ( i = 0; i < faces.size(); i++ ) {
        area += faceArea(faces.get(i));
    }
    return area;
}

MgfTestFile::MgfTestFile():
    name(),
    text()
{
}

MgfTestFile::MgfTestFile(const String &inName, const String &inText):
    name(inName),
    text(inText)
{
}

/**
The files of a test, in memory: an "i" entity of one of them reads another
*/
class MemoryIncludeResolver : public MgfIncludeResolver {
  private:
    const ArrayList<MgfTestFile> &files;

  public:
    explicit MemoryIncludeResolver(const ArrayList<MgfTestFile> &inFiles):
        files(inFiles)
    {
    }

    PersistenceElement *open(const String &name) {
        long i;
        for ( i = 0; i < files.size(); i++ ) {
            if ( name.equals(files.get(i).getName()) ) {
                const String &text = files.get(i).getText();
                return FilePersistenceElement::ofBytes((const unsigned char *)(text.c_str()), text.length());
            }
        }
        return NULL;
    }
};

MgfSceneRecord *
MgfReaderTestSupport::read(const ArrayList<MgfTestFile> &files) {
    // The reader's defaults: 4 quarter circle divisions, two-sided surfaces allowed
    return read(files, MgfReaderConfiguration());
}

MgfSceneRecord *
MgfReaderTestSupport::read(const ArrayList<MgfTestFile> &files, const MgfReaderConfiguration &configuration) {
    MemoryIncludeResolver resolver(files);
    PersistenceElement *scene = resolver.open(files.get(0).getName());
    MgfSceneRecord *record = new MgfSceneRecord();
    MgfReader::read(scene, files.get(0).getName(), &resolver, configuration, record);
    delete scene;
    return record;
}

MgfSceneRecord *
MgfReaderTestSupport::read(const String &text) {
    return read(text, MgfReaderConfiguration());
}

MgfSceneRecord *
MgfReaderTestSupport::read(const String &text, const MgfReaderConfiguration &configuration) {
    ArrayList<MgfTestFile> files;
    files.add(MgfTestFile(String("scene.mgf"), text));
    return read(files, configuration);
}

double
MgfReaderTestSupport::gray(const double rgb[3]) {
    // Luminance weights of the reader's RGB space, as photometric
    // reflectances are measured
    const Cie colorSpace;
    return colorSpace.spectrumGray(rgb[0], rgb[1], rgb[2]);
}
