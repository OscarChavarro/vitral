#ifndef __MD_2_MESH__
#define __MD_2_MESH__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"
class Image;
class TriangleMesh;

class _AnimationInfo {
private:
    String name;
    short start;
    short end;

public:
    _AnimationInfo();
    _AnimationInfo(const _AnimationInfo& ai);

    const String &getName() const { return name; }
    void setName(const String &value) { name = value; }
    short getStart() const { return start; }
    void setStart(short value) { start = value; }
    short getEnd() const { return end; }
    void setEnd(short value) { end = value; }
};

/**
An animated model of Quake II (.md2), as read by `Md2Persistence`.

C++ port note: the 17 integers of the header are `long` here (`int` in the
cpp port), since `int` has 16 bits on Turbo C++ and the identifier and the
offsets of a file do not fit in it.
*/
class Md2Mesh {
private:
    long ident;
    long version;
    long skinWidth;
    long skinHeight;
    long frameSize;
    long numSkins;
    long numVertices;
    long numTexCoords;
    long numTriangles;
    long numGlCommands;
    long numFrames;
    long offsetSkins;
    long offsetTexCoords;
    long offsetTriangles;
    long offsetFrames;
    long offsetGlCommands;
    long offsetEnd;

    ArrayList<String> skinNames;
    /// OWN: elements (some may be null) deleted in `Md2Mesh::deleteSkins`, also called by the
    /// destructor.
    ArrayList<Image*> skins;
    ArrayList<String> frameNames;
    ArrayList< ArrayList<float> > frameVertices;
    ArrayList< ArrayList<short> > frameNormalIndices;
    ArrayList< ArrayList<float> > glCmdTexCoordsStrip;
    ArrayList< ArrayList<int> > glCmdVertIndexStrip;
    ArrayList< ArrayList<float> > glCmdTexCoordsFan;
    ArrayList< ArrayList<int> > glCmdVertIndexFan;
    /// One entry per OpenGL command, in the order of the file: TRUE for a strip, FALSE for a fan
    ArrayList<BOOLEAN> glCmdIsStrip;
    ArrayList<float> texCoords;
    ArrayList< ArrayList<int> > triangles;

private:
    ArrayList<_AnimationInfo> aniInfos;
    float frameTimeSeg;
    float elapsedTimeSeg;
    short currentAnimationInd;
    short maxAnimationInd;

    /// BORROW (return): address of `get`; never deleted by the caller.
    _AnimationInfo* getAniInfo(const String& nameAnim);
    void fillAniInfo();

public:
    Md2Mesh();
    ~Md2Mesh();

    /** Deletes the skins and leaves their list empty */
    void deleteSkins();

    /**
    The triangles of a key frame of the model (without interpolation between
    frames), as a triangle mesh with the positions of the frame.
    @param frame index of the frame, from 0 to `frameVertices.size() - 1`
    @return a new mesh with positions and triangles only, owned by the
    caller, or null if the model has no such frame or no triangles
    */
    /// OWN (return): new object; the caller deletes it.
    TriangleMesh* exportToTriangleMesh(int frame) const;

    short getMaxAnimationInd() const;
    void setMaxAnimationInd(short maxAnimationInd);
    short getCurrentAnimationInd() const;
    void setCurrentAnimationInd(short currentAnimationInd);
    float getFrameTimeSeg() const;
    void setFrameTimeSeg(float frameTimeSeg);
    float getElapsedTimeSeg() const;
    void setElapsedTimeSeg(float elapsedTimeSeg);

    /// BORROW: `outStartEndRef`: valid during the call; never deleted here.
    void returnStartEndAnim(short inIndex, short outStartEndRef[2]);
    /// BORROW: `outStartEndRef`: valid during the call; never deleted here.
    void returnStartEndAnim(const String& inNameAnim, short outStartEndRef[2]);

    /**
    @param index index of an animation (clamped to the animations there are)
    @return its name, or an empty string when the model has no frames
    */
    String getAnimationName(short index);

    static const float anorms[162][3];

    long getIdent() const { return ident; }
    void setIdent(long value) { ident = value; }
    long getVersion() const { return version; }
    void setVersion(long value) { version = value; }
    long getSkinWidth() const { return skinWidth; }
    void setSkinWidth(long value) { skinWidth = value; }
    long getSkinHeight() const { return skinHeight; }
    void setSkinHeight(long value) { skinHeight = value; }
    long getFrameSize() const { return frameSize; }
    void setFrameSize(long value) { frameSize = value; }
    long getNumSkins() const { return numSkins; }
    void setNumSkins(long value) { numSkins = value; }
    long getNumVertices() const { return numVertices; }
    void setNumVertices(long value) { numVertices = value; }
    long getNumTexCoords() const { return numTexCoords; }
    void setNumTexCoords(long value) { numTexCoords = value; }
    long getNumTriangles() const { return numTriangles; }
    void setNumTriangles(long value) { numTriangles = value; }
    long getNumGlCommands() const { return numGlCommands; }
    void setNumGlCommands(long value) { numGlCommands = value; }
    long getNumFrames() const { return numFrames; }
    void setNumFrames(long value) { numFrames = value; }
    long getOffsetSkins() const { return offsetSkins; }
    void setOffsetSkins(long value) { offsetSkins = value; }
    long getOffsetTexCoords() const { return offsetTexCoords; }
    void setOffsetTexCoords(long value) { offsetTexCoords = value; }
    long getOffsetTriangles() const { return offsetTriangles; }
    void setOffsetTriangles(long value) { offsetTriangles = value; }
    long getOffsetFrames() const { return offsetFrames; }
    void setOffsetFrames(long value) { offsetFrames = value; }
    long getOffsetGlCommands() const { return offsetGlCommands; }
    void setOffsetGlCommands(long value) { offsetGlCommands = value; }
    long getOffsetEnd() const { return offsetEnd; }
    void setOffsetEnd(long value) { offsetEnd = value; }
    const ArrayList<String> &getSkinNames() const { return skinNames; }
    ArrayList<String> &getSkinNames() { return skinNames; }
    /// The mesh owns the images of the list: an image added to it is deleted by the mesh, and one
    /// that is taken out of it, or replaced, is of the caller
    const ArrayList<Image*> &getSkins() const { return skins; }
    ArrayList<Image*> &getSkins() { return skins; }
    const ArrayList<String> &getFrameNames() const { return frameNames; }
    ArrayList<String> &getFrameNames() { return frameNames; }
    const ArrayList< ArrayList<float> > &getFrameVertices() const { return frameVertices; }
    ArrayList< ArrayList<float> > &getFrameVertices() { return frameVertices; }
    const ArrayList< ArrayList<short> > &getFrameNormalIndices() const { return frameNormalIndices; }
    ArrayList< ArrayList<short> > &getFrameNormalIndices() { return frameNormalIndices; }
    const ArrayList< ArrayList<float> > &getGlCmdTexCoordsStrip() const { return glCmdTexCoordsStrip; }
    ArrayList< ArrayList<float> > &getGlCmdTexCoordsStrip() { return glCmdTexCoordsStrip; }
    const ArrayList< ArrayList<int> > &getGlCmdVertIndexStrip() const { return glCmdVertIndexStrip; }
    ArrayList< ArrayList<int> > &getGlCmdVertIndexStrip() { return glCmdVertIndexStrip; }
    const ArrayList< ArrayList<float> > &getGlCmdTexCoordsFan() const { return glCmdTexCoordsFan; }
    ArrayList< ArrayList<float> > &getGlCmdTexCoordsFan() { return glCmdTexCoordsFan; }
    const ArrayList< ArrayList<int> > &getGlCmdVertIndexFan() const { return glCmdVertIndexFan; }
    ArrayList< ArrayList<int> > &getGlCmdVertIndexFan() { return glCmdVertIndexFan; }
    const ArrayList<BOOLEAN> &getGlCmdIsStrip() const { return glCmdIsStrip; }
    ArrayList<BOOLEAN> &getGlCmdIsStrip() { return glCmdIsStrip; }
    const ArrayList<float> &getTexCoords() const { return texCoords; }
    ArrayList<float> &getTexCoords() { return texCoords; }
    void setTexCoords(const ArrayList<float> &value) { texCoords = value; }
    const ArrayList< ArrayList<int> > &getTriangles() const { return triangles; }
    ArrayList< ArrayList<int> > &getTriangles() { return triangles; }
private:
    // Not copyable: declared and not defined
    Md2Mesh(const Md2Mesh&);
    Md2Mesh& operator=(const Md2Mesh&);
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
    ArrayList<_md2Vertex> verts;

public:
    /// BORROW (return): array `scale`; never deleted by the caller.
    const float *getScale() const { return scale; }
    /// BORROW (return): array `translate`; never deleted by the caller.
    const float *getTranslate() const { return translate; }
    /// BORROW (return): array `name`; never deleted by the caller.
    const unsigned char *getName() const { return name; }
    const ArrayList<_md2Vertex> &getVerts() const { return verts; }
};

#endif
