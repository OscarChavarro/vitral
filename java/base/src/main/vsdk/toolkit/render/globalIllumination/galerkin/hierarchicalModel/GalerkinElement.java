/**
Galerkin finite elements: one structure for both surface and cluster elements
*/

package vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel;

import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import java.util.ArrayList;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.color.ColorRgbCell;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.common.linealAlgebra.Matrix2x2;
import vsdk.toolkit.common.linealAlgebra.Vector2Dd;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.PlanarFace;
import vsdk.toolkit.numericalAnalysis.cubatureRules.CubatureDegree;
import vsdk.toolkit.numericalAnalysis.cubatureRules.CubatureFamily;
import vsdk.toolkit.numericalAnalysis.cubatureRules.QuadrilateralCubatureRule;
import vsdk.toolkit.numericalAnalysis.cubatureRules.TriangleCubatureRule;
import vsdk.toolkit.render.globalIllumination.galerkin.configuration.GalerkinElementRenderMode;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.ShaftPolygon;
import vsdk.toolkit.render.globalIllumination.galerkin.configuration.GalerkinIterationMethod;

/**
The Galerkin radiosity specific data to be kept with every surface or
cluster element. A flag indicates whether a given element is a cluster or
surface elements. There are only a few differences between surface and cluster
elements: cluster elements always have a constant basis on them, they hold
the index of the node of the GalerkinGeometryTable to which they are
associated, while a surface element holds the index of the face of the
GalerkinFaceTable to which it belongs, they have only irregular sub-elements,
and no up trans

The element is the handle of one row of the GalerkinElementTable of its
state. The handle keeps the data that cannot be a flat column yet: the face
or node index, the state, the id, the up-transform, the parent and child
references and the irregular sub-element list. The list of its links lives
in the GalerkinLinkListTable of the state.
*/
public final class GalerkinElement {
    private static int numberOfElements = 0;
    private static int numberOfClusters = 0;

    // What stays in the handle: references and variable-length data, which
    // cannot be columns of a flat (shareable) table yet
    private int faceIndex; // The face of a surface element in the face table of the state, -1 for a cluster
    private int node; // The node of a cluster element in the geometry table of the state, -1 for a surface element
    private final GalerkinState galerkinState;
    private final GalerkinElementTable table; // The element table of galerkinState, where the row lives
    private final int number; // The row of the element in the table
    // The rows, in the link table of the state, of the links with other
    // elements are kept in the link list table of the state (getLinkLists),
    // under the number of the element: when using a shooting algorithm, the
    // links are kept with the source element. When doing gathering, the links
    // are kept with the receiver element.
    private final GalerkinLinkListTable linkLists;
    private int id; // Unique id of the element, from 1
    private GalerkinElement parent; // Parent element in the hierarchy, or null
    // The four regular sub-elements of a surface element (triangles and
    // quadrilaterals are subdivided in four), or null when not subdivided
    private GalerkinElement[] regularSubElements;
    private ArrayList<GalerkinElement> irregularSubElements; // Sub-elements of a cluster, or null
    // Relates the (u, v) parameters of a regular sub-element to those of its
    // parent, null for a top-level element
    private Matrix2x2 transformToParent;
    // Views of the colour cells of the row in the table, made once (the Java
    // counterpart of the ColorRgb objects that C++ places over the columns):
    // getCoefficientsPerElement coefficients each, as the rows of the table
    private final ColorRgbCell[] radianceViews;
    private final ColorRgbCell[] receivedRadianceViews;
    private ColorRgbCell[] unShotRadianceViews; // Made when the row first has un-shot radiance
    private final ColorRgbCell edView;
    private final ColorRgbCell rdView;

    private static final Matrix2x2[] quadToParentTransformMatrix = buildQuadTransforms();
    private static final Matrix2x2[] triangleToParentTransformMatrix = buildTriangleTransforms();

    private static Matrix2x2[] buildQuadTransforms() {
        return new Matrix2x2[] {
            new Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.0, 0.0),
            new Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.5, 0.0),
            new Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.0, 0.5),
            new Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.5, 0.5)
        };
    }

    private static Matrix2x2[] buildTriangleTransforms() {
        return new Matrix2x2[] {
            new Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.0, 0.0),
            new Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.5, 0.0),
            new Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.0, 0.5),
            new Matrix2x2(-0.5, 0.0, 0.0, -0.5, 0.5, 0.5)
        };
    }

    /**
    Private inner constructor; the row (number) is reserved in the element
    table of the state by the caller
    */
    private GalerkinElement(GalerkinState inGalerkinState, int inNumber) {
        faceIndex = -1;
        node = -1;
        galerkinState = inGalerkinState;
        table = inGalerkinState.getElements();
        number = inNumber;
        linkLists = inGalerkinState.getLinkLists();
        id = 0;
        parent = null;
        regularSubElements = null;
        irregularSubElements = null;
        transformToParent = null;
        radianceViews = makeViews(table.getRadianceCells(number));
        receivedRadianceViews = makeViews(table.getReceivedRadianceCells(number));
        unShotRadianceViews = null;
        edView = new ColorRgbCell(table.getEdCells(number), table.getColorOffset(number));
        rdView = new ColorRgbCell(table.getRdCells(number), table.getColorOffset(number));

        linkLists.prepare(number);
        table.attach(number, this);

        setId(numberOfElements + 1); // Let the IDs start from 1, not 0
        setPotential(0.0);
        setReceivedPotential(0.0);
        setUnShotPotential(0.0);
        setDirectPotential(0.0);
        setParent(null);
        setRegularSubElements(null);
        setIrregularSubElements(null);
        setTransformToParent(null);
        setArea(0.0);
        setChildNumber(GalerkinElementRenderMode.NOT_A_REGULAR_SUB_ELEMENT.getValue());
        setBasisSize((byte)0);
        setBasisUsed((byte)0);
        setNumberOfPatches(1); // Correct for surface elements, it will be computed later for clusters
        setMinimumArea(Double.MAX_VALUE);
        setBlockerSize(0.0); // Correct eq. blocker size will be computer later on

        numberOfElements++;
    }

    /** The views of the coefficients of the row in a colour column */
    private ColorRgbCell[] makeViews(double[] cells) {
        final int coefficients = table.getCoefficientsPerElement();
        final int first = table.getCoefficientOffset(number);
        ColorRgbCell[] views = new ColorRgbCell[coefficients];
        for ( int i = 0; i < coefficients; i++ ) {
            views[i] = new ColorRgbCell(cells, first + 3 * i);
        }
        return views;
    }

    /** Creates the top-level (surface) element of a face of the face table of the state */
    public static GalerkinElement createTopLevel(GalerkinState inGalerkinState, int inFaceIndex) {
        GalerkinElement element = new GalerkinElement(inGalerkinState, inGalerkinState.prepareElements().reserve(1));
        element.initTopLevel(inFaceIndex);
        return element;
    }

    private void initTopLevel(int inFaceIndex) {
        faceIndex = inFaceIndex;
        final GalerkinFaceTable faces = galerkinState.getFaces();
        setArea(faces.getFace(faceIndex).getArea());
        setMinimumArea(getArea());
        setBlockerSize(2.0 * (double)Math.sqrt(getArea() / Math.PI));
        setDirectPotential(0.0); // Every face starts without direct potential (GalerkinDirectPotentials)

        setRd(faces.getRd(faceIndex));
        if ( faces.isLightSource(faceIndex) ) {
            setFlags(getFlags() | (GalerkinElementFlags.IS_LIGHT_SOURCE_MASK));
            setEd(faces.getEd(faceIndex));
            setEd(getEd().scaleInverse(Math.PI));
        }

        reAllocCoefficients();
    }

    /**
    Creates the cluster element of a node of the geometry table of the state;
    its area still needs to be determined
    */
    public static GalerkinElement createCluster(GalerkinState inGalerkinState, int inNode) {
        GalerkinElement element = new GalerkinElement(inGalerkinState, inGalerkinState.prepareElements().reserve(1));
        element.initCluster(inNode);
        return element;
    }

    private void initCluster(int inNode) {
        node = inNode;
        setArea(0.0); // Needs to be computed after the whole cluster hierarchy has been constructed
        setFlags(getFlags() | (GalerkinElementFlags.IS_CLUSTER_MASK));
        reAllocCoefficients();

        setRd(new ColorRgb(1.0, 1.0, 1.0));

        // Whether the cluster contains light sources or not is also determined after the hierarchy is constructed
        numberOfClusters++;
    }

    /**
    Java counterpart of the C++ destructor: gives back the link table rows of
    the interactions of the element and then its link list, destroys its
    regular sub-elements,
    releases its row of the element table and takes the element out of the
    element counters. Java: a handle whose row was already released (a second
    call, which in C++ would be a double delete) is left alone.
    */
    public void destroy() {
        if ( table.getElement(number) != this ) {
            return;
        }
        for ( int i = 0; i < getNumberOfInteractions(); i++ ) {
            Interaction.release(getInteraction(i));
        }
        linkLists.release(number);

        GalerkinElement[] children = getRegularSubElements();
        if ( children != null ) {
            for ( int i = 0; i < 4; i++ ) {
                children[i].destroy();
            }
        }

        final boolean cluster = isCluster();
        table.release(number);
        numberOfElements--;
        if ( cluster ) {
            numberOfClusters--;
        }
    }

    public static int getNumberOfElements() {
        return numberOfElements;
    }

    public static int getNumberOfClusters() {
        return numberOfClusters;
    }

    public static int getNumberOfSurfaceElements() {
        return numberOfElements - numberOfClusters;
    }

    /** The top-level element of a face; a missing element is a fatal error */
    public static GalerkinElement fromFaceIndex(GalerkinState galerkinState, int faceIndex) {
        final GalerkinElement element = galerkinState.topLevelElementOrNull(faceIndex);
        if ( element == null ) {
            System.err.printf("Fatal: Trying to access as GalerkinElement on a face without element\n");
            System.exit(1);
        }
        return element;
    }

    public static void initializeBasis() {
        final QuadrilateralCubatureRule quadrilateralRule = new QuadrilateralCubatureRule(CubatureDegree.DEGREE_8, CubatureFamily.NON_PRODUCT);
        final TriangleCubatureRule triangleRule = new TriangleCubatureRule(CubatureDegree.DEGREE_8, CubatureFamily.NON_PRODUCT);
        GalerkinBasis.computeRegularFilterCoefficients(
            GalerkinBasis.mutableBasisForVertexCount(4),
            quadToParentTransformMatrix,
            quadrilateralRule);
        GalerkinBasis.computeRegularFilterCoefficients(
            GalerkinBasis.mutableBasisForVertexCount(3),
            triangleToParentTransformMatrix,
            triangleRule);
    }

    public void regularSubDivide(double epsilon) {
        if ( isCluster() ) {
            Logger.reportMessage(null, Logger.FATAL_ERROR, "galerkinElementRegularSubDivide", "Cannot regularly subdivide cluster elements");
        }

        if ( getRegularSubElements() != null ) {
            return;
        }

        GalerkinElement[] children = new GalerkinElement[4];
        // The four children have consecutive numbers
        final int firstChildNumber = table.reserve(4);
        for ( int i = 0; i < 4; i++ ) {
            GalerkinElement child = new GalerkinElement(galerkinState, firstChildNumber + i);
            child.faceIndex = faceIndex;
            child.setParent(this);
            child.setTransformToParent((getFace().getNumberOfVertices() == 3)
                ? triangleToParentTransformMatrix[i]
                : quadToParentTransformMatrix[i]);
            child.setArea(0.25 * getArea());
            child.setBlockerSize(2.0 * (double)Math.sqrt(child.getArea() / Math.PI));
            child.setChildNumber(i);
            child.reAllocCoefficients();
            GalerkinBasis.push(this, getRadiance(), child, child.getRadiance(), epsilon);
            child.setPotential(getPotential());
            child.setDirectPotential(getDirectPotential());
            if ( galerkinState.getGalerkinIterationMethod() == GalerkinIterationMethod.SOUTH_WELL ) {
                GalerkinBasis.push(this, getUnShotRadiance(), child, child.getUnShotRadiance(), epsilon);
                child.setUnShotPotential(getUnShotPotential());
            }
            child.setFlags(child.getFlags() | ((getFlags() & GalerkinElementFlags.IS_LIGHT_SOURCE_MASK)));
            child.setRd(getRd());
            child.setEd(getEd());
            children[i] = child;
        }
        setRegularSubElements(children);
    }

    private GalerkinElement regularSubElementAtPoint(double[] u, double[] v) {
        if ( isCluster() || getRegularSubElements() == null ) {
            return this;
        }

        GalerkinElement childElement = null;
        double uu = u[0];
        double vv = v[0];
        switch ( getFace().getNumberOfVertices() ) {
            case 3:
                if ( uu + vv <= 0.5 ) {
                    childElement = getRegularSubElements()[0];
                    u[0] = uu * 2.0;
                    v[0] = vv * 2.0;
                } else if ( uu > 0.5 ) {
                    childElement = getRegularSubElements()[1];
                    u[0] = (uu - 0.5) * 2.0;
                    v[0] = vv * 2.0;
                } else if ( vv > 0.5 ) {
                    childElement = getRegularSubElements()[2];
                    u[0] = uu * 2.0;
                    v[0] = (vv - 0.5) * 2.0;
                } else {
                    childElement = getRegularSubElements()[3];
                    u[0] = (0.5 - uu) * 2.0;
                    v[0] = (0.5 - vv) * 2.0;
                }
                break;
            case 4:
                if ( vv <= 0.5 ) {
                    if ( uu < 0.5 ) {
                        childElement = getRegularSubElements()[0];
                        u[0] = uu * 2.0;
                    } else {
                        childElement = getRegularSubElements()[1];
                        u[0] = (uu - 0.5) * 2.0;
                    }
                    v[0] = vv * 2.0;
                } else {
                    if ( uu < 0.5 ) {
                        childElement = getRegularSubElements()[2];
                        u[0] = uu * 2.0;
                    } else {
                        childElement = getRegularSubElements()[3];
                        u[0] = (uu - 0.5) * 2.0;
                    }
                    v[0] = (vv - 0.5) * 2.0;
                }
                break;
            default:
                Logger.reportMessage(null, Logger.FATAL_ERROR, "galerkinElementRegularSubElementAtPoint", "Can handle only triangular or quadrilateral elements");
        }
        return childElement;
    }

    public GalerkinElement regularLeafAtPoint(double[] u, double[] v) {
        GalerkinElement leaf = this;
        while ( leaf.getRegularSubElements() != null ) {
            leaf = leaf.regularSubElementAtPoint(u, v);
        }
        return leaf;
    }

    public int vertices(Vector3Dd[] p) {
        if ( isCluster() ) {
            AxisAlignedBoundingBox boundingBox = AxisAlignedBoundingBox.empty();
            boundingBox = bounds(boundingBox);
            boundingBox.corners(p);
            return 8;
        }

        final PlanarFace face = getFace();
        Matrix2x2 topTrans = null;
        Vector2Dd uv;
        if ( getTransformToParent() != null ) {
            topTrans = topTransform();
        }

        uv = new Vector2Dd(0.0, 0.0);
        if ( getTransformToParent() != null ) uv = topTrans.transformPoint(uv);
        p[0] = face.uniformPointAt(uv.x(), uv.y());

        uv = new Vector2Dd(1.0, 0.0);
        if ( getTransformToParent() != null ) uv = topTrans.transformPoint(uv);
        p[1] = face.uniformPointAt(uv.x(), uv.y());

        if ( face.getNumberOfVertices() == 4 ) {
            uv = new Vector2Dd(1.0, 1.0);
            if ( getTransformToParent() != null ) uv = topTrans.transformPoint(uv);
            p[2] = face.uniformPointAt(uv.x(), uv.y());

            uv = new Vector2Dd(0.0, 1.0);
            if ( getTransformToParent() != null ) uv = topTrans.transformPoint(uv);
            p[3] = face.uniformPointAt(uv.x(), uv.y());
        }
        else {
            uv = new Vector2Dd(0.0, 1.0);
            if ( getTransformToParent() != null ) uv = topTrans.transformPoint(uv);
            p[2] = face.uniformPointAt(uv.x(), uv.y());
            p[3] = new Vector3Dd(0.0, 0.0, 0.0);
        }

        return face.getNumberOfVertices();
    }

    /**
    Computes a bounding box for the element: the cluster's box, or the given
    box enlarged to the vertices of a surface element. AxisAlignedBoundingBox
    is an immutable value, so the box is returned
    */
    public AxisAlignedBoundingBox bounds(AxisAlignedBoundingBox boundingBox) {
        if ( isCluster() ) {
            return getClusterBounds();
        }

        Vector3Dd[] p = new Vector3Dd[] {new Vector3Dd(), new Vector3Dd(), new Vector3Dd(), new Vector3Dd()};
        int numberOfVertices = vertices(p);
        for ( int i = 0; i < numberOfVertices; i++ ) {
            boundingBox = boundingBox.expandedBy(p[i]);
        }
        return boundingBox;
    }

    /**
    Evaluates the radiance of a surface element at its vertices, in the order of
    vertices(), adding the ambient term when the state uses ambient radiance.
    Returns the number of vertices: 3 or 4
    */
    public int vertexRadiances(ColorRgb[] radiances) {
        final int numberOfVertices = getFace().getNumberOfVertices();

        if ( numberOfVertices == 3 ) {
            radiances[0] = GalerkinBasis.radianceAtPoint(this, getRadiance(), 0.0, 0.0);
            radiances[1] = GalerkinBasis.radianceAtPoint(this, getRadiance(), 1.0, 0.0);
            radiances[2] = GalerkinBasis.radianceAtPoint(this, getRadiance(), 0.0, 1.0);
        } else {
            radiances[0] = GalerkinBasis.radianceAtPoint(this, getRadiance(), 0.0, 0.0);
            radiances[1] = GalerkinBasis.radianceAtPoint(this, getRadiance(), 1.0, 0.0);
            radiances[2] = GalerkinBasis.radianceAtPoint(this, getRadiance(), 1.0, 1.0);
            radiances[3] = GalerkinBasis.radianceAtPoint(this, getRadiance(), 0.0, 1.0);
        }

        if ( galerkinState.getUseAmbientRadiance() != 0 ) {
            final ColorRgb reflectivity = galerkinState.getFaces().getRd(faceIndex);
            final ColorRgb ambientRadiance = galerkinState.getAmbientRadiance();
            final ColorRgb ambient = new ColorRgb(reflectivity.getR() * ambientRadiance.getR(),
                                                  reflectivity.getG() * ambientRadiance.getG(),
                                                  reflectivity.getB() * ambientRadiance.getB());
            for ( int i = 0; i < numberOfVertices; i++ ) {
                radiances[i] = radiances[i].add(ambient);
            }
        }

        return numberOfVertices;
    }

    public Vector3Dd midPoint() {
        if ( isCluster() ) {
            return getClusterBounds().centroid();
        }

        Vector3Dd[] p = new Vector3Dd[] {new Vector3Dd(), new Vector3Dd(), new Vector3Dd(), new Vector3Dd(), new Vector3Dd(), new Vector3Dd(), new Vector3Dd(), new Vector3Dd()};
        int numberOfVertices = vertices(p);
        Vector3Dd c = new Vector3Dd();
        for ( int i = 0; i < numberOfVertices; i++ ) {
            c = c.add(p[i]);
        }
        c = c.multiply(1.0 / (double)numberOfVertices);
        return c;
    }

    /**
    Initializes the polygon with the plane and the vertices of a surface
    element. Cannot be used for clusters
    */
    public void initPolygon(ShaftPolygon polygon) {
        if ( isCluster() ) {
            Logger.reportMessage(null, Logger.FATAL_ERROR, "galerkinElementPolygon", "Cannot use this function for cluster elements");
        }
        final PlanarFace face = getFace();
        polygon.setPlane(face.getNormal(), face.getPlaneConstant());
        Vector3Dd[] p = new Vector3Dd[] {new Vector3Dd(), new Vector3Dd(), new Vector3Dd(), new Vector3Dd()};
        final int numberOfVertices = vertices(p);
        polygon.setVertices(p, numberOfVertices);
    }

    public void reAllocCoefficients() {
        byte localBasisSize = 0;

        if ( isCluster() ) {
            // We always use a constant basis on cluster elements
            localBasisSize = 1;
        }
        else {
            switch ( galerkinState.getBasisType() ) {
                case GALERKIN_CONSTANT:
                    localBasisSize = 1;
                    break;
                case GALERKIN_LINEAR:
                    localBasisSize = 3;
                    break;
                case GALERKIN_QUADRATIC:
                    localBasisSize = 6;
                    break;
                case GALERKIN_CUBIC:
                    localBasisSize = 10;
                    break;
                default:
                    Logger.reportMessage(null, Logger.FATAL_ERROR, "galerkinElementReAllocCoefficients", String.format("Invalid basis type %s", galerkinState.getBasisType()));
                    break;
            }
        }

        if ( localBasisSize > table.getCoefficientsPerElement() ) {
            Logger.reportMessage(this, Logger.FATAL_ERROR, "reAllocCoefficients", "More radiance coefficients than the element table holds");
        }

        // In place, as C++: the coefficients of the previous size are kept,
        // the new ones are cleared
        final int keptBasisSize = Math.min(getBasisSize(), localBasisSize);

        ColorRgbMath.arrayClear(getRadiance(), keptBasisSize, localBasisSize - keptBasisSize);
        ColorRgbMath.arrayClear(getReceivedRadiance(), keptBasisSize, localBasisSize - keptBasisSize);

        if ( galerkinState.getGalerkinIterationMethod() == GalerkinIterationMethod.SOUTH_WELL ) {
            if ( isCluster() ) {
                // A new cleared array, as the previous one was replaced by a cleared one
                table.setHasUnShotRadiance(number, false);
                table.setHasUnShotRadiance(number, true);
            }
            else if ( getUnShotRadiance() != null ) {
                ColorRgbMath.arrayClear(getUnShotRadiance(), keptBasisSize, localBasisSize - keptBasisSize);
            }
            else {
                table.setHasUnShotRadiance(number, true);
                // While a top-level element is being constructed it is not in the
                // scene's element table yet, and it is its face's top-level element
                // (a patch without material has a black Ed)
                final GalerkinElement topLevelElement = getParent() == null ? this : galerkinState.topLevelElement(faceIndex);
                getUnShotRadiance()[0].set(topLevelElement.getEd());
            }
        }
        else {
            table.setHasUnShotRadiance(number, false);
        }

        setBasisSize(localBasisSize);
        if ( getBasisUsed() > getBasisSize() ) {
            setBasisUsed(getBasisSize());
        }
    }

    /** Number (row) of the element in the GalerkinElementTable of its state */
    public int getNumber() {
        return number;
    }

    // Element data kept in the table
    /** The view of the Ed cells of the row (C++ returns a reference to them) */
    public ColorRgbCell getEd() {
        return edView;
    }

    /** Copies the colour into the Ed cells of the row */
    public void setEd(ColorRgb value) {
        edView.set(value);
    }

    public void setEd(ColorRgbCell value) {
        edView.set(value);
    }

    /** The view of the Rd cells of the row (C++ returns a reference to them) */
    public ColorRgbCell getRd() {
        return rdView;
    }

    /** Copies the colour into the Rd cells of the row */
    public void setRd(ColorRgb value) {
        rdView.set(value);
    }

    public void setRd(ColorRgbCell value) {
        rdView.set(value);
    }

    /**
    Radiance coefficients, in the table: views of the getCoefficientsPerElement
    coefficients of the row (the basis size of the element are used)
    */
    public ColorRgbCell[] getRadiance() {
        return radianceViews;
    }

    public ColorRgbCell[] getReceivedRadiance() {
        return receivedRadianceViews;
    }

    /** Un-shot radiance coefficients, or null when the iteration method has none */
    public ColorRgbCell[] getUnShotRadiance() {
        final double[] cells = table.getUnShotRadianceCells(number);
        if ( cells == null ) {
            return null;
        }
        if ( unShotRadianceViews == null ) {
            unShotRadianceViews = makeViews(cells);
        }
        return unShotRadianceViews;
    }

    public double getArea() {
        return table.getArea(number);
    }

    public void setArea(double value) {
        table.setArea(number, value);
    }

    public int getFlags() {
        return table.getFlags(number);
    }

    public void setFlags(int value) {
        table.setFlags(number, value);
    }

    public boolean isCluster() {
        return (table.getFlags(number) & GalerkinElementFlags.IS_CLUSTER_MASK) != 0;
    }

    public int getId() {
        return id;
    }

    public void setId(int value) {
        id = value;
    }

    public GalerkinElement getParent() {
        return parent;
    }

    /** Sets the parent reference and the parent number column */
    public void setParent(GalerkinElement value) {
        parent = value;
        table.setParent(number, value == null ? -1 : value.getNumber());
    }

    public GalerkinElement[] getRegularSubElements() {
        return regularSubElements;
    }

    /** Sets the children references and the first regular child number column */
    public void setRegularSubElements(GalerkinElement[] value) {
        regularSubElements = value;
        table.setFirstRegularChild(number, value == null ? -1 : value[0].getNumber());
    }

    public ArrayList<GalerkinElement> getIrregularSubElements() {
        return irregularSubElements;
    }

    public void setIrregularSubElements(ArrayList<GalerkinElement> value) {
        irregularSubElements = value;
    }

    public Matrix2x2 getTransformToParent() {
        return transformToParent;
    }

    public void setTransformToParent(Matrix2x2 value) {
        transformToParent = value;
    }

    /**
    The transform from the (u, v) parameters of the element to those of its
    top-level element, composed by concatenating the up-transforms of the
    element and of all its parent elements; null for a top-level element
    (Matrix2x2 is immutable, so the composed transform is returned)
    */
    public Matrix2x2 topTransform() {
        if ( transformToParent == null ) {
            return null;
        }
        GalerkinElement window = this;
        Matrix2x2 transform = window.transformToParent;
        do {
            window = window.parent;
            if ( window != null && window.transformToParent != null ) {
                transform = window.transformToParent.multiply(transform);
            }
        } while ( window != null && window.transformToParent != null );
        return transform;
    }

    /** Number of the parent, or -1 */
    public int getParentNumber() {
        return table.getParent(number);
    }

    /** Number of the first of the four (consecutive) regular children, or -1 */
    public int getFirstRegularChildNumber() {
        return table.getFirstRegularChild(number);
    }

    // Galerkin data kept in the table
    public double getPotential() {
        return table.getPotential(number);
    }

    public void setPotential(double value) {
        table.setPotential(number, value);
    }

    public double getReceivedPotential() {
        return table.getReceivedPotential(number);
    }

    public void setReceivedPotential(double value) {
        table.setReceivedPotential(number, value);
    }

    public double getUnShotPotential() {
        return table.getUnShotPotential(number);
    }

    public void setUnShotPotential(double value) {
        table.setUnShotPotential(number, value);
    }

    public double getDirectPotential() {
        return table.getDirectPotential(number);
    }

    public void setDirectPotential(double value) {
        table.setDirectPotential(number, value);
    }

    /** Equal to area for a surface element or the area of the smallest surface element in a cluster */
    public double getMinimumArea() {
        return table.getMinimumArea(number);
    }

    public void setMinimumArea(double value) {
        table.setMinimumArea(number, value);
    }

    /** Equivalent blocker size for multi-resolution visibility */
    public double getBlockerSize() {
        return table.getBlockerSize(number);
    }

    public void setBlockerSize(double value) {
        table.setBlockerSize(number, value);
    }

    /** Number of patches in a cluster */
    public int getNumberOfPatches() {
        return table.getNumberOfPatches(number);
    }

    public void setNumberOfPatches(int value) {
        table.setNumberOfPatches(number, value);
    }

    /** Rang nr of regular sub-element in parent */
    public int getChildNumber() {
        return table.getChildNumber(number);
    }

    public void setChildNumber(int value) {
        table.setChildNumber(number, value);
    }

    /** Number of coefficients to represent radiance */
    public byte getBasisSize() {
        return table.getBasisSize(number);
    }

    public void setBasisSize(byte value) {
        table.setBasisSize(number, value);
    }

    /** Number of coefficients effectively used (<=basis_size) */
    public byte getBasisUsed() {
        return table.getBasisUsed(number);
    }

    public void setBasisUsed(byte value) {
        table.setBasisUsed(number, value);
    }

    // The links of the element, kept as rows of the link table of the state
    public int getNumberOfInteractions() {
        return linkLists.getSize(number);
    }

    public Interaction getInteraction(int index) {
        return galerkinState.getLinks().getLink(linkLists.get(number, index));
    }

    /** Appends the link to the list */
    public void addInteraction(Interaction link) {
        linkLists.add(number, link.getRow());
    }

    /** Replaces the link at the index */
    public void setInteraction(int index, Interaction link) {
        linkLists.set(number, index, link.getRow());
    }

    /** Removes the links from the index on */
    public void truncateInteractions(int size) {
        linkLists.truncate(number, size);
    }

    public GalerkinState getGalerkinState() {
        return galerkinState;
    }

    /** The face of a surface element in the face table of the state, -1 for a cluster */
    public int getFaceIndex() {
        return faceIndex;
    }

    /** The geometry of the face of a surface element (its row of the face table) */
    public PlanarFace getFace() {
        return galerkinState.getFaces().getFace(faceIndex);
    }

    /** The node of a cluster element in the geometry table of the state, -1 for a surface element */
    public int getNode() {
        return node;
    }

    /** The bounding box of the node of a cluster element */
    public AxisAlignedBoundingBox getClusterBounds() {
        return galerkinState.getGeometries().getBounds(node);
    }
}

