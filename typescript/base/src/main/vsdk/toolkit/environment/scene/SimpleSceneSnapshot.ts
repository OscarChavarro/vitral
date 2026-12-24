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
    private readonly simpleBodies: List<SimpleBody>;
    private readonly lights: List<Light>;
    private readonly background: Background;
    private readonly cameraSnapshot: CameraSnapshot;
    private preparedScene: PreparedSimpleScene | null; // Null until prepared

    public constructor(
        simpleBodies: List<SimpleBody>,
        lights: List<Light>,
        background: Background,
        cameraSnapshot: CameraSnapshot,
    ) {
        super();
        this.simpleBodies = Collections.unmodifiableList(
            new ArrayList<SimpleBody>(Objects.requireNonNull(simpleBodies, "simpleBodies cannot be null")),
        );
        this.lights = Collections.unmodifiableList(
            new ArrayList<Light>(Objects.requireNonNull(lights, "lights cannot be null")),
        );
        this.background = Objects.requireNonNull(background, "background cannot be null");
        this.cameraSnapshot = Objects.requireNonNull(cameraSnapshot, "cameraSnapshot cannot be null");
        this.preparedScene = null;
    }

    public getSimpleBodies(): List<SimpleBody> {
        return this.simpleBodies;
    }

    public getLights(): List<Light> {
        return this.lights;
    }

    public getBackground(): Background {
        return this.background;
    }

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
    public getPreparedScene(): PreparedSimpleScene | null {
        return this.preparedScene !== null && this.preparedScene.isUpToDate(this.simpleBodies)
            ? this.preparedScene
            : null;
    }
}
