package vsdk.toolkit.io.xml;

import java.util.ArrayList;

import vsdk.toolkit.io.FilePersistenceElement;

/**
A segment of a line of XML code, as `XmlImporter` gives it: a tag, with its
name and its attributes as parameters, or a text out of the tags (white space
or comments included), named `NOTAG_NAME`, with its text as the value of its
only parameter, `CONTENT_PARAM`. The source start and end are the positions of
its first and last bytes in the line.
*/
public class XmlNode extends FilePersistenceElement
{
    public static final String NOTAG_NAME = "_NOTAG_";
    public static final String CONTENT_PARAM = "content";

    private String name;
    private final ArrayList<XmlNodeParam> params;
    private int sourceStart;
    private int sourceEnd;
    private boolean closed;
    private XmlNodeParam currentParam;

    /**
    A segment with a content parameter, as the ones out of the tags.
    */
    public XmlNode(String name, String content)
    {
        this(name);
        XmlNodeParam p = new XmlNodeParam(CONTENT_PARAM);
        p.setValue(content);
        params.add(p);
    }

    public XmlNode(String name)
    {
        this.name = name;
        params = new ArrayList<XmlNodeParam>();
        currentParam = null;
        sourceStart = 0;
        sourceEnd = 0;
        closed = false;
    }

    /**
    @return true for a tag that ends with "/>"
    */
    public boolean isClosed()
    {
        return closed;
    }

    public void setClosed(boolean c)
    {
        closed = c;
    }

    /**
    @return true for a segment out of the tags whose content has only blanks
    (spaces, tabs and line ends) or is empty
    */
    public boolean isEmpty()
    {
        if ( !name.equals(NOTAG_NAME) || params.size() != 1 ||
             !params.get(0).getParam().equals(CONTENT_PARAM) ) {
            return false;
        }
        String content = params.get(0).getValue();
        if ( content == null ) {
            return true;
        }
        for ( int i = 0; i < content.length(); i++ ) {
            if ( " \t\r\n".indexOf(content.charAt(i)) < 0 ) {
                return false;
            }
        }
        return true;
    }

    /**
    Adds a parameter without value, which `addString` gives one.
    */
    public void addIdentifier(String val)
    {
        currentParam = new XmlNodeParam(val);
        params.add(currentParam);
    }

    /**
    Sets the value of the last parameter added by `addIdentifier`, if any.
    */
    public void addString(String val)
    {
        if ( currentParam != null ) {
            currentParam.setValue(val);
        }
    }

    /**
    @return the value of the first parameter with the name, or null if there
    is none or it has no value
    */
    public String getValueByParam(String key)
    {
        for ( XmlNodeParam p : params ) {
            if ( p.getParam().equals(key) ) {
                return p.getValue();
            }
        }
        return null;
    }

    /**
    The same as `getValueByParam`.
    */
    public String value(String param)
    {
        return getValueByParam(param);
    }

    /**
    @return the name, and the parameters as "name: p1=v1, p2", without the
    values that are null or empty
    */
    @Override
    public String toString()
    {
        StringBuilder msg = new StringBuilder(getName());
        for ( int i = 0; i < params.size(); i++ ) {
            msg.append(i == 0 ? ": " : ", ");
            msg.append(params.get(i).getParam());
            String val = params.get(i).getValue();
            if ( val != null && !val.isEmpty() ) {
                msg.append("=").append(val);
            }
        }
        return msg.toString();
    }

    public String getName()
    {
        return name;
    }

    public void setName(String name)
    {
        this.name = name;
    }

    public int getSourceStart()
    {
        return sourceStart;
    }

    public void setSourceStart(int sourceStart)
    {
        this.sourceStart = sourceStart;
    }

    public int getSourceEnd()
    {
        return sourceEnd;
    }

    public void setSourceEnd(int sourceEnd)
    {
        this.sourceEnd = sourceEnd;
    }
}
