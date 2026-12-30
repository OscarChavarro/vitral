package vsdk.toolkit.physics.doom;

import java.util.ArrayList;

import static vsdk.toolkit.mathCore.numericalAnalysis.fixedPointArithmetic.FixedPointDefs.FRACBITS;
import static vsdk.toolkit.mathCore.numericalAnalysis.fixedPointArithmetic.FixedPointDefs.FRACUNIT;
import static vsdk.toolkit.mathCore.numericalAnalysis.lookUpTables.LookUpTableTrigonometricDefs.ANG45;
import static vsdk.toolkit.mathCore.numericalAnalysis.lookUpTables.LookUpTableTrigonometricDefs.ANG90;
import static vsdk.toolkit.mathCore.numericalAnalysis.lookUpTables.LookUpTableTrigonometricDefs.ANGLETOFINESHIFT;
import static vsdk.toolkit.mathCore.numericalAnalysis.lookUpTables.LookUpTableTrigonometricDefs.FINEANGLES;
import static vsdk.toolkit.mathCore.numericalAnalysis.lookUpTables.LookUpTableTrigonometricDefs.FINEMASK;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;
import vsdk.toolkit.environment.geometry.doom.DoomMap;
import vsdk.toolkit.environment.geometry.doom.DoomMapThing;
import vsdk.toolkit.environment.geometry.doom.DoomMapThingType;
import vsdk.toolkit.environment.scene.WalkCommand;
import vsdk.toolkit.mathCore.numericalAnalysis.fixedPointArithmetic.FixedPoint;
import vsdk.toolkit.mathCore.numericalAnalysis.lookUpTables.LookUpTableTrigonometric;

/**
The player of the Doom engine walking on a map, one tic (1/35 s) at a
time, as P_PlayerThink and P_MobjThinker move it: the commands turn it and
thrust it while it stands on the floor, the friction stops it, the gravity
takes it down, the walls stop it or it slides along them, it climbs steps of
24 units with a smooth rise of the view, and the view bobs as it walks.
The walls that it crosses go to a DoomWallCrossings, and the floors and the
ceilings that move change its height (clipHeight).  No things, no damage
*/
public class DoomPlayerMotion
{
    public static final int TICS_PER_SECOND = 35;
    // The size of the player and the height of its eyes over its feet
    public static final int RADIUS = 16 * FRACUNIT;
    public static final int HEIGHT = 56 * FRACUNIT;
    public static final int VIEW_HEIGHT = 41 * FRACUNIT;
    // The highest bob of the view: 16 units
    public static final int MAXIMUM_BOB = 0x100000;
    // The fastest move of a body in a tic, along each axis
    public static final int MAXIMUM_MOVE = 30 * FRACUNIT;
    public static final int GRAVITY = FRACUNIT;
    public static final int FRICTION = 0xe800;
    public static final int STOP_SPEED = 0x1000;
    // The tics that the player does not move after a teleport
    public static final int TELEPORT_REACTION_TIME = 18;

    private final DoomMapCollision collision;
    private final DoomBody body;
    private int viewHeight;
    private int deltaViewHeight;
    private int viewZ;
    private int bob;
    private int levelTime;
    // The tics that the player waits after a teleport
    private int reactionTime;
    // Whether the player stood on the floor at its last move
    private boolean grounded;

    /**
    The player where it starts: on the floor of the sector of a point of the
    map (in map units), facing the angle of its thing (degrees, as the
    engine rounds them to multiples of 45).  The collision must outlive it
    */
    public DoomPlayerMotion(DoomMapCollision inCollision, int x, int y, int angleInDegrees)
    {
        collision = inCollision;
        body = startBody(inCollision, x, y, angleInDegrees);
        viewHeight = VIEW_HEIGHT;
        deltaViewHeight = 0;
        viewZ = 0;
        bob = 0;
        levelTime = 0;
        reactionTime = 0;
        grounded = true;
        viewZ = body.getZ() + viewHeight;
    }

    /**
    The start of the first player of a map (its thing, in map units and degrees), or the middle of the map
    facing east. The outputs are arrays of one element.
    */
    public static void startOf(DoomMap map, ArrayList<DoomMapThing> things, int[] x, int[] y, int[] angle)
    {
        for ( int i = 0; i < things.size(); i++ ) {
            if ( things.get(i).getThingType() == DoomMapThingType.PLAYER_1_START ) {
                x[0] = things.get(i).getPosition().x();
                y[0] = things.get(i).getPosition().y();
                angle[0] = things.get(i).getAngle();
                return;
            }
        }
        final ArrayList<Vector2Di> vertices = map.getVertices();
        int left = 0;
        int right = 0;
        int bottom = 0;
        int top = 0;
        for ( int i = 0; i < vertices.size(); i++ ) {
            final Vector2Di vertex = vertices.get(i);
            left = i == 0 || vertex.x() < left ? vertex.x() : left;
            right = i == 0 || vertex.x() > right ? vertex.x() : right;
            bottom = i == 0 || vertex.y() < bottom ? vertex.y() : bottom;
            top = i == 0 || vertex.y() > top ? vertex.y() : top;
        }
        x[0] = (left + right) / 2;
        y[0] = (bottom + top) / 2;
        angle[0] = 0;
    }

    /**
    The body of a player at the start: on the floor of its sector
    */
    private static DoomBody startBody(DoomMapCollision collision, int x, int y, int angleInDegrees)
    {
        final int fixedX = x << FRACBITS;
        final int fixedY = y << FRACBITS;
        final int sector = collision.sectorAt(fixedX, fixedY);
        final int floorZ = sector < 0 ? 0 : collision.getFloorZ(sector);
        final int ceilingZ = sector < 0 ? DoomPlayerMotion.HEIGHT : collision.getCeilingZ(sector);
        return new DoomBody(fixedX, fixedY, ANG45 * (angleInDegrees / 45), DoomPlayerMotion.RADIUS,
            DoomPlayerMotion.HEIGHT, floorZ, ceilingZ);
    }

    /**
    P_Thrust
    */
    private void thrust(int angle, int move)
    {
        angle >>>= ANGLETOFINESHIFT;
        body.setMomentum(body.getMomentumX() +
            FixedPoint.fixedMul(move, LookUpTableTrigonometric.getFinecosine()[angle]),
            body.getMomentumY() + FixedPoint.fixedMul(move, LookUpTableTrigonometric.finesine[angle]));
    }

    /**
    P_MovePlayer: true when the player stands on the floor
    */
    private boolean movePlayer(WalkCommand command)
    {
        body.setAngle(body.getAngle() + (command.getTurn() << FRACBITS));
        // The player only controls its move while it stands on the floor
        final boolean onGround = body.getZ() <= body.getFloorZ();
        if ( command.getForwardMove() != 0 && onGround ) {
            thrust(body.getAngle(), command.getForwardMove() * 2048);
        }
        if ( command.getSideMove() != 0 && onGround ) {
            thrust(body.getAngle() - ANG90, command.getSideMove() * 2048);
        }
        return onGround;
    }

    /**
    P_CalcHeight
    */
    private void calculateHeight(boolean onGround)
    {
        // The bob of the walk, which a game also uses (the swing of a weapon)
        bob = FixedPoint.fixedMul(body.getMomentumX(), body.getMomentumX()) +
            FixedPoint.fixedMul(body.getMomentumY(), body.getMomentumY());
        bob >>= 2;
        if ( bob > MAXIMUM_BOB ) {
            bob = MAXIMUM_BOB;
        }
        if ( !onGround ) {
            viewZ = body.getZ() + viewHeight;
            return;
        }
        final int angle = (FINEANGLES / 20 * levelTime) & FINEMASK;
        final int bobOffset = FixedPoint.fixedMul(bob / 2, LookUpTableTrigonometric.finesine[angle]);

        // The view goes back to its height after a step or a fall
        viewHeight += deltaViewHeight;
        if ( viewHeight > VIEW_HEIGHT ) {
            viewHeight = VIEW_HEIGHT;
            deltaViewHeight = 0;
        }
        if ( viewHeight < VIEW_HEIGHT / 2 ) {
            viewHeight = VIEW_HEIGHT / 2;
            if ( deltaViewHeight <= 0 ) {
                deltaViewHeight = 1;
            }
        }
        if ( deltaViewHeight != 0 ) {
            deltaViewHeight += FRACUNIT / 4;
            if ( deltaViewHeight == 0 ) {
                deltaViewHeight = 1;
            }
        }
        viewZ = body.getZ() + viewHeight + bobOffset;
        if ( viewZ > body.getCeilingZ() - 4 * FRACUNIT ) {
            viewZ = body.getCeilingZ() - 4 * FRACUNIT;
        }
    }

    /**
    P_XYMovement
    */
    /// BORROW: `crossingsRef`: valid during the call.
    private void moveOnThePlane(WalkCommand command, DoomWallCrossings crossingsRef)
    {
        int momentumX = body.getMomentumX();
        int momentumY = body.getMomentumY();
        momentumX = momentumX > MAXIMUM_MOVE ? MAXIMUM_MOVE : (momentumX < -MAXIMUM_MOVE ? -MAXIMUM_MOVE : momentumX);
        momentumY = momentumY > MAXIMUM_MOVE ? MAXIMUM_MOVE : (momentumY < -MAXIMUM_MOVE ? -MAXIMUM_MOVE : momentumY);
        body.setMomentum(momentumX, momentumY);

        // Long moves go in halves
        int moveX = momentumX;
        int moveY = momentumY;
        do {
            int tryX;
            int tryY;
            if ( moveX > MAXIMUM_MOVE / 2 || moveY > MAXIMUM_MOVE / 2 ) {
                tryX = body.getX() + moveX / 2;
                tryY = body.getY() + moveY / 2;
                moveX >>= 1;
                moveY >>= 1;
            }
            else {
                tryX = body.getX() + moveX;
                tryY = body.getY() + moveY;
                moveX = 0;
                moveY = 0;
            }
            if ( !collision.tryMove(body, tryX, tryY, crossingsRef) ) {
                collision.slideMove(body, crossingsRef);
            }
        } while ( moveX != 0 || moveY != 0 );

        // No friction in the air
        if ( body.getZ() > body.getFloorZ() ) {
            return;
        }
        if ( body.getMomentumX() > -STOP_SPEED && body.getMomentumX() < STOP_SPEED &&
             body.getMomentumY() > -STOP_SPEED && body.getMomentumY() < STOP_SPEED &&
             command.getForwardMove() == 0 && command.getSideMove() == 0 ) {
            body.setMomentum(0, 0);
        }
        else {
            body.setMomentum(FixedPoint.fixedMul(body.getMomentumX(), FRICTION),
                FixedPoint.fixedMul(body.getMomentumY(), FRICTION));
        }
    }

    /**
    P_ZMovement
    */
    private void moveUpAndDown()
    {
        // A smooth step up: the view stays where it was and rises
        if ( body.getZ() < body.getFloorZ() ) {
            viewHeight -= body.getFloorZ() - body.getZ();
            deltaViewHeight = (VIEW_HEIGHT - viewHeight) >> 3;
        }
        body.setZ(body.getZ() + body.getMomentumZ());
        if ( body.getZ() <= body.getFloorZ() ) {
            if ( body.getMomentumZ() < 0 ) {
                // A hard landing squats the view for a moment
                if ( body.getMomentumZ() < -GRAVITY * 8 ) {
                    deltaViewHeight = body.getMomentumZ() >> 3;
                }
                body.setMomentumZ(0);
            }
            body.setZ(body.getFloorZ());
        }
        else if ( body.getMomentumZ() == 0 ) {
            body.setMomentumZ(-GRAVITY * 2);
        }
        else {
            body.setMomentumZ(body.getMomentumZ() - GRAVITY);
        }
        if ( body.getZ() + body.getHeight() > body.getCeilingZ() ) {
            if ( body.getMomentumZ() > 0 ) {
                body.setMomentumZ(0);
            }
            body.setZ(body.getCeilingZ() - body.getHeight());
        }
    }

    /**
    P_PlayerThink: turns the player, thrusts it and moves its view
    */
    public void think(WalkCommand command)
    {
        // After a teleport the player stays still a while
        if ( reactionTime > 0 ) {
            reactionTime--;
        }
        else {
            grounded = movePlayer(command);
        }
        calculateHeight(grounded);
    }

    /**
    P_MobjThinker: moves the player on the plane and up and down, and ends
    the tic.  The crossings, when they are not null, hear of the walls
    crossed
    */
    /// BORROW: `crossingsRef`: valid during the call.
    public void move(WalkCommand command, DoomWallCrossings crossingsRef)
    {
        if ( body.getMomentumX() != 0 || body.getMomentumY() != 0 ) {
            moveOnThePlane(command, crossingsRef);
        }
        if ( body.getZ() != body.getFloorZ() || body.getMomentumZ() != 0 ) {
            moveUpAndDown();
        }
        levelTime++;
    }

    /**
    A whole tic: think() and move() with no crossings
    */
    public void tic(WalkCommand command)
    {
        think(command);
        move(command, null);
    }

    /**
    P_Teleport for the player: to a point (fixed point) on its floor,
    facing an angle, stopped, and still for TELEPORT_REACTION_TIME tics
    */
    public void teleport(int x, int y, int angle)
    {
        // P_TeleportMove takes the floor and the ceiling of the sector of the point
        final int sector = collision.sectorAt(x, y);
        final int floorZ = sector < 0 ? body.getFloorZ() : collision.getFloorZ(sector);
        final int ceilingZ = sector < 0 ? body.getCeilingZ() : collision.getCeilingZ(sector);
        body.moveTo(x, y, floorZ, ceilingZ);
        body.setZ(floorZ);
        viewZ = body.getZ() + viewHeight;
        reactionTime = TELEPORT_REACTION_TIME;
        body.setAngle(angle);
        body.setMomentum(0, 0);
        body.setMomentumZ(0);
    }

    /**
    P_ThingHeightClip, after a floor or a ceiling moved; false when the
    player does not fit where it is
    */
    public boolean clipHeight()
    {
        return collision.clipHeight(body);
    }

    public DoomBody getBody()
    {
        return body;
    }

    /**
    The height of the eyes, with the bob
    */
    public int getViewZ()
    {
        return viewZ;
    }

    public int getViewHeight()
    {
        return viewHeight;
    }

    public int getBob()
    {
        return bob;
    }

    /**
    The tics since the player started
    */
    public int getLevelTime()
    {
        return levelTime;
    }
}
