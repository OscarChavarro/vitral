import { ArrayList } from "../../../../java/util/ArrayList.js";
import { Collections } from "../../../../java/util/Collections.js";
import type { List } from "../../../../java/util/List.js";
import { Objects } from "../../../../java/util/Objects.js";

import { Entity } from "../../common/Entity.js";
import type { Background } from "../background/Background.js";
import type { CameraSnapshot } from "../camera/CameraSnapshot.js";
import type { Light } from "../light/Light.js";
import { PreparedSimpleScene } from "./PreparedSimpleScene.js";
import type { SimpleBody } from "./SimpleBody.js";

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
export class SimpleSceneSnapshot extends Entity {
    /// ARENA: bodies of the list given to the constructor, owned by its scene; they must outlive this snapshot
    private readonly simpleBodies: List<SimpleBody>;
    /// BORROW: lights of the list given to the constructor, owned by its scene; they must outlive this snapshot
    private readonly lights: List<Light>;
    /// BORROW: background of the scene; must outlive this snapshot
    private readonly backgroundRef: Background;
    /// OWN: part of this object; released with it
    private readonly cameraSnapshot: CameraSnapshot;
    /// OWN: part of this object until `SimpleSceneSnapshot.prepare`
    private preparedScene: PreparedSimpleScene | null; // Null until prepared

    /// OWN: `cameraSnapshot`: ownership passes to this snapshot; released with it
    /// BORROW: `backgroundRef`: kept in attribute `backgroundRef`
    public constructor(
        simpleBodies: List<SimpleBody>,
        lights: List<Light>,
        backgroundRef: Background,
        cameraSnapshot: CameraSnapshot,
    ) {
        super();
        this.simpleBodies = Collections.unmodifiableList(
            new ArrayList<SimpleBody>(Objects.requireNonNull(simpleBodies, "simpleBodies cannot be null")),
        );
        this.lights = Collections.unmodifiableList(
            new ArrayList<Light>(Objects.requireNonNull(lights, "lights cannot be null")),
        );
        this.backgroundRef = Objects.requireNonNull(backgroundRef, "background cannot be null");
        this.cameraSnapshot = Objects.requireNonNull(cameraSnapshot, "cameraSnapshot cannot be null");
        this.preparedScene = null;
    }

    public getSimpleBodies(): List<SimpleBody> {
        return this.simpleBodies;
    }

    public getLights(): List<Light> {
        return this.lights;
    }

    /// BORROW (return): attribute `backgroundRef`
    public getBackground(): Background {
        return this.backgroundRef;
    }

    /// BORROW (return): attribute `cameraSnapshot`
    public getCameraSnapshot(): CameraSnapshot {
        return this.cameraSnapshot;
    }

    /**
    Bakes the tables of the ray queries (`PreparedSimpleScene`) from the
    current state of the bodies, unless they are already up to date. As the
    acceleration structures, single threaded and before the render pass.
    */
    public prepare(): void {
        if (this.getPreparedScene() === null) {
            this.preparedScene = new PreparedSimpleScene(this.simpleBodies);
        }
    }

    /** @return the tables, or null if they are missing or out of date */
    /// BORROW (return): attribute `preparedScene`
    public getPreparedScene(): PreparedSimpleScene | null {
        return this.preparedScene !== null && this.preparedScene.isUpToDate(this.simpleBodies)
            ? this.preparedScene
            : null;
    }
}
