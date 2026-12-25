package vsdk.toolkit.render;

// Java basic classes
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;

// VSDK classes
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.common.linealAlgebra.Vector4Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators._PolyhedralBoundedSolidFaceValidator;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidLoop;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.material.SimpleMaterial;

/**
Normals and colors of the triangles that present the faces of a
`PolyhedralBoundedSolid` (the adapters tessellate each face into
triangles, i.e. with the GLU polygon tessellator):

- `isShadedFace`/`calculateFaceNormal`: the faces drawn as surfaces (not
  degenerate, with a containing plane) and their unit normals.
- `buildSmoothedVertexNormals`/`resolveVertexNormal`: smooth (Gouraud and
  Phong) shading averages, at each vertex, the normals of the faces around it
  that are within a threshold angle of the face being drawn; vertices are
  identified by their coordinates, quantized by `VERTEX_KEY_QUANTIZATION`.
- `buildFlatShadedTriangles`/`evaluateFlatColor`: flat shading gives each
  triangle one color, lit at its centroid by the Phong model (ambient,
  diffuse and specular terms, the normal turned to the viewer, the result
  clamped to [0, 1]).
*/
public final class PolyhedralBoundedSolidShading
{
    /// Coordinates are rounded to multiples of 1 / VERTEX_KEY_QUANTIZATION
    public static final double VERTEX_KEY_QUANTIZATION = 1.0e6;

    private PolyhedralBoundedSolidShading()
    {
    }

    /**
    @return true if the face is drawn as a surface: it is not degenerate (see
    `_PolyhedralBoundedSolidFaceValidator.isSurfaceDegenerate`) and has a
    containing plane
    */
    public static boolean isShadedFace(_PolyhedralBoundedSolidFace face)
    {
        return face != null &&
            !_PolyhedralBoundedSolidFaceValidator.isSurfaceDegenerate(face) &&
            face.getContainingPlane() != null;
    }

    /**
    @return the unit normal of the containing plane of a shaded face
    */
    public static Vector3Dd calculateFaceNormal(_PolyhedralBoundedSolidFace face)
    {
        InfinitePlane plane = face.getContainingPlane();
        return plane.getNormal().normalized();
    }

    /**
    @return the key of a vertex: its quantized coordinates, as "x,y,z"
    */
    public static String vertexKey(double x, double y, double z)
    {
        return Math.round(x * VERTEX_KEY_QUANTIZATION) + "," +
            Math.round(y * VERTEX_KEY_QUANTIZATION) + "," +
            Math.round(z * VERTEX_KEY_QUANTIZATION);
    }

    /**
    @param solid a solid
    @return for each vertex key (see `vertexKey`), the unit normals of the
    shaded faces with a non null normal whose loops pass through the vertex,
    once per pass, in the order of the faces
    */
    public static HashMap<String, ArrayList<Vector3Dd>> buildSmoothedVertexNormals(
        PolyhedralBoundedSolid solid)
    {
        HashMap<String, ArrayList<Vector3Dd>> incidentNormals =
            new HashMap<String, ArrayList<Vector3Dd>>();

        if ( solid == null || solid.getPolygonsList() == null ) {
            return incidentNormals;
        }
        for ( int i = 0; i < solid.getPolygonsList().size(); i++ ) {
            _PolyhedralBoundedSolidFace face = solid.getPolygonsList().get(i);
            if ( !isShadedFace(face) ) {
                continue;
            }
            Vector3Dd faceNormal = face.getContainingPlane().getNormal();
            if ( faceNormal == null || faceNormal.length() <= VSDK.EPSILON ) {
                continue;
            }
            faceNormal = faceNormal.normalized();

            for ( int j = 0; j < face.getBoundariesList().size(); j++ ) {
                _PolyhedralBoundedSolidLoop loop = face.getBoundariesList().get(j);
                if ( loop == null || loop.getBoundaryStartHalfEdge() == null ) {
                    continue;
                }
                _PolyhedralBoundedSolidHalfEdge start = loop.getBoundaryStartHalfEdge();
                _PolyhedralBoundedSolidHalfEdge he = start;
                do {
                    if ( he.getStartingVertex() != null &&
                         he.getStartingVertex().getPosition() != null ) {
                        Vector3Dd p = he.getStartingVertex().getPosition();
                        String key = vertexKey(p.x(), p.y(), p.z());
                        ArrayList<Vector3Dd> current = incidentNormals.get(key);
                        if ( current == null ) {
                            current = new ArrayList<Vector3Dd>();
                            incidentNormals.put(key, current);
                        }
                        current.add(faceNormal);
                    }
                    he = he.next();
                } while ( he != null && he != start );
            }
        }
        return incidentNormals;
    }

    /**
    @param vertexNormals normals of `buildSmoothedVertexNormals`, or null for
    flat normals
    @param fallback unit normal of the face being drawn
    @param smoothingThresholdDegrees largest angle between the face and the
    faces averaged with it (clamped to [0, 180])
    @return the normalized sum of the normals at the vertex within the
    threshold of the fallback, or the fallback if there are none
    */
    public static Vector3Dd resolveVertexNormal(
        HashMap<String, ArrayList<Vector3Dd>> vertexNormals, double x,
        double y, double z, Vector3Dd fallback,
        double smoothingThresholdDegrees)
    {
        if ( vertexNormals == null || vertexNormals.isEmpty() ) {
            return fallback;
        }
        ArrayList<Vector3Dd> incidentNormals = vertexNormals.get(vertexKey(x, y, z));
        if ( incidentNormals == null || incidentNormals.isEmpty() ) {
            return fallback;
        }
        double clampedThreshold = Math.max(0.0,
            Math.min(180.0, smoothingThresholdDegrees));
        double cosineThreshold = Math.cos(Math.toRadians(clampedThreshold));
        Vector3Dd sum = new Vector3Dd(0, 0, 0);
        int count = 0;

        for ( int i = 0; i < incidentNormals.size(); i++ ) {
            Vector3Dd candidate = incidentNormals.get(i);
            if ( candidate == null || candidate.length() <= VSDK.EPSILON ) {
                continue;
            }
            Vector3Dd normalizedCandidate = candidate.normalized();
            if ( fallback.dotProduct(normalizedCandidate) >= cosineThreshold ) {
                sum = sum.add(normalizedCandidate);
                count++;
            }
        }
        if ( count == 0 || sum.length() <= VSDK.EPSILON ) {
            return fallback;
        }
        return sum.normalized();
    }

    /**
    Triangles with one color each.
    */
    public static final class FlatShadedTriangles
    {
        private final float[] positions;
        private final float[] colors;

        public FlatShadedTriangles(float[] positions, float[] colors)
        {
            this.positions = positions;
            this.colors = colors;
        }

        /** @return x, y, z of each vertex */
        public float[] getPositions()
        {
            return positions;
        }

        /** @return r, g, b of each vertex */
        public float[] getColors()
        {
            return colors;
        }
    }

    /**
    @param positions x, y, z, w of each vertex, three per triangle
    @param normals x, y, z of each vertex (the first one of each triangle is
    used)
    @param modelMatrix transformation from solid space to world space
    @param modelMatrixInverseTranspose transformation of the normals
    @param material material of the solid
    @param lights lights of the scene, or null
    @param cameraPosition viewer position, or null to look along -z
    @return the triangles, each with the color of `evaluateFlatColor` at its
    centroid; none if an argument is missing or there is not a triangle
    */
    public static FlatShadedTriangles buildFlatShadedTriangles(
        float[] positions, float[] normals, Matrix4x4d modelMatrix,
        Matrix4x4d modelMatrixInverseTranspose, SimpleMaterial material,
        List<Light> lights, Vector3Dd cameraPosition)
    {
        if ( positions == null || normals == null || modelMatrix == null ||
             modelMatrixInverseTranspose == null || positions.length < 12 ||
             normals.length < 9 ) {
            return new FlatShadedTriangles(new float[0], new float[0]);
        }
        int count = Math.min(positions.length / 12, normals.length / 9);
        float[] outPositions = new float[count * 9];
        float[] outColors = new float[count * 9];

        for ( int t = 0; t < count; t++ ) {
            int pos = t * 12;
            int normal = t * 9;
            Vector3Dd p0 = new Vector3Dd(positions[pos], positions[pos + 1],
                positions[pos + 2]);
            Vector3Dd p1 = new Vector3Dd(positions[pos + 4], positions[pos + 5],
                positions[pos + 6]);
            Vector3Dd p2 = new Vector3Dd(positions[pos + 8], positions[pos + 9],
                positions[pos + 10]);
            Vector3Dd centroidLocal = p0.add(p1).add(p2).multiply(1.0 / 3.0);
            Vector3Dd centroidGlobal = modelMatrix.multiply(centroidLocal);
            Vector3Dd normalLocal = new Vector3Dd(normals[normal],
                normals[normal + 1], normals[normal + 2]).normalized();
            Vector4Dd normalGlobal4 = modelMatrixInverseTranspose.multiply(
                new Vector4Dd(normalLocal.x(), normalLocal.y(), normalLocal.z(),
                    0.0));
            Vector3Dd normalGlobal = new Vector3Dd(normalGlobal4.x(),
                normalGlobal4.y(), normalGlobal4.z()).normalized();
            ColorRgb color = evaluateFlatColor(centroidGlobal, normalGlobal,
                material, lights, cameraPosition);
            Vector3Dd[] corners = { p0, p1, p2 };

            for ( int k = 0; k < 3; k++ ) {
                int at = t * 9 + k * 3;
                outPositions[at] = (float)corners[k].x();
                outPositions[at + 1] = (float)corners[k].y();
                outPositions[at + 2] = (float)corners[k].z();
                outColors[at] = (float)color.r();
                outColors[at + 1] = (float)color.g();
                outColors[at + 2] = (float)color.b();
            }
        }
        return new FlatShadedTriangles(outPositions, outColors);
    }

    /**
    @return the Phong color of a point: the ambient color of the material
    plus, for each light, its emission times the diffuse color times n.l and
    times the specular color times (r.v)^phongExponent, with the normal n
    turned to the viewer; each channel clamped to [0, 1]
    */
    public static ColorRgb evaluateFlatColor(Vector3Dd pointGlobal,
        Vector3Dd normalGlobal, SimpleMaterial material, List<Light> lights,
        Vector3Dd cameraPosition)
    {
        Vector3Dd normal = normalGlobal;
        Vector3Dd viewDir = cameraPosition != null
            ? cameraPosition.subtract(pointGlobal)
            : new Vector3Dd(0, 0, 1);
        if ( viewDir.length() > VSDK.EPSILON ) {
            viewDir = viewDir.normalized();
            if ( normal.dotProduct(viewDir) < 0.0 ) {
                normal = normal.multiply(-1.0);
            }
        }

        ColorRgb ambient = material.getAmbient();
        ColorRgb diffuse = material.getDiffuse();
        ColorRgb specular = material.getSpecular();
        double r = ambient.r();
        double g = ambient.g();
        double b = ambient.b();

        if ( lights != null ) {
            for ( int i = 0; i < lights.size(); i++ ) {
                Light light = lights.get(i);
                Vector3Dd lightDir = light.getPosition().subtract(pointGlobal);
                if ( lightDir.length() <= VSDK.EPSILON ) {
                    continue;
                }
                lightDir = lightDir.normalized();
                double ndotl = Math.max(normal.dotProduct(lightDir), 0.0);
                Vector3Dd reflection = normal.multiply(2.0 * ndotl)
                    .subtract(lightDir);
                double spec = 0.0;
                if ( ndotl > 0.0 && viewDir.length() > VSDK.EPSILON &&
                     reflection.length() > VSDK.EPSILON ) {
                    spec = Math.pow(Math.max(reflection.normalized()
                        .dotProduct(viewDir), 0.0),
                        material.getPhongExponent());
                }
                ColorRgb lightColor = light.getEmission();
                r += lightColor.r() * diffuse.r() * ndotl +
                    lightColor.r() * specular.r() * spec;
                g += lightColor.g() * diffuse.g() * ndotl +
                    lightColor.g() * specular.g() * spec;
                b += lightColor.b() * diffuse.b() * ndotl +
                    lightColor.b() * specular.b() * spec;
            }
        }
        return new ColorRgb(clamp01(r), clamp01(g), clamp01(b));
    }

    private static double clamp01(double value)
    {
        if ( value < 0.0 ) {
            return 0.0;
        }
        if ( value > 1.0 ) {
            return 1.0;
        }
        return value;
    }
}
