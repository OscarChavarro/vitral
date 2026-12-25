package vsdk.toolkit.animation;

// VitralSDK classes
import vsdk.toolkit.environment.geometry.surface.Md2Mesh;

public class Md2AnimationListener  extends AnimationListener {
    /// BORROW: mesh of the caller; must outlive this listener.
    private final Md2Mesh md2MeshRef;

    /// BORROW: `md2MeshRef`: kept in attribute `md2MeshRef` (see its owner).
    public Md2AnimationListener(Md2Mesh md2MeshRef)
    {
        this.md2MeshRef = md2MeshRef;
    }

    @Override
    public void tick(AnimationEvent e) {
        // Vector3Dd p = new Vector3Dd(e.getT()*10.0, 0.0, 1.0);
        
        if ( md2MeshRef != null ) {
            //model.setAnimationTestCursorPosition(p);
            md2MeshRef.setElapsedTimeSeg((float)e.getTime());
        }
    }    
}
