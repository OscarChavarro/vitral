package vsdk.toolkit.environment.geometry.surface.polygon;

import java.io.Serial;
import java.util.ArrayList;
import java.util.List;

import vsdk.toolkit.common.FundamentalEntity;
import vsdk.toolkit.environment.geometry.element.Vertex2D;

public class _Polygon2DContour extends FundamentalEntity implements Comparable<_Polygon2DContour>
{
    @Serial
    private static final long serialVersionUID = 20260419L;
    private List<Vertex2D> vertices;
    // If this contour is a hole, exteriorContour is the contour that contains it.
    /// ARENA: contour of `Polygon2D.loops`, null for an outer one; released with the polygon.
    private _Polygon2DContour exteriorContourRef;
    private boolean fleetingFlag; //Caution, not a long term flag.

    public _Polygon2DContour()
    {
        vertices = new ArrayList<>();
        exteriorContourRef = null;
    }

    public void addVertex(double x, double y, double r, double g, double b)
    {
        vertices.add(new Vertex2D(x, y, r, g, b));
    }

    public void addVertex(double x, double y)
    {
        vertices.add(new Vertex2D(x, y));
    }
    
    public void pushVertex(double x, double y)
    {
        vertices.add(0, new Vertex2D(x, y));
    }
    
    /**
    @return a new 6 valued double array containing the coordinates of a min-max
    bounding box for current geometry.
    */
    /// OWN (return): new object; the caller holds it.
    public double[] getMinMax()
    {
        /// OWN: returned to the caller.
        double minMax[];
        Vertex2D v;
        int i, size;
        double minX;
        double minY;
        double maxX;
        double maxY;
        

        minMax = new double[6];
        size = vertices.size();
        if(size>0) {
            v = vertices.get(0);
            minX = v.getX();
            minY = v.getY();
            maxX = v.getX();
            maxY = v.getY();
        } else {// To operate in the same way that others getMinMax() functions.
            minX = Double.MAX_VALUE;
            minY = Double.MAX_VALUE;
            maxX = -Double.MAX_VALUE;
            maxY = -Double.MAX_VALUE;
        }
        for ( i = 1; i < size; ++i ) {
            v = vertices.get(i);
            if ( v.getX() > maxX ) {
                maxX = v.getX();
            }
            if ( v.getX() < minX ) {
                minX = v.getX();
            }
            if ( v.getY() > maxY ) {
                maxY = v.getY();
            }
            if ( v.getY() < minY ) {
                minY = v.getY();
            }
        }

        minMax[0] = minX;
        minMax[1] = minY;
        minMax[2] = 0;
        minMax[3] = maxX;
        minMax[4] = maxY;
        minMax[5] = 0;

        return minMax;
    }
    /**
     * The variable modifyState is kept for source compatibility.
     * @param modifyState
     * @return 
     */
    public double calcMinMaxArea(boolean modifyState)
    {
        /// OWN: used only in this method; released at its end.
        double minMax[];
        
        minMax = getMinMax();
        return (minMax[3]-minMax[0])*(minMax[4]-minMax[1]);
    }
    
//    /**
//     * @return the hole
//     */
//    public boolean isHole() {
//        return hole;
//    }
//
//    /**
//     * @param hole the hole to set
//     */
//    public void setHole(boolean hole) {
//        this.hole = hole;
//    }

    /**
     * @return the exteriorContour
     */
    /// ARENA (return): contour of `Polygon2D.loops`, null for an outer one; released with the
    /// polygon.
    public _Polygon2DContour getExteriorContour() {
        return exteriorContourRef;
    }

    /**
     * @param exteriorContourRef the exteriorContour to set
     */
    /// ARENA: `exteriorContourRef`: contour of `Polygon2D.loops`, null for an outer one; released
    /// with the polygon.
    public void setExteriorContour(_Polygon2DContour exteriorContourRef) {
        this.exteriorContourRef = exteriorContourRef;
    }

    /**
     * To use it efficiently(specialy, ordering a list of objects of this class),
     * call before CalcMinMaxArea() in both objects.
     * @param objRef
     * @return 
     */
    /// BORROW: `objRef`: valid during the call.
    @Override
    public int compareTo(_Polygon2DContour objRef)
    {
        //if ( ! (obj instanceof _Polygon2DContour) ) {
        //    return -1;
        //}
        /// BORROW: `objRef`; valid in this method.
        _Polygon2DContour otherRef;
        otherRef = /*(_Polygon2DContour)*/ objRef;

        double area = calcMinMaxArea(false);
        double otherArea = otherRef.calcMinMaxArea(false);
        
        if(area == otherArea)
            return 0;
        if(area < otherArea)
            return -1;
        else
            return 1;
    }

    public List<Vertex2D> getVertices()
    {
        return vertices;
    }

    public boolean isFleetingFlag()
    {
        return fleetingFlag;
    }

    public void setFleetingFlag(boolean value)
    {
        fleetingFlag = value;
    }
}
