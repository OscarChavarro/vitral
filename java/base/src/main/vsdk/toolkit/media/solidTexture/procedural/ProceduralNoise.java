package vsdk.toolkit.media.solidTexture.procedural;

import java.nio.ByteBuffer;
import java.nio.ByteOrder;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.statistics.SolidTextureStatistics;
import vsdk.toolkit.mathCore.numericalAnalysis.lookUpTables.LookUpTableChecksum16;
import vsdk.toolkit.mathCore.numericalAnalysis.lookUpTables.LookUpTableSine;

public final class ProceduralNoise
{
    private static final int MIN_X = -10000;
    private static final int MIN_Y = MIN_X;
    private static final int MIN_Z = MIN_X;
    private static final int MAXSIZE = 267;
    private static final double REAL_SCALE = 2.0 / 65535.0;

    /// OWN: part of this object; released with it, in `reset`, or when `initialize` makes it again.
    private short[] permutationTable;
    /// OWN: part of this object; released with it, in `reset`, or when `initialize` makes it again.
    private double[] rTable;
    private final LookUpTableSine sineLookUpTable;
    private final LookUpTableChecksum16 checksumLookUpTable;
    /// BORROW: counters of the caller, or null; must outlive this object.
    private SolidTextureStatistics solidTextureStatisticsRef;

    public ProceduralNoise()
    {
        this(null);
    }

    /// BORROW: `inSolidTextureStatisticsRef`: counters of the caller, or null; must outlive the
    /// noise that keeps them.
    public ProceduralNoise(SolidTextureStatistics inSolidTextureStatisticsRef)
    {
        permutationTable = null;
        rTable = null;
        sineLookUpTable = new LookUpTableSine(11);
        checksumLookUpTable = new LookUpTableChecksum16();
        solidTextureStatisticsRef = inSolidTextureStatisticsRef;
    }

    /**
    Leaves the noise as a new one, without tables until `initialize`, so that
    the objects that refer to it stay valid.
    */
    /// BORROW: `inSolidTextureStatisticsRef`: counters of the caller, or null; must outlive the
    /// noise that keeps them.
    public void reset(SolidTextureStatistics inSolidTextureStatisticsRef)
    {
        permutationTable = null;
        rTable = null;
        solidTextureStatisticsRef = inSolidTextureStatisticsRef;
    }

    public void initialize()
    {
        initRTable();
    }

    public double sCurve(double a)
    {
        return a * a * (3.0 - 2.0 * a);
    }

    public double cycloidal(double value)
    {
        if ( value >= 0.0 ) {
            return sineLookUpTable.eval(value - Math.floor(value));
        }
        return 0.0 - sineLookUpTable.eval(0.0 - (value + Math.floor(0.0 - value)));
    }

    public double triangleWave(double value)
    {
        double offset;
        if ( value >= 0.0 ) {
            offset = value - Math.floor(value);
        }
        else {
            double temp1 = -1.0 - Math.floor(Math.abs(value));
            offset = value - temp1;
        }
        if ( offset >= 0.5 ) {
            return 2.0 * (1.0 - offset);
        }
        return 2.0 * offset;
    }

    public double noise(double x, double y, double z)
    {
        ensureInitialized();
        if ( solidTextureStatisticsRef != null ) {
            solidTextureStatisticsRef.setCallsToNoise(solidTextureStatisticsRef.getCallsToNoise() + 1);
        }

        Lattice l = setupLattice(x, y, z);
        double sum;
        short m;

        m = (short)(hash3d(l.getLowerCellX(), l.getLowerCellY(), l.getLowerCellZ()) & 0xff);
        sum = incrSum(m, l.getLowerWeightX() * l.getLowerWeightY() * l.getLowerWeightZ(), l.getX() - l.getLowerCellX(), l.getY() - l.getLowerCellY(), l.getZ() - l.getLowerCellZ());
        m = (short)(hash3d(l.getUpperCellX(), l.getLowerCellY(), l.getLowerCellZ()) & 0xff);
        sum += incrSum(m, l.getUpperWeightX() * l.getLowerWeightY() * l.getLowerWeightZ(), l.getX() - l.getUpperCellX(), l.getY() - l.getLowerCellY(), l.getZ() - l.getLowerCellZ());
        m = (short)(hash3d(l.getLowerCellX(), l.getUpperCellY(), l.getLowerCellZ()) & 0xff);
        sum += incrSum(m, l.getLowerWeightX() * l.getUpperWeightY() * l.getLowerWeightZ(), l.getX() - l.getLowerCellX(), l.getY() - l.getUpperCellY(), l.getZ() - l.getLowerCellZ());
        m = (short)(hash3d(l.getUpperCellX(), l.getUpperCellY(), l.getLowerCellZ()) & 0xff);
        sum += incrSum(m, l.getUpperWeightX() * l.getUpperWeightY() * l.getLowerWeightZ(), l.getX() - l.getUpperCellX(), l.getY() - l.getUpperCellY(), l.getZ() - l.getLowerCellZ());
        m = (short)(hash3d(l.getLowerCellX(), l.getLowerCellY(), l.getUpperCellZ()) & 0xff);
        sum += incrSum(m, l.getLowerWeightX() * l.getLowerWeightY() * l.getUpperWeightZ(), l.getX() - l.getLowerCellX(), l.getY() - l.getLowerCellY(), l.getZ() - l.getUpperCellZ());
        m = (short)(hash3d(l.getUpperCellX(), l.getLowerCellY(), l.getUpperCellZ()) & 0xff);
        sum += incrSum(m, l.getUpperWeightX() * l.getLowerWeightY() * l.getUpperWeightZ(), l.getX() - l.getUpperCellX(), l.getY() - l.getLowerCellY(), l.getZ() - l.getUpperCellZ());
        m = (short)(hash3d(l.getLowerCellX(), l.getUpperCellY(), l.getUpperCellZ()) & 0xff);
        sum += incrSum(m, l.getLowerWeightX() * l.getUpperWeightY() * l.getUpperWeightZ(), l.getX() - l.getLowerCellX(), l.getY() - l.getUpperCellY(), l.getZ() - l.getUpperCellZ());
        m = (short)(hash3d(l.getUpperCellX(), l.getUpperCellY(), l.getUpperCellZ()) & 0xff);
        sum += incrSum(m, l.getUpperWeightX() * l.getUpperWeightY() * l.getUpperWeightZ(), l.getX() - l.getUpperCellX(), l.getY() - l.getUpperCellY(), l.getZ() - l.getUpperCellZ());

        sum += 0.5;
        if ( sum < 0.0 ) sum = 0.0;
        if ( sum > 1.0 ) sum = 1.0;
        return sum;
    }

    public Vector3Dd differentialNoise(double x, double y, double z)
    {
        ensureInitialized();
        if ( solidTextureStatisticsRef != null ) {
            solidTextureStatisticsRef.setCallsToDNoise(solidTextureStatisticsRef.getCallsToDNoise() + 1);
        }

        Lattice l = setupLattice(x, y, z);
        double px = l.getX() - l.getLowerCellX();
        double py = l.getY() - l.getLowerCellY();
        double pz = l.getZ() - l.getLowerCellZ();
        double s = l.getLowerWeightX() * l.getLowerWeightY() * l.getLowerWeightZ();
        short m = (short)(hash3d(l.getLowerCellX(), l.getLowerCellY(), l.getLowerCellZ()) & 0xff);
        double rx = incrSum(m, s, px, py, pz);
        double ry = incrSum(m + 4, s, px, py, pz);
        double rz = incrSum(m + 8, s, px, py, pz);

        m = (short)(hash3d(l.getUpperCellX(), l.getLowerCellY(), l.getLowerCellZ()) & 0xff);
        px = l.getX() - l.getUpperCellX();
        s = l.getUpperWeightX() * l.getLowerWeightY() * l.getLowerWeightZ();
        rx += incrSum(m, s, px, py, pz);
        ry += incrSum(m + 4, s, px, py, pz);
        rz += incrSum(m + 8, s, px, py, pz);

        m = (short)(hash3d(l.getUpperCellX(), l.getUpperCellY(), l.getLowerCellZ()) & 0xff);
        py = l.getY() - l.getUpperCellY();
        s = l.getUpperWeightX() * l.getUpperWeightY() * l.getLowerWeightZ();
        rx += incrSum(m, s, px, py, pz);
        ry += incrSum(m + 4, s, px, py, pz);
        rz += incrSum(m + 8, s, px, py, pz);

        m = (short)(hash3d(l.getLowerCellX(), l.getUpperCellY(), l.getLowerCellZ()) & 0xff);
        px = l.getX() - l.getLowerCellX();
        s = l.getLowerWeightX() * l.getUpperWeightY() * l.getLowerWeightZ();
        rx += incrSum(m, s, px, py, pz);
        ry += incrSum(m + 4, s, px, py, pz);
        rz += incrSum(m + 8, s, px, py, pz);

        m = (short)(hash3d(l.getLowerCellX(), l.getUpperCellY(), l.getUpperCellZ()) & 0xff);
        pz = l.getZ() - l.getUpperCellZ();
        s = l.getLowerWeightX() * l.getUpperWeightY() * l.getUpperWeightZ();
        rx += incrSum(m, s, px, py, pz);
        ry += incrSum(m + 4, s, px, py, pz);
        rz += incrSum(m + 8, s, px, py, pz);

        m = (short)(hash3d(l.getUpperCellX(), l.getUpperCellY(), l.getUpperCellZ()) & 0xff);
        px = l.getX() - l.getUpperCellX();
        s = l.getUpperWeightX() * l.getUpperWeightY() * l.getUpperWeightZ();
        rx += incrSum(m, s, px, py, pz);
        ry += incrSum(m + 4, s, px, py, pz);
        rz += incrSum(m + 8, s, px, py, pz);

        m = (short)(hash3d(l.getUpperCellX(), l.getLowerCellY(), l.getUpperCellZ()) & 0xff);
        py = l.getY() - l.getLowerCellY();
        s = l.getUpperWeightX() * l.getLowerWeightY() * l.getUpperWeightZ();
        rx += incrSum(m, s, px, py, pz);
        ry += incrSum(m + 4, s, px, py, pz);
        rz += incrSum(m + 8, s, px, py, pz);

        m = (short)(hash3d(l.getLowerCellX(), l.getLowerCellY(), l.getUpperCellZ()) & 0xff);
        px = l.getX() - l.getLowerCellX();
        s = l.getLowerWeightX() * l.getLowerWeightY() * l.getUpperWeightZ();
        rx += incrSum(m, s, px, py, pz);
        ry += incrSum(m + 4, s, px, py, pz);
        rz += incrSum(m + 8, s, px, py, pz);

        return new Vector3Dd(rx, ry, rz);
    }

    /// BORROW: `resultRef`: valid during the call.
    public void differentialNoise(Vector3Dd[] resultRef, double x, double y, double z)
    {
        resultRef[0] = differentialNoise(x, y, z);
    }

    public double turbulence(double x, double y, double z, int octaves)
    {
        double t = 0.0;
        for ( int i = 0; i < octaves; i++ ) {
            double scale = Math.pow(0.5, i);
            t += fabsInline(noise(x / scale, y / scale, z / scale)) * scale;
        }
        return t;
    }

    public Vector3Dd differentialTurbulence(double x, double y, double z, int octaves)
    {
        double rx = 0.0;
        double ry = 0.0;
        double rz = 0.0;
        for ( int i = 0; i < octaves; i++ ) {
            double scale = Math.pow(0.5, i);
            Vector3Dd value = differentialNoise(x / scale, y / scale, z / scale);
            rx += value.x() * scale;
            ry += value.y() * scale;
            rz += value.z() * scale;
        }
        return new Vector3Dd(rx, ry, rz);
    }

    /// BORROW: `resultRef`: valid during the call.
    public void differentialTurbulence(Vector3Dd[] resultRef, double x, double y, double z,
                                       int octaves)
    {
        resultRef[0] = differentialTurbulence(x, y, z, octaves);
    }

    /// BORROW (return): table of this object; valid while it lives.
    public short[] hashTable()
    {
        return permutationTable;
    }

    public LookUpTableChecksum16 checksumTable()
    {
        return checksumLookUpTable;
    }

    private void ensureInitialized()
    {
        if ( permutationTable == null || rTable == null ) {
            initialize();
        }
    }

    private void initTextureTable()
    {
        CRandom random = new CRandom(0L);
        permutationTable = new short[4096];
        for ( int i = 0; i < 4096; i++ ) {
            permutationTable[i] = (short)i;
        }
        for ( int i = 4095; i >= 0; i-- ) {
            int j = random.next() % 4096;
            short temp = permutationTable[i];
            permutationTable[i] = permutationTable[j];
            permutationTable[j] = temp;
        }
    }

    private void initRTable()
    {
        initTextureTable();
        rTable = new double[MAXSIZE];
        for ( int i = 0; i < MAXSIZE; i++ ) {
            rTable[i] = (checksumVector(new Vector3Dd(i, i, i)) & 0xffff) * REAL_SCALE - 1.0;
        }
    }

    private int checksumVector(Vector3Dd v)
    {
        Vector3Dd scaled = new Vector3Dd(v.x() * 0.12345, v.y() * 0.12345, v.z() * 0.12345);
        ByteBuffer buffer = ByteBuffer.allocate(24).order(ByteOrder.LITTLE_ENDIAN);
        buffer.putDouble(scaled.x());
        buffer.putDouble(scaled.y());
        buffer.putDouble(scaled.z());
        return checksumLookUpTable.eval(buffer.array(), 24);
    }

    private short hash3d(long a, long b, long c)
    {
        int i0 = (int)(a & 0xfffL);
        int i1 = (permutationTable[i0] ^ (int)(b & 0xfffL)) & 0xfff;
        int i2 = (permutationTable[i1] ^ (int)(c & 0xfffL)) & 0xfff;
        return permutationTable[i2];
    }

    private double incrSum(int m, double s, double x, double y, double z)
    {
        return s * (rTable[m] * 0.5 + rTable[m + 1] * x + rTable[m + 2] * y + rTable[m + 3] * z);
    }

    private Lattice setupLattice(double x, double y, double z)
    {
        Lattice l = new Lattice();
        l.setX(x - MIN_X);
        l.setY(y - MIN_Y);
        l.setZ(z - MIN_Z);
        l.setLowerCellX((long)l.getX());
        l.setLowerCellY((long)l.getY());
        l.setLowerCellZ((long)l.getZ());
        l.setUpperCellX(l.getLowerCellX() + 1);
        l.setUpperCellY(l.getLowerCellY() + 1);
        l.setUpperCellZ(l.getLowerCellZ() + 1);
        l.setUpperWeightX(sCurve(l.getX() - l.getLowerCellX()));
        l.setUpperWeightY(sCurve(l.getY() - l.getLowerCellY()));
        l.setUpperWeightZ(sCurve(l.getZ() - l.getLowerCellZ()));
        l.setLowerWeightX(1.0 - l.getUpperWeightX());
        l.setLowerWeightY(1.0 - l.getUpperWeightY());
        l.setLowerWeightZ(1.0 - l.getUpperWeightZ());
        return l;
    }

    private static double fabsInline(double x)
    {
        return x < 0.0 ? 0.0 - x : x;
    }

    private static final class Lattice
    {
        private double x;
        private double y;
        private double z;
        private long lowerCellX;
        private long lowerCellY;
        private long lowerCellZ;
        private long upperCellX;
        private long upperCellY;
        private long upperCellZ;
        private double upperWeightX;
        private double upperWeightY;
        private double upperWeightZ;
        private double lowerWeightX;
        private double lowerWeightY;
        private double lowerWeightZ;

        double getX()
        {
            return x;
        }

        void setX(double x)
        {
            this.x = x;
        }

        double getY()
        {
            return y;
        }

        void setY(double y)
        {
            this.y = y;
        }

        double getZ()
        {
            return z;
        }

        void setZ(double z)
        {
            this.z = z;
        }

        long getLowerCellX()
        {
            return lowerCellX;
        }

        void setLowerCellX(long lowerCellX)
        {
            this.lowerCellX = lowerCellX;
        }

        long getLowerCellY()
        {
            return lowerCellY;
        }

        void setLowerCellY(long lowerCellY)
        {
            this.lowerCellY = lowerCellY;
        }

        long getLowerCellZ()
        {
            return lowerCellZ;
        }

        void setLowerCellZ(long lowerCellZ)
        {
            this.lowerCellZ = lowerCellZ;
        }

        long getUpperCellX()
        {
            return upperCellX;
        }

        void setUpperCellX(long upperCellX)
        {
            this.upperCellX = upperCellX;
        }

        long getUpperCellY()
        {
            return upperCellY;
        }

        void setUpperCellY(long upperCellY)
        {
            this.upperCellY = upperCellY;
        }

        long getUpperCellZ()
        {
            return upperCellZ;
        }

        void setUpperCellZ(long upperCellZ)
        {
            this.upperCellZ = upperCellZ;
        }

        double getUpperWeightX()
        {
            return upperWeightX;
        }

        void setUpperWeightX(double upperWeightX)
        {
            this.upperWeightX = upperWeightX;
        }

        double getUpperWeightY()
        {
            return upperWeightY;
        }

        void setUpperWeightY(double upperWeightY)
        {
            this.upperWeightY = upperWeightY;
        }

        double getUpperWeightZ()
        {
            return upperWeightZ;
        }

        void setUpperWeightZ(double upperWeightZ)
        {
            this.upperWeightZ = upperWeightZ;
        }

        double getLowerWeightX()
        {
            return lowerWeightX;
        }

        void setLowerWeightX(double lowerWeightX)
        {
            this.lowerWeightX = lowerWeightX;
        }

        double getLowerWeightY()
        {
            return lowerWeightY;
        }

        void setLowerWeightY(double lowerWeightY)
        {
            this.lowerWeightY = lowerWeightY;
        }

        double getLowerWeightZ()
        {
            return lowerWeightZ;
        }

        void setLowerWeightZ(double lowerWeightZ)
        {
            this.lowerWeightZ = lowerWeightZ;
        }
    }

    private static final class CRandom
    {
        private long state;

        CRandom(long seed)
        {
            state = seed & 0x7fffffffL;
        }

        int next()
        {
            state = (state * 1103515245L + 12345L) & 0x7fffffffL;
            return (int)((state >>> 16) & 0x7fffL);
        }
    }
}
