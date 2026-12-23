package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.geometry;

import java.util.ArrayList;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.PlanarFace;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.PatchMesh;

/**
Merges the patches that have a source level into source polygons
(doc/discontinuityMeshing.md, "Sources"): patches of the same level and
material, coplanar, and connected through shared edges form one polygon.
Its boundary is found by cancelling the edges that two members share in
opposite directions and chaining the rest into loops; the collinear
vertices are removed. When the edges do not chain (a non-conforming
mesh), every member becomes a polygon of its own. Works in patch order, so
the result does not depend on the threads.

Luminaires (decision 15): the emitters (level 1) of one material that
touch each other, through a shared vertex, form a luminaire. A luminaire
made of more than MAXIMUM_POLYGONS_PER_LUMINAIRE source polygons is a
tessellated curved emitter (a sphere, a cylinder): the edges of its facets
are not discontinuities of the true source, and locating the events of its
hundreds of facets would multiply the location work by their number. Its
patches get no source polygon: they cast no discontinuities and their links
are classified by shadow rays. Stateless.
*/
public final class SourcePolygonBuilder {
    private static final double RELATIVE_TOLERANCE = 1.0e-6;
    private static final double COLLINEAR_SINE = 1.0e-9;
    private static final int MAXIMUM_POLYGONS_PER_LUMINAIRE = 12;

    private SourcePolygonBuilder() {
    }

    private static double toleranceOf(PatchMesh a, PatchMesh b) {
        final double size = Math.sqrt(a.getFace().getArea() + b.getFace().getArea());
        return RELATIVE_TOLERANCE * size;
    }

    private static boolean samePoint(Vector3Dd a, Vector3Dd b, double tolerance) {
        return a.distance(b) <= tolerance;
    }

    private static boolean mergeable(PatchMesh a, PatchMesh b) {
        final PlanarFace p = a.getFace();
        final PlanarFace q = b.getFace();
        if ( a.getMaterialId() != b.getMaterialId() ) {
            return false;
        }
        final double tolerance = toleranceOf(a, b);
        if ( p.getNormal().dotProduct(q.getNormal()) < 1.0 - COLLINEAR_SINE ) {
            return false;
        }
        for ( int i = 0; i < q.getNumberOfVertices(); i++ ) {
            final double distance = p.getNormal().dotProduct(q.getPosition(i)) + p.getPlaneConstant();
            if ( Math.abs(distance) > tolerance ) {
                return false;
            }
        }
        // A shared edge: two consecutive vertices of p on two vertices of q
        int shared = 0;
        for ( int i = 0; i < p.getNumberOfVertices(); i++ ) {
            for ( int j = 0; j < q.getNumberOfVertices(); j++ ) {
                if ( samePoint(p.getPosition(i), q.getPosition(j), tolerance) ) {
                    shared++;
                }
            }
        }
        return shared >= 2;
    }

    /**
    Same material and a shared vertex
    */
    private static boolean touching(PatchMesh a, PatchMesh b) {
        final PlanarFace p = a.getFace();
        final PlanarFace q = b.getFace();
        if ( a.getMaterialId() != b.getMaterialId() ) {
            return false;
        }
        final double tolerance = toleranceOf(a, b);
        for ( int i = 0; i < p.getNumberOfVertices(); i++ ) {
            for ( int j = 0; j < q.getNumberOfVertices(); j++ ) {
                if ( samePoint(p.getPosition(i), q.getPosition(j), tolerance) ) {
                    return true;
                }
            }
        }
        return false;
    }

    private static int findRoot(int[] parent, int i) {
        while ( parent[i] != i ) {
            parent[i] = parent[parent[i]];
            i = parent[i];
        }
        return i;
    }

    private static boolean buildBoundary(
        ArrayList<PatchMesh> members,
        ArrayList<Vector3Dd> vertices,
        ArrayList<Integer> loopStarts) {
        final double tolerance = toleranceOf(members.get(0), members.get(0));
        final ArrayList<Vector3Dd> edgeStart = new ArrayList<>();
        final ArrayList<Vector3Dd> edgeEnd = new ArrayList<>();
        for ( int m = 0; m < members.size(); m++ ) {
            final PlanarFace patch = members.get(m).getFace();
            final int n = patch.getNumberOfVertices();
            for ( int i = 0; i < n; i++ ) {
                edgeStart.add(patch.getPosition(i));
                edgeEnd.add(patch.getPosition((i + 1) % n));
            }
        }
        final int numberOfEdges = edgeStart.size();
        final boolean[] used = new boolean[numberOfEdges];
        // Cancel the shared edges
        for ( int e = 0; e < numberOfEdges; e++ ) {
            for ( int f = e + 1; f < numberOfEdges && !used[e]; f++ ) {
                if ( !used[f]
                  && samePoint(edgeStart.get(e), edgeEnd.get(f), tolerance)
                  && samePoint(edgeEnd.get(e), edgeStart.get(f), tolerance) ) {
                    used[e] = true;
                    used[f] = true;
                }
            }
        }
        // Chain the boundary edges into loops
        final ArrayList<Vector3Dd> loop = new ArrayList<>();
        for ( int e = 0; e < numberOfEdges; e++ ) {
            if ( used[e] ) {
                continue;
            }
            loop.clear();
            int current = e;
            while ( true ) {
                used[current] = true;
                loop.add(edgeStart.get(current));
                if ( samePoint(edgeEnd.get(current), loop.get(0), tolerance) ) {
                    break;
                }
                int next = -1;
                for ( int f = 0; f < numberOfEdges && next < 0; f++ ) {
                    if ( !used[f] && samePoint(edgeStart.get(f), edgeEnd.get(current), tolerance) ) {
                        next = f;
                    }
                }
                if ( next < 0 ) {
                    return false;
                }
                current = next;
            }
            // Without the collinear vertices
            final int n = loop.size();
            final int start = vertices.size();
            for ( int i = 0; i < n; i++ ) {
                final Vector3Dd previous = loop.get((i + n - 1) % n);
                final Vector3Dd vertex = loop.get(i);
                final Vector3Dd next = loop.get((i + 1) % n);
                final Vector3Dd in = vertex.subtract(previous);
                final Vector3Dd out = next.subtract(vertex);
                if ( in.crossProduct(out).length() > COLLINEAR_SINE * in.length() * out.length() ) {
                    vertices.add(vertex);
                }
            }
            if ( vertices.size() - start < 3 ) {
                return false;
            }
            loopStarts.add(start);
        }
        return loopStarts.size() > 0;
    }

    private static void addPolygon(
        ArrayList<PatchMesh> members,
        int level,
        ArrayList<SourcePolygon> sources) {
        final ArrayList<Vector3Dd> vertices = new ArrayList<>();
        final ArrayList<Integer> loopStarts = new ArrayList<>();
        final ArrayList<Integer> memberIndices = new ArrayList<>();
        for ( int m = 0; m < members.size(); m++ ) {
            memberIndices.add(members.get(m).getIndex());
        }
        final PlanarFace first = members.get(0).getFace();
        if ( !buildBoundary(members, vertices, loopStarts) ) {
            if ( members.size() > 1 ) {
                for ( int m = 0; m < members.size(); m++ ) {
                    final ArrayList<PatchMesh> single = new ArrayList<>();
                    single.add(members.get(m));
                    addPolygon(single, level, sources);
                }
                return;
            }
            // A single patch: its own vertices
            vertices.clear();
            loopStarts.clear();
            loopStarts.add(0);
            for ( int i = 0; i < first.getNumberOfVertices(); i++ ) {
                vertices.add(first.getPosition(i));
            }
        }
        final int index = sources.size();
        sources.add(new SourcePolygon(
            index, level, first.getNormal(), first.getPlaneConstant(), vertices, loopStarts, memberIndices));
        for ( int m = 0; m < members.size(); m++ ) {
            members.get(m).setSourcePolygonIndex(index);
        }
    }

    /**
    Builds the source polygons of levels 1 to maximumLevel from the source
    level of every mesh, and gives every member mesh the index of its polygon
    */
    public static void build(
        ArrayList<PatchMesh> meshes,
        int maximumLevel,
        ArrayList<SourcePolygon> sources) {
        for ( int level = 1; level <= maximumLevel; level++ ) {
            final ArrayList<PatchMesh> candidates = new ArrayList<>();
            for ( int i = 0; i < meshes.size(); i++ ) {
                if ( meshes.get(i).getSourceLevel() == level ) {
                    candidates.add(meshes.get(i));
                }
            }
            final int n = candidates.size();
            final int[] parent = new int[n];
            for ( int i = 0; i < n; i++ ) {
                parent[i] = i;
            }
            for ( int i = 0; i < n; i++ ) {
                for ( int j = i + 1; j < n; j++ ) {
                    if ( mergeable(candidates.get(i), candidates.get(j)) ) {
                        final int a = findRoot(parent, i);
                        final int b = findRoot(parent, j);
                        if ( a != b ) {
                            parent[a < b ? b : a] = a < b ? a : b;
                        }
                    }
                }
            }
            // Luminaires of the emitters, and the number of polygons (groups) of each
            final int[] luminaire = new int[n];
            final int[] polygonsOfLuminaire = new int[n];
            for ( int i = 0; i < n; i++ ) {
                luminaire[i] = i;
                polygonsOfLuminaire[i] = 0;
            }
            if ( level == 1 ) {
                for ( int i = 0; i < n; i++ ) {
                    for ( int j = i + 1; j < n; j++ ) {
                        final int a = findRoot(luminaire, i);
                        final int b = findRoot(luminaire, j);
                        if ( a != b && touching(candidates.get(i), candidates.get(j)) ) {
                            luminaire[a < b ? b : a] = a < b ? a : b;
                        }
                    }
                }
            }
            for ( int i = 0; i < n; i++ ) {
                if ( findRoot(parent, i) == i ) {
                    final int root = findRoot(luminaire, i);
                    polygonsOfLuminaire[root]++;
                }
            }
            // Groups in the order of their first member
            for ( int i = 0; i < n; i++ ) {
                if ( findRoot(parent, i) != i
                  || polygonsOfLuminaire[findRoot(luminaire, i)] > MAXIMUM_POLYGONS_PER_LUMINAIRE ) {
                    continue;
                }
                final ArrayList<PatchMesh> members = new ArrayList<>();
                for ( int j = i; j < n; j++ ) {
                    if ( findRoot(parent, j) == i ) {
                        members.add(candidates.get(j));
                    }
                }
                addPolygon(members, level, sources);
            }
        }
    }
}
