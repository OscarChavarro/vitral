package vsdk.toolkit.io.geometry.vrml;

import java.util.ArrayList;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
Collects the fields of one built-in node, each with the type its
declaration gives, and builds the immutable `WrlNode` at once. Fields
equal to their default are left out when asked. Private to the package:
the exporters use it.
*/
public class _WrlNodeBuilder {
    /// BORROW: built-in type of `WrlBuiltInNodeTypes`, or null; valid until the program ends.
    private WrlNodeType typeRef;

    private String defName;

    private ArrayList<WrlNodeField> fields;

    private boolean omittingDefaults;

    /// BORROW (return): declaration of the built-in type; valid until the program ends; null when
    /// not found.
    private WrlFieldDeclaration declarationOf(String field)
    {
        return typeRef == null ? null : typeRef.findDeclaration(field);
    }

    /**
    @param typeName a built-in node type
    */
    public _WrlNodeBuilder(String typeName, boolean inOmittingDefaults)
    {
        this.typeRef = WrlBuiltInNodeTypes.find(typeName);
        this.defName = new String();
        this.fields = new ArrayList<WrlNodeField>();
        this.omittingDefaults = inOmittingDefaults;
    }

    public void setDefName(String name)
    {
        defName = name;
    }

    /**
    The numbers, strings or nodes of the value, with the declared type of the field
    */
    public void addValue(String field, WrlFieldValue value)
    {
        /// BORROW: result of `_WrlNodeBuilder.declarationOf`; valid in this method.
        WrlFieldDeclaration declarationRef = declarationOf(field);
        if ( declarationRef == null ) {
            return;
        }
        WrlFieldValue typed = new WrlFieldValue();
        if ( value.getNodeCount() > 0 ) {
            ArrayList<WrlNode> nodes = new ArrayList<WrlNode>();
            for ( int i = 0; i < value.getNodeCount(); i++ ) {
                nodes.add(value.getNode(i));
            }
            typed = WrlFieldValue.ofNodes(declarationRef.getType(), nodes);
        } else if ( value.getStringCount() > 0 ) {
            ArrayList<String> strings = new ArrayList<String>();
            for ( int i = 0; i < value.getStringCount(); i++ ) {
                strings.add(value.getString(i));
            }
            typed = WrlFieldValue.ofStrings(declarationRef.getType(), strings);
        } else {
            ArrayList<Double> numbers = new ArrayList<Double>();
            for ( int i = 0; i < value.getNumberCount(); i++ ) {
                numbers.add(value.getNumber(i));
            }
            typed = WrlFieldValue.ofNumbers(declarationRef.getType(), numbers);
        }
        if ( omittingDefaults && declarationRef.hasValue() && declarationRef.getValue().equals(typed) ) {
            return;
        }
        fields.add(new WrlNodeField(String.valueOf(field), typed));
    }

    public void addBoolean(String field, boolean value)
    {
        addValue(field, WrlFieldValue.ofBoolean(value));
    }

    public void addNumber(String field, double value)
    {
        addValue(field, WrlFieldValue.ofNumber(WrlFieldTypeId.WRL_SFFLOAT, value));
    }

    public void addNumbers(String field, ArrayList<Double> numbers)
    {
        addValue(field, WrlFieldValue.ofNumbers(WrlFieldTypeId.WRL_MFFLOAT, numbers));
    }

    /**
    An SFVec3f or an SFColor
    */
    public void addVector(String field, Vector3Dd value)
    {
        ArrayList<Double> numbers = new ArrayList<Double>();
        numbers.add(value.x());
        numbers.add(value.y());
        numbers.add(value.z());
        addNumbers(field, numbers);
    }

    public void addRotation(String field, Vector3Dd axis, double angle)
    {
        ArrayList<Double> numbers = new ArrayList<Double>();
        numbers.add(axis.x());
        numbers.add(axis.y());
        numbers.add(axis.z());
        numbers.add(angle);
        addNumbers(field, numbers);
    }

    /**
    An SFString, or an MFString with one string
    */
    public void addString(String field, String value)
    {
        addValue(field, WrlFieldValue.ofString(value));
    }

    public void addStrings(String field, ArrayList<String> values)
    {
        addValue(field, WrlFieldValue.ofStrings(WrlFieldTypeId.WRL_MFSTRING, values));
    }

    /**
    Nothing for a null node
    */
    /// ARENA: `nodeRef`: node of the `nodes` list; released with the exported document; may be
    /// null.
    public void addNode(String field, WrlNode nodeRef)
    {
        if ( nodeRef != null ) {
            ArrayList<WrlNode> nodes = new ArrayList<WrlNode>();
            nodes.add(nodeRef);
            addValue(field, WrlFieldValue.ofNodes(WrlFieldTypeId.WRL_SFNODE, nodes));
        }
    }

    public void addNodes(String field, ArrayList<WrlNode> nodes)
    {
        if ( nodes.size() > 0 ) {
            addValue(field, WrlFieldValue.ofNodes(WrlFieldTypeId.WRL_MFNODE, nodes));
        }
    }

    /**
    The node, added to the list that owns it
    */
    /// BORROW: `ownerRef`: valid during the call.
    /// ARENA (return): new node of the list given; released by the owner of that list.
    public WrlNode build(ArrayList<WrlNode> ownerRef)
    {
        /// OWN: handed to list `ownerRef`, returned to the caller.
        WrlNode node = new WrlNode(typeRef, defName, fields, new ArrayList<WrlFieldDeclaration>(),
            new ArrayList<WrlStatement>(), 0);
        ownerRef.add(node);
        return node;
    }
}
