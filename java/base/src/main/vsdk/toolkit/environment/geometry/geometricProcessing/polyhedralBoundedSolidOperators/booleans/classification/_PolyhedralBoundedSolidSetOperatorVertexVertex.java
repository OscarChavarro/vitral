//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;

import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidVertex;

/**
Stores one vertex/vertex coincidence from the `sonvv` set introduced by
program [MANT1988].15.1.
*/
public class _PolyhedralBoundedSolidSetOperatorVertexVertex
    extends _PolyhedralBoundedSolidOperator
{
    /// ARENA: vertex of the solid's `verticesList`; released with the solid.
    private _PolyhedralBoundedSolidVertex vaRef;
    /// ARENA: vertex of the solid's `verticesList`; released with the solid.
    private _PolyhedralBoundedSolidVertex vbRef;

    public String toString()
    {
        String msg = "(" + vaRef + ") / (" + vbRef + "}";
        return msg;
    }

    /// ARENA (return): vertex of the solid's `verticesList`; released with the solid.
    public _PolyhedralBoundedSolidVertex getVa()
    {
        return vaRef;
    }

    /// ARENA: `valueRef`: vertex of the solid's `verticesList`; released with the solid.
    public void setVa(_PolyhedralBoundedSolidVertex valueRef)
    {
        vaRef = valueRef;
    }

    /// ARENA (return): vertex of the solid's `verticesList`; released with the solid.
    public _PolyhedralBoundedSolidVertex getVb()
    {
        return vbRef;
    }

    /// ARENA: `valueRef`: vertex of the solid's `verticesList`; released with the solid.
    public void setVb(_PolyhedralBoundedSolidVertex valueRef)
    {
        vbRef = valueRef;
    }
}
