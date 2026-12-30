import type { ArrayList } from "../../../../java/util/ArrayList.js";
import type { DoomMap } from "../../environment/geometry/doom/DoomMap.js";
import type { DoomMapThing } from "../../environment/geometry/doom/DoomMapThing.js";
import { DoomMapThingType } from "../../environment/geometry/doom/DoomMapThingType.js";
import type { WalkCommand } from "../../environment/scene/WalkCommand.js";
import { FixedPoint } from "../../mathCore/numericalAnalysis/fixedPointArithmetic/FixedPoint.js";
import { FixedPointDefs } from "../../mathCore/numericalAnalysis/fixedPointArithmetic/FixedPointDefs.js";
import { LookUpTableTrigonometric } from "../../mathCore/numericalAnalysis/lookUpTables/LookUpTableTrigonometric.js";
import { LookUpTableTrigonometricDefs } from "../../mathCore/numericalAnalysis/lookUpTables/LookUpTableTrigonometricDefs.js";
import { DoomBody } from "./DoomBody.js";
import type { DoomMapCollision } from "./DoomMapCollision.js";
import type { DoomWallCrossings } from "./DoomWallCrossings.js";

/**
The player of the Doom engine walking on a map, one tic (1/35 s) at a
time, as P_PlayerThink and P_MobjThinker move it: the commands turn it and
thrust it while it stands on the floor, the friction stops it, the gravity
takes it down, the walls stop it or it slides along them, it climbs steps of
24 units with a smooth rise of the view, and the view bobs as it walks.
The walls that it crosses go to a DoomWallCrossings, and the floors and the
ceilings that move change its height (clipHeight).  No things, no damage

The fixed point arithmetic is the C++ `int` one (sums wrap to 32 bits with
`| 0`) and the binary angles are unsigned (`>>> 0`).
*/
export class DoomPlayerMotion {
    public static readonly TICS_PER_SECOND = 35;
    // The size of the player and the height of its eyes over its feet
    public static readonly RADIUS = 16 * FixedPointDefs.FRACUNIT;
    public static readonly HEIGHT = 56 * FixedPointDefs.FRACUNIT;
    public static readonly VIEW_HEIGHT = 41 * FixedPointDefs.FRACUNIT;
    // The highest bob of the view: 16 units
    public static readonly MAXIMUM_BOB = 0x100000;
    // The fastest move of a body in a tic, along each axis
    public static readonly MAXIMUM_MOVE = 30 * FixedPointDefs.FRACUNIT;
    public static readonly GRAVITY = FixedPointDefs.FRACUNIT;
    public static readonly FRICTION = 0xe800;
    public static readonly STOP_SPEED = 0x1000;
    // The tics that the player does not move after a teleport
    public static readonly TELEPORT_REACTION_TIME = 18;

    private readonly collision: DoomMapCollision;
    private readonly body: DoomBody;
    private viewHeight: number;
    private deltaViewHeight: number;
    private viewZ: number;
    private bob: number;
    private levelTime: number;
    // The tics that the player waits after a teleport
    private reactionTime: number;
    // Whether the player stood on the floor at its last move
    private grounded: boolean;

    /**
    The player where it starts: on the floor of the sector of a point of the
    map (in map units), facing the angle of its thing (degrees, as the
    engine rounds them to multiples of 45).  The collision must outlive it
    */
    public constructor(inCollision: DoomMapCollision, x: number, y: number, angleInDegrees: number) {
        this.collision = inCollision;
        this.body = DoomPlayerMotion.startBody(inCollision, x, y, angleInDegrees);
        this.viewHeight = DoomPlayerMotion.VIEW_HEIGHT;
        this.deltaViewHeight = 0;
        this.viewZ = 0;
        this.bob = 0;
        this.levelTime = 0;
        this.reactionTime = 0;
        this.grounded = true;
        this.viewZ = (this.body.getZ() + this.viewHeight) | 0;
    }

    /**
    The start of the first player of a map (its thing, in map units and degrees), or the middle of the map
    facing east. The C++ reference parameters are arrays of one number.
    */
    public static startOf(
        map: DoomMap,
        things: ArrayList<DoomMapThing>,
        x: number[],
        y: number[],
        angle: number[],
    ): void {
        for (let i = 0; i < things.size(); i++) {
            if (things.get(i).getThingType() === DoomMapThingType.PLAYER_1_START) {
                x[0] = things.get(i).getPosition().x();
                y[0] = things.get(i).getPosition().y();
                angle[0] = things.get(i).getAngle();
                return;
            }
        }
        const vertices = map.getVertices();
        let left = 0;
        let right = 0;
        let bottom = 0;
        let top = 0;
        for (let i = 0; i < vertices.size(); i++) {
            const vertex = vertices.get(i);
            left = i === 0 || vertex.x() < left ? vertex.x() : left;
            right = i === 0 || vertex.x() > right ? vertex.x() : right;
            bottom = i === 0 || vertex.y() < bottom ? vertex.y() : bottom;
            top = i === 0 || vertex.y() > top ? vertex.y() : top;
        }
        x[0] = Math.trunc((left + right) / 2);
        y[0] = Math.trunc((bottom + top) / 2);
        angle[0] = 0;
    }

    /**
    The body of a player at the start: on the floor of its sector
    */
    private static startBody(collision: DoomMapCollision, x: number, y: number, angleInDegrees: number): DoomBody {
        const fixedX = x << FixedPointDefs.FRACBITS;
        const fixedY = y << FixedPointDefs.FRACBITS;
        const sector = collision.sectorAt(fixedX, fixedY);
        const floorZ = sector < 0 ? 0 : collision.getFloorZ(sector);
        const ceilingZ = sector < 0 ? DoomPlayerMotion.HEIGHT : collision.getCeilingZ(sector);
        return new DoomBody(
            fixedX,
            fixedY,
            Math.imul(LookUpTableTrigonometricDefs.ANG45, Math.trunc(angleInDegrees / 45)) >>> 0,
            DoomPlayerMotion.RADIUS,
            DoomPlayerMotion.HEIGHT,
            floorZ,
            ceilingZ,
        );
    }

    /**
    P_Thrust
    */
    private thrust(angle: number, move: number): void {
        angle = angle >>> LookUpTableTrigonometricDefs.ANGLETOFINESHIFT;
        this.body.setMomentum(
            (this.body.getMomentumX() + FixedPoint.fixedMul(move, LookUpTableTrigonometric.getFinecosine()[angle]!)) |
                0,
            (this.body.getMomentumY() + FixedPoint.fixedMul(move, LookUpTableTrigonometric.finesine[angle]!)) | 0,
        );
    }

    /**
    P_MovePlayer: true when the player stands on the floor
    */
    private movePlayer(command: WalkCommand): boolean {
        this.body.setAngle((this.body.getAngle() + ((command.getTurn() << FixedPointDefs.FRACBITS) >>> 0)) >>> 0);
        // The player only controls its move while it stands on the floor
        const onGround = this.body.getZ() <= this.body.getFloorZ();
        if (command.getForwardMove() !== 0 && onGround) {
            this.thrust(this.body.getAngle(), Math.imul(command.getForwardMove(), 2048));
        }
        if (command.getSideMove() !== 0 && onGround) {
            this.thrust(
                (this.body.getAngle() - LookUpTableTrigonometricDefs.ANG90) >>> 0,
                Math.imul(command.getSideMove(), 2048),
            );
        }
        return onGround;
    }

    /**
    P_CalcHeight
    */
    private calculateHeight(onGround: boolean): void {
        const FRACUNIT = FixedPointDefs.FRACUNIT;
        // The bob of the walk, which a game also uses (the swing of a weapon)
        this.bob =
            (FixedPoint.fixedMul(this.body.getMomentumX(), this.body.getMomentumX()) +
                FixedPoint.fixedMul(this.body.getMomentumY(), this.body.getMomentumY())) |
            0;
        this.bob >>= 2;
        if (this.bob > DoomPlayerMotion.MAXIMUM_BOB) {
            this.bob = DoomPlayerMotion.MAXIMUM_BOB;
        }
        if (!onGround) {
            this.viewZ = (this.body.getZ() + this.viewHeight) | 0;
            return;
        }
        const angle =
            Math.imul(Math.trunc(LookUpTableTrigonometricDefs.FINEANGLES / 20), this.levelTime) &
            LookUpTableTrigonometricDefs.FINEMASK;
        const bobOffset = FixedPoint.fixedMul(Math.trunc(this.bob / 2), LookUpTableTrigonometric.finesine[angle]!);
        // The view goes back to its height after a step or a fall
        this.viewHeight = (this.viewHeight + this.deltaViewHeight) | 0;
        if (this.viewHeight > DoomPlayerMotion.VIEW_HEIGHT) {
            this.viewHeight = DoomPlayerMotion.VIEW_HEIGHT;
            this.deltaViewHeight = 0;
        }
        if (this.viewHeight < Math.trunc(DoomPlayerMotion.VIEW_HEIGHT / 2)) {
            this.viewHeight = Math.trunc(DoomPlayerMotion.VIEW_HEIGHT / 2);
            if (this.deltaViewHeight <= 0) {
                this.deltaViewHeight = 1;
            }
        }
        if (this.deltaViewHeight !== 0) {
            this.deltaViewHeight = (this.deltaViewHeight + Math.trunc(FRACUNIT / 4)) | 0;
            if (this.deltaViewHeight === 0) {
                this.deltaViewHeight = 1;
            }
        }
        this.viewZ = (this.body.getZ() + this.viewHeight + bobOffset) | 0;
        if (this.viewZ > ((this.body.getCeilingZ() - 4 * FRACUNIT) | 0)) {
            this.viewZ = (this.body.getCeilingZ() - 4 * FRACUNIT) | 0;
        }
    }

    /**
    P_XYMovement
    */
    /// BORROW: `crossingsRef`: valid during the call
    private moveOnThePlane(command: WalkCommand, crossingsRef: DoomWallCrossings | null): void {
        const MAXIMUM_MOVE = DoomPlayerMotion.MAXIMUM_MOVE;
        const STOP_SPEED = DoomPlayerMotion.STOP_SPEED;
        let momentumX = this.body.getMomentumX();
        let momentumY = this.body.getMomentumY();
        momentumX = momentumX > MAXIMUM_MOVE ? MAXIMUM_MOVE : momentumX < -MAXIMUM_MOVE ? -MAXIMUM_MOVE : momentumX;
        momentumY = momentumY > MAXIMUM_MOVE ? MAXIMUM_MOVE : momentumY < -MAXIMUM_MOVE ? -MAXIMUM_MOVE : momentumY;
        this.body.setMomentum(momentumX, momentumY);
        // Long moves go in halves
        let moveX = momentumX;
        let moveY = momentumY;
        do {
            let tryX: number;
            let tryY: number;
            if (moveX > Math.trunc(MAXIMUM_MOVE / 2) || moveY > Math.trunc(MAXIMUM_MOVE / 2)) {
                tryX = (this.body.getX() + Math.trunc(moveX / 2)) | 0;
                tryY = (this.body.getY() + Math.trunc(moveY / 2)) | 0;
                moveX >>= 1;
                moveY >>= 1;
            } else {
                tryX = (this.body.getX() + moveX) | 0;
                tryY = (this.body.getY() + moveY) | 0;
                moveX = 0;
                moveY = 0;
            }
            if (!this.collision.tryMove(this.body, tryX, tryY, crossingsRef)) {
                this.collision.slideMove(this.body, crossingsRef);
            }
        } while (moveX !== 0 || moveY !== 0);
        // No friction in the air
        if (this.body.getZ() > this.body.getFloorZ()) {
            return;
        }
        if (
            this.body.getMomentumX() > -STOP_SPEED &&
            this.body.getMomentumX() < STOP_SPEED &&
            this.body.getMomentumY() > -STOP_SPEED &&
            this.body.getMomentumY() < STOP_SPEED &&
            command.getForwardMove() === 0 &&
            command.getSideMove() === 0
        ) {
            this.body.setMomentum(0, 0);
        } else {
            this.body.setMomentum(
                FixedPoint.fixedMul(this.body.getMomentumX(), DoomPlayerMotion.FRICTION),
                FixedPoint.fixedMul(this.body.getMomentumY(), DoomPlayerMotion.FRICTION),
            );
        }
    }

    /**
    P_ZMovement
    */
    private moveUpAndDown(): void {
        const GRAVITY = DoomPlayerMotion.GRAVITY;
        // A smooth step up: the view stays where it was and rises
        if (this.body.getZ() < this.body.getFloorZ()) {
            this.viewHeight = (this.viewHeight - ((this.body.getFloorZ() - this.body.getZ()) | 0)) | 0;
            this.deltaViewHeight = ((DoomPlayerMotion.VIEW_HEIGHT - this.viewHeight) | 0) >> 3;
        }
        this.body.setZ((this.body.getZ() + this.body.getMomentumZ()) | 0);
        if (this.body.getZ() <= this.body.getFloorZ()) {
            if (this.body.getMomentumZ() < 0) {
                // A hard landing squats the view for a moment
                if (this.body.getMomentumZ() < -GRAVITY * 8) {
                    this.deltaViewHeight = this.body.getMomentumZ() >> 3;
                }
                this.body.setMomentumZ(0);
            }
            this.body.setZ(this.body.getFloorZ());
        } else if (this.body.getMomentumZ() === 0) {
            this.body.setMomentumZ(-GRAVITY * 2);
        } else {
            this.body.setMomentumZ((this.body.getMomentumZ() - GRAVITY) | 0);
        }
        if (((this.body.getZ() + this.body.getHeight()) | 0) > this.body.getCeilingZ()) {
            if (this.body.getMomentumZ() > 0) {
                this.body.setMomentumZ(0);
            }
            this.body.setZ((this.body.getCeilingZ() - this.body.getHeight()) | 0);
        }
    }

    /**
    P_PlayerThink: turns the player, thrusts it and moves its view
    */
    public think(command: WalkCommand): void {
        // After a teleport the player stays still a while
        if (this.reactionTime > 0) {
            this.reactionTime--;
        } else {
            this.grounded = this.movePlayer(command);
        }
        this.calculateHeight(this.grounded);
    }

    /**
    P_MobjThinker: moves the player on the plane and up and down, and ends
    the tic.  The crossings, when they are not null, hear of the walls
    crossed
    */
    /// BORROW: `crossingsRef`: valid during the call
    public move(command: WalkCommand, crossingsRef: DoomWallCrossings | null): void {
        if (this.body.getMomentumX() !== 0 || this.body.getMomentumY() !== 0) {
            this.moveOnThePlane(command, crossingsRef);
        }
        if (this.body.getZ() !== this.body.getFloorZ() || this.body.getMomentumZ() !== 0) {
            this.moveUpAndDown();
        }
        this.levelTime++;
    }

    /**
    A whole tic: think() and move() with no crossings
    */
    public tic(command: WalkCommand): void {
        this.think(command);
        this.move(command, null);
    }

    /**
    P_Teleport for the player: to a point (fixed point) on its floor,
    facing an angle, stopped, and still for TELEPORT_REACTION_TIME tics
    */
    public teleport(x: number, y: number, angle: number): void {
        // P_TeleportMove takes the floor and the ceiling of the sector of the point
        const sector = this.collision.sectorAt(x, y);
        const floorZ = sector < 0 ? this.body.getFloorZ() : this.collision.getFloorZ(sector);
        const ceilingZ = sector < 0 ? this.body.getCeilingZ() : this.collision.getCeilingZ(sector);
        this.body.moveTo(x, y, floorZ, ceilingZ);
        this.body.setZ(floorZ);
        this.viewZ = (this.body.getZ() + this.viewHeight) | 0;
        this.reactionTime = DoomPlayerMotion.TELEPORT_REACTION_TIME;
        this.body.setAngle(angle);
        this.body.setMomentum(0, 0);
        this.body.setMomentumZ(0);
    }

    /**
    P_ThingHeightClip, after a floor or a ceiling moved; false when the
    player does not fit where it is
    */
    public clipHeight(): boolean {
        return this.collision.clipHeight(this.body);
    }

    public getBody(): DoomBody {
        return this.body;
    }

    /**
    The height of the eyes, with the bob
    */
    public getViewZ(): number {
        return this.viewZ;
    }

    public getViewHeight(): number {
        return this.viewHeight;
    }

    public getBob(): number {
        return this.bob;
    }

    /**
    The tics since the player started
    */
    public getLevelTime(): number {
        return this.levelTime;
    }
}
