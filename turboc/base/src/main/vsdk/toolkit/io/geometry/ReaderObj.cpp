#include "java/io/BufferedReader.h"
#include "java/io/FileReader.h"
#include "java/util/ArrayList.txx"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
#include "vsdk/toolkit/media/RGBAImageUncompressed.h"
#include "vsdk/toolkit/io/geometry/ReaderObj.h"
#include "vsdk/toolkit/io/geometry/_ReaderObjLines.h"
#include "vsdk/toolkit/io/geometry/_ReaderObjMaterialLibrary.h"
#include "vsdk/toolkit/io/geometry/_ReaderObjMeshBuilder.h"
#include "vsdk/toolkit/io/geometry/_ReaderObjVertex.h"

// The state of a read.
class _ReaderObjReading {
  public:
    String path;
    ArrayList<Vector3Dd> positions;
    ArrayList<Vector3Dd> normals;
    ArrayList<Vector3Dd> textureCoordinates;
    HashMap<String, Image*> textures;
    TriangleMeshGroup* group;
    _ReaderObjMaterialLibrary materials;
    _ReaderObjMeshBuilder object;
    String problem;

    explicit _ReaderObjReading(const String& inPath)
        : path(inPath), group(new TriangleMeshGroup()), object("OBJ_default_material")
    {
    }

    // Adds the mesh of the object, if it has triangles.
    void endObject()
    {
        if ( positions.size() == 0 ) {
            return;
        }
        object.useFirstMaterialOf(materials);
        TriangleMesh mesh = object.build(positions, normals, textureCoordinates);
        if ( mesh.getNumVertices() > 0 ) {
            group->addMesh(mesh);
        }
    }
};

<<<<<<< Updated upstream
// The file of the name beside the file of the path.
static String sibling(const String& path, const String& name)
=======
static String dirnameOf(const String& path)
{
    int slash = path.lastIndexOf('/');
    int backslash = path.lastIndexOf('\\');
    int p = slash > backslash ? slash : backslash;
    if (p == -1) return String(".");
    return path.substring(0, p);
}

static String joinPath(const String& a, const String& b)
{
    if (a.isEmpty() || a.equals(".")) return b;
    return a + "/" + b;
}

static int readIndexInteger(const String& token)
>>>>>>> Stashed changes
{
    int end = path.lastIndexOf('/');
    if ( path.lastIndexOf('\\') > end ) {
        end = path.lastIndexOf('\\');
    }
    return path.substring(0, end + 1) + name;
}

// The texture of a file beside the OBJ file, read once; NULL for `(null)`
// and for files that cannot be read.
static Image* textureOf(_ReaderObjReading& reading, const String& name)
{
<<<<<<< Updated upstream
    if ( !reading.textures.containsKey(name) ) {
        Image* texture = 0;
        if ( !name.equals("(null)") ) {
            texture = (Image*)ImagePersistence::importRGBA(File(sibling(reading.path, name)));
=======
    ReaderObjVertex r;
    ArrayList<String> parts;
    // Split by '/', preserving empty tokens
    int prev = 0;
    for (int i = 0; i <= (int)text.length(); i++) {
        if (i == (int)text.length() || text.charAt(i) == '/') {
            parts.add(text.substring(prev, i));
            prev = i + 1;
>>>>>>> Stashed changes
        }
        reading.textures.put(name, texture);
    }
<<<<<<< Updated upstream
    return *reading.textures.get(name);
=======

    if (parts.size() >= 1 && !parts.get(0).isEmpty()) r.vertexPositionIndex = readIndexInteger(parts.get(0));
    if (parts.size() >= 2 && !parts.get(1).isEmpty()) r.vertexTextureCoordinateIndex = readIndexInteger(parts.get(1));
    if (parts.size() >= 3 && !parts.get(2).isEmpty()) r.vertexNormalIndex = readIndexInteger(parts.get(2));
    if (parts.size() == 2 && text.length() > 0 && text.charAt(text.length() - 1) != '/') {
        r.vertexNormalIndex = r.vertexTextureCoordinateIndex;
        r.vertexTextureCoordinateIndex = -1;
    }
    return r;
>>>>>>> Stashed changes
}

// The vector of the first numbers after the keyword; 0 for the rest.
static BOOLEAN vectorOf(_ReaderObjReading& reading, const ArrayList<String>& tokens, int count,
                        const String& line, Vector3Dd* vector)
{
<<<<<<< Updated upstream
    double values[3];
    values[0] = values[1] = values[2] = 0.0;
    int i;
    for ( i = 0; i < count; i++ ) {
        String text;
        if ( !_ReaderObjLines::token(tokens, i + 1, line, &text, &reading.problem) ) {
            return FALSE;
        }
        if ( !_ReaderObjLines::parseDouble(text, &values[i]) ) {
            return _ReaderObjLines::malformed(line, &reading.problem);
        }
    }
    if ( count < 3 && tokens.size() > 3 &&
         !_ReaderObjLines::parseDouble(tokens.get(3), &values[2]) ) {
        values[2] = 0.0;
=======
    ArrayList< ArrayList<ReaderObjVertex> > ret;

    // Skip the 'f' tag and get the rest of the line
    const char* lineStr = line.c_str();
    int offset = 0;
    while (offset < (int)line.length() && !isspace((unsigned char)lineStr[offset])) offset++;
    while (offset < (int)line.length() && isspace((unsigned char)lineStr[offset])) offset++;

    ArrayList<ReaderObjVertex> poly;
    // Parse remaining tokens (space-separated vertex specs)
    while (offset < (int)line.length()) {
        // Skip leading spaces
        while (offset < (int)line.length() && isspace((unsigned char)lineStr[offset])) offset++;
        if (offset >= (int)line.length()) break;

        // Find end of token
        int tokenStart = offset;
        while (offset < (int)line.length() && !isspace((unsigned char)lineStr[offset])) offset++;

        // Add vertex
        String token = line.substring(tokenStart, offset);
        poly.add(readFaceVertex(token));
    }

    if (poly.size() < 3) return ret;

    for (size_t i = 2; i < (size_t)poly.size(); i++) {
        ArrayList<ReaderObjVertex> tri;
        tri.add(poly.get(0));
        tri.add(poly.get((long int)i - 1));
        tri.add(poly.get((long int)i));
        ret.add(tri);
    }
    return ret;
}

static Vector3Dd readVertex(const String& line)
{
    double x = 0, y = 0, z = 0;
    sscanf(line.c_str(), "%*s %lf %lf %lf", &x, &y, &z);
    return Vector3Dd(x, y, z);
}

static Vector3Dd readVertexTexture(const String& line)
{
    double x = 0, y = 0, z = 0;
    int readCount = sscanf(line.c_str(), "%*s %lf %lf %lf", &x, &y, &z);
    if (readCount < 2) {
        sscanf(line.c_str(), "%*s %lf %lf", &x, &y);
        z = 0;
>>>>>>> Stashed changes
    }
    *vector = Vector3Dd(values[0], values[1], values[2]);
    return TRUE;
}

static BOOLEAN readLine(_ReaderObjReading& reading, const ArrayList<String>& tokens,
                        const String& line)
{
<<<<<<< Updated upstream
    const String& keyword = tokens.get(0);
    Vector3Dd vector;
    String argument;
    if ( keyword.equals("v") || keyword.equals("vn") ) {
        if ( !vectorOf(reading, tokens, 3, line, &vector) ) {
            return FALSE;
        }
        if ( keyword.equals("v") ) {
            reading.positions.add(vector);
        }
        else {
            reading.normals.add(vector);
=======
    materialNames.clear();
    materialValues.clear();
    char tagStr[256] = {0}, mtlFileStr[256] = {0};
    sscanf(mtllibLine.c_str(), "%255s %255s", tagStr, mtlFileStr);
    String mtlFile(mtlFileStr);
    if (mtlFile.isEmpty()) return;

    String mtlPath = joinPath(dirnameOf(objFile), mtlFile);
    const String platformName = File::toPlatformName(mtlPath);
    FILE* in = fopen(platformName.c_str(), "r");
    if (!in) return;

    SimpleMaterial active;
    active = active.withDoubleSided(FALSE).withName("default");
    BOOLEAN hasRealMaterial = FALSE;

    char line[1024];
    while (fgets(line, sizeof(line), in)) {
        char cmdStr[256] = {0};
        sscanf(line, "%255s", cmdStr);
        String cmd(cmdStr);
        if (cmd.equals("Ns")) {
            double v;
            if (sscanf(line, "%*s %lf", &v) == 1) active = active.withPhongExponent(v);
        }
        else if (cmd.equals("d")) {
            double v;
            if (sscanf(line, "%*s %lf", &v) == 1) active = active.withOpacity(v);
        }
        else if (cmd.equals("Tr")) {
            double tr;
            if (sscanf(line, "%*s %lf", &tr) == 1) active = active.withOpacity(1.0 - tr);
        }
        else if (cmd.equals("Kd")) {
            double r, g, b;
            if (sscanf(line, "%*s %lf %lf %lf", &r, &g, &b) == 3) active = active.withDiffuse(ColorRgb(r, g, b));
        }
        else if (cmd.equals("Ka")) {
            double r, g, b;
            if (sscanf(line, "%*s %lf %lf %lf", &r, &g, &b) == 3) active = active.withAmbient(ColorRgb(r, g, b));
        }
        else if (cmd.equals("Ks")) {
            double r, g, b;
            if (sscanf(line, "%*s %lf %lf %lf", &r, &g, &b) == 3) active = active.withSpecular(ColorRgb(r, g, b));
        }
        else if (cmd.equals("Ke")) {
            double r, g, b;
            if (sscanf(line, "%*s %lf %lf %lf", &r, &g, &b) == 3) active = active.withEmission(ColorRgb(r, g, b));
        }
        else if (cmd.equals("Kt") || cmd.equals("Tf")) {
            double r, g, b;
            if (sscanf(line, "%*s %lf %lf %lf", &r, &g, &b) == 3) active = active.withTransmittance(ColorRgb(r, g, b));
        }
        else if (cmd.equals("Ni")) {
            double ior;
            if (sscanf(line, "%*s %lf", &ior) == 1) active = active.withIndexOfRefraction(ior);
        }
        else if (cmd.equals("illum")) {
            // Ignored by Vitral material model.
        }
        else if (cmd.equals("newmtl")) {
            char nameStr[256] = {0};
            sscanf(line, "%*s %255s", nameStr);
            String name(nameStr);
            if (hasRealMaterial) {
                materialNames.add(active.getName());
                materialValues.add(active);
            }
            active = SimpleMaterial().withDoubleSided(FALSE).withName(name);
            hasRealMaterial = TRUE;
>>>>>>> Stashed changes
        }
    }
    else if ( keyword.equals("vt") ) {
        if ( !vectorOf(reading, tokens, 2, line, &vector) ) {
            return FALSE;
        }
        reading.textureCoordinates.add(vector);
    }
<<<<<<< Updated upstream
    else if ( keyword.equals("f") ) {
        ArrayList<_ReaderObjVertex> corners;
        long int i;
        for ( i = 1; i < tokens.size(); i++ ) {
            corners.add(_ReaderObjVertex::parse(tokens.get(i)));
=======

    ArrayList<ReaderObjVertex> finalVertexes;

    long i;
    for (i = 0; i < triangleDatasetsArray.size(); i++) {
        for (int k = 0; k < 3; k++) {
            ReaderObjVertex p = triangleDatasetsArray.get(i).get(k);
            int vertexIdx = -1;
            for (long int vi = 0; vi < finalVertexes.size(); vi++) {
                if (finalVertexes.get(vi) == p) {
                    vertexIdx = (int)vi;
                    break;
                }
            }
            if (vertexIdx < 0) {
                vertexIdx = (int)finalVertexes.size();
                finalVertexes.add(p);
            }
            triangleDatasetsArray.get(i).get(k).vertexPositionIndex = vertexIdx;
>>>>>>> Stashed changes
        }
        reading.object.addPolygon(corners);
    }
<<<<<<< Updated upstream
    else if ( keyword.equals("mtllib") || keyword.equals("usemtl") || keyword.equals("usemap") ) {
        // The name after the keyword
        if ( !_ReaderObjLines::token(tokens, 1, line, &argument, &reading.problem) ) {
            return FALSE;
        }
        if ( keyword.equals("mtllib") ) {
            reading.materials = _ReaderObjMaterialLibrary();
            return _ReaderObjMaterialLibrary::read(sibling(reading.path, argument),
                                                   &reading.materials, &reading.problem);
        }
        if ( keyword.equals("usemtl") ) {
            reading.object.useMaterial(reading.materials.get(argument));
=======

    ArrayList<Vertex> newVertexArray;
    newVertexArray.ensureCapacity((long int)finalVertexes.size());
    const double pi = acos(-1.0);
    Matrix4x4d R;
    R = R.axisRotation(90.0 * pi / 180.0, Vector3Dd(1, 0, 0));

    for (i = 0; i < finalVertexes.size(); i++) {
        int srcPos = resolveObjIndex(
            finalVertexes.get(i).vertexPositionIndex, (int)vertexPositionsArray.size());
        if (srcPos < 0 || srcPos >= (int)vertexPositionsArray.size()) srcPos = 0;
        Vertex vtx(R.multiply(vertexPositionsArray.get((long int)srcPos)));

        int ti = resolveObjIndex(finalVertexes.get(i).vertexTextureCoordinateIndex,
            (int)vertexTextureCoordinatesArray.size());
        if (ti >= 0 && ti < (int)vertexTextureCoordinatesArray.size()) {
            vtx.u = vertexTextureCoordinatesArray.get((long int)ti).x();
            vtx.v = vertexTextureCoordinatesArray.get((long int)ti).y();
        }

        int ni =
            resolveObjIndex(finalVertexes.get(i).vertexNormalIndex, (int)vertexNormalsArray.size());
        if (ni >= 0 && ni < (int)vertexNormalsArray.size()) {
            vtx.normal = R.multiply(vertexNormalsArray.get((long int)ni));
>>>>>>> Stashed changes
        }
        else {
            reading.object.useTexture(textureOf(reading, argument));
        }
<<<<<<< Updated upstream
    }
    else if ( keyword.equals("o") || keyword.equals("g") ) {
        String name = tokens.size() > 1 ? tokens.get(1) : reading.object.getName();
        if ( reading.positions.size() == 0 ) {
            // Before the first position, the object only gets a name
            reading.object.setName(name);
        }
        else {
            reading.endObject();
            reading.object = _ReaderObjMeshBuilder(name);
        }
=======
        newVertexArray.add(vtx);
    }

    ArrayList<Triangle> newTriangleArray;
    newTriangleArray.ensureCapacity((long int)triangleDatasetsArray.size());
    for (i = 0; i < triangleDatasetsArray.size(); i++) newTriangleArray.add(Triangle());
    for (i = 0; i < triangleDatasetsArray.size(); i++) {
        newTriangleArray.get((long int)i).setPoint0(triangleDatasetsArray.get(i).get(0).vertexPositionIndex);
        newTriangleArray.get((long int)i).setPoint1(triangleDatasetsArray.get(i).get(1).vertexPositionIndex);
        newTriangleArray.get((long int)i).setPoint2(triangleDatasetsArray.get(i).get(2).vertexPositionIndex);
    }

    mesh.setVertexes(newVertexArray, TRUE, FALSE, FALSE, TRUE);
    mesh.setTriangles(newTriangleArray);

    mesh.setMaterials(nextMaterialsArray);

    ArrayList<int> auxMaterialRange;
    auxMaterialRange.add((int)triangleDatasetsArray.size());
    auxMaterialRange.add((int)nextMaterialsArray.size() - 1);
    materialTriangleRangeTable.add(auxMaterialRange);

    ArrayList< ArrayList<int> > materialRanges;
    for (i = 0; i < materialTriangleRangeTable.size(); i++) {
        ArrayList<int> row;
        row.add(0); row.add(0);
        materialRanges.add(row);
    }
    for (i = 1; i < materialTriangleRangeTable.size(); i++) {
        materialRanges.get((long int)i).get(0) = materialTriangleRangeTable.get(i).get(0);
        materialRanges.get((long int)i).get(1) = materialTriangleRangeTable.get(i - 1).get(1);
    }
    mesh.setMaterialRanges(materialRanges);

    mesh.setTextures(nextTexturesArray);

    int numTextureSpans = 0;
    size_t textureIndex;
    for (textureIndex = 0; textureIndex < (size_t)textureSpanTriangleRangeTable.size(); textureIndex++) {
        numTextureSpans += (int)textureSpanTriangleRangeTable.get(textureIndex).size();
    }

    ArrayList< ArrayList<int> > textureRangesTmp;
    for (textureIndex = 0; textureIndex < (size_t)textureSpanTriangleRangeTable.size(); textureIndex++) {
        for (size_t j = 0; j < (size_t)textureSpanTriangleRangeTable.get(textureIndex).size(); j++) {
            ArrayList<int> row;
            row.add(textureSpanTriangleRangeTable.get(textureIndex).get(j).get(1));
            row.add((int)textureIndex);
            textureRangesTmp.add(row);
        }
    }
    for (i = 1; i < textureRangesTmp.size(); i++) {
        ArrayList<int> key = textureRangesTmp.get(i);
        long int j = i - 1;
        while (j >= 0 && textureRangesTmp.get(j).get(0) > key.get(0)) {
            textureRangesTmp.get(j + 1) = textureRangesTmp.get(j);
            j--;
        }
        textureRangesTmp.get(j + 1) = key;
    }
    ArrayList< ArrayList<int> > textureRanges;
    for (i = 0; i < textureRangesTmp.size(); i++) {
        ArrayList<int> row;
        row.add(textureRangesTmp.get(i).get(0));
        row.add(textureRangesTmp.get(i).get(1));
        textureRanges.add(row);
>>>>>>> Stashed changes
    }
    // comments, smoothing groups and other statements are not used
    return TRUE;
}

// The group of the meshes of the file; NULL, with the problem, where Java
// throws.
static TriangleMeshGroup* readFile(const File& file, String* problem)
{
<<<<<<< Updated upstream
    if ( !file.isFile() || !file.canRead() ) {
        *problem = String("OBJ file \"") + file.getPath() + "\" cannot be read";
        return 0;
    }
    _ReaderObjReading reading(file.getPath());
    FileReader fileReader(file);
    BufferedReader input(&fileReader);
    String line;
    BOOLEAN read = TRUE;
    while ( read && input.readLine(line) ) {
        ArrayList<String> tokens = _ReaderObjLines::tokens(line);
        if ( tokens.size() > 0 ) {
            read = readLine(reading, tokens, line);
        }
    }
    input.close();
    if ( !read ) {
        *problem = reading.problem;
        delete reading.group;
        return 0;
    }
    reading.endObject();
    return reading.group;
=======
    if (nextMaterialsArray.size() > 0 || materialValues.size() == 0) {
        return;
    }
    nextMaterialsArray.add(new SimpleMaterial(materialValues.get(0)));
    ArrayList<int> r;
    r.add(0);
    r.add(0);
    materialTriangleRangeTable.add(r);
>>>>>>> Stashed changes
}

static SimpleMaterial defaultMaterial()
{
<<<<<<< Updated upstream
    return SimpleMaterial()
        .withAmbient(ColorRgb(0.2, 0.2, 0.2))
        .withDiffuse(ColorRgb(0.5, 0.9, 0.5))
        .withSpecular(ColorRgb(1, 1, 1))
        .withDoubleSided(FALSE);
}

void ReaderObj::importEnvironment(const File& sceneFile, SimpleScene* scene, String* problem)
{
    if ( scene == 0 ) {
        return;
    }
    String failure;
    TriangleMeshGroup* group = readFile(sceneFile, &failure);
    if ( group == 0 ) {
        if ( problem != 0 ) {
            *problem = failure;
        }
        else {
            Logger::reportMessage("ReaderObj", Logger::ERROR, "importEnvironment", failure);
=======
    const String fileName = sceneFile.getPath().c_str();
    const String platformName = File::toPlatformName(fileName);
    FILE* in = fopen(platformName.c_str(), "r");
    if (!in) return new TriangleMeshGroup();

    ArrayList<Vector3Dd> vertexPositionsArray;
    ArrayList<Vector3Dd> vertexNormalsArray;
    ArrayList<Vector3Dd> vertexTextureCoordinatesArray;
    ArrayList< ArrayList<ReaderObjVertex> > triangleDatasetsArray;

    String nextGeometricObjectName = "OBJ_default_material";
    ArrayList<Image*> nextTexturesArray;
    ArrayList<SimpleMaterial*> nextMaterialsArray;

    ArrayList<TriangleMesh> meshGroup;
    ArrayList< ArrayList< ArrayList<int> > > textureSpanTriangleRangeTable;
    ArrayList< ArrayList<int> > initialTextureSpans;
    ArrayList<int> initialTextureRange;
    initialTextureRange.add(0);
    initialTextureRange.add(0);
    initialTextureSpans.add(initialTextureRange);
    textureSpanTriangleRangeTable.add(initialTextureSpans);
    ArrayList< ArrayList<int> > materialTriangleRangeTable;

    HashMap<String, Image*> texturesHashMap;
    ArrayList<String> materialNames;
    ArrayList<SimpleMaterial> materialValues;
    int textureIndex = 0;

    char lineBuf[1024];
    while (fgets(lineBuf, sizeof(lineBuf), in)) {
        String javaLine(lineBuf);
        if (javaLine.lastIndexOf("mtllib ", 0) == 0) {
            readMaterials(javaLine, fileName, materialNames, materialValues);
        }
        if (javaLine.lastIndexOf("usemtl ", 0) == 0) {
            char tStr[256] = {0}, matNameStr[256] = {0};
            sscanf(lineBuf, "%255s %255s", tStr, matNameStr);
            String matName(matNameStr);
            BOOLEAN found = FALSE;
            for (long int mi = 0; mi < materialNames.size(); mi++) {
                if (materialNames.get(mi).equals(matName)) {
                    nextMaterialsArray.add(new SimpleMaterial(materialValues.get(mi)));
                    found = TRUE;
                    break;
                }
            }
            if (!found) nextMaterialsArray.add(new SimpleMaterial());
            ArrayList<int> r;
            r.add((int)triangleDatasetsArray.size());
            r.add((int)nextMaterialsArray.size() - 1);
            materialTriangleRangeTable.add(r);
        }
        if (javaLine.lastIndexOf("v ", 0) == 0) vertexPositionsArray.add(readVertex(javaLine));
        if (javaLine.lastIndexOf("vn ", 0) == 0) vertexNormalsArray.add(readVertex(javaLine));
        if (javaLine.lastIndexOf("vt ", 0) == 0) vertexTextureCoordinatesArray.add(readVertexTexture(javaLine));
        if (javaLine.lastIndexOf("f ", 0) == 0) {
            ArrayList< ArrayList<ReaderObjVertex> > fan = readPolygonAsTriangleFan(javaLine);
            for (size_t i = 0; i < (size_t)fan.size(); i++) triangleDatasetsArray.add(fan.get(i));
        }
        if (javaLine.lastIndexOf("usemap ", 0) == 0) {
            char tStr[256] = {0}, texNameStr[256] = {0};
            sscanf(lineBuf, "%255s %255s", tStr, texNameStr);
            String texName(texNameStr);

            if (!texturesHashMap.containsKey(texName)) {
                Image* tex = 0;
                if (!texName.equals("(null)")) {
                    String texPath = joinPath(dirnameOf(fileName), texName);
                    // Turbo C++ 3.0 does not apply the derived-to-base
                    // conversion through this static factory result.
                    tex = (Image*)ImagePersistence::importRGBA(File(texPath.c_str()));
                }
                texturesHashMap.put(texName, tex);
                if (tex != 0) {
                    nextTexturesArray.add(tex);
                    textureSpanTriangleRangeTable.add(ArrayList< ArrayList<int> >());
                    textureIndex = (int)nextTexturesArray.size();
                }
                else {
                    textureIndex = 0;
                }
            }
            else {
                Image* tex = *texturesHashMap.get(texName);
                if (tex == 0) {
                    textureIndex = 0;
                }
                else {
                    textureIndex = 0;
                    for (long int i = 0; i < nextTexturesArray.size(); i++) {
                        if (nextTexturesArray.get(i) == tex) { textureIndex = (int)i + 1; break; }
                    }
                    if (textureIndex == 0) {
                        nextTexturesArray.add(tex);
                        textureSpanTriangleRangeTable.add(ArrayList< ArrayList<int> >());
                        textureIndex = (int)nextTexturesArray.size();
                    }
                }
            }

            while ((size_t)textureIndex >= (size_t)textureSpanTriangleRangeTable.size()) {
                textureSpanTriangleRangeTable.add(ArrayList< ArrayList<int> >());
            }
            ArrayList<int> newRange;
            newRange.add((int)triangleDatasetsArray.size());
            newRange.add(0);
            textureSpanTriangleRangeTable.get((size_t)textureIndex).add(newRange);
        }
        if (javaLine.lastIndexOf("o ", 0) == 0 || javaLine.lastIndexOf("g ", 0) == 0) {
            if (vertexPositionsArray.size() > 0) {
                ensureMaterialSelection(nextMaterialsArray, materialValues,
                    materialTriangleRangeTable);
                addMeshToGroup(meshGroup, nextGeometricObjectName,
                               vertexPositionsArray, vertexNormalsArray, vertexTextureCoordinatesArray,
                               triangleDatasetsArray, nextTexturesArray, textureSpanTriangleRangeTable,
                               nextMaterialsArray, materialTriangleRangeTable);
            }

            char tStr[256] = {0}, nameStr[256] = {0};
            sscanf(lineBuf, "%255s %255s", tStr, nameStr);
            nextGeometricObjectName = String(nameStr);

            if (vertexPositionsArray.size() > 0) {
                nextTexturesArray.clear();
                nextMaterialsArray.clear();
                triangleDatasetsArray.clear();
                materialTriangleRangeTable.clear();
                textureSpanTriangleRangeTable.clear();
                ArrayList< ArrayList<int> > defaultTextureSpans;
                ArrayList<int> defaultTextureRange;
                defaultTextureRange.add(0);
                defaultTextureRange.add(0);
                defaultTextureSpans.add(defaultTextureRange);
                textureSpanTriangleRangeTable.add(defaultTextureSpans);
                textureIndex = 0;
            }
>>>>>>> Stashed changes
        }
        return;
    }
<<<<<<< Updated upstream
    SimpleBody* body = new SimpleBody();
    body->setGeometry(group);
    body->setPosition(Vector3Dd());
    body->setRotation(Matrix4x4d());
    body->setRotationInverse(Matrix4x4d());
    body->setMaterial(new SimpleMaterial(defaultMaterial()));
    scene->getSimpleBodies().add(body);
=======

    if (vertexPositionsArray.size() > 0) {
        ensureMaterialSelection(nextMaterialsArray, materialValues,
            materialTriangleRangeTable);
        addMeshToGroup(meshGroup, nextGeometricObjectName,
                       vertexPositionsArray, vertexNormalsArray, vertexTextureCoordinatesArray,
                       triangleDatasetsArray, nextTexturesArray, textureSpanTriangleRangeTable,
                       nextMaterialsArray, materialTriangleRangeTable);
    }

    fclose(in);

    TriangleMeshGroup* finalGroup = new TriangleMeshGroup();
    for (long int i = 0; i < meshGroup.size(); i++) {
        if (meshGroup.get(i).getNumVertices() > 0) finalGroup->addMesh(meshGroup.get(i));
    }

    nextMaterialsArray.clear();
    return finalGroup;
}

static void addThing(TriangleMeshGroup* g, ArrayList<SimpleBody*>& bodies)
{
    if (g == 0) return;
    SimpleBody* thing = new SimpleBody();
    thing->setGeometry(g);
    thing->setPosition(Vector3Dd());
    thing->setRotation(Matrix4x4d());
    thing->setRotationInverse(Matrix4x4d());
    thing->setMaterial(new SimpleMaterial(defaultMaterial()));
    bodies.add(thing);
}

void ReaderObj::importEnvironment(const File& sceneFile, SimpleScene* scene)
{
    if (scene == 0) return;
    TriangleMeshGroup* mg = readObj(sceneFile);
    addThing(mg, scene->getSimpleBodies());
>>>>>>> Stashed changes
}
