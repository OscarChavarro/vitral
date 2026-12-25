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
    private _PolyhedralBoundedSolidVertex va;
    private _PolyhedralBoundedSolidVertex vb;

    public String toString()
    {
        String msg = "(" + va + ") / (" + vb + "}";
        return msg;
    }

    public _PolyhedralBoundedSolidVertex getVa()
    {
        return va;
    }

    public void setVa(_PolyhedralBoundedSolidVertex value)
    {
        va = value;
    }

    public _PolyhedralBoundedSolidVertex getVb()
    {
        return vb;
    }

    public void setVb(_PolyhedralBoundedSolidVertex value)
    {
        vb = value;
    }
}
