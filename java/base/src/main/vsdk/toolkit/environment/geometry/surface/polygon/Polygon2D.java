package vsdk.toolkit.environment.geometry.surface.polygon;

import java.io.Serial;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;

import vsdk.toolkit.environment.geometry.element.Vertex2D;
import vsdk.toolkit.environment.geometry.element.GeometryBounds;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.common.dataStructures.BinaryTreeNode;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.surface.Surface;

public class Polygon2D extends Surface
{
    @Serial
    private static final long serialVersionUID = 20260419L;

    /// OWN: the elements belong to this object; released with it, or in `Polygon2D.eraseLastLoop`.
    private List<_Polygon2DContour> loops;
    /// ARENA: contour of `loops`, null when there is none; released with this polygon.
    private _Polygon2DContour currentLoopRef;
    // headNode is the head node of the n-ary tree codified in a binary tree
    // in left child-right sibling way.
    /// OWN: root of the tree; released in `Polygon2D.setHeadNode`, or with this object.
    private BinaryTreeNode<_Polygon2DContour> headNode;
    
    public Polygon2D()
    {
        loops = new ArrayList<_Polygon2DContour>();
        nextLoop();
    }

    public void addVertex(double x, double y, double r, double g, double b)
    {
        currentLoopRef.addVertex(x, y, r, g, b);
    }

    public void addVertex(double x, double y)
    {
        currentLoopRef.addVertex(x, y);
    }

    public void pushVertex(double x, double y)
    {
        currentLoopRef.pushVertex(x, y);
    }

    public final void nextLoop()
    {
        currentLoopRef = new _Polygon2DContour();
        loops.add(currentLoopRef);
    }

    public final void eraseLastLoop()
    {
        int i;
        /// BORROW: element of `loops`; valid in this method.
        _Polygon2DContour loopRef;
        
        if(loops.size() > 1) {
            // Remove also the holes of that loop. LRR.
            for(i=0; i<loops.size(); ++i) {
                loopRef = loops.get(i);
                if(loopRef.getExteriorContour() == loops.get(loops.size()-1)) {
                    loops.remove(i);
                    --i;
                }
            }
            if(loops.size() > 1) {
                loops.remove(loops.size()-1);
                currentLoopRef = loops.get(loops.size()-1);
            }
            // Rebuild the n-ary tree codified in a binary tree.
            classifyContourHoles();
        }
    }
    
    public void invert()
    {
        /// BORROW: element of `loops`; valid in this loop.
        for(_Polygon2DContour p2DContourRef : loops) {
            Collections.reverse(p2DContourRef.getVertices());
        }
    }
    
    @Override
    public void getBounds(GeometryBounds result)
    {
        double minX = 0, minY = 0, minZ = 0, maxX = 0, maxY = 0, maxZ = 0;
        boolean first = true;
        for ( int i = 0; i < loops.size(); i++ ) {
            for ( int j = 0; j < loops.get(i).getVertices().size(); j++ ) {
                final Vertex2D v = loops.get(i).getVertices().get(j);
                final double x = v.getX();
                final double y = v.getY();
                final double z = 0;
                if ( !Double.isFinite(x) || !Double.isFinite(y) || !Double.isFinite(z) ) {
                    result.setIndeterminate();
                    return;
                }
                if ( first ) {
                    minX = maxX = x;
                    minY = maxY = y;
                    minZ = maxZ = z;
                    first = false;
                }
                minX = Math.min(minX, x);
                minY = Math.min(minY, y);
                minZ = Math.min(minZ, z);
                maxX = Math.max(maxX, x);
                maxY = Math.max(maxY, y);
                maxZ = Math.max(maxZ, z);
            }
        }
        if ( first ) {
            result.setEmpty();
        }
        else {
            result.setFinite(new Vector3Dd(minX, minY, minZ), new Vector3Dd(maxX, maxY, maxZ));
        }
    }

    /**
    @return a new 6 valued double array containing the coordinates of a min-max
    bounding box for current geometry.
    */
    /// OWN (return): new object; the caller holds it.
    @Override
    public double[] getMinMax()
    {
        /// OWN: returned to the caller.
        double minMax[];
        /// BORROW: element of `loops`; valid in this method.
        _Polygon2DContour lRef;
        Vertex2D v;
        int i;
        int j;
        minMax = new double[6];

        double minX = Double.MAX_VALUE;
        double minY = Double.MAX_VALUE;
        double maxX = -Double.MAX_VALUE;
        double maxY = -Double.MAX_VALUE;

        for ( i = 0; i < loops.size(); i++ ) {
            for ( j = 0; j < loops.get(i).getVertices().size(); j++ ) {
                v = loops.get(i).getVertices().get(j);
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
        }

        minMax[0] = minX;
        minMax[1] = minY;
        minMax[2] = 0;
        minMax[3] = maxX;
        minMax[4] = maxY;
        minMax[5] = 0;

        return minMax;
    }

    /// OWN (return): new object; the caller holds it.
    public Ray doIntersectionFirstHit(Ray inOut_ray)
    {
        return null;
    }

    /// BORROW: `outHitRef`: valid during the call.
    @Override
    public boolean doIntersectionFirstHit(Ray inRay, RayHit outHitRef)
    {
        return false;
    }
    /// BORROW: `outDataRef`: valid during the call.
    public void
    doExtraInformation(Ray inRay, double intT, 
                       RayHit outDataRef)
    {

    }
    
    /**
     * @return the headNode
     */
    /// ARENA (return): node of the tree of contours; released with the tree.
    public BinaryTreeNode<_Polygon2DContour> getHeadNode() {
        return headNode;
    }

    /**
     * @param headNode the headNode to set
     */
    /// OWN: `headNode`: ownership passes to this object; the previous tree is released here.
    public void setHeadNode(BinaryTreeNode<_Polygon2DContour> headNode) {
        this.headNode = headNode;
    }
    // Contour classification, moved here from the removed PolygonProcessor as
    // cpp did (Polygon2D::classifyContourHoles / isPointInsideContour). The
    // Java bodies are the original algorithm (n-ary contour tree, EPSILON
    // boundary band) that the cpp version simplifies; they are kept as they were.
    private static final double EPSILON = 1E-18;

    public void classifyContourHoles()
    {
        /// BORROW: this object; valid in this method.
        Polygon2D polygonRef = this;
        int i,j;
        //Node of the Great Hole that contains everything.
        ArrayList<_Polygon2DContour> tempList;
        /// BORROW: `p2DContourRef`, `p2DContourTestRef`: result of `List.get`; valid in this
        /// method.
        _Polygon2DContour p2DContourRef,p2DContourTestRef;

        // Clear temporary tree flags.
        for(i=0; i<polygonRef.loops.size(); ++i) {
            p2DContourRef = polygonRef.loops.get(i);
            // Indicates that the contour is in the binary tree.
            p2DContourRef.setFleetingFlag(false);
            // The contour could be a hole in a previous classification.
            p2DContourRef.setExteriorContour(null);
        }
        // Head node contains no data.
        polygonRef.setHeadNode(new BinaryTreeNode<_Polygon2DContour>(null));
        tempList = new ArrayList<_Polygon2DContour>();
        // Fill tempList and create the binary tree.
        for(i=0; i<polygonRef.loops.size(); ++i) {
            p2DContourRef = polygonRef.loops.get(i);
            if ( p2DContourRef.isFleetingFlag() ) {
                // Already in the tree, with one of the contours it contains.
                continue;
            }
            tempList.clear();
            tempList.add(p2DContourRef);
            for(j=i+1; j<polygonRef.loops.size(); ++j) {
                p2DContourTestRef = polygonRef.loops.get(j);
                if(!p2DContourTestRef.isFleetingFlag()) {
                     // If p2DContourTest is not in the binary tree:
                    if(isContourInsideContour(p2DContourRef.getVertices()
                            ,p2DContourTestRef.getVertices())) {
                        tempList.add(p2DContourTestRef);
                    }
                }
            }
            // Sorts in descending order.
            Collections.sort(tempList, Collections.reverseOrder());
            insertListInBinaryTree(tempList,polygonRef.getHeadNode());
        }
    }

    /// BORROW: `headNodeRef`: can be returned to the caller.
    private static void insertListInBinaryTree(
             ArrayList<_Polygon2DContour> list
            ,BinaryTreeNode<_Polygon2DContour> headNodeRef) // Head node is in the 0 level.
    {
        /// BORROW: element of `list`; valid in this method.
        _Polygon2DContour p2DContourRef;
        /// ARENA: node of the same tree; whoever creates the nodes releases them.
        BinaryTreeNode<_Polygon2DContour> containingContourNodeRef;
        int levelOfContainingContourNode[] = new int[1];

        if(list.isEmpty())
            return;
        p2DContourRef = list.get(0);
        containingContourNodeRef = findContainingContourNode(
                 p2DContourRef
                ,headNodeRef
                ,levelOfContainingContourNode);
        insertListInBinaryTreeNode(list,containingContourNodeRef,levelOfContainingContourNode[0]);
    }

    /// ARENA: `containingListNodeRef`: node of the same tree; whoever creates the nodes releases
    /// them.
    private static void insertListInBinaryTreeNode(
             ArrayList<_Polygon2DContour> list
            ,BinaryTreeNode<_Polygon2DContour> containingListNodeRef
            ,int levelOfContainingContourNode)
    {
        int i;
        /// ARENA: `childRef`, `lastChildRef`: node of the tree being built; released with it.
        BinaryTreeNode<_Polygon2DContour> childRef,lastChildRef=null;
        /// BORROW: element of `list`; valid in this method.
        _Polygon2DContour p2DContourRef;
        int levelOfNode;

        levelOfNode = levelOfContainingContourNode + 1;
        if((levelOfNode%2) == 0)
            list.get(0).setExteriorContour(containingListNodeRef.getData());
        // Find the last child of the node and add a new one.
        childRef = containingListNodeRef.getChild();
        if(childRef == null) {
            lastChildRef = new BinaryTreeNode<_Polygon2DContour>(list.get(0));
            containingListNodeRef.setChild(lastChildRef);
        } else {
            while(childRef != null) {
                lastChildRef = childRef;
                childRef = childRef.getSibling();
            }
            childRef = new BinaryTreeNode<_Polygon2DContour>(list.get(0));
            if ( lastChildRef != null ) {
                lastChildRef.setSibling(childRef);
            }
            lastChildRef = childRef;
        }
        // Indicates that the contour is in the binary tree.
        list.get(0).setFleetingFlag(true);
        // Fill the binary tree with the rest of elements of list.
        for(i=1; i<list.size(); ++i) {
            ++levelOfNode;
            p2DContourRef = list.get(i);
            if((levelOfNode%2) == 0) { // Is a hole.
                p2DContourRef.setExteriorContour(lastChildRef.getData());
            }
            childRef = new BinaryTreeNode<_Polygon2DContour>(p2DContourRef);
            lastChildRef.setChild(childRef);
            childRef.getData().setFleetingFlag(true);
            lastChildRef = childRef;
        }
    }

    /**
     * Finds the contour node that contains the p2DContour in the binary tree
     * represented by headNode.
     * @param p2DContourRef
     * @param headNodeRef
     * @param levelOfContainingContourNode is zero based. This array contains one element.
     * @return
     */
    /// BORROW: `p2DContourRef`: valid during the call.
    /// ARENA: `headNodeRef`: node of the tree of contours; released with the tree.
    private static BinaryTreeNode<_Polygon2DContour> findContainingContourNode(
             _Polygon2DContour p2DContourRef
            ,BinaryTreeNode<_Polygon2DContour> headNodeRef
            ,int levelOfContainingContourNode[])
    {
        boolean isTheContainingContourNode;
        /// BORROW: result of `BinaryTreeNode.getSibling`, result of `BinaryTreeNode.getChild`;
        /// valid in this method.
        BinaryTreeNode<_Polygon2DContour> childRef;

        levelOfContainingContourNode[0] = 0;
        while(headNodeRef != null) {
            childRef = headNodeRef.getChild();
            isTheContainingContourNode = true;
            while(childRef != null) {
                if(isContourInsideContour(p2DContourRef.getVertices(),childRef.getData().getVertices())) {
                    isTheContainingContourNode = false;
                    //findContainingContourNode(p2DContour,child);
                    headNodeRef = childRef;
                    ++levelOfContainingContourNode[0];
                    break;
                }
                childRef = childRef.getSibling();
            }
            if(isTheContainingContourNode)
                return headNodeRef;
        }
        // Reaches here only if headNode == null.
        return headNodeRef;
    }

    /// ARENA: `headNodeRef`: node of the same tree; whoever creates the nodes releases them.
    /// BORROW: `p2DContourRef`: valid during the call.
    @SuppressWarnings("unused")
    private static boolean binaryTreeContainContour(
             BinaryTreeNode<_Polygon2DContour> headNodeRef
            ,_Polygon2DContour p2DContourRef)
    {
        if(headNodeRef == null)
            return false;
        if(headNodeRef.getData() == p2DContourRef)
            return true;
        if(binaryTreeContainContour(headNodeRef.getSibling(),p2DContourRef))
            return true;
        return binaryTreeContainContour(headNodeRef.getChild(),p2DContourRef);
    }

    /**
     * Test if the contour is inside the polygon. This function assumes that
     * the contour is fully inside or fully outside.
     * @param contour
     * @param mainPolygon
     * @return
     */
    private static boolean isContourInsideContour(
             List<Vertex2D> contour
            ,List<Vertex2D> mainPolygon)
    {
        int i;
        Vertex2D point;
        byte result;

        for (i = 0; i < contour.size(); ++i) {
            point = contour.get(i);

            result = isPointInsideContour(point, mainPolygon);
            if(result == 1)
                return true;
            if(result == -1)
                return false;
            // If result equals 0 the point is in the contour of the mainPolygon,
            // the search continues.
        }
        // If every point is in the contour of the mainPolygon. Note that in this
        // case the contour can be anywhere(inside, outside, intersecting).
        return false;
    }


    /* Function isPointInPolygon2D is based on the function developed by W. Randolph
     Franklin:
     http://www.ecse.rpi.edu/Homepages/wrf/Research/Short_Notes/pnpoly.html
     visited on sep 08 2014.
     The part that tests if the point is in de boundary is new.

     License to Use

     Copyright (c) 1970-2003, Wm. Randolph Franklin

     Permission is hereby granted, free of charge, to any person obtaining a
     copy of this software and associated documentation files (the "Software"),
     to deal in the Software without restriction, including without limitation
     the rights to use, copy, modify, merge, publish, distribute, sublicense,
     and/or sell copies of the Software, and to permit persons to whom the
     Software is furnished to do so, subject to the following conditions:

     Redistributions of source code must retain the above copyright notice,
     this list of conditions and the following disclaimers.
     Redistributions in binary form must reproduce the above copyright notice
     in the documentation and/or other materials provided with the distribution.
     The name of W. Randolph Franklin may not be used to endorse or promote
     products derived from this Software without specific prior written permission.
     THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
     OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
     FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
     AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,
     WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR
     IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
     */
    /**
     * Test if point is inside, outside or on the boundary of the polygon.
     *
     * @param point
     * @param polygon
     * @return 1 if the point is inside, -1 if the point is outside, 0 if the
     * point is on the boundary.
     */
    public static byte isPointInsideContour(Vertex2D point,
                                              List<Vertex2D> polygon)
    {
        int i,polSize;
        boolean isInside = false;
        double temp;
        Vertex2D polPoint,polPointNext;

        polSize = polygon.size();
        if(polSize<3) {
            return -1;
        }
        for(i=0; i<polSize; ++i) {
//            if(point.y == polPoint.y && point.x<polPoint.x){
//                if(polPoint.y<polPointNext.y != polPoint.y<dllnNode.previous.data.y)
//                    isInside = !isInside;
//            } else
            polPoint = polygon.get(i);
            if(i == polSize-1)
                polPointNext = polygon.get(0);
            else
                polPointNext = polygon.get(i+1);
            temp = polPoint.getY() - polPointNext.getY();
            if ( Math.abs(temp) < EPSILON ) { //Horizontal line.
                if ( Math.abs(point.getY() - (polPointNext.getY() + temp / 2)) < EPSILON ) {
                    if ( (polPointNext.getX() - point.getX()) * (point.getX() - polPoint.getX()) >= 0 ) {
                        return 0;
                    }
                }
            }
            if ( point.getY() < polPoint.getY() != point.getY() < polPointNext.getY() ) {
                temp = ((polPointNext.getX() - polPoint.getX()) * (point.getY() - polPoint.getY())
                        / (polPointNext.getY() - polPoint.getY()) + polPoint.getX());
                if ( Math.abs(point.getX() - temp) < EPSILON ) {
                    return 0;
                }
                if ( point.getX() < temp ) {
                    isInside = !isInside;
                }
            }
        }
        if ( isInside ) {
            return 1;
        } else {
            return -1;
        }
    }

    public List<_Polygon2DContour> getLoops()
    {
        return loops;
    }

    public void setLoops(List<_Polygon2DContour> value)
    {
        loops = value;
    }
}
