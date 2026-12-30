#ifndef __MGF_READER_TEST_SUPPORT__
#define __MGF_READER_TEST_SUPPORT__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfMaterialConverter.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfReaderConfiguration.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfSceneBuilder.h"

/**
A material as the reader defined it: the MGF material of its
MgfMaterialDefinition, and the lobes the default MgfMaterialConverter makes
of it
*/
class MgfMaterialRecord {
  public:
    String name;
    MgfMaterial mgf;
    BOOLEAN hasEmission;
    BOOLEAN hasReflection;
    BOOLEAN hasTransmission;
    // Diffuse and non diffuse RGB of each lobe, and its exponent
    double emissionDiffuse[3];
    double reflectionDiffuse[3];
    double reflectionSpecular[3];
    double reflectionExponent;
    double transmissionDiffuse[3];
    double transmissionSpecular[3];
    double transmissionExponent;
    double refractionIndexReal;
    double refractionIndexImaginary;
    BOOLEAN sided;

    MgfMaterialRecord();
};

/**
A face as the reader gave it: its vertex positions and normals (resolved from
the handles when the face was given), the mirroring flag, whether it has a
back face twin, and the material handle selected when it was given
*/
class MgfFaceRecord {
  public:
    ArrayList<Vector3Dd> points;
    ArrayList<Vector3Dd> normals;
    ArrayList<BOOLEAN> hasNormal;
    BOOLEAN reversed;
    BOOLEAN withBackFace;
    int material;

    MgfFaceRecord();
};

// C++ port note: equality of the elements of ArrayList (see vsdkEquals in
// Objects.h), by identity of their names and handles
inline BOOLEAN
vsdkEquals(const MgfMaterialRecord &a, const MgfMaterialRecord &b)
{
    return a.name.equals(b.name) && a.sided == b.sided;
}

inline BOOLEAN
vsdkEquals(const MgfFaceRecord &a, const MgfFaceRecord &b)
{
    return a.material == b.material && a.reversed == b.reversed &&
        a.withBackFace == b.withBackFace && a.points.equals(b.points);
}

/**
One open level of MgfSceneRecord: the scene or an object.
C++ port note: a class of its own (nested in MgfSceneRecord in the cpp
port), as its vsdkEquals for ArrayList is declared before MgfSceneRecord
*/
class MgfSceneRecordLevel {
  public:
    BOOLEAN hasList;
    int geometries;

    MgfSceneRecordLevel(): hasList(FALSE), geometries(0) {}
};

inline BOOLEAN
vsdkEquals(const MgfSceneRecordLevel &a, const MgfSceneRecordLevel &b)
{
    return a.hasList == b.hasList && a.geometries == b.geometries;
}

/**
What the reader gave a scene builder while reading one scene: every call is
recorded. Its answers are those of RenderPark's builder, where the reader
comes from: vertex and material handles in creation order, a surface kept
when it has faces, objects nested at most MAXIMUM_OBJECT_DEPTH deep, and an
object closed with geometry when it kept a surface or an object and the
enclosing level has held one surface already (RenderPark creates the list of
a level at its first surface end).
*/
class MgfSceneRecord : public MgfSceneBuilder {
  private:
    enum { MAXIMUM_OBJECT_DEPTH = 100 };

    MgfMaterialConverter converter;
    int selectedMaterial;
    int facesInSurface;
    MgfSceneRecordLevel currentLevel;
    ArrayList<MgfSceneRecordLevel> openLevels;

    // Vertex of each handle given
    ArrayList<Vector3Dd> handlePoints;
    ArrayList<Vector3Dd> handleNormals;
    ArrayList<BOOLEAN> handleHasNormal;

  public:
    ArrayList<MgfMaterialRecord> materials;
    ArrayList<MgfFaceRecord> faces;
    int addedVertices;
    int keptSurfaces;
    // Object name given with each kept surface
    ArrayList<String> keptSurfaceNames;
    int openedObjects;
    int closedObjects;

    MgfSceneRecord();

    int defineMaterial(const MgfMaterialDefinition *definition, MgfWarningReporter *warnings);
    void selectMaterial(int materialHandle);
    void beginSurface();
    BOOLEAN endSurface(const String &objectName);
    BOOLEAN beginObject();
    int endObject();
    void beginScene();
    void endScene();
    int addVertex(const Vector3Dd &point, const Vector3Dd *normal);
    void addBackVertex(int vertexHandle);
    void addFace(int numberOfVertices, const int *vertexHandles, BOOLEAN reversed, BOOLEAN withBackFace);

    /// Vertex positions of a face, in the order of its orientation
    ArrayList<Vector3Dd> facePoints(const MgfFaceRecord &face) const;
    /// Unit normal of a face by the right hand rule over its oriented points
    Vector3Dd faceNormal(const MgfFaceRecord &face) const;
    double faceArea(const MgfFaceRecord &face) const;
    double totalArea() const;
};

/**
A file of a test, in memory: its name and its text.
C++ port note: the std::pair<std::string, std::string> of the cpp port
*/
class MgfTestFile {
  private:
    String name;
    String text;

  public:
    // Only used by ArrayList
    MgfTestFile();
    MgfTestFile(const String &inName, const String &inText);

    const String &getName() const { return name; }
    const String &getText() const { return text; }
};

inline BOOLEAN
vsdkEquals(const MgfTestFile &a, const MgfTestFile &b)
{
    return a.getName().equals(b.getName()) && a.getText().equals(b.getText());
}

/**
Reads MGF text, held in memory, with the reader's default configuration (or
the one given) into an MgfSceneRecord. The first file is read; the others are there for
its includes. Returns the record of the builder calls.
*/
class MgfReaderTestSupport {
  public:
    static MgfSceneRecord *read(const ArrayList<MgfTestFile> &files);
    static MgfSceneRecord *read(const ArrayList<MgfTestFile> &files, const MgfReaderConfiguration &configuration);
    static MgfSceneRecord *read(const String &text);
    static MgfSceneRecord *read(const String &text, const MgfReaderConfiguration &configuration);
    static double gray(const double rgb[3]);
};

#endif
