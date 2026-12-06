#ifndef __MD_2_MESH__
#define __MD_2_MESH__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"
class Image;
class TriangleMesh;

class _AnimationInfo {
public:
    String name;
    short start;
    short end;

    _AnimationInfo();
    _AnimationInfo(const _AnimationInfo& ai);
};

/**
An animated model of Quake II (.md2), as read by `Md2Persistence`.

C++ port note: the 17 integers of the header are `long` here (`int` in the
cpp port), since `int` has 16 bits on Turbo C++ and the identifier and the
offsets of a file do not fit in it.
*/
class Md2Mesh {
public:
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

    _AnimationInfo* getAniInfo(const String& nameAnim);
    void fillAniInfo();

public:
    Md2Mesh();

    /**
    The triangles of a key frame of the model (without interpolation between
    frames), as a triangle mesh with the positions of the frame.
    @param frame index of the frame, from 0 to `frameVertices.size() - 1`
    @return a new mesh with positions and triangles only, owned by the
    caller, or null if the model has no such frame or no triangles
    */
    TriangleMesh* exportToTriangleMesh(int frame) const;

    short getMaxAnimationInd() const;
    void setMaxAnimationInd(short maxAnimationInd);
    short getCurrentAnimationInd() const;
    void setCurrentAnimationInd(short currentAnimationInd);
    float getFrameTimeSeg() const;
    void setFrameTimeSeg(float frameTimeSeg);
    float getElapsedTimeSeg() const;
    void setElapsedTimeSeg(float elapsedTimeSeg);

    void returnStartEndAnim(short inIndex, short outStartEnd[2]);
    void returnStartEndAnim(const String& inNameAnim, short outStartEnd[2]);

    /**
    @param index index of an animation (clamped to the animations there are)
    @return its name, or an empty string when the model has no frames
    */
    String getAnimationName(short index);

    static const float anorms[162][3];
};

// Compressed vertex
class _md2Vertex {
public:
    unsigned char v[3];
    unsigned char normalIndex;
};

// Texture coords
class _md2TexCoord {
public:
    short s;
    short t;
};

// Triangle info
class _md2Triangle {
public:
    short vertex[3];
    short st[3];
};

// Model frame
class _md2Frame {
public:
    float scale[3];
    float translate[3];
    unsigned char name[16];
    ArrayList<_md2Vertex> verts;
};

#endif
