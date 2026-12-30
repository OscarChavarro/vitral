package vsdk.toolkit.environment.material;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

public interface Material
{
    /// OWN (return): new object; the caller holds it.
    Material copy();
    /// BORROW: `vectorRef`: valid during the call.
    /// BORROW (return): this object.
    Material translate(Vector3Dd vectorRef);
    /// BORROW: `vectorRef`: valid during the call.
    /// BORROW (return): this object.
    Material rotate(Vector3Dd vectorRef);
    /// BORROW: `vectorRef`: valid during the call.
    /// BORROW (return): this object.
    Material scale(Vector3Dd vectorRef);
}
