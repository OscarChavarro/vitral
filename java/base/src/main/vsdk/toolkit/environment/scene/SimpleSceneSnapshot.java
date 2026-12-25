package vsdk.toolkit.environment.scene;

import java.io.Serial;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import java.util.Objects;

import vsdk.toolkit.common.Entity;
import vsdk.toolkit.environment.background.Background;
import vsdk.toolkit.environment.camera.CameraSnapshot;
import vsdk.toolkit.environment.light.Light;

/**
Immutable scene container used by the raytracer for a consistent render pass.

Frozen once prepared: `SimpleRaytracer.prepareAccelerationStructures` builds
the acceleration structures of its bodies (`ParallelRaytracer` calls it
before starting its threads), and from then on the snapshot and everything
it references are only read, by any number of threads, until the render
pass ends. Changing a body, its geometry or a light during the pass is not
allowed; a later pass takes a new snapshot, or prepares this one again
before tracing.
*/
public final class SimpleSceneSnapshot extends Entity
{
    @Serial private static final long serialVersionUID = 20260421L;

    /// ARENA: bodies of the list given to the constructor, owned by its scene; they must outlive
    /// this snapshot.
    private final List<SimpleBody> simpleBodies;
    /// BORROW: lights of the list given to the constructor, owned by its scene; they must outlive
    /// this snapshot.
    private final List<Light> lights;
    /// BORROW: background of the scene; must outlive this snapshot.
    private final Background backgroundRef;
    /// OWN: part of this object; released with it.
    private final CameraSnapshot cameraSnapshot;
    /// OWN: part of this object; released with it, or in `SimpleSceneSnapshot.prepare`.
    private transient PreparedSimpleScene preparedScene; // Null until prepared

    /// BORROW: `backgroundRef`: kept in attribute `backgroundRef` (see its owner).
    /// OWN: `cameraSnapshot`: ownership passes to this snapshot; released with it.
    public SimpleSceneSnapshot(
        List<SimpleBody> simpleBodies,
        List<Light> lights,
        Background backgroundRef,
        CameraSnapshot cameraSnapshot)
    {
        this.simpleBodies = Collections.unmodifiableList(
            new ArrayList<SimpleBody>(
                Objects.requireNonNull(
                    simpleBodies,
                    "simpleBodies cannot be null")));
        this.lights = Collections.unmodifiableList(
            new ArrayList<Light>(
                Objects.requireNonNull(
                    lights,
                    "lights cannot be null")));
        this.backgroundRef =
            Objects.requireNonNull(backgroundRef, "background cannot be null");
        this.cameraSnapshot =
            Objects.requireNonNull(cameraSnapshot, "cameraSnapshot cannot be null");
    }

    public List<SimpleBody> getSimpleBodies()
    {
        return simpleBodies;
    }

    public List<Light> getLights()
    {
        return lights;
    }

    /// BORROW (return): attribute `backgroundRef`.
    public Background getBackground()
    {
        return backgroundRef;
    }

    /// BORROW (return): attribute `cameraSnapshot`.
    public CameraSnapshot getCameraSnapshot()
    {
        return cameraSnapshot;
    }

    /**
    Bakes the tables of the ray queries (`PreparedSimpleScene`) from the
    current state of the bodies, unless they are already up to date. As the
    acceleration structures, single threaded and before the render pass.
    */
    public void prepare()
    {
        if ( getPreparedScene() == null ) {
            preparedScene = new PreparedSimpleScene(simpleBodies);
        }
    }

    /** @return the tables, or null if they are missing or out of date */
    /// BORROW (return): attribute `preparedScene`.
    public PreparedSimpleScene getPreparedScene()
    {
        return preparedScene != null && preparedScene.isUpToDate(simpleBodies) ? preparedScene : null;
    }
}
