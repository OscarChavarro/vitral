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
    /// ARENA: vertex of the solid's `verticesList`; released with the solid.
    private _PolyhedralBoundedSolidVertex vRef;
    /// ARENA: face of the solid's `polygonsList`; released with the solid.
    private _PolyhedralBoundedSolidFace fRef;

    public String toString()
    {
        String msg = "{" + vRef + " / " + fRef + "}";
        return msg;
    }

    /// ARENA (return): vertex of the solid's `verticesList`; released with the solid.
    public _PolyhedralBoundedSolidVertex getV()
    {
        return vRef;
    }

    /// ARENA: `valueRef`: vertex of the solid's `verticesList`; released with the solid.
    public void setV(_PolyhedralBoundedSolidVertex valueRef)
    {
        vRef = valueRef;
    }

    /// ARENA (return): face of the solid's `polygonsList`; released with the solid.
    public _PolyhedralBoundedSolidFace getF()
    {
        return fRef;
    }

    /// ARENA: `valueRef`: face of the solid's `polygonsList`; released with the solid.
    public void setF(_PolyhedralBoundedSolidFace valueRef)
    {
        fRef = valueRef;
    }
}
