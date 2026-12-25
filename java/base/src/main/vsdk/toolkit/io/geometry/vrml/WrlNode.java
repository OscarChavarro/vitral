package vsdk.toolkit.io.geometry.vrml;

import java.util.ArrayList;

/**
A node of a VRML document: its type, the name `DEF` gave it (if any), and
the fields written in its body, in order. Fields not written take the
default of the declaration (`getValue`). A Script node also has its own
interface declarations; any node body may hold PROTO and ROUTE statements
(VRML 97, A.3), kept in order. A node can be the child of several parents
(`USE`): it belongs to the `WrlDocument`, which deletes it.
*/
public class WrlNode {
    /// BORROW: built-in type, or the type inside a `WrlPrototype`, which must outlive this node.
    private WrlNodeType typeRef;

    private String defName;

    private ArrayList<WrlNodeField> fields;

    private ArrayList<WrlFieldDeclaration> interfaceDeclarations;

    private ArrayList<WrlStatement> statements;

    private int line;

    /// BORROW: `inTypeRef`: built-in type, or the type inside a `WrlPrototype`; must outlive this
    /// node.
    public WrlNode(WrlNodeType inTypeRef, String inDefName, ArrayList<WrlNodeField> inFields, ArrayList<WrlFieldDeclaration> inInterfaceDeclarations, ArrayList<WrlStatement> inStatements, int inLine)
    {
        this.typeRef = inTypeRef;
        this.defName = inDefName;
        this.fields = new ArrayList<WrlNodeField>(inFields);
        this.interfaceDeclarations = new ArrayList<WrlFieldDeclaration>(inInterfaceDeclarations);
        this.statements = new ArrayList<WrlStatement>(inStatements);
        this.line = inLine;
        
    }

    /// BORROW (return): built-in type, or the type inside a `WrlPrototype`.
    public WrlNodeType getType()
    {
        return typeRef;
    }

    public String getTypeName()
    {
        return typeRef.getName();
    }

    public boolean hasDefName()
    {
        return !defName.isEmpty();
    }

    public String getDefName()
    {
        return defName;
    }

    /**
    Line of the type name in the file, 0 for a node not read from text
    */
    public int getLine()
    {
        return line;
    }

    public int getFieldCount()
    {
        return (int)(fields.size());
    }

    public WrlNodeField getField(int index)
    {
        return fields.get(index);
    }

    /**
    The field written with that name (the last one, if written twice), or nullptr
    */
    /// BORROW (return): field of this node; valid while it lives; null when not found.
    public WrlNodeField findField(String fieldName)
    {
        for ( int i = fields.size() - 1; i >= 0; i-- ) {
            if ( fields.get(i).getName().equals(fieldName) ) {
                return fields.get(i);
            }
        }
        return null;
    }

    public int getInterfaceDeclarationCount()
    {
        return (int)(interfaceDeclarations.size());
    }

    public WrlFieldDeclaration getInterfaceDeclaration(int index)
    {
        return interfaceDeclarations.get(index);
    }

    public int getStatementCount()
    {
        return (int)(statements.size());
    }

    public WrlStatement getStatement(int index)
    {
        return statements.get(index);
    }

    /**
    The declaration of a field of the type or of the node's own interface
    */
    /// BORROW (return): declaration of the node or its type; valid while they live; null when not
    /// found.
    public WrlFieldDeclaration findDeclaration(String fieldName)
    {
        /// BORROW: result of `WrlNodeType.findDeclaration`, result of `WrlNodeType.findIn`; valid
        /// in this method.
        WrlFieldDeclaration declarationRef = typeRef.findDeclaration(fieldName);
        if ( declarationRef == null ) {
            declarationRef = WrlNodeType.findIn(interfaceDeclarations, fieldName);
        }
        return declarationRef;
    }

    /// BORROW (return): declaration of the node or its type; valid while they live; null when not
    /// found.
    public WrlFieldDeclaration findEventIn(String eventName)
    {
        /// BORROW: result of `WrlNodeType.findEventIn`, result of `WrlNodeType.findEventInIn`;
        /// valid in this method.
        WrlFieldDeclaration declarationRef = typeRef.findEventIn(eventName);
        if ( declarationRef == null ) {
            declarationRef = WrlNodeType.findEventInIn(interfaceDeclarations, eventName);
        }
        return declarationRef;
    }

    /// BORROW (return): declaration of the node or its type; valid while they live; null when not
    /// found.
    public WrlFieldDeclaration findEventOut(String eventName)
    {
        /// BORROW: result of `WrlNodeType.findEventOut`, result of `WrlNodeType.findEventOutIn`;
        /// valid in this method.
        WrlFieldDeclaration declarationRef = typeRef.findEventOut(eventName);
        if ( declarationRef == null ) {
            declarationRef = WrlNodeType.findEventOutIn(interfaceDeclarations, eventName);
        }
        return declarationRef;
    }

    /**
    The value of a field: the one written, or the default of its
    declaration. An unknown value (`isKnown` false) when the field does not
    exist, is `IS`-mapped, or is declared without a value.
    */
    public WrlFieldValue getValue(String fieldName)
    {
        /// BORROW: result of `WrlNode.findField`; valid in this method.
        WrlNodeField fieldRef = findField(fieldName);
        if ( fieldRef != null ) {
            return fieldRef.getValue();
        }
        /// BORROW: result of `WrlNode.findDeclaration`; valid in this method.
        WrlFieldDeclaration declarationRef = findDeclaration(fieldName);
        if ( declarationRef != null && declarationRef.hasValue() && !declarationRef.isMapped() ) {
            return declarationRef.getValue();
        }
        return new WrlFieldValue();
    }
}
