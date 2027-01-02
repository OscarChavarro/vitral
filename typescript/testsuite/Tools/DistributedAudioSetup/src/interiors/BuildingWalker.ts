import { SceneWalker, Vector3Dd, type WalkCommand } from "@vitral/base";
import type { Obstacle } from "./BuildingScene";
import type { PlanPoint } from "./InteriorTypes";

/** Someone who walks in the building, with the eyes at the height of a person, and does not go through its walls */
export class BuildingWalker extends SceneWalker {
    private static readonly TICS_PER_SECOND = 35;
    private static readonly EYE_HEIGHT = 1.6;
    private static readonly RADIUS = 0.2;
    /** Meters of a tic for each unit of a command: 1.4 m/s when the keyboard walks */
    private static readonly METERS_PER_MOVE = 0.0016;
    private static readonly FULL_TURN = 65536.0;
    /** In a corner, to go out of a wall can lead into other one */
    private static readonly LARGEST_PUSHES = 4;

    /** @param yaw in radians, from the X axis */
    public constructor(
        private place: PlanPoint,
        private yaw: number,
        private obstacles: readonly Obstacle[],
    ) {
        super();
    }

    /** Gives it the walls of a building that was edited */
    public setObstacles(newObstacles: readonly Obstacle[]): void {
        this.obstacles = newObstacles;
    }

    public getPlace(): PlanPoint {
        return this.place;
    }

    public override getTicsPerSecond(): number {
        return BuildingWalker.TICS_PER_SECOND;
    }

    public override getStatus(): number {
        return SceneWalker.WALKING;
    }

    public override getEyePosition(): Vector3Dd {
        return new Vector3Dd(this.place.x, this.place.y, BuildingWalker.EYE_HEIGHT);
    }

    public override getYaw(): number {
        return this.yaw;
    }

    public override tic(command: WalkCommand): void {
        this.yaw += (2.0 * Math.PI * command.getTurn()) / BuildingWalker.FULL_TURN;
        const forward = command.getForwardMove() * BuildingWalker.METERS_PER_MOVE;
        const side = command.getSideMove() * BuildingWalker.METERS_PER_MOVE;
        const cosine = Math.cos(this.yaw);
        const sine = Math.sin(this.yaw);
        let next = {
            x: this.place.x + forward * cosine + side * sine,
            y: this.place.y + forward * sine - side * cosine,
        };
        for (let i = 0; i < BuildingWalker.LARGEST_PUSHES; i++) {
            const pushed = this.pushOut(next);
            if (pushed === null) {
                this.place = next;
                return;
            }
            next = pushed;
        }
        // There is no room for it: it stays where it was
    }

    /** Takes a place out of the first wall that it touches, or gives null when it touches none */
    private pushOut(place: PlanPoint): PlanPoint | null {
        for (const { start, end } of this.obstacles) {
            const along = { x: end.x - start.x, y: end.y - start.y };
            const squared = along.x * along.x + along.y * along.y;
            const position = ((place.x - start.x) * along.x + (place.y - start.y) * along.y) / squared;
            const fraction = Math.max(0.0, Math.min(1.0, position));
            const away = { x: place.x - start.x - fraction * along.x, y: place.y - start.y - fraction * along.y };
            const distance = Math.hypot(away.x, away.y);
            if (distance > 0.0 && distance < BuildingWalker.RADIUS - 1.0e-9) {
                const scale = BuildingWalker.RADIUS / distance;
                return { x: place.x + away.x * (scale - 1.0), y: place.y + away.y * (scale - 1.0) };
            }
        }
        return null;
    }
}
