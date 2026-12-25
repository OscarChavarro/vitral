//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;

import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidVertex;

/**
Stores one vertex/face coincidence from the `sonva`/`sonvb` sets introduced by
program [MANT1988].15.1.
*/
public class _PolyhedralBoundedSolidSetOperatorVertexFace
    extends _PolyhedralBoundedSolidOperator
{
    private _PolyhedralBoundedSolidVertex v;
    private _PolyhedralBoundedSolidFace f;

    public String toString()
    {
        String msg = "{" + v + " / " + f + "}";
        return msg;
    }

    public _PolyhedralBoundedSolidVertex getV()
    {
        return v;
    }

    public void setV(_PolyhedralBoundedSolidVertex value)
    {
        v = value;
    }

    public _PolyhedralBoundedSolidFace getF()
    {
        return f;
    }

    public void setF(_PolyhedralBoundedSolidFace value)
    {
        f = value;
    }
}
