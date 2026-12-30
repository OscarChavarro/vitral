package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidNumericPolicy;

public class _BoundaryRepresentationFromCurveBuildState
{
    /// OWN: new solid; returned to the caller at the end of `createBrepFromParametricCurve`.
    private final PolyhedralBoundedSolid solid;
    private boolean firstLoop;
    private boolean beginningOfLoop;
    private int nextVertexId;
    private int lastLoopStartVertexId;
    private int nextFaceId;
    private Vector3Dd firstPointInLoop;
    private Vector3Dd lastAcceptedPoint;
    private double weldEpsilon;
    private int verticesInCurrentLoop;

    public _BoundaryRepresentationFromCurveBuildState()
    {
        solid = new PolyhedralBoundedSolid();
        firstLoop = true;
        beginningOfLoop = true;
        nextVertexId = 1;
        lastLoopStartVertexId = 1;
        nextFaceId = 1;
        firstPointInLoop = new Vector3Dd();
        lastAcceptedPoint = null;
        weldEpsilon = PolyhedralBoundedSolidNumericPolicy.BREP_BIG_EPSILON;
        verticesInCurrentLoop = 0;
    }

    /// BORROW (return): attribute `solid`.
    public PolyhedralBoundedSolid getSolid()
    {
        return solid;
    }

    public boolean isFirstLoop()
    {
        return firstLoop;
    }

    public void setFirstLoop(boolean value)
    {
        firstLoop = value;
    }

    public boolean isBeginningOfLoop()
    {
        return beginningOfLoop;
    }

    public void setBeginningOfLoop(boolean value)
    {
        beginningOfLoop = value;
    }

    public int getNextVertexId()
    {
        return nextVertexId;
    }

    public void setNextVertexId(int value)
    {
        nextVertexId = value;
    }

    public int getLastLoopStartVertexId()
    {
        return lastLoopStartVertexId;
    }

    public void setLastLoopStartVertexId(int value)
    {
        lastLoopStartVertexId = value;
    }

    public int getNextFaceId()
    {
        return nextFaceId;
    }

    public void setNextFaceId(int value)
    {
        nextFaceId = value;
    }

    public Vector3Dd getFirstPointInLoop()
    {
        return firstPointInLoop;
    }

    public void setFirstPointInLoop(Vector3Dd value)
    {
        firstPointInLoop = value;
    }

    public Vector3Dd getLastAcceptedPoint()
    {
        return lastAcceptedPoint;
    }

    public void setLastAcceptedPoint(Vector3Dd value)
    {
        lastAcceptedPoint = value;
    }

    public double getWeldEpsilon()
    {
        return weldEpsilon;
    }

    public void setWeldEpsilon(double value)
    {
        weldEpsilon = value;
    }

    public int getVerticesInCurrentLoop()
    {
        return verticesInCurrentLoop;
    }

    public void setVerticesInCurrentLoop(int value)
    {
        verticesInCurrentLoop = value;
    }
}
