package vsdk.toolkit.environment.scene;

import java.util.ArrayList;
import vsdk.toolkit.environment.geometry.element.RayBoundary;
import vsdk.toolkit.environment.geometry.element.RayCrossing;
import vsdk.toolkit.environment.geometry.element.RayCrossingBody;
import vsdk.toolkit.environment.geometry.element.RayCrossingKind;
import vsdk.toolkit.environment.geometry.element.RayCrossingSink;
import vsdk.toolkit.environment.geometry.element.RayInstanceStep;
import vsdk.toolkit.environment.material.Material;

/**
Buffers events so a failed source query never emits a partial result.
*/
public class InstanceRayCrossingBuffer implements RayCrossingSink {
    private final ArrayList<RayBoundary> boundaries = new ArrayList<RayBoundary>();

    private final ArrayList<RayCrossingKind> kinds = new ArrayList<RayCrossingKind>();

    /// BORROW: bodies of the events received or the body of this buffer, owned by the scene; valid
    /// during the ray query.
    private final ArrayList<RayCrossingBody> bodies = new ArrayList<RayCrossingBody>();

    /// BORROW: materials of the events received or the one of this buffer, owned by their bodies;
    /// valid during the ray query.
    private final ArrayList<Material> materials = new ArrayList<Material>();

    private final RayInstanceStep instance = new RayInstanceStep();

    /// BORROW: body that emits the crossings; valid during the ray query.
    private SceneSolid bodyRef;

    /// BORROW: material of the body that emits the crossings, may be null; valid during the ray
    /// query.
    private Material materialRef;

    private boolean failed;

    /// BORROW: `ownerRef`: kept in attribute `bodyRef` (see its owner).
    /// BORROW: `appearanceRef`: kept in attribute `materialRef` (see its owner).
    public InstanceRayCrossingBuffer(RayInstanceStep value, SceneSolid ownerRef, Material appearanceRef) {
        instance.assign(value);
        this.bodyRef = ownerRef;
        this.materialRef = appearanceRef;
        this.failed = false;}

    @Override
    public void crossing(RayCrossing event) {
    if (failed) return;
    RayBoundary boundary = new RayBoundary(event);
    if (!boundary.appendInstance(instance) || !boundaries.add(boundary) || !kinds.add(event.getKind()) ||
        !bodies.add(event.getBody() != null ? event.getBody() : bodyRef) || !materials.add(event.getMaterial() != null ? event.getMaterial() : materialRef))
        failed = true;
}

    public boolean isValid() { return !failed; }

    public void deliver(RayCrossingSink sink) {
    if (failed) return;
    for (long i=0; i<boundaries.size(); ++i) {
        RayCrossing event = new RayCrossing(boundaries.get((int)(i)).getT(), boundaries.get((int)(i)).getGeometry(), kinds.get((int)(i)));
        event.assign(boundaries.get((int)(i))); // RayBoundary part (cpp static_cast<RayBoundary&>)
        event.setBody(bodies.get((int)(i))); event.setMaterial(materials.get((int)(i)));
        sink.crossing(event);
    }
}
}
