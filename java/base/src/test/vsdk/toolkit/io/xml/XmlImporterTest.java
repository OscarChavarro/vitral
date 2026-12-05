package vsdk.toolkit.io.xml;

import java.nio.charset.StandardCharsets;
import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

/**
Lines of XML code split into the nodes of their tags and of the texts between
them, and the nodes themselves.
*/
class XmlImporterTest
{
    private static String described(ArrayList<XmlNode> nodes)
    {
        StringBuilder text = new StringBuilder();
        for ( XmlNode node : nodes ) {
            text.append("[").append(node).append(node.isClosed() ? " /" : "")
                .append(" @").append(node.getSourceStart()).append("-")
                .append(node.getSourceEnd()).append("]");
        }
        return text.toString();
    }

    @Test
    void given_lineWithTagsAndTexts_when_importing_then_givesTheirNodesInOrder()
    {
        // 1. Arrange
        String line = "<scene name=\"a b\" id='7'>text <br/><img src=x.png " +
            "alt=\"1 > 0\" hidden />done</scene>";

        // Action
        ArrayList<XmlNode> nodes = new XmlImporter().importFromLine(line);

        // Assert
        assertThat(described(nodes)).isEqualTo(
            "[scene: name=a b, id=7 @0-24]" +
            "[_NOTAG_: content=text  @25-29]" +
            "[br / @30-34]" +
            "[img: src=x.png, alt=1 > 0, hidden / @35-70]" +
            "[_NOTAG_: content=done @71-74]" +
            "[/scene @75-82]");
        assertThat(nodes.get(0).getValueByParam("name")).isEqualTo("a b");
        assertThat(nodes.get(3).value("alt")).isEqualTo("1 > 0");
        assertThat(nodes.get(3).value("hidden")).isNull();
        assertThat(nodes.get(3).value("width")).isNull();
    }

    @Test
    void given_blanksCommentsAndAFinalText_when_importing_then_keepsThemAsTextNodes()
    {
        // 1. Arrange
        String line = " \t<!-- a > b --><a\tb = \"x\"\n>tail";

        // Action
        ArrayList<XmlNode> nodes = new XmlImporter().importFromLine(line);

        // Assert
        assertThat(described(nodes)).isEqualTo(
            "[_NOTAG_: content= \t @0-1]" +
            "[_NOTAG_: content=<!-- a > b --> @2-15]" +
            "[a: b=x @16-27]" +
            "[_NOTAG_: content=tail @28-31]");
        assertThat(nodes.get(0).isEmpty()).isTrue();
        assertThat(nodes.get(1).isEmpty()).isFalse();
        assertThat(nodes.get(2).isEmpty()).isFalse();
        assertThat(nodes.get(3).isEmpty()).isFalse();
    }

    @Test
    void given_utf8Texts_when_importing_then_decodesThemAndCountsBytes()
    {
        // 1. Arrange
        String line = "<a t=\"ñ€😀\">año €";
        byte[] bytes = line.getBytes(StandardCharsets.UTF_8);

        // Action
        ArrayList<XmlNode> nodes = new XmlImporter().importFromByteArray(bytes);

        // Assert
        assertThat(nodes).hasSize(2);
        assertThat(nodes.get(0).value("t")).isEqualTo("ñ€😀");
        assertThat(nodes.get(0).getSourceEnd()).isEqualTo(16);
        assertThat(nodes.get(1).value(XmlNode.CONTENT_PARAM)).isEqualTo("año €");
        assertThat(nodes.get(1).getSourceEnd()).isEqualTo(bytes.length - 1);
    }

    @Test
    void given_unendedAndEmptyTags_when_importing_then_givesNodesUpToTheirEnd()
    {
        // 1. Arrange
        XmlImporter importer = new XmlImporter();

        // Action
        String unended = described(importer.importFromLine("<a b=\"x y"));
        String unquoted = described(importer.importFromLine("<a \"x\" =y b=>"));
        String empty = described(importer.importFromLine("<></><"));
        String comment = described(importer.importFromLine("x<!-- y"));
        String nothing = described(importer.importFromLine(""));

        // Assert
        assertThat(unended).isEqualTo("[a: b=x y @0-8]");
        assertThat(unquoted).isEqualTo("[a: b @0-12]");
        assertThat(empty).isEqualTo("[ @0-1][/ @2-4][ @5-5]");
        assertThat(comment).isEqualTo(
            "[_NOTAG_: content=x @0-0][_NOTAG_: content=<!-- y @1-6]");
        assertThat(nothing).isEmpty();
    }

    @Test
    void given_nodes_when_changingThem_then_keepTheirParameters()
    {
        // 1. Arrange
        XmlNode tag = new XmlNode("a");
        XmlNode text = new XmlNode(XmlNode.NOTAG_NAME, null);
        XmlNode bare = new XmlNode(XmlNode.NOTAG_NAME);
        XmlNode twice = new XmlNode(XmlNode.NOTAG_NAME, " ");

        // Action
        tag.addString("ignored");
        tag.addIdentifier("b");
        tag.addIdentifier("c");
        tag.addString("");
        tag.addString("3");
        tag.setName("d");
        tag.setClosed(true);
        twice.addIdentifier("e");

        // Assert
        assertThat(tag.toString()).isEqualTo("d: b, c=3");
        assertThat(tag.isClosed()).isTrue();
        assertThat(tag.getValueByParam("b")).isNull();
        assertThat(tag.isEmpty()).isFalse();
        assertThat(text.isEmpty()).isTrue();
        assertThat(text.toString()).isEqualTo("_NOTAG_: content");
        assertThat(bare.isEmpty()).isFalse();
        assertThat(bare.toString()).isEqualTo("_NOTAG_");
        assertThat(twice.isEmpty()).isFalse();
    }
}
