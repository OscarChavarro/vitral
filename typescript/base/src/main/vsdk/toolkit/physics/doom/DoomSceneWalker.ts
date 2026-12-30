import type { ArrayList } from "../../../../java/util/ArrayList.js";
import { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
import type { DoomMap } from "../../environment/geometry/doom/DoomMap.js";
import { DoomMapDynamicState } from "../../environment/geometry/doom/DoomMapDynamicState.js";
import type { DoomMapThing } from "../../environment/geometry/doom/DoomMapThing.js";
import { SceneWalker } from "../../environment/scene/SceneWalker.js";
import type { WalkCommand } from "../../environment/scene/WalkCommand.js";
import { FixedPointDefs } from "../../mathCore/numericalAnalysis/fixedPointArithmetic/FixedPointDefs.js";
import { DoomMapCollision } from "./DoomMapCollision.js";
import { DoomPlayerMotion } from "./DoomPlayerMotion.js";

/**
The one who walks on a map of the Doom engine (DoomPlayerMotion): it starts at the start of the first player, the
commands move it in the units of the engine, and its eyes are the view of the player (viewz, with the bob of the
walk). Only the walk: the map does not change (its doors, lifts and switches stay as they are) and it never leaves
the map, so it is always WALKING. As the doors do not open, only the one sided lines stop it: it goes through the
lines with a sector behind them (a closed door, a secret door, a step of any height, a window) and walks on the
floor of the sector where it is (DoomMapCollision, through the two sided walls). The map does not say which
sectors are doors or secrets: that is in the specials of its lines, which each game reads its own way.
*/
export class DoomSceneWalker extends SceneWalker {
    private readonly state: DoomMapDynamicState;
    private readonly collision: DoomMapCollision;
    private readonly motion: DoomPlayerMotion;

    /**
    The one who walks on a map, at the start of the first player of its things
    */
    public constructor(map: DoomMap, things: ArrayList<DoomMapThing>) {
        super();
        this.state = new DoomMapDynamicState(map);
        this.collision = new DoomMapCollision(map, this.state, true);
        this.motion = DoomSceneWalker.startMotion(this.collision, map, things);
    }

    private static startMotion(
        collision: DoomMapCollision,
        map: DoomMap,
        things: ArrayList<DoomMapThing>,
    ): DoomPlayerMotion {
        const x = [0];
        const y = [0];
        const angle = [0];
        DoomPlayerMotion.startOf(map, things, x, y, angle);
        return new DoomPlayerMotion(collision, x[0]!, y[0]!, angle[0]!);
    }

    public getTicsPerSecond(): number {
        return DoomPlayerMotion.TICS_PER_SECOND;
    }

    public getStatus(): number {
        return SceneWalker.WALKING;
    }

    public tic(command: WalkCommand): void {
        this.motion.tic(command);
    }

    /**
    The view of the player, in the units of the map
    */
    public getEyePosition(): Vector3Dd {
        const body = this.motion.getBody();
        const unit = FixedPointDefs.FRACUNIT;
        return new Vector3Dd(body.getX() / unit, body.getY() / unit, this.motion.getViewZ() / unit);
    }

    /**
    The angle of the player (a binary angle) in radians
    */
    public getYaw(): number {
        return (this.motion.getBody().getAngle() * 2.0 * Math.acos(-1.0)) / 4294967296.0;
    }

    public getMotion(): DoomPlayerMotion {
        return this.motion;
    }
}
