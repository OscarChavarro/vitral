#ifndef __SKETCHPAD_COMMAND__
#define __SKETCHPAD_COMMAND__

/**
A command that scripts and agents can give, as a row of the table of
`SketchpadCommandInterpreter`.
*/
struct SketchpadCommand {
    enum Effect {
        QUERY = 0,
        /** Changes how the drawing is seen */
        VIEW,
        /** Changes the drawing; not possible while a demo plays */
        EDIT,
        /** As `EDIT`, and something may be lost */
        DESTRUCTIVE,
        /** Changes the library, not the drawing */
        STORE,
        STORE_DESTRUCTIVE,
        /** Controls the demo */
        DEMO
    };

    /// BORROW: string constant; never deleted.
    const char *nameRef;
    Effect effect;
    /// BORROW: string constant; never deleted.
    const char *descriptionRef;
    /** Fields of the JSON Schema of the arguments, separated by commas */
    /// BORROW: string constant; never deleted.
    const char *propertiesRef;
    /** Names of the obligatory ones, as a JSON array; empty for none */
    /// BORROW: string constant; never deleted.
    const char *requiredRef;
};

#endif
