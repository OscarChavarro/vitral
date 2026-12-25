package vsdk.toolkit.io.xml;

import vsdk.toolkit.io.FilePersistenceElement;

/**
A parameter of an `XmlNode`: the name of an attribute and its value, which is
null when the attribute has none.
*/
public class XmlNodeParam extends FilePersistenceElement
{
    private String param;
    private String value;

    public XmlNodeParam(String param)
    {
        this.param = param;
        value = null;
    }

    public String getParam()
    {
        return param;
    }

    public String getValue()
    {
        return value;
    }

    public void setValue(String value)
    {
        this.value = value;
    }
}
