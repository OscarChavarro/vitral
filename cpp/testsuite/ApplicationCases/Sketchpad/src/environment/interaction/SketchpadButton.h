#ifndef __SKETCHPAD_BUTTON__
#define __SKETCHPAD_BUTTON__

/**
The push buttons of the panel. `getName` is the word for scripts and tools,
`getKey` the key of the keyboard and `getLabel` what the panel shows.
*/
class SketchpadButton {
  public:
    enum Value {
        DRAW = 0,
        CIRCLE_CENTER,
        MOVE,
        STOP,
        DELETE_ENTITY,
        INSTANCE,
        COPY_1,
        COPY_2,
        COPY_3,
        COPY_4,
        CONSTRAINT,
        HORV,
        TIE,
        DESIGNATE,
        FIX,
        UNFIX,
        CHANGE_INSTANCE,
        DISMEMBER,
        TEXT,
        NUMBER,
        HOLD,
        GARBAGE,
        SNAPSHOT,
        TRANSPARENT,
        COUNT
    };

    static const char *getName(int button)
    {
        static const char *const NAMES[] = {"draw", "circle_center", "move", "stop", "delete", "instance", "copy_1",
            "copy_2", "copy_3", "copy_4", "constraint", "horv", "tie", "designate", "fix", "unfix",
            "change_instance", "dismember", "text", "number", "hold", "garbage", "snapshot", "transparent"};
        return NAMES[button];
    }
    static const char *getLabel(int button)
    {
        static const char *const LABELS[] = {"DRAW", "CIRCLE CENTER", "MOVE", "STOP", "DELETE", "INSTANCE",
            "COPY 1", "COPY 2", "COPY 3", "COPY 4", "CONSTRAINT", "HORV", "TIE", "DESIGNATE", "FIX", "UNFIX",
            "CHANGE INST", "DISMEMBER", "TEXT", "NUMBER", "HOLD", "GARBAGE", "SNAPSHOT", "TRANSPARENT"};
        return LABELS[button];
    }
    static char getKey(int button)
    {
        static const char KEYS[] = "dcmsxi1234khtgfueb\"nojwv";
        return KEYS[button];
    }
    /** @return the button of a key, or -1 */
    static int findKey(char key)
    {
        for ( int i = 0; i < COUNT; i++ ) {
            if ( getKey(i) == key ) {
                return i;
            }
        }
        return -1;
    }
    /** @return the button with that name, or -1 */
    /// BORROW: `nameRef`: valid during the call; never deleted here.
    static int find(const char *nameRef)
    {
        for ( int i = 0; i < COUNT; i++ ) {
            const char *candidateRef = getName(i);
            int j = 0;
            while ( candidateRef[j] != '\0' && candidateRef[j] == nameRef[j] ) {
                j++;
            }
            if ( candidateRef[j] == nameRef[j] ) {
                return i;
            }
        }
        return -1;
    }
    /** @return true if it acts on the place where the pen is */
    static bool isPointing(int button)
    {
        return button != STOP && button != HOLD && button != SNAPSHOT;
    }
};

#endif
