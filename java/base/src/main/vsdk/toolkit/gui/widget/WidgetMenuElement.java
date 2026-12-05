package vsdk.toolkit.gui.widget;

public abstract class WidgetMenuElement extends WidgetElement
{

    @Override
    public abstract String toString();
    public abstract String toString(int level);

    /// Two spaces by level, the indentation of the tree printed by `toString`
    protected static String indentation(int level)
    {
        return "  ".repeat(level);
    }

    /**
    Given a Windows32 SDK API / Aquynza style coded name, this method
    generates the simplified name, separating from it its mnemonic and
    accelerator if any.

    For example, if codedName has the value <code>&Open\tCtrl+O</code>, the
    simplified name will be "Open", the mnemonic will be 'O' and the
    accelerator will be "Ctrl+O". This method return its simplified name.
    */
    protected String processSimplifiedName(String codedName)
    {
        if ( codedName == null ) return null;

        String simplifiedName = "";

        int i;
        char c;

        for ( i = 0; i < codedName.length(); i++ ) {
            c = codedName.charAt(i);
            if ( c == '&' ) continue;

            if ( c == '\t' ) {
                break;
            }

            if ( c == '#' ) {
                // Process UNICODE escape sequences...
                int start = i;
                i++;
                int num1=0;
                int num2=0;
                int num3=0;
                int num4;
                int num;
                for ( ; i < codedName.length(); i++ ) {
                    c = codedName.charAt(i);
                    if ( c == '#' ) {
                        simplifiedName = simplifiedName + c;
                        break;
                    }
                    num = Character.digit(c, 16);
                    if ( num < 0 ) {
                        break;
                    }
                    if ( i == start+1 ) {
                        num1 = num;
                    }
                    else if ( i == start+2 ) {
                        num2 = num;
                    }
                    else if ( i == start+3 ) {
                        num3 = num;
                    }
                    else if ( i == start+4 ) {
                        num4 = num;
                        c = (char)(num1 << 12 | num2 << 8 | num3 << 4 | num4);
                        simplifiedName = simplifiedName + c;
                        break;
                    }
                }
            }
            else {
                simplifiedName = simplifiedName + c;
            }
        }

        return simplifiedName;
    }

    /**
    Given a Windows32 SDK API / Aquynza style coded name, this method
    generates the simplified name, separating from it its mnemonic and
    accelerator if any.

    For example, if codedName has the value <code>&Open\tCtrl+O</code>, the
    simplified name will be "Open", the mnemonic will be 'O' and the
    accelerator will be "Ctrl+O". This method return its mnemonic.
    */
    protected char processMnemonic(String codedName)
    {
        if ( codedName == null ) return '\0';

        int i;
        char c;

        for ( i = 0; i < codedName.length()-1; i++ ) {
            c = codedName.charAt(i);
            if ( c == '&' ) {
                i++;
                c = codedName.charAt(i);
                return c;
            }
        }

        return '\0';
    }

    /**
    Given a Windows32 SDK API / Aquynza style coded name, this method
    generates the simplified name, separating from it its mnemonic and
    accelerator if any.

    For example, if codedName has the value <code>Open\tCtrl+O</code>, the
    simplified name will be "Open", the mnemonic will be 'O' and the
    accelerator will be "Ctrl+O". This method return its accelerator,
    or null if it is no accelerator.
    */
    protected String processAccelerator(String codedName)
    {
        if ( codedName == null ) return null;

        String accelerator = "";

        int i;
        char c;

        for ( i = 0; i < codedName.length(); i++ ) {
            c = codedName.charAt(i);
            if ( c == '\t' ) break;
        }

        for ( i++ ;i < codedName.length(); i++ ) {
            c = codedName.charAt(i);
            accelerator = accelerator + c;
        }

        if ( accelerator.length() <= 0 ) return null;

        return accelerator;
    }
}
