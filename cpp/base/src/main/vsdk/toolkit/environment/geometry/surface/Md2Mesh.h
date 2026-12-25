#ifndef __MD_2_MESH__
#define __MD_2_MESH__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
class Image;
class TriangleMesh;

class _AnimationInfo {
private:
    java::String name;
    short start;
    short end;

public:

    _AnimationInfo();
    _AnimationInfo(const _AnimationInfo& ai);

    const java::String &getName() const { return name; }
    void setName(const java::String &value) { name = value; }
    short getStart() const { return start; }
    void setStart(short value) { start = value; }
    short getEnd() const { return end; }
    void setEnd(short value) { end = value; }
};

class Md2Mesh {
private:
    int ident;
    int version;
    int skinWidth;
    int skinHeight;
    int frameSize;
    int numSkins;
    int numVertices;
    int numTexCoords;
    int numTriangles;
    int numGlCommands;
    int numFrames;
    int offsetSkins;
    int offsetTexCoords;
    int offsetTriangles;
    int offsetFrames;
    int offsetGlCommands;
    int offsetEnd;

    java::ArrayList<java::String> skinNames;
    /// OWN: elements (some may be null) deleted in `Md2Mesh::deleteSkins`, also called by the
    /// destructor.
    java::ArrayList<Image*> skins;
    java::ArrayList<java::String> frameNames;
    java::ArrayList< java::ArrayList<float> > frameVertices;
    java::ArrayList< java::ArrayList<short> > frameNormalIndices;
    java::ArrayList< java::ArrayList<float> > glCmdTexCoordsStrip;
    java::ArrayList< java::ArrayList<int> > glCmdVertIndexStrip;
    java::ArrayList< java::ArrayList<float> > glCmdTexCoordsFan;
    java::ArrayList< java::ArrayList<int> > glCmdVertIndexFan;
    /// One entry per OpenGL command, in the order of the file: true for a strip, false for a fan
    java::ArrayList<bool> glCmdIsStrip;
    java::ArrayList<float> texCoords;
    java::ArrayList< java::ArrayList<int> > triangles;

private:
    java::ArrayList<_AnimationInfo> aniInfos;
    float frameTimeSeg;
    float elapsedTimeSeg;
    short currentAnimationInd;
    short maxAnimationInd;

    /// BORROW (return): address of `get`; never deleted by the caller.
    _AnimationInfo* getAniInfo(const java::String& nameAnim);
    void fillAniInfo();

public:
    Md2Mesh();
    Md2Mesh(const Md2Mesh&) = delete;
    Md2Mesh& operator=(const Md2Mesh&) = delete;
    ~Md2Mesh();

    /** Deletes the skins and leaves their list empty */
    void deleteSkins();

    short getMaxAnimationInd() const;
    void setMaxAnimationInd(short maxAnimationInd);
    short getCurrentAnimationInd() const;
    void setCurrentAnimationInd(short currentAnimationInd);
    float getFrameTimeSeg() const;
    void setFrameTimeSeg(float frameTimeSeg);
    float getElapsedTimeSeg() const;
    void setElapsedTimeSeg(float elapsedTimeSeg);

    /**
    The triangles of a key frame of the model (without interpolation between
    frames), as a triangle mesh with the positions of the frame.
    @param frame index of the frame, from 0 to `frameVertices.size() - 1`
    @return a new mesh (owned by the caller) with positions and triangles
    only, or null if the model has no such frame or no triangles
    */
    /// OWN (return): new object; the caller deletes it.
    TriangleMesh* exportToTriangleMesh(int frame);

    /// BORROW: `outStartEndRef`: valid during the call; never deleted here.
    void returnStartEndAnim(short inIndex, short outStartEndRef[2]);
    /// BORROW: `outStartEndRef`: valid during the call; never deleted here.
    void returnStartEndAnim(const java::String& inNameAnim, short outStartEndRef[2]);
    /// The name of an animation, clamped to the existing ones; empty without frame names
    java::String getAnimationName(short index);

    static const float anorms[162][3];

    int getIdent() const { return ident; }
    void setIdent(int value) { ident = value; }
    int getVersion() const { return version; }
    void setVersion(int value) { version = value; }
    int getSkinWidth() const { return skinWidth; }
    void setSkinWidth(int value) { skinWidth = value; }
    int getSkinHeight() const { return skinHeight; }
    void setSkinHeight(int value) { skinHeight = value; }
    int getFrameSize() const { return frameSize; }
    void setFrameSize(int value) { frameSize = value; }
    int getNumSkins() const { return numSkins; }
    void setNumSkins(int value) { numSkins = value; }
    int getNumVertices() const { return numVertices; }
    void setNumVertices(int value) { numVertices = value; }
    int getNumTexCoords() const { return numTexCoords; }
    void setNumTexCoords(int value) { numTexCoords = value; }
    int getNumTriangles() const { return numTriangles; }
    void setNumTriangles(int value) { numTriangles = value; }
    int getNumGlCommands() const { return numGlCommands; }
    void setNumGlCommands(int value) { numGlCommands = value; }
    int getNumFrames() const { return numFrames; }
    void setNumFrames(int value) { numFrames = value; }
    int getOffsetSkins() const { return offsetSkins; }
    void setOffsetSkins(int value) { offsetSkins = value; }
    int getOffsetTexCoords() const { return offsetTexCoords; }
    void setOffsetTexCoords(int value) { offsetTexCoords = value; }
    int getOffsetTriangles() const { return offsetTriangles; }
    void setOffsetTriangles(int value) { offsetTriangles = value; }
    int getOffsetFrames() const { return offsetFrames; }
    void setOffsetFrames(int value) { offsetFrames = value; }
    int getOffsetGlCommands() const { return offsetGlCommands; }
    void setOffsetGlCommands(int value) { offsetGlCommands = value; }
    int getOffsetEnd() const { return offsetEnd; }
    void setOffsetEnd(int value) { offsetEnd = value; }
    const java::ArrayList<java::String> &getSkinNames() const { return skinNames; }
    java::ArrayList<java::String> &getSkinNames() { return skinNames; }
    /// The mesh owns the images of the list: an image added to it is deleted by the mesh, and one
    /// that is taken out of it, or replaced, is of the caller
    const java::ArrayList<Image *> &getSkins() const { return skins; }
    java::ArrayList<Image *> &getSkins() { return skins; }
    const java::ArrayList<java::String> &getFrameNames() const { return frameNames; }
    java::ArrayList<java::String> &getFrameNames() { return frameNames; }
    const java::ArrayList<java::ArrayList<float>> &getFrameVertices() const { return frameVertices; }
    java::ArrayList<java::ArrayList<float>> &getFrameVertices() { return frameVertices; }
    const java::ArrayList<java::ArrayList<short>> &getFrameNormalIndices() const { return frameNormalIndices; }
    java::ArrayList<java::ArrayList<short>> &getFrameNormalIndices() { return frameNormalIndices; }
    const java::ArrayList<java::ArrayList<float>> &getGlCmdTexCoordsStrip() const { return glCmdTexCoordsStrip; }
    java::ArrayList<java::ArrayList<float>> &getGlCmdTexCoordsStrip() { return glCmdTexCoordsStrip; }
    const java::ArrayList<java::ArrayList<int>> &getGlCmdVertIndexStrip() const { return glCmdVertIndexStrip; }
    java::ArrayList<java::ArrayList<int>> &getGlCmdVertIndexStrip() { return glCmdVertIndexStrip; }
    const java::ArrayList<java::ArrayList<float>> &getGlCmdTexCoordsFan() const { return glCmdTexCoordsFan; }
    java::ArrayList<java::ArrayList<float>> &getGlCmdTexCoordsFan() { return glCmdTexCoordsFan; }
    const java::ArrayList<java::ArrayList<int>> &getGlCmdVertIndexFan() const { return glCmdVertIndexFan; }
    java::ArrayList<java::ArrayList<int>> &getGlCmdVertIndexFan() { return glCmdVertIndexFan; }
    const java::ArrayList<bool> &getGlCmdIsStrip() const { return glCmdIsStrip; }
    java::ArrayList<bool> &getGlCmdIsStrip() { return glCmdIsStrip; }
    const java::ArrayList<float> &getTexCoords() const { return texCoords; }
    java::ArrayList<float> &getTexCoords() { return texCoords; }
    void setTexCoords(const java::ArrayList<float> &value) { texCoords = value; }
    const java::ArrayList<java::ArrayList<int>> &getTriangles() const { return triangles; }
    java::ArrayList<java::ArrayList<int>> &getTriangles() { return triangles; }
};

// Compressed vertex
class _md2Vertex {
private:
    unsigned char v[3];
    unsigned char normalIndex;

public:
    /// BORROW (return): array `v`; never deleted by the caller.
    const unsigned char *getV() const { return v; }
    unsigned char getNormalIndex() const { return normalIndex; }
};

// Texture coords
class _md2TexCoord {
private:
    short s;
    short t;

public:
    short getS() const { return s; }
    short getT() const { return t; }
};

// Triangle info
class _md2Triangle {
private:
    short vertex[3];
    short st[3];

public:
    /// BORROW (return): array `vertex`; never deleted by the caller.
    const short *getVertex() const { return vertex; }
    /// BORROW (return): array `st`; never deleted by the caller.
    const short *getSt() const { return st; }
};

// Model frame
class _md2Frame {
private:
    float scale[3];
    float translate[3];
    unsigned char name[16];
    java::ArrayList<_md2Vertex> verts;

public:
    /// BORROW (return): array `scale`; never deleted by the caller.
    const float *getScale() const { return scale; }
    /// BORROW (return): array `translate`; never deleted by the caller.
    const float *getTranslate() const { return translate; }
    /// BORROW (return): array `name`; never deleted by the caller.
    const unsigned char *getName() const { return name; }
    const java::ArrayList<_md2Vertex> &getVerts() const { return verts; }
};

#endif
