package vsdk.toolkit.io.xml;

import vsdk.toolkit.io.FilePersistenceElement;

/**
A parameter of an `XmlNode`: the name of an attribute and its value, which is
null when the attribute has none.
*/
public class XmlNodeParam extends FilePersistenceElement
{
    public String param;
    public String value;

    public XmlNodeParam(String param)
    {
        this.param = param;
        value = null;
    }
}
