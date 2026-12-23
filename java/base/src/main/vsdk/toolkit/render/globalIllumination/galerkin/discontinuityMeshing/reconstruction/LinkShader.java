package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.reconstruction;

import java.util.ArrayList;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Vector2Dd;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinVisibilityQuery;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.discontinuities.ShadowRegions;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.PatchMesh;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.TriangleElement;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.linking.TriangleLink;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.solver.WorkerScratch;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.transport.PointFormFactor;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.transport.TriangleFormFactor;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.transport.VisibilityClassifier;

/**
The radiance at a node of the local mesh ([LISC1993] section 6, figure 5):

- A: the radiance of the leaf element that contains the node, averaged over
  the leaves that share it when it lies on their boundary;
- B: E + rho sum, over the links of the leaf containing the node and of its
  ancestors, of the analytic point form factor to the link's source element
  times the visible fraction of the link times the source radiance;
- D: B, with the visibility of the links that may be partial and whose
  source is on a source polygon taken at the node from the shadow regions
  of that polygon: 1 outside its penumbra, 0 in its umbra, and in the
  penumbra (or on a region boundary) recomputed with shadow rays to
  stratified points of the source element.

Reads only data that the solve no longer changes. Stateless.
*/
public final class LinkShader {
    public enum Method {
        METHOD_A,
        METHOD_B,
        METHOD_D
    }

    // Stratified points of method D: the centroids of the 16 triangles of a 4 x 4 subdivision
    private static final int STRATIFICATION = 4;
    // Source polygons whose class at a node is remembered while shading it
    private static final int NODE_CLASS_CACHE = 8;

    private LinkShader() {
    }

    private static void collectLeaves(
        TriangleElement element,
        Vector2Dd point,
        double tolerance,
        ArrayList<TriangleElement> leaves) {
        if ( !element.contains(point, tolerance) ) {
            return;
        }
        if ( element.isLeaf() ) {
            leaves.add(element);
            return;
        }
        for ( int i = 0; i < element.getNumberOfChildren(); i++ ) {
            collectLeaves(element.getChild(i), point, tolerance, leaves);
        }
    }

    private static double nodeVisibility(
        Vector3Dd point,
        TriangleElement receiver,
        TriangleElement source,
        GalerkinVisibilityQuery visibilityQuery,
        WorkerScratch scratch,
        double epsilon) {
        int visible = 0;
        int total = 0;
        final double step = 1.0 / STRATIFICATION;
        for ( int i = 0; i < STRATIFICATION; i++ ) {
            for ( int j = 0; i + j < STRATIFICATION; j++ ) {
                // Upward sub-triangle (i, j), (i + 1, j), (i, j + 1) and, but on the last diagonal, its downward neighbor
                for ( int k = 0; k < 2; k++ ) {
                    if ( k == 1 && i + j == STRATIFICATION - 1 ) {
                        continue;
                    }
                    final double u = k == 0 ? (i + 1.0 / 3.0) * step : (i + 2.0 / 3.0) * step;
                    final double v = k == 0 ? (j + 1.0 / 3.0) * step : (j + 2.0 / 3.0) * step;
                    total++;
                    if ( TriangleFormFactor.unoccluded(
                            point, source.spacePointAt(u, v), receiver, source, visibilityQuery, scratch, epsilon) ) {
                        visible++;
                    }
                }
            }
        }
        return total > 0 ? (double)visible / total : 1.0;
    }

    /**
    @param leaf the leaf of the node, for methods B and D
    @param recomputeVisibility for method D: whether the source polygons
    have shadow regions (the solve located the events)
    */
    public static ColorRgb radianceAt(
        Method method,
        PatchMesh mesh,
        TriangleElement leaf,
        Vector2Dd point,
        boolean recomputeVisibility,
        GalerkinVisibilityQuery visibilityQuery,
        WorkerScratch scratch,
        double epsilon) {
        if ( method == Method.METHOD_A ) {
            final ArrayList<TriangleElement> leaves = new ArrayList<>();
            for ( int i = 0; i < mesh.getNumberOfRoots(); i++ ) {
                collectLeaves(mesh.getRoot(i), point, mesh.getLengthTolerance(), leaves);
            }
            if ( leaves.size() == 0 ) {
                return leaf.getRadiance();
            }
            ColorRgb sum = new ColorRgb(0.0, 0.0, 0.0);
            for ( int i = 0; i < leaves.size(); i++ ) {
                sum = sum.add(leaves.get(i).getRadiance());
            }
            return sum.multiply(1.0 / (double)leaves.size());
        }

        final Vector3Dd spacePoint = mesh.getFrame().toSpace(point);
        final Vector3Dd normal = mesh.getFrame().getNormal();
        // Method D: the class of the node in the shadow regions of each source
        // polygon met, so that only a node in a penumbra traces shadow rays
        final int[] classifiedPolygon = new int[NODE_CLASS_CACHE];
        final ShadowRegions.Visibility[] polygonClass = new ShadowRegions.Visibility[NODE_CLASS_CACHE];
        int classifiedPolygons = 0;
        final Vector3Dd[] corners = new Vector3Dd[3];
        ColorRgb received = mesh.getClusterNode() != null
            ? mesh.getClusterNode().getAccumulatedReceived() : new ColorRgb();
        for ( TriangleElement element = leaf; element != null; element = element.getParent() ) {
            received = received.add(element.getClusterReceived());
            for ( int i = 0; i < element.getNumberOfLinks(); i++ ) {
                final TriangleLink link = element.getLink(i);
                final TriangleElement source = link.getSource();
                for ( int k = 0; k < 3; k++ ) {
                    corners[k] = source.getSpaceVertex(k);
                }
                final double formFactor = PointFormFactor.toTriangle(
                    spacePoint, normal, corners, source.getMesh().getFrame().getNormal());
                if ( formFactor <= 0.0 ) {
                    continue;
                }
                double visibility = link.getVisibleFraction();
                if ( link.getVisibility() == ShadowRegions.Visibility.VISIBLE ) {
                    visibility = 1.0;
                }
                else if ( method == Method.METHOD_D && recomputeVisibility
                  && source.getMesh().getSourcePolygonIndex() >= 0 ) {
                    final int sourcePolygon = source.getMesh().getSourcePolygonIndex();
                    int c = 0;
                    while ( c < classifiedPolygons && classifiedPolygon[c] != sourcePolygon ) {
                        c++;
                    }
                    final ShadowRegions.Visibility nodeClass;
                    if ( c < classifiedPolygons ) {
                        nodeClass = polygonClass[c];
                    }
                    else {
                        nodeClass = VisibilityClassifier.classifyPoint(mesh, source.getMesh(), point);
                        if ( classifiedPolygons < NODE_CLASS_CACHE ) {
                            classifiedPolygon[classifiedPolygons] = sourcePolygon;
                            polygonClass[classifiedPolygons] = nodeClass;
                            classifiedPolygons++;
                        }
                    }
                    if ( nodeClass == ShadowRegions.Visibility.VISIBLE ) {
                        visibility = 1.0;
                    }
                    else if ( nodeClass == ShadowRegions.Visibility.OCCLUDED ) {
                        continue;
                    }
                    else {
                        visibility = nodeVisibility(spacePoint, element, source, visibilityQuery, scratch, epsilon);
                    }
                }
                received = received.addScaled(formFactor * visibility, source.getRadiance());
            }
        }
        return mesh.getSelfEmittedRadiance().add(mesh.getReflectance().multiply(received));
    }
}
