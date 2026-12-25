import { describe, expect, it } from "vitest";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { Widget } from "vsdk/toolkit/gui/widget/Widget.js";
import { DialogPersistence } from "vsdk/toolkit/io/gui/DialogPersistence.js";

/**
Translation of `java/base/src/test/vsdk/toolkit/io/gui/DialogPersistenceTest.java`.
The definition arrives as its JSON text; the import of the shared file
`etc/gui/dialogs.json` is tested in the fs package, which reads files.
*/
describe("DialogPersistenceTest", () => {
    function importError(json: string): string {
        const widget = new Widget();
        try {
            DialogPersistence.importDialogs(json, widget);
        } catch (e) {
            if (e instanceof IllegalArgumentException) return e.getMessage() ?? "";
            return (e as Error).name;
        }
        return "";
    }

    function dialogWith(content: string): string {
        return '{"schemaVersion":1,"dialogs":[{"id":"a","titleKey":"T","content":[' + content + "]}]}";
    }

    it("given_everyKindOfElement_when_importingThem_then_keepsTheirFields", () => {
        // 1. Arrange
        const widget = new Widget();
        const json = dialogWith(
            '{"kind":"column","children":[' +
                '{"kind":"slider","binding":"s"},' +
                '{"kind":"label","binding":"l","labelKey":" "},' +
                '{"kind":"checkbox","binding":"c","id":"check"},' +
                '{"kind":"fileChooser"}]}',
        );

        // Action
        DialogPersistence.importDialogs(json, widget);

        // Assert
        const dialog = widget.getDialogById("a")!;
        expect(dialog.isModal()).toBe(false);
        const column = dialog.getElements()[0]!;
        expect(column.getChildren().map((e) => e.getKind())).toEqual(["slider", "label", "checkbox", "fileChooser"]);
        // A blank field is missing
        expect(column.getChildren()[1]!.getLabelKey()).toBeNull();
        expect(column.getChildren()[2]!.getId()).toBe("check");
        expect(column.getChildren()[3]!.getBinding()).toBeNull();
    });

    it("given_invalidDefinitions_when_importingThem_then_rejectsThemNamingTheWrongNode", () => {
        // 1. Arrange
        const sources = [
            '{"schemaVersion":2,"dialogs":[]}',
            '{"schemaVersion":1,"dialogs":{}}',
            '{"schemaVersion":1,"dialogs":[' +
                '{"id":"a","titleKey":"T","content":[]},' +
                '{"id":"a","titleKey":"T","content":[]}]}',
            '{"schemaVersion":1,"dialogs":[{"id":"a","content":[]}]}',
            '{"schemaVersion":1,"dialogs":[{"id":"a","titleKey":"T"}]}',
            dialogWith('{"kind":"spinner"}'),
            dialogWith('{"kind":"row","children":[{"kind":"button"}]}'),
            dialogWith('{"kind":"slider"}'),
            dialogWith('{"kind":"textInput","id":"x","binding":"b"},' + '{"kind":"button","id":"x","action":"c"}'),
        ];
        const expected = [
            "dialogs.json: unsupported schemaVersion",
            "dialogs.json: dialogs must be an array",
            "dialogs[1]: duplicate dialog id a",
            "dialogs[0]: missing titleKey",
            "dialogs[0].content: expected array",
            "dialogs[0].content[0]: unsupported kind spinner",
            "dialogs[0].content[0].children[0]: missing action",
            "dialogs[0].content[0]: missing binding",
            "dialogs[0].content[1]: duplicate element id x",
        ];

        for (let i = 0; i < sources.length; i++) {
            // Action
            const message = importError(sources[i]!);

            // Assert
            expect(message, sources[i]).toBe(expected[i]);
        }
    });

    it("given_dialogAlreadyInTheWidgetOrAnEmptySource_when_importing_then_rejectsIt", () => {
        // 1. Arrange
        const widget = new Widget();
        const json = '{"schemaVersion":1,"dialogs":[' + '{"id":"a","titleKey":"T","content":[]}]}';
        DialogPersistence.importDialogs(json, widget);

        // Action / Assert
        expect(() => DialogPersistence.importDialogs(json, widget)).toThrow("dialogs[0]: duplicate dialog id a");
        expect(() => DialogPersistence.importDialogs("", new Widget())).toThrow(
            "dialogs.json: unsupported schemaVersion",
        );
        expect(importError('{"schemaVersion":1,')).not.toBe("");
    });

    it("given_jsonEscapes_when_importing_then_decodesThem", () => {
        // 1. Arrange
        const widget = new Widget();

        // Action
        DialogPersistence.importDialogs(
            '{"schemaVersion":1,"dialogs":[{"id":"d\\u00e9",' + '"titleKey":"a\\"b","modal":true,"content":[]}]}',
            widget,
        );

        // Assert
        const dialog = widget.getDialogById("dé");
        expect(dialog).not.toBeNull();
        expect(dialog!.getTitleKey()).toBe('a"b');
        expect(dialog!.isModal()).toBe(true);
    });
});
