import { describe, expect, it } from "vitest";
import { ArrayList } from "java/util/ArrayList.js";
import { XmlImporter } from "vsdk/toolkit/io/xml/XmlImporter.js";
import { XmlNode } from "vsdk/toolkit/io/xml/XmlNode.js";

// Lines of XML code split into the nodes of their tags and of the texts
// between them, and the nodes themselves.

function described(nodes: ArrayList<XmlNode>): string {
    let text = "";
    for (const node of nodes) {
        text +=
            "[" +
            node.toString() +
            (node.isClosed() ? " /" : "") +
            " @" +
            node.getSourceStart() +
            "-" +
            node.getSourceEnd() +
            "]";
    }
    return text;
}

describe("XmlImporterTest", () => {
    it("given_lineWithTagsAndTexts_when_importing_then_givesTheirNodesInOrder", () => {
        // 1. Arrange
        const line = "<scene name=\"a b\" id='7'>text <br/><img src=x.png " + 'alt="1 > 0" hidden />done</scene>';

        // Action
        const nodes = new XmlImporter().importFromLine(line);

        // Assert
        expect(described(nodes)).toBe(
            "[scene: name=a b, id=7 @0-24]" +
                "[_NOTAG_: content=text  @25-29]" +
                "[br / @30-34]" +
                "[img: src=x.png, alt=1 > 0, hidden / @35-70]" +
                "[_NOTAG_: content=done @71-74]" +
                "[/scene @75-82]",
        );
        expect(nodes.get(0).getValueByParam("name")).toBe("a b");
        expect(nodes.get(3).value("alt")).toBe("1 > 0");
        expect(nodes.get(3).value("hidden")).toBeNull();
        expect(nodes.get(3).value("width")).toBeNull();
    });

    it("given_blanksCommentsAndAFinalText_when_importing_then_keepsThemAsTextNodes", () => {
        // 1. Arrange
        const line = ' \t<!-- a > b --><a\tb = "x"\n>tail';

        // Action
        const nodes = new XmlImporter().importFromLine(line);

        // Assert
        expect(described(nodes)).toBe(
            "[_NOTAG_: content= \t @0-1]" +
                "[_NOTAG_: content=<!-- a > b --> @2-15]" +
                "[a: b=x @16-27]" +
                "[_NOTAG_: content=tail @28-31]",
        );
        expect(nodes.get(0).isEmpty()).toBe(true);
        expect(nodes.get(1).isEmpty()).toBe(false);
        expect(nodes.get(2).isEmpty()).toBe(false);
        expect(nodes.get(3).isEmpty()).toBe(false);
    });

    it("given_utf8Texts_when_importing_then_decodesThemAndCountsBytes", () => {
        // 1. Arrange
        const line = '<a t="ñ€😀">año €';
        const bytes = new TextEncoder().encode(line);

        // Action
        const nodes = new XmlImporter().importFromByteArray(bytes);

        // Assert
        expect(nodes.size()).toBe(2);
        expect(nodes.get(0).value("t")).toBe("ñ€😀");
        expect(nodes.get(0).getSourceEnd()).toBe(16);
        expect(nodes.get(1).value(XmlNode.CONTENT_PARAM)).toBe("año €");
        expect(nodes.get(1).getSourceEnd()).toBe(bytes.length - 1);
    });

    it("given_unendedAndEmptyTags_when_importing_then_givesNodesUpToTheirEnd", () => {
        // 1. Arrange
        const importer = new XmlImporter();

        // Action
        const unended = described(importer.importFromLine('<a b="x y'));
        const unquoted = described(importer.importFromLine('<a "x" =y b=>'));
        const empty = described(importer.importFromLine("<></><"));
        const comment = described(importer.importFromLine("x<!-- y"));
        const nothing = described(importer.importFromLine(""));

        // Assert
        expect(unended).toBe("[a: b=x y @0-8]");
        expect(unquoted).toBe("[a: b @0-12]");
        expect(empty).toBe("[ @0-1][/ @2-4][ @5-5]");
        expect(comment).toBe("[_NOTAG_: content=x @0-0][_NOTAG_: content=<!-- y @1-6]");
        expect(nothing).toBe("");
    });

    it("given_nodes_when_changingThem_then_keepTheirParameters", () => {
        // 1. Arrange
        const tag = new XmlNode("a");
        const text = new XmlNode(XmlNode.NOTAG_NAME, null);
        const bare = new XmlNode(XmlNode.NOTAG_NAME);
        const twice = new XmlNode(XmlNode.NOTAG_NAME, " ");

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
        expect(tag.toString()).toBe("d: b, c=3");
        expect(tag.isClosed()).toBe(true);
        expect(tag.getValueByParam("b")).toBeNull();
        expect(tag.isEmpty()).toBe(false);
        expect(text.isEmpty()).toBe(true);
        expect(text.toString()).toBe("_NOTAG_: content");
        expect(bare.isEmpty()).toBe(false);
        expect(bare.toString()).toBe("_NOTAG_");
        expect(twice.isEmpty()).toBe(false);
    });
});
