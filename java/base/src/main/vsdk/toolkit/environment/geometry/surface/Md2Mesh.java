/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */

package vsdk.toolkit.environment.geometry.surface;

// Java basic classes
import java.util.ArrayList;
import vsdk.toolkit.media.image.Image;

// VitralSDK classes

/**
 *
 * @author 
 */
public class Md2Mesh {
    private int ident;                  // magic number: "IDP2" (844121161)
    private int version;                // version: must be 8
    private int skinWidth;              // texture width
    private int skinHeight;             // texture height
    private int frameSize;              // size in bytes of a frame
    private int numSkins;               // number of skins
    private int numVertices;            // number of vertices per frame
    private int numTexCoords;           // number of texture coordinates
    private int numTriangles;           // number of triangles
    private int numGlCommands;          // number of opengl commands
    private int numFrames;              // number of frames
    private int offsetSkins;            // offset skin data
    private int offsetTexCoords;        // offset texture coordinate data
    private int offsetTriangles;        // offset triangle data
    private int offsetFrames;           // offset frame data
    private int offsetGlCommands;       // offset OpenGL command data
    private int offsetEnd;              // offset end of file
  
    private ArrayList<String> skinNames = new ArrayList<String>();
    /// OWN: the elements belong to this mesh (some may be null); released with it, or when they are
    /// replaced.
    private Image[] skins;
    private ArrayList<String> frameNames = new ArrayList<String>();
    private ArrayList<float[]> frameVertices = new ArrayList<float[]>();
    private ArrayList<short[]> frameNormalIndices = new ArrayList<short[]>();
    private ArrayList<float[]> glCmdTexCoordsStrip = new ArrayList<float[]>();
    private ArrayList<int[]> glCmdVertIndexStrip = new ArrayList<int[]>();
    private ArrayList<float[]> glCmdTexCoordsFan = new ArrayList<float[]>();
    private ArrayList<int[]> glCmdVertIndexFan = new ArrayList<int[]>();
    /**
    One entry per OpenGL command, in the order of the file: true for a
    strip, false for a fan.
    */
    private ArrayList<Boolean> glCmdIsStrip = new ArrayList<Boolean>();
    private float[]  texCoords;
    private int[][] triangles;
    private ArrayList<_AnimationInfo> aniInfos = new ArrayList<_AnimationInfo>();
    private float frameTimeSeg = 0.25f;
    private float elapsedTimeSeg;
//    private int currentFrame=0;
    private short currentAnimationInd=0;
    private short maxAnimationInd=0;

    public short getMaxAnimationInd() {
        return maxAnimationInd;
    }
    public void setMaxAnimationInd(short maxAnimationInd) {
        this.maxAnimationInd = maxAnimationInd;
    }
    public short getCurrentAnimationInd() {
        return currentAnimationInd;
    }
    public void setCurrentAnimationInd(short currentAnimationInd) {
        this.currentAnimationInd = (short)(currentAnimationInd % (maxAnimationInd+1));
    }
    public float getFrameTimeSeg() {
        return frameTimeSeg;
    }
    public void setFrameTimeSeg(float frameTimeSeg) {
        this.frameTimeSeg = frameTimeSeg;
    }
    public float getElapsedTimeSeg() {
        return elapsedTimeSeg;
    }
    public void setElapsedTimeSeg(float elapsedTimeSeg) {
        this.elapsedTimeSeg = elapsedTimeSeg;
    }
//    public int getCurrentFrame() {
//        return currentFrame;
//    }
//    public void setCurrentFrame(int currentFrame) {
//        this.currentFrame = currentFrame % numFrames;
//    }
    
//    public int getCurrentFrameInc() {
//        if(currentFrame == numFrames)// All the animations.
//            currentFrame = 0;
//        else
//            ++currentFrame; 
//        return currentFrame;
//    };
    
    /**
    The triangles of a key frame of the model (without interpolation between
    frames), as a triangle mesh with the positions of the frame.
    @param frame index of the frame, from 0 to `frameVertices.size() - 1`
    @return a new mesh with positions and triangles only, or null if the
    model has no such frame or no triangles
    */
    /// OWN (return): new object; the caller holds it.
    public TriangleMesh exportToTriangleMesh(int frame)
    {
        if ( frame < 0 || frame >= frameVertices.size() || triangles == null ) {
            return null;
        }
        float[] vertices = frameVertices.get(frame);
        /// OWN: returned to the caller.
        TriangleMesh mesh = new TriangleMesh();
        double[] positions;
        int[] indexes;
        int count = Math.min(numTriangles, triangles.length / 2);
        int i;
        int j;

        mesh.initVertexPositionsArray(vertices.length / 3);
        positions = mesh.getVertexPositions();
        for ( i = 0; i < positions.length; i++ ) {
            positions[i] = vertices[i];
        }
        mesh.initTriangleArrays(count);
        indexes = mesh.getTriangleIndexes();
        for ( i = 0; i < count; i++ ) {
            // triangles[2*i] are the vertex indexes, triangles[2*i+1] the
            // texture coordinate indexes
            for ( j = 0; j < 3; j++ ) {
                indexes[3*i+j] = triangles[2*i][j];
            }
        }
        return mesh;
    }

    // If frameNames is empty return 0 and 0 in outStartEnd array.
    /// BORROW: `outStartEndRef`: valid during the call.
    public void returnStartEndAnim(short inIndex, short[] outStartEndRef) {
        if(frameNames.isEmpty ()) {
            outStartEndRef[0] = 0;
            outStartEndRef[1] = 0;
            return;
        }
        if(aniInfos.isEmpty()) {
            fillAniInfo();
        }
        outStartEndRef[0] = aniInfos.get(inIndex).getStart();
        outStartEndRef[1] = aniInfos.get(inIndex).getEnd();
    }
    
    // If frameNames is empty or inNameAnim is not found, return 0 and 0 in
    // in outStartEnd array.
    /// BORROW: `outStartEndRef`: valid during the call.
    public void returnStartEndAnim(String inNameAnim, short[] outStartEndRef) {
        /// BORROW: result of `Md2Mesh.getAniInfo`; valid in this method.
        _AnimationInfo aiRef;
        
        if(frameNames.isEmpty ()) {
            outStartEndRef[0] = 0;
            outStartEndRef[1] = 0;
            return;
        }
        if(aniInfos.isEmpty()) {
            fillAniInfo();
        }
        aiRef = getAniInfo(inNameAnim);
        if(aiRef != null){
            outStartEndRef[0] = aiRef.getStart();
            outStartEndRef[1] = aiRef.getEnd();
        }
        else {
            outStartEndRef[0] = 0;
            outStartEndRef[1] = 0;            
        }
    }

    public String getAnimationName(short index) {
        if ( frameNames.isEmpty() ) {
            return "";
        }
        if ( aniInfos.isEmpty() ) {
            fillAniInfo();
        }
        if ( aniInfos.isEmpty() ) {
            return "";
        }

        int safeIndex = index;
        if ( safeIndex < 0 ) {
            safeIndex = 0;
        }
        if ( safeIndex >= aniInfos.size() ) {
            safeIndex = aniInfos.size() - 1;
        }
        return aniInfos.get(safeIndex).getName();
    }
    
    /// BORROW (return): element of `aniInfos`.
    private _AnimationInfo getAniInfo(String nameAnim) {
        /// BORROW: element of `aniInfos`; valid in this loop.
        for(_AnimationInfo aiRef : aniInfos) {
            if(aiRef.getName().equals(nameAnim.trim())) return aiRef;
        }
        return null;
    }
    
    private void fillAniInfo() {
        short i,pos;
        String fName;
        _AnimationInfo aniInfoT;
        
        aniInfoT = new _AnimationInfo();
        // aniInfoT.name initially must be different from any frame name,
        // this is guaranteed with a length superior to 16.
        aniInfoT.setName("12345678901234567890");
        for(i=0;i<frameNames.size ();++i) {
            fName = frameNames.get(i);
            fName = fName.trim();
            pos = (short)fName.indexOf('\u0000');// \u0000 = null character.
            if(pos == -1)
                pos = (short)fName.length();
            fName = fName.substring(0, pos);
            pos--;
            while(pos!=-1 && Character.isDigit(fName.charAt(pos)))
                --pos;
            fName = fName.substring(0, pos+1);
            if(!fName.equals(aniInfoT.getName())) {
                if(i != 0) {
                    aniInfoT.setEnd((short)(i-1));
                    aniInfos.add(aniInfoT);
                }
                aniInfoT = new _AnimationInfo();
                aniInfoT.setName(fName);
                aniInfoT.setStart(i);
            }
        }
        // The last animation(needs the 'i' final value).
        aniInfoT.setEnd((short)(i-1));
        aniInfos.add(aniInfoT);
        maxAnimationInd = (short)(aniInfos.size()-1);
    }
    
    public static final float[][] anorms =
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

    public int getIdent() {
        return ident;
    }

    public void setIdent(int value) {
        ident = value;
    }

    public int getVersion() {
        return version;
    }

    public void setVersion(int value) {
        version = value;
    }

    public int getSkinWidth() {
        return skinWidth;
    }

    public void setSkinWidth(int value) {
        skinWidth = value;
    }

    public int getSkinHeight() {
        return skinHeight;
    }

    public void setSkinHeight(int value) {
        skinHeight = value;
    }

    public int getFrameSize() {
        return frameSize;
    }

    public void setFrameSize(int value) {
        frameSize = value;
    }

    public int getNumSkins() {
        return numSkins;
    }

    public void setNumSkins(int value) {
        numSkins = value;
    }

    public int getNumVertices() {
        return numVertices;
    }

    public void setNumVertices(int value) {
        numVertices = value;
    }

    public int getNumTexCoords() {
        return numTexCoords;
    }

    public void setNumTexCoords(int value) {
        numTexCoords = value;
    }

    public int getNumTriangles() {
        return numTriangles;
    }

    public void setNumTriangles(int value) {
        numTriangles = value;
    }

    public int getNumGlCommands() {
        return numGlCommands;
    }

    public void setNumGlCommands(int value) {
        numGlCommands = value;
    }

    public int getNumFrames() {
        return numFrames;
    }

    public void setNumFrames(int value) {
        numFrames = value;
    }

    public int getOffsetSkins() {
        return offsetSkins;
    }

    public void setOffsetSkins(int value) {
        offsetSkins = value;
    }

    public int getOffsetTexCoords() {
        return offsetTexCoords;
    }

    public void setOffsetTexCoords(int value) {
        offsetTexCoords = value;
    }

    public int getOffsetTriangles() {
        return offsetTriangles;
    }

    public void setOffsetTriangles(int value) {
        offsetTriangles = value;
    }

    public int getOffsetFrames() {
        return offsetFrames;
    }

    public void setOffsetFrames(int value) {
        offsetFrames = value;
    }

    public int getOffsetGlCommands() {
        return offsetGlCommands;
    }

    public void setOffsetGlCommands(int value) {
        offsetGlCommands = value;
    }

    public int getOffsetEnd() {
        return offsetEnd;
    }

    public void setOffsetEnd(int value) {
        offsetEnd = value;
    }

    public ArrayList<String> getSkinNames() {
        return skinNames;
    }

    public Image[] getSkins() {
        return skins;
    }

    public void setSkins(Image[] value) {
        skins = value;
    }

    public ArrayList<String> getFrameNames() {
        return frameNames;
    }

    public ArrayList<float[]> getFrameVertices() {
        return frameVertices;
    }

    public ArrayList<short[]> getFrameNormalIndices() {
        return frameNormalIndices;
    }

    public ArrayList<float[]> getGlCmdTexCoordsStrip() {
        return glCmdTexCoordsStrip;
    }

    public ArrayList<int[]> getGlCmdVertIndexStrip() {
        return glCmdVertIndexStrip;
    }

    public ArrayList<float[]> getGlCmdTexCoordsFan() {
        return glCmdTexCoordsFan;
    }

    public ArrayList<int[]> getGlCmdVertIndexFan() {
        return glCmdVertIndexFan;
    }

    public ArrayList<Boolean> getGlCmdIsStrip() {
        return glCmdIsStrip;
    }

    public float[] getTexCoords() {
        return texCoords;
    }

    public void setTexCoords(float[] value) {
        texCoords = value;
    }

    public int[][] getTriangles() {
        return triangles;
    }

    public void setTriangles(int[][] value) {
        triangles = value;
    }
}

class _AnimationInfo {
    private String name;
    //int number; // Not the number of frames but the order.
    private short start;
    private short end;
    public _AnimationInfo() {
    }
    public _AnimationInfo(_AnimationInfo ai) {
        name = ai.name;
        start = ai.start;
        end = ai.end;
    }

    public String getName() {
        return name;
    }

    public void setName(String value) {
        name = value;
    }

    public short getStart() {
        return start;
    }

    public void setStart(short value) {
        start = value;
    }

    public short getEnd() {
        return end;
    }

    public void setEnd(short value) {
        end = value;
    }
}
/*
// Compressed vertex
class _md2Vertex {
   public final byte[] v = new byte[3];         // Unsigned position
   public byte normalIndex;                     // Unsigned normal vector index
};

// Texture coords
class _md2TexCoord
{
  public short s;
  public short t;
};

// Triangle info
class _md2Triangle
{
  public short[] vertex = new short[3];   // Unsigned vertex indices of the triangle
  public short[] st = new short[3];       // Unsigned tex. coord. indices
};

// Model frame
class _md2Frame
{
  public float[] scale = new float[3];            // scale factor
  public float[] translate = new float[3];        // translation vector
  public byte[] name = new byte[16];              // frame name
  public _md2Vertex[] verts;                      // list of frame's vertices
};
*/
