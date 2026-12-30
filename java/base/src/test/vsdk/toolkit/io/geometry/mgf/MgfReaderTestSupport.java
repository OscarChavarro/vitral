package vsdk.toolkit.io.geometry.mgf;

import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.Collections;
import vsdk.toolkit.common.color.Cie;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.material.PhongMaterial;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.PersistenceElement;

/**
A material as the reader defined it: the MGF material of its
MgfMaterialDefinition, and the lobes the default MgfMaterialConverter makes
of it
*/
class MgfMaterialRecord {
    String name = "";
    MgfMaterial mgf = new MgfMaterial();
    boolean hasEmission = false;
    boolean hasReflection = false;
    boolean hasTransmission = false;
    // Diffuse and non diffuse RGB of each lobe, and its exponent
    double[] emissionDiffuse = new double[3];
    double[] reflectionDiffuse = new double[3];
    double[] reflectionSpecular = new double[3];
    double reflectionExponent = 0.0;
    double[] transmissionDiffuse = new double[3];
    double[] transmissionSpecular = new double[3];
    double transmissionExponent = 0.0;
    double refractionIndexReal = 1.0;
    double refractionIndexImaginary = 0.0;
    boolean sided = false;
}

/**
A face as the reader gave it: its vertex positions and normals (resolved from
the handles when the face was given), the mirroring flag, whether it has a
back face twin, and the material handle selected when it was given
*/
class MgfFaceRecord {
    ArrayList<Vector3Dd> points = new ArrayList<Vector3Dd>();
    ArrayList<Vector3Dd> normals = new ArrayList<Vector3Dd>();
    ArrayList<Boolean> hasNormal = new ArrayList<Boolean>();
    boolean reversed = false;
    boolean withBackFace = false;
    int material = -1;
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
final class MgfSceneRecord implements MgfSceneBuilder {
    private static final int MAXIMUM_OBJECT_DEPTH = 100;

    // One open level: the scene or an object
    private static class Level {
        boolean hasList = false;
        int geometries = 0;
    }

    private final MgfMaterialConverter converter = new MgfMaterialConverter();
    private int selectedMaterial = -1;
    private int facesInSurface = 0;
    private Level currentLevel = new Level();
    private final ArrayList<Level> openLevels = new ArrayList<Level>();
    // Vertex of each handle given
    private final ArrayList<Vector3Dd> handlePoints = new ArrayList<Vector3Dd>();
    private final ArrayList<Vector3Dd> handleNormals = new ArrayList<Vector3Dd>();
    private final ArrayList<Boolean> handleHasNormal = new ArrayList<Boolean>();

    ArrayList<MgfMaterialRecord> materials = new ArrayList<MgfMaterialRecord>();
    ArrayList<MgfFaceRecord> faces = new ArrayList<MgfFaceRecord>();
    int addedVertices = 0;
    int keptSurfaces = 0;
    // Object name given with each kept surface
    ArrayList<String> keptSurfaceNames = new ArrayList<String>();
    int openedObjects = 0;
    int closedObjects = 0;

    private static void copyColor(ColorRgb color, double[] out)
    {
        out[0] = color.getR();
        out[1] = color.getG();
        out[2] = color.getB();
    }

    @Override
    public int defineMaterial(MgfMaterialDefinition definition, MgfWarningReporter warnings)
    {
        MgfMaterialRecord record = new MgfMaterialRecord();
        record.name = definition.getName();
        record.mgf = new MgfMaterial(definition.getMaterial());
        PhongMaterial material = converter.convert(definition, null);
        if ( material.getEmission() != null ) {
            record.hasEmission = true;
            copyColor(material.getEmission().getDiffuse(), record.emissionDiffuse);
        }
        if ( material.getReflection() != null ) {
            record.hasReflection = true;
            copyColor(material.getReflection().getDiffuse(), record.reflectionDiffuse);
            copyColor(material.getReflection().getNonDiffuse(), record.reflectionSpecular);
            record.reflectionExponent = material.getReflection().getExponent();
        }
        if ( material.getTransmission() != null ) {
            record.hasTransmission = true;
            copyColor(material.getTransmission().getDiffuse(), record.transmissionDiffuse);
            copyColor(material.getTransmission().getNonDiffuse(), record.transmissionSpecular);
            record.transmissionExponent = material.getTransmission().getExponent();
        }
        record.refractionIndexReal = material.getStoredRefractionIndexReal();
        record.refractionIndexImaginary = material.getStoredRefractionIndexImaginary();
        record.sided = definition.isSided();
        materials.add(record);
        return materials.size() - 1;
    }

    @Override
    public void selectMaterial(int materialHandle)
    {
        selectedMaterial = materialHandle;
    }

    @Override
    public void beginSurface()
    {
        facesInSurface = 0;
    }

    @Override
    public boolean endSurface(String objectName)
    {
        currentLevel.hasList = true;
        boolean kept = facesInSurface > 0;
        facesInSurface = 0;
        if ( kept ) {
            currentLevel.geometries++;
            keptSurfaces++;
            keptSurfaceNames.add(objectName);
        }
        return kept;
    }

    @Override
    public boolean beginObject()
    {
        openedObjects++;
        if ( openLevels.size() >= MAXIMUM_OBJECT_DEPTH ) {
            return false;
        }
        openLevels.add(currentLevel);
        currentLevel = new Level();
        return true;
    }

    @Override
    public int endObject()
    {
        closedObjects++;
        boolean withGeometry = currentLevel.hasList && currentLevel.geometries > 0;
        if ( openLevels.isEmpty() ) {
            currentLevel = new Level();
            return OBJECT_STACK_UNDERFLOW;
        }
        currentLevel = openLevels.remove(openLevels.size() - 1);
        if ( withGeometry && currentLevel.hasList ) {
            currentLevel.geometries++;
            return OBJECT_CLOSED_WITH_GEOMETRY;
        }
        return OBJECT_CLOSED_EMPTY;
    }

    @Override
    public void beginScene()
    {
        currentLevel = new Level();
        currentLevel.hasList = true;
        openLevels.clear();
    }

    @Override
    public void endScene()
    {
    }

    @Override
    public int addVertex(Vector3Dd point, Vector3Dd normal)
    {
        addedVertices++;
        handlePoints.add(point);
        handleNormals.add(normal != null ? normal : new Vector3Dd(0.0, 0.0, 0.0));
        handleHasNormal.add(normal != null);
        return handlePoints.size() - 1;
    }

    @Override
    public void addBackVertex(int vertexHandle)
    {
    }

    @Override
    public void addFace(int numberOfVertices, int[] vertexHandles, boolean reversed, boolean withBackFace)
    {
        MgfFaceRecord face = new MgfFaceRecord();
        for ( int i = 0; i < numberOfVertices; i++ ) {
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

    /** Vertex positions of a face, in the order of its orientation */
    ArrayList<Vector3Dd> facePoints(MgfFaceRecord face)
    {
        // A mirrored face is built with its orientation reversed
        ArrayList<Vector3Dd> out = new ArrayList<Vector3Dd>(face.points);
        if ( face.reversed ) {
            Collections.reverse(out);
        }
        return out;
    }

    /** Unit normal of a face by the right hand rule over its oriented points */
    Vector3Dd faceNormal(MgfFaceRecord face)
    {
        ArrayList<Vector3Dd> p = facePoints(face);
        Vector3Dd sum = new Vector3Dd(0.0, 0.0, 0.0);
        for ( int i = 1; i + 1 < p.size(); i++ ) {
            sum = sum.add(p.get(i).subtract(p.get(0)).crossProduct(p.get(i + 1).subtract(p.get(0))));
        }
        return sum.multiply(1.0 / sum.length());
    }

    double faceArea(MgfFaceRecord face)
    {
        ArrayList<Vector3Dd> p = facePoints(face);
        Vector3Dd sum = new Vector3Dd(0.0, 0.0, 0.0);
        for ( int i = 1; i + 1 < p.size(); i++ ) {
            sum = sum.add(p.get(i).subtract(p.get(0)).crossProduct(p.get(i + 1).subtract(p.get(0))));
        }
        return 0.5 * sum.length();
    }

    double totalArea()
    {
        double area = 0.0;
        for ( int i = 0; i < faces.size(); i++ ) {
            area += faceArea(faces.get(i));
        }
        return area;
    }
}

/**
Reads MGF text, held in memory, with the reader's default configuration (or
the one given) into an MgfSceneRecord. The first file is read; the others are there for
its includes. Returns the record of the builder calls.
*/
class MgfReaderTestSupport {
    /**
    The files of a test, in memory: an "i" entity of one of them reads another
    */
    private static final class MemoryIncludeResolver extends MgfIncludeResolver {
        private final String[][] files;

        MemoryIncludeResolver(String[][] inFiles)
        {
            files = inFiles;
        }

        @Override
        public PersistenceElement open(String name)
        {
            for ( int i = 0; i < files.length; i++ ) {
                if ( name.equals(files[i][0]) ) {
                    return FilePersistenceElement.ofBytes(files[i][1].getBytes(StandardCharsets.ISO_8859_1));
                }
            }
            return null;
        }
    }

    /**
    @param files pairs {name, text}
    */
    static MgfSceneRecord read(String[][] files)
    {
        // The reader's defaults: 4 quarter circle divisions, two-sided surfaces allowed
        return read(files, new MgfReaderConfiguration());
    }

    static MgfSceneRecord read(String[][] files, MgfReaderConfiguration configuration)
    {
        MemoryIncludeResolver resolver = new MemoryIncludeResolver(files);
        PersistenceElement scene = resolver.open(files[0][0]);
        MgfSceneRecord record = new MgfSceneRecord();
        MgfReader.read(scene, files[0][0], resolver, configuration, record);
        try {
            scene.close();
        }
        catch ( java.io.IOException e ) {
            // A memory element does not fail to close
        }
        return record;
    }

    static MgfSceneRecord read(String text)
    {
        return read(text, new MgfReaderConfiguration());
    }

    static MgfSceneRecord read(String text, MgfReaderConfiguration configuration)
    {
        return read(new String[][] {{"scene.mgf", text}}, configuration);
    }

    static double gray(double[] rgb)
    {
        // Luminance weights of the reader's RGB space, as photometric
        // reflectances are measured
        Cie colorSpace = new Cie();
        return colorSpace.spectrumGray(rgb[0], rgb[1], rgb[2]);
    }
}
