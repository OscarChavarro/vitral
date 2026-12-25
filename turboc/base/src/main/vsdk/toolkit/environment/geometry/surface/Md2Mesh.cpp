#include <ctype.h>
#include <stddef.h>

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/Md2Mesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/media/image/Image.h"
/**
C++ port note: the triangle list is never null, so a model without
triangles has it empty.
*/
TriangleMesh* Md2Mesh::exportToTriangleMesh(int frame) const
{
    if ( frame < 0 || frame >= frameVertices.size() || triangles.size() == 0 ) {
        return NULL;
    }
    const ArrayList<float>& vertices = frameVertices.get(frame);
    /// OWN: returned to the caller.
    TriangleMesh* mesh = new TriangleMesh();
    long count = numTriangles < triangles.size() / 2 ?
        numTriangles : triangles.size() / 2;
    long i;
    int j;

    mesh->initVertexPositionsArray((int)(vertices.size() / 3));
    ArrayList<double>& positions = mesh->getVertexPositions();
    for ( i = 0; i < positions.size(); i++ ) {
        positions.get(i) = vertices.get(i);
    }
    mesh->initTriangleArrays((int)count);
    ArrayList<int>& indexes = mesh->getTriangleIndexes();
    for ( i = 0; i < count; i++ ) {
        // triangles[2*i] are the vertex indexes, triangles[2*i+1] the
        // texture coordinate indexes
        for ( j = 0; j < 3; j++ ) {
            indexes.get(3*i+j) = triangles.get(2*i).get(j);
        }
    }
    return mesh;
}

_AnimationInfo::_AnimationInfo() : start(0), end(0) {}
_AnimationInfo::_AnimationInfo(const _AnimationInfo& ai) : name(ai.name), start(ai.start), end(ai.end) {}

Md2Mesh::Md2Mesh()
    : ident(0), version(0), skinWidth(0), skinHeight(0), frameSize(0),
      numSkins(0), numVertices(0), numTexCoords(0), numTriangles(0),
      numGlCommands(0), numFrames(0), offsetSkins(0), offsetTexCoords(0),
      offsetTriangles(0), offsetFrames(0), offsetGlCommands(0), offsetEnd(0),
      frameTimeSeg(0.25f), elapsedTimeSeg(0.0f), currentAnimationInd(0), maxAnimationInd(0)
{
}

Md2Mesh::~Md2Mesh()
{
    deleteSkins();
}

void Md2Mesh::deleteSkins()
{
    for (long int i = 0; i < skins.size(); i++) {
        delete skins.get(i);
    }
    skins.clear();
}

short Md2Mesh::getMaxAnimationInd() const { return maxAnimationInd; }
void Md2Mesh::setMaxAnimationInd(short m) { maxAnimationInd = m; }
short Md2Mesh::getCurrentAnimationInd() const { return currentAnimationInd; }
void Md2Mesh::setCurrentAnimationInd(short c)
{
    short denom = (short)(maxAnimationInd + 1);
    currentAnimationInd = (denom > 0) ? (short)(c % denom) : 0;
}
float Md2Mesh::getFrameTimeSeg() const { return frameTimeSeg; }
void Md2Mesh::setFrameTimeSeg(float f) { frameTimeSeg = f; }
float Md2Mesh::getElapsedTimeSeg() const { return elapsedTimeSeg; }
void Md2Mesh::setElapsedTimeSeg(float e) { elapsedTimeSeg = e; }

void Md2Mesh::returnStartEndAnim(short inIndex, short outStartEndRef[2])
{
    if (frameNames.size() == 0) {
        outStartEndRef[0] = 0;
        outStartEndRef[1] = 0;
        return;
    }
    if (aniInfos.size() == 0) {
        fillAniInfo();
    }
    if (inIndex < 0 || inIndex >= (short)aniInfos.size()) {
        outStartEndRef[0] = 0;
        outStartEndRef[1] = 0;
        return;
    }
    outStartEndRef[0] = aniInfos.get(inIndex).getStart();
    outStartEndRef[1] = aniInfos.get(inIndex).getEnd();
}

void Md2Mesh::returnStartEndAnim(const String& inNameAnim, short outStartEndRef[2])
{
    if (frameNames.size() == 0) {
        outStartEndRef[0] = 0;
        outStartEndRef[1] = 0;
        return;
    }
    if (aniInfos.size() == 0) {
        fillAniInfo();
    }
    /// BORROW: result of `Md2Mesh::getAniInfo`; valid in this function; never deleted here.
    _AnimationInfo* aiRef = getAniInfo(inNameAnim);
    if (aiRef != 0) {
        outStartEndRef[0] = aiRef->getStart();
        outStartEndRef[1] = aiRef->getEnd();
    }
    else {
        outStartEndRef[0] = 0;
        outStartEndRef[1] = 0;
    }
}

String Md2Mesh::getAnimationName(short index)
{
    int safeIndex = index;

    if (frameNames.size() == 0) {
        return String("");
    }
    if (aniInfos.size() == 0) {
        fillAniInfo();
    }
    if (aniInfos.size() == 0) {
        return String("");
    }
    if (safeIndex < 0) {
        safeIndex = 0;
    }
    if (safeIndex >= (int)aniInfos.size()) {
        safeIndex = (int)aniInfos.size() - 1;
    }
    return aniInfos.get(safeIndex).getName();
}

_AnimationInfo* Md2Mesh::getAniInfo(const String& nameAnim)
{
    String needle = nameAnim;
    while (!needle.isEmpty() && isspace((unsigned char)needle.charAt(needle.length()-1))) {
        needle = needle.substring(0, needle.length()-1);
    }
    for (size_t i = 0; i < (size_t)aniInfos.size(); i++) {
        if (aniInfos.get(i).getName().equals(needle)) {
            return &aniInfos.get(i);
        }
    }
    return 0;
}

void Md2Mesh::fillAniInfo()
{
    aniInfos.clear();
    _AnimationInfo aniInfoT;
    aniInfoT.setName("12345678901234567890");

    short i = 0;
    for (i = 0; i < (short)frameNames.size(); i++) {
        String fName = frameNames.get(i);

        while (!fName.isEmpty() && isspace((unsigned char)fName.charAt(fName.length()-1))) {
            fName = fName.substring(0, fName.length()-1);
        }

        int posNull = fName.indexOf('\0');
        if (posNull != -1) {
            fName = fName.substring(0, posNull);
        }

        int pos = (int)fName.length() - 1;
        while (pos != -1 && isdigit((unsigned char)fName.charAt((size_t)pos))) {
            pos--;
        }
        fName = fName.substring(0, (size_t)(pos + 1));

        if (!fName.equals(aniInfoT.getName())) {
            if (i != 0) {
                aniInfoT.setEnd((short)(i - 1));
                aniInfos.add(aniInfoT);
            }
            aniInfoT = _AnimationInfo();
            aniInfoT.setName(fName);
            aniInfoT.setStart(i);
        }
    }

    if (frameNames.size() > 0) {
        aniInfoT.setEnd((short)(i - 1));
        aniInfos.add(aniInfoT);
    }
    maxAnimationInd = (short)(aniInfos.size() == 0 ? 0 : (aniInfos.size() - 1));
}

const float Md2Mesh::anorms[162][3] =
    {
        {-0.525731f, 0.000000f, 0.850651f}, 
        {-0.442863f, 0.238856f, 0.864188f}, 
        {-0.295242f, 0.000000f, 0.955423f}, 
        {-0.309017f, 0.500000f, 0.809017f}, 
        {-0.162460f, 0.262866f, 0.951056f}, 
        {0.000000f, 0.000000f, 1.000000f}, 
        {0.000000f, 0.850651f, 0.525731f}, 
        {-0.147621f, 0.716567f, 0.681718f}, 
        {0.147621f, 0.716567f, 0.681718f}, 
        {0.000000f, 0.525731f, 0.850651f}, 
        {0.309017f, 0.500000f, 0.809017f}, 
        {0.525731f, 0.000000f, 0.850651f}, 
        {0.295242f, 0.000000f, 0.955423f}, 
        {0.442863f, 0.238856f, 0.864188f}, 
        {0.162460f, 0.262866f, 0.951056f}, 
        {-0.681718f, 0.147621f, 0.716567f}, 
        {-0.809017f, 0.309017f, 0.500000f}, 
        {-0.587785f, 0.425325f, 0.688191f}, 
        {-0.850651f, 0.525731f, 0.000000f}, 
        {-0.864188f, 0.442863f, 0.238856f}, 
        {-0.716567f, 0.681718f, 0.147621f}, 
        {-0.688191f, 0.587785f, 0.425325f}, 
        {-0.500000f, 0.809017f, 0.309017f}, 
        {-0.238856f, 0.864188f, 0.442863f}, 
        {-0.425325f, 0.688191f, 0.587785f}, 
        {-0.716567f, 0.681718f, -0.147621f}, 
        {-0.500000f, 0.809017f, -0.309017f}, 
        {-0.525731f, 0.850651f, 0.000000f}, 
        {0.000000f, 0.850651f, -0.525731f}, 
        {-0.238856f, 0.864188f, -0.442863f}, 
        {0.000000f, 0.955423f, -0.295242f}, 
        {-0.262866f, 0.951056f, -0.162460f}, 
        {0.000000f, 1.000000f, 0.000000f}, 
        {0.000000f, 0.955423f, 0.295242f}, 
        {-0.262866f, 0.951056f, 0.162460f}, 
        {0.238856f, 0.864188f, 0.442863f}, 
        {0.262866f, 0.951056f, 0.162460f}, 
        {0.500000f, 0.809017f, 0.309017f}, 
        {0.238856f, 0.864188f, -0.442863f}, 
        {0.262866f, 0.951056f, -0.162460f}, 
        {0.500000f, 0.809017f, -0.309017f}, 
        {0.850651f, 0.525731f, 0.000000f}, 
        {0.716567f, 0.681718f, 0.147621f}, 
        {0.716567f, 0.681718f, -0.147621f}, 
        {0.525731f, 0.850651f, 0.000000f}, 
        {0.425325f, 0.688191f, 0.587785f}, 
        {0.864188f, 0.442863f, 0.238856f}, 
        {0.688191f, 0.587785f, 0.425325f}, 
        {0.809017f, 0.309017f, 0.500000f}, 
        {0.681718f, 0.147621f, 0.716567f}, 
        {0.587785f, 0.425325f, 0.688191f}, 
        {0.955423f, 0.295242f, 0.000000f}, 
        {1.000000f, 0.000000f, 0.000000f}, 
        {0.951056f, 0.162460f, 0.262866f}, 
        {0.850651f, -0.525731f, 0.000000f}, 
        {0.955423f, -0.295242f, 0.000000f}, 
        {0.864188f, -0.442863f, 0.238856f}, 
        {0.951056f, -0.162460f, 0.262866f}, 
        {0.809017f, -0.309017f, 0.500000f}, 
        {0.681718f, -0.147621f, 0.716567f}, 
        {0.850651f, 0.000000f, 0.525731f}, 
        {0.864188f, 0.442863f, -0.238856f}, 
        {0.809017f, 0.309017f, -0.500000f}, 
        {0.951056f, 0.162460f, -0.262866f}, 
        {0.525731f, 0.000000f, -0.850651f}, 
        {0.681718f, 0.147621f, -0.716567f}, 
        {0.681718f, -0.147621f, -0.716567f}, 
        {0.850651f, 0.000000f, -0.525731f}, 
        {0.809017f, -0.309017f, -0.500000f}, 
        {0.864188f, -0.442863f, -0.238856f}, 
        {0.951056f, -0.162460f, -0.262866f}, 
        {0.147621f, 0.716567f, -0.681718f}, 
        {0.309017f, 0.500000f, -0.809017f}, 
        {0.425325f, 0.688191f, -0.587785f}, 
        {0.442863f, 0.238856f, -0.864188f}, 
        {0.587785f, 0.425325f, -0.688191f}, 
        {0.688191f, 0.587785f, -0.425325f}, 
        {-0.147621f, 0.716567f, -0.681718f}, 
        {-0.309017f, 0.500000f, -0.809017f}, 
        {0.000000f, 0.525731f, -0.850651f}, 
        {-0.525731f, 0.000000f, -0.850651f}, 
        {-0.442863f, 0.238856f, -0.864188f}, 
        {-0.295242f, 0.000000f, -0.955423f}, 
        {-0.162460f, 0.262866f, -0.951056f}, 
        {0.000000f, 0.000000f, -1.000000f}, 
        {0.295242f, 0.000000f, -0.955423f}, 
        {0.162460f, 0.262866f, -0.951056f}, 
        {-0.442863f, -0.238856f, -0.864188f}, 
        {-0.309017f, -0.500000f, -0.809017f}, 
        {-0.162460f, -0.262866f, -0.951056f}, 
        {0.000000f, -0.850651f, -0.525731f}, 
        {-0.147621f, -0.716567f, -0.681718f}, 
        {0.147621f, -0.716567f, -0.681718f}, 
        {0.000000f, -0.525731f, -0.850651f}, 
        {0.309017f, -0.500000f, -0.809017f}, 
        {0.442863f, -0.238856f, -0.864188f}, 
        {0.162460f, -0.262866f, -0.951056f}, 
        {0.238856f, -0.864188f, -0.442863f}, 
        {0.500000f, -0.809017f, -0.309017f}, 
        {0.425325f, -0.688191f, -0.587785f}, 
        {0.716567f, -0.681718f, -0.147621f}, 
        {0.688191f, -0.587785f, -0.425325f}, 
        {0.587785f, -0.425325f, -0.688191f}, 
        {0.000000f, -0.955423f, -0.295242f}, 
        {0.000000f, -1.000000f, 0.000000f}, 
        {0.262866f, -0.951056f, -0.162460f}, 
        {0.000000f, -0.850651f, 0.525731f}, 
        {0.000000f, -0.955423f, 0.295242f}, 
        {0.238856f, -0.864188f, 0.442863f}, 
        {0.262866f, -0.951056f, 0.162460f}, 
        {0.500000f, -0.809017f, 0.309017f}, 
        {0.716567f, -0.681718f, 0.147621f}, 
        {0.525731f, -0.850651f, 0.000000f}, 
        {-0.238856f, -0.864188f, -0.442863f}, 
        {-0.500000f, -0.809017f, -0.309017f}, 
        {-0.262866f, -0.951056f, -0.162460f}, 
        {-0.850651f, -0.525731f, 0.000000f}, 
        {-0.716567f, -0.681718f, -0.147621f}, 
        {-0.716567f, -0.681718f, 0.147621f}, 
        {-0.525731f, -0.850651f, 0.000000f}, 
        {-0.500000f, -0.809017f, 0.309017f}, 
        {-0.238856f, -0.864188f, 0.442863f}, 
        {-0.262866f, -0.951056f, 0.162460f}, 
        {-0.864188f, -0.442863f, 0.238856f}, 
        {-0.809017f, -0.309017f, 0.500000f}, 
        {-0.688191f, -0.587785f, 0.425325f}, 
        {-0.681718f, -0.147621f, 0.716567f}, 
        {-0.442863f, -0.238856f, 0.864188f}, 
        {-0.587785f, -0.425325f, 0.688191f}, 
        {-0.309017f, -0.500000f, 0.809017f}, 
        {-0.147621f, -0.716567f, 0.681718f}, 
        {-0.425325f, -0.688191f, 0.587785f}, 
        {-0.162460f, -0.262866f, 0.951056f}, 
        {0.442863f, -0.238856f, 0.864188f}, 
        {0.162460f, -0.262866f, 0.951056f}, 
        {0.309017f, -0.500000f, 0.809017f}, 
        {0.147621f, -0.716567f, 0.681718f}, 
        {0.000000f, -0.525731f, 0.850651f}, 
        {0.425325f, -0.688191f, 0.587785f}, 
        {0.587785f, -0.425325f, 0.688191f}, 
        {0.688191f, -0.587785f, 0.425325f}, 
        {-0.955423f, 0.295242f, 0.000000f}, 
        {-0.951056f, 0.162460f, 0.262866f}, 
        {-1.000000f, 0.000000f, 0.000000f}, 
        {-0.850651f, 0.000000f, 0.525731f}, 
        {-0.955423f, -0.295242f, 0.000000f}, 
        {-0.951056f, -0.162460f, 0.262866f}, 
        {-0.864188f, 0.442863f, -0.238856f}, 
        {-0.951056f, 0.162460f, -0.262866f}, 
        {-0.809017f, 0.309017f, -0.500000f}, 
        {-0.864188f, -0.442863f, -0.238856f}, 
        {-0.951056f, -0.162460f, -0.262866f}, 
        {-0.809017f, -0.309017f, -0.500000f}, 
        {-0.681718f, 0.147621f, -0.716567f}, 
        {-0.681718f, -0.147621f, -0.716567f}, 
        {-0.850651f, 0.000000f, -0.525731f}, 
        {-0.688191f, 0.587785f, -0.425325f}, 
        {-0.587785f, 0.425325f, -0.688191f}, 
        {-0.425325f, 0.688191f, -0.587785f}, 
        {-0.425325f, -0.688191f, -0.587785f}, 
        {-0.587785f, -0.425325f, -0.688191f}, 
        {-0.688191f, -0.587785f, -0.425325f}
    };
