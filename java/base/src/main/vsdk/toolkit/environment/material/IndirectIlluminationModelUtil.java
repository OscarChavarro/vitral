package vsdk.toolkit.environment.material;

/**
C++ declares it in `IndirectIlluminationModel.h` and defines it in
`IndirectIlluminationModel.cpp`.
*/
public final class IndirectIlluminationModelUtil {
    public static final int COUNT = 1;
    /** The bits of no scheme */
    public static final int NONE = 0;
    /** The bits of the default configuration: the constant ambient term */
    public static final int DEFAULT_MODELS = 1;

    private IndirectIlluminationModelUtil()
    {
    }

    public static IndirectIlluminationModel fromCode(int code)
    {
        switch ( code ) {
          case 0: return IndirectIlluminationModel.CONSTANT_AMBIENT;
          default: return IndirectIlluminationModel.CONSTANT_AMBIENT;
        }
    }

    /** @return the bit of `value` in a set of schemes */
    public static int bit(IndirectIlluminationModel value)
    {
        return 1 << value.ordinal();
    }

    /** Short name used by command lines and GLSL modules: "constantAmbient" */
    public static String name(IndirectIlluminationModel value)
    {
        switch ( value ) {
          case CONSTANT_AMBIENT: return "constantAmbient";
          default: return "constantAmbient";
        }
    }

    /**
    Inverse of `name`; false when the name is unknown.
    @param name name to parse
    @param outValue C++ reference output parameter: `outValue[0]` receives
    the scheme
    @return true when the name is known
    */
    public static boolean fromName(String name, IndirectIlluminationModel[] outValue)
    {
        if ( name == null ) {
            return false;
        }
        for ( int i = 0; i < COUNT; i++ ) {
            IndirectIlluminationModel candidate = fromCode(i);
            if ( name.equals(IndirectIlluminationModelUtil.name(candidate)) ) {
                outValue[0] = candidate;
                return true;
            }
        }
        return false;
    }
}
