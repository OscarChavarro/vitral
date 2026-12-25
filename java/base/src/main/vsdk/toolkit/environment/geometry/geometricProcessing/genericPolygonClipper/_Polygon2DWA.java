package vsdk.toolkit.environment.geometry.geometricProcessing.polygonClipper;

import java.util.ArrayList;
import vsdk.toolkit.environment.geometry.element.Vertex2D;
import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;
import vsdk.toolkit.environment.geometry.surface.polygon._Polygon2DContour;

/**
 * Similar to Polygon2D but is used in polygon clipping(use _Polygon2DContourWA not _Polygon2DContour).
 *
 * This class have a copy constructor that, if required, cleans the original
 * polygon.
 */
public class _Polygon2DWA {

    private ArrayList<_Polygon2DContourWA> loops;
    private static final double MERGE_FRACTION = 0.0001;
    private static final double COLLINEARITY_FRACTION = 0.000001;
    private _Polygon2DContourWA currentLoop;
    private final double mergeDistance;
    private final double collinearityDistance;

    public _Polygon2DWA() {
        mergeDistance = MERGE_FRACTION;
        collinearityDistance = COLLINEARITY_FRACTION;
        loops = new ArrayList<_Polygon2DContourWA>();
        nextLoop();
    }

    public _Polygon2DWA(Polygon2D polyToCopy, boolean copyClean) {
        this(polyToCopy, copyClean, 1.0);
    }

    /**
     * Copy constructor with normal polygon. If copyClean is true this
     * constructor copies polyToCopy without repeated points and without points
     * that lie in a line between any to points.
     *
     * @param polyToCopy The normal polygon to copy.
     * @param copyClean
     * @param scale The distances for merging vertices and for collinearity
     * are fractions of this length.
     */
    public _Polygon2DWA(Polygon2D polyToCopy, boolean copyClean, double scale) {
        boolean oneOrMoreLoops = false;
        Vertex2D prevV, prevPV;
        boolean removeLast, isFirst;
        int i,j;

        mergeDistance = MERGE_FRACTION * scale;
        collinearityDistance = COLLINEARITY_FRACTION * scale;
        loops = new ArrayList<_Polygon2DContourWA>();
//        for ( _Polygon2DContour contourToCopy : polyToCopy.loops ) {
        for ( i = 0; i < polyToCopy.getLoops().size(); ++i ) {
            _Polygon2DContour contourToCopy = polyToCopy.getLoops().get(i);
            oneOrMoreLoops = true;
            nextLoop();
            if ( contourToCopy.getVertices().isEmpty() ) {
                if ( copyClean ) {
                    loops.remove(loops.size() - 1);
                    currentLoop = null;
                }
                continue;
            }
            if ( contourToCopy.getVertices().size() == 1 ) {
                prevV = contourToCopy.getVertices().get(0);
                addVertex(prevV.getX(), prevV.getY(), prevV.getColor().r(), prevV.getColor().g(), prevV.getColor().b());
            } else {
                prevV = contourToCopy.getVertices().get(contourToCopy.getVertices().size() - 1);
                prevPV = contourToCopy.getVertices().get(contourToCopy.getVertices().size() - 2);
                removeLast = false;
                isFirst = true;
//                for ( Vertex2D v : contourToCopy.vertices ) {
                for ( j = 0; j < contourToCopy.getVertices().size(); ++j ) {
                    Vertex2D v = contourToCopy.getVertices().get(j);
                    if ( copyClean ) {
                        if ( Math.abs(prevV.getX() - v.getX()) > mergeDistance || Math.abs(prevV.getY() - v.getY()) > mergeDistance ) {
                            addVertex(v.getX(), v.getY(), v.getColor().r(), v.getColor().g(), v.getColor().b());
                            if ( areCollinearAndOposite2DVectors(prevPV, prevV, v) ) {
                                if ( isFirst ) {
                                    removeLast = true;
                                } else if ( currentLoop.getVertices().size() >= 2 ) {
                                    //Remove prevV in the copy:
                                    currentLoop.removeVertex(currentLoop.getVertices().size() - 2);
                                }
                            } else //If prevV is not removed from the copy:
                            {
                                prevPV = prevV;
                            }
                            prevV = v;
                        }
                        isFirst = false;
                    } else {
                        addVertex(v.getX(), v.getY(), v.getColor().r(), v.getColor().g(), v.getColor().b());
                    }
                }
                if ( removeLast && currentLoop.getVertices().size() > 0 ) {
                    currentLoop.removeVertex(currentLoop.getVertices().size() - 1);
                }
                if ( !copyClean && currentLoop.getVertices().size() == 0 ) { //In the case of two or more repeated points.
                    prevV = contourToCopy.getVertices().get(0);
                    addVertex(prevV.getX(), prevV.getY(), prevV.getColor().r(), prevV.getColor().g(), prevV.getColor().b());
                }
            }
            if ( copyClean ) {
                double area = 0.0;
                _DoubleLinkedListNode<_VertexNode2D> head = currentLoop.getVertices().getHead();
                if ( head != null ) {
                    _DoubleLinkedListNode<_VertexNode2D> node = head;
                    do {
                        area += (node.getData().getX() - head.getData().getX()) * (node.getNext().getData().getY() - head.getData().getY()) -
                            (node.getData().getY() - head.getData().getY()) * (node.getNext().getData().getX() - head.getData().getX());
                        node = node.getNext();
                    } while ( node != head );
                }
                if ( currentLoop.getVertices().size() < 3 || area == 0.0 ) {
                    loops.remove(loops.size() - 1);
                    currentLoop = null;
                }
            }
        }
        if ( !oneOrMoreLoops ) {
            nextLoop(); //At least one loop.
        }
    }
//    /** This function copies polyToCopy into destPolyWA[0] without repeated points and
//     * without points that lie in a line between any to points.
//     * @param destPolyWA
//     * @param polyToCopy 
//     */
//    public void copyPolyClean(_Polygon2DWA[] destPolyWA, Polygon2D polyToCopy) {
//        for(_Polygon2DContour p2DCont : polyToCopy.loops)
//            for(_Polygon2DContourWA p2DCont : p2DCont.vertices) {
//                
//            }
//    }

    /**
     * Tells if a vertex is between two others and on the line through them.
     * The test is a distance and not an angle: in a contour with many small
     * edges, as a circle, the angles are small but the vertices are needed.
     */
    private boolean areCollinearAndOposite2DVectors(Vertex2D vEndA, Vertex2D vStartAB, Vertex2D vEndB) {
        double ax = vEndA.getX() - vStartAB.getX();
        double ay = vEndA.getY() - vStartAB.getY();
        double bx = vEndB.getX() - vStartAB.getX();
        double by = vEndB.getY() - vStartAB.getY();
        double length = Math.sqrt((bx - ax) * (bx - ax) + (by - ay) * (by - ay));

        return ax * bx + ay * by < 0 && Math.abs(ax * by - ay * bx) <= collinearityDistance * length;
    }

    public final void addVertex(double x, double y, double r, double g, double b) {
        currentLoop.addVertex(x, y, r, g, b);
    }

    public void addVertex(double x, double y) {
        currentLoop.addVertex(x, y);
    }

    public final void nextLoop() {
        currentLoop = new _Polygon2DContourWA();
        loops.add(currentLoop);
    }

    public ArrayList<_Polygon2DContourWA> getLoops() {
        return loops;
    }
}
