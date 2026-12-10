package vsdk.toolkit.physics.doom;

/**
What follows the walls that a body crosses as it moves (the specials of
P_TryMove): DoomMapCollision tells it each wall whose side the center of
the body changed, with the side where it was
*/
public interface DoomWallCrossings
{
    void crossWall(int wall, int side);
}
