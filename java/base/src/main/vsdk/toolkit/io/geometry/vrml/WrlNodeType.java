package vsdk.toolkit.io.geometry.vrml;

import java.util.ArrayList;

/**
A node type: its name and the declarations of its interface. The 54
built-in types come from `WrlBuiltInNodeTypes`; each PROTO and EXTERNPROTO
defines one more, which knows its prototype. The Script type also accepts
interface declarations inside each node (VRML 97, 6.40).
*/
public class WrlNodeType {
    private String name;

    private ArrayList<WrlFieldDeclaration> declarations;

    /// BORROW: the prototype that holds this type as an attribute; null for a built-in type.
    private WrlPrototype prototypeRef;

    private boolean script;

    /// BORROW: `inPrototypeRef`: the prototype that holds this type as an attribute; null for a
    /// built-in type.
    public WrlNodeType(String inName, ArrayList<WrlFieldDeclaration> inDeclarations, WrlPrototype inPrototypeRef, boolean inScript)
    {
        this.name = inName;
        this.declarations = new ArrayList<WrlFieldDeclaration>(inDeclarations);
        this.prototypeRef = inPrototypeRef;
        this.script = inScript;
        
    }

    public String getName()
    {
        return name;
    }

    public int getDeclarationCount()
    {
        return (int)(declarations.size());
    }

    public WrlFieldDeclaration getDeclaration(int index)
    {
        return declarations.get(index);
    }

    /**
    The declaration of that exact name, or nullptr
    */
    /// BORROW (return): declaration of this type; valid while it lives; null when not found.
    public WrlFieldDeclaration findDeclaration(String fieldName)
    {
        return findIn(declarations, fieldName);
    }

    /**
    The declaration that receives the event of that name: an eventIn, or
    an exposedField named `name` or `set_name`; nullptr if there is none
    */
    /// BORROW (return): declaration of this type; valid while it lives; null when not found.
    public WrlFieldDeclaration findEventIn(String eventName)
    {
        return findEventInIn(declarations, eventName);
    }

    /**
    The declaration that sends the event of that name: an eventOut, or an
    exposedField named `name` or `name_changed`; nullptr if there is none
    */
    /// BORROW (return): declaration of this type; valid while it lives; null when not found.
    public WrlFieldDeclaration findEventOut(String eventName)
    {
        return findEventOutIn(declarations, eventName);
    }

    /**
    The PROTO or EXTERNPROTO of a user type; nullptr for a built-in type
    */
    /// BORROW (return): the prototype that holds this type; null for a built-in type.
    public WrlPrototype getPrototype()
    {
        return prototypeRef;
    }

    public boolean isBuiltIn()
    {
        return prototypeRef == null;
    }

    public boolean isScript()
    {
        return script;
    }

    /**
    The same lookups over any list of declarations
    */
    /// BORROW (return): declaration of the list; valid while it lives; null when not found.
    public static WrlFieldDeclaration findIn(ArrayList<WrlFieldDeclaration> list, String fieldName)
    {
        for ( int i = 0; i < list.size(); i++ ) {
            if ( list.get(i).getName().equals(fieldName) ) {
                return list.get(i);
            }
        }
        return null;
    }

    /// BORROW (return): declaration of the list; valid while it lives; null when not found.
    public static WrlFieldDeclaration findEventInIn(ArrayList<WrlFieldDeclaration> list, String eventName)
    {
        /// BORROW: result of `WrlNodeType.findIn`; valid in this method.
        WrlFieldDeclaration declarationRef = findIn(list, eventName);
        if ( declarationRef != null && declarationRef.receivesEvents() ) {
            return declarationRef;
        }
        if ( eventName.startsWith("set_") ) {
            declarationRef = findIn(list, eventName.substring(4));
            if ( declarationRef != null && declarationRef.getAccess() == WrlFieldAccess.WRL_EXPOSED_FIELD ) {
                return declarationRef;
            }
        }
        return null;
    }

    /// BORROW (return): declaration of the list; valid while it lives; null when not found.
    public static WrlFieldDeclaration findEventOutIn(ArrayList<WrlFieldDeclaration> list, String eventName)
    {
        /// BORROW: result of `WrlNodeType.findIn`; valid in this method.
        WrlFieldDeclaration declarationRef = findIn(list, eventName);
        if ( declarationRef != null && declarationRef.sendsEvents() ) {
            return declarationRef;
        }
        String suffix = String.valueOf("_changed");
        if ( eventName.endsWith(suffix) && eventName.length() > suffix.length() ) {
            declarationRef = findIn(list, eventName.substring(0, eventName.length() - suffix.length()));
            if ( declarationRef != null && declarationRef.getAccess() == WrlFieldAccess.WRL_EXPOSED_FIELD ) {
                return declarationRef;
            }
        }
        return null;
    }
}
