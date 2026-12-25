package scivis;

public class StartPointPosition
{
    private int x;
    private int y;

    public StartPointPosition()
    {
        x = 0;
        y = 0;
    }

    public StartPointPosition(int x, int y)
    {
        this.x = x;
        this.y = y;
    } 

    public int getX()
    {
        return x;
    }

    public int getY()
    {
        return y;
    }
}
