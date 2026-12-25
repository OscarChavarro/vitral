import { describe, expect, it } from "vitest";
import { ExceptionWidgetBadName } from "vsdk/toolkit/gui/widget/ExceptionWidgetBadName.js";
import { Widget } from "vsdk/toolkit/gui/widget/Widget.js";
import { WidgetButtonGroup } from "vsdk/toolkit/gui/widget/WidgetButtonGroup.js";
import { WidgetDialog } from "vsdk/toolkit/gui/widget/WidgetDialog.js";
import type { WidgetMenu } from "vsdk/toolkit/gui/widget/WidgetMenu.js";
import type { WidgetMenuItem } from "vsdk/toolkit/gui/widget/WidgetMenuItem.js";
import { GuiPersistence, type GuiPersistenceImageReader } from "vsdk/toolkit/io/gui/GuiPersistence.js";
import { RGBAImageUncompressed } from "vsdk/toolkit/media/image/RGBAImageUncompressed.js";
import { RGBImageUncompressed } from "vsdk/toolkit/media/image/RGBImageUncompressed.js";

/**
Translation of `java/base/src/test/vsdk/toolkit/io/gui/GuiPersistenceTest.java`.
Java reads the icons as targa files of a temporary folder; here the image
reader of the import gives the same images for their paths. The import of the
shared file `etc/gui/english.json` is tested in the fs package.
*/
describe("GuiPersistenceTest", () => {
    function rgbaImage(pixels: number[][]): RGBAImageUncompressed {
        const image = new RGBAImageUncompressed();
        image.init(pixels.length, 1);
        pixels.forEach((p, x) => image.putPixel(x, 0, p[0]!, p[1]!, p[2]!, p[3]!));
        return image;
    }

    function rgbImage(pixels: number[][]): RGBImageUncompressed {
        const image = new RGBImageUncompressed();
        image.init(pixels.length, 1);
        pixels.forEach((p, x) => image.putPixel(x, 0, p[0]!, p[1]!, p[2]!));
        return image;
    }

    /// Reads "icon.tga" and "mask.tga" of the data path "data"
    const reader: GuiPersistenceImageReader = {
        importRGBA(path: string): Promise<RGBAImageUncompressed> {
            if (path !== "data/icon.tga") return Promise.reject(new Error("missing " + path));
            return Promise.resolve(
                rgbaImage([
                    [255, 0, 0, 255],
                    [0, 255, 0, 255],
                ]),
            );
        },
        importRGB(path: string): Promise<RGBImageUncompressed> {
            if (path !== "data/mask.tga") return Promise.reject(new Error("missing " + path));
            return Promise.resolve(
                rgbImage([
                    [30, 60, 90],
                    [0, 0, 0],
                ]),
            );
        },
    };

    function alpha(image: RGBAImageUncompressed, x: number): number {
        return image.getPixel(x, 0).getA() & 0xff;
    }

    it("given_definitionWithEveryPart_when_importingIt_then_buildsTheWidgetModel", async () => {
        // 1. Arrange
        const json =
            "{" +
            '"commands":[' +
            '{"id":"IDC_OPEN","name":"Open","brief":"Opens",' +
            '"help":["first ","second"],"icon":"icon.tga",' +
            '"iconTransparency":"mask.tga","secondaryIcon":"icon.tga",' +
            '"secondaryIconTransparency":"missing.tga"},' +
            '{"id":"IDC_CLOSE","help":"one line","name":null}],' +
            '"variables":[' +
            '{"id":"radius","type":"double","range":"[0, 1]","initialValue":"0.5"},' +
            '{"id":"center","type":"Vector3Dd"},' +
            '{"id":"color","type":"ColorRgb"},' +
            '{"id":"count","type":"Integer"},' +
            '{"id":"visible","type":"BOOLEAN"},' +
            '{"id":"label","type":"String"},' +
            '{"id":"unknown","type":"matrix"},' +
            '{"id":"untyped"}],' +
            '"menubar":{"name":"GLOBAL","children":[' +
            '{"type":"menu","name":"&File","children":[' +
            '{"type":"item","name":"&Open\\tCtrl+O","modifiers":["IDC_OPEN","CHECKED"]},' +
            '{"type":"item","modifiers":["SEPARATOR"]},' +
            '{"type":"other"}]}]},' +
            '"popups":[{"name":"SCENE","children":[]}],' +
            '"buttonGroups":[' +
            '{"name":"TOOLS","showIcons":true,"showText":"on","showTitle":"no",' +
            '"direction":"horizontal","commands":["IDC_OPEN","IDC_MISSING"]},' +
            '{"name":"SIDE"}],' +
            '"dialogs":[{"id":"IDD_OPTIONS","name":"Options","collapsable":true,' +
            '"orientation":"horizontal","variables":["radius"],"commands":["IDC_OPEN"],' +
            '"dialogRefs":["IDD_COLORS"],"dialogs":[{"id":"IDD_INNER",' +
            '"orientation":"vertical"}]}],' +
            '"messages":{"IDM_HELLO":"Hello","IDM_COUNT":3,"IDM_RATIO":0.5}' +
            "}";
        const errors: unknown[] = [];
        const consoleError = console.error;
        console.error = (...args: unknown[]) => errors.push(...args);

        // Action
        let widget: Widget;
        try {
            widget = await GuiPersistence.importAquynzaGui(json, "data", reader);
        } finally {
            console.error = consoleError;
        }

        // Assert
        expect(errors[0]).toBe('Warning: could not read the image file "missing.tga".');
        const open = widget.getCommandByName("IDC_OPEN")!;
        expect(open.getName()).toBe("Open");
        expect(open.getBriefDescription()).toBe("Opens");
        expect(open.getHelp()).toBe("first second");
        expect(alpha(open.getIcon()!, 0)).toBe(60);
        expect(alpha(open.getIcon()!, 1)).toBe(0);
        expect(open.getIcon()!.getPixel(0, 0).getR() & 0xff).toBe(255);
        // Without its mask, the secondary icon keeps its alpha
        expect(alpha(open.getSecondaryIcon()!, 1)).toBe(255);
        expect(open.getSecondaryIconTransparency()).toBeNull();
        const close = widget.getCommandByName("IDC_CLOSE")!;
        expect(close.getHelp()).toBe("one line");
        expect(close.getIcon()).toBeNull();

        const names = ["radius", "center", "color", "count", "visible", "label"];
        const types = ["Double", "Vector3Dd", "ColorRgb", "Integer", "Boolean", "String"];
        for (let i = 0; i < names.length; i++) {
            expect(widget.getVariableByName(names[i]!)!.getType(), names[i]).toBe(types[i]);
        }
        expect(widget.getVariableByName("radius")!.getValidRange()).toBe("[0, 1]");
        expect(widget.getVariableByName("radius")!.getInitialvalue()).toBe("0.5");
        expect(widget.getVariableByName("unknown")).toBeNull();
        expect(widget.getVariableByName("untyped")).toBeNull();

        const menubar = widget.getMenubar()!;
        expect(menubar.getName()).toBe("GLOBAL");
        const file = menubar.getChildren()[0] as WidgetMenu;
        // The menus inside the menubar are registered as popups too
        expect(widget.getPopup("File")).toBe(file);
        expect(widget.getPopup("SCENE")).not.toBeNull();
        expect(file.getChildren().length).toBe(2);
        const openItem = file.getChildren()[0] as WidgetMenuItem;
        expect(openItem.getName()).toBe("Open");
        expect(openItem.getAccelerator()).toBe("Ctrl+O");
        expect(openItem.getCommandName()).toBe("IDC_OPEN");
        expect(openItem.isChecked()).toBe(true);
        expect((file.getChildren()[1] as WidgetMenuItem).isSeparator()).toBe(true);

        const tools = widget.getButtonGroup("TOOLS")!;
        expect(tools.isShowIconsSet()).toBe(true);
        expect(tools.isShowTextSet()).toBe(true);
        expect(tools.isShowTitleSet()).toBe(false);
        expect(tools.getDirection()).toBe(WidgetButtonGroup.HORIZONTAL);
        expect([...tools.getCommands()]).toEqual([open]);
        const side = widget.getButtonGroup("SIDE")!;
        expect(side.getDirection()).toBe(WidgetButtonGroup.VERTICAL);
        expect(side.isShowIconsSet()).toBe(false);

        const options = widget.getDialogById("IDD_OPTIONS")!;
        expect(options.getName()).toBe("Options");
        expect(options.isCollapsable()).toBe(true);
        expect(options.getOrientation()).toBe(WidgetDialog.ORIENTATION_HORIZONTAL);
        expect([...options.getPendingVariableNames()]).toEqual(["radius"]);
        expect([...options.getPendingCommandNames()]).toEqual(["IDC_OPEN"]);
        expect([...options.getPendingDialogRefNames()]).toEqual(["IDD_COLORS"]);
        expect(options.getChildren().length).toBe(1);
        const inner = options.getChildren()[0] as WidgetDialog;
        expect(inner.getId()).toBe("IDD_INNER");
        expect(inner.getOrientation()).toBe(WidgetDialog.ORIENTATION_VERTICAL);
        expect(inner.isCollapsable()).toBe(false);

        expect(widget.getMessage("IDM_HELLO")).toBe("Hello");
        expect(widget.getMessage("IDM_COUNT")).toBe("3");
        expect(widget.getMessage("IDM_RATIO")).toBe("0.5");
        expect(widget.getMessage("IDM_MISSING")).toBe("IDM_MISSING");
    });

    it("given_emptyDefinitions_when_importingThem_then_giveAnEmptyWidget", async () => {
        // 1. Arrange
        const sources = [
            "",
            "{}",
            '{"commands":{},"variables":3,"menubar":null,' +
                '"popups":{},"buttonGroups":"x","dialogs":{},"messages":[]}',
        ];

        for (const source of sources) {
            // Action
            const widget = await GuiPersistence.importAquynzaGui(source, ".", reader);

            // Assert
            expect(widget.getMenubar(), source).toBeNull();
            expect(widget.getDialogList().length, source).toBe(0);
            expect(widget.getMessage("IDM_HELLO"), source).toBe("IDM_HELLO");
        }
    });

    it("given_partsWithoutTheirRequiredNames_when_importingThem_then_rejectsThem", async () => {
        // 1. Arrange
        const sources = [
            '{"commands":[{"name":"Open"}]}',
            '{"variables":[{"id":"","type":"double"}]}',
            '{"menubar":{"children":[]}}',
            '{"popups":[{"name":null}]}',
            '{"buttonGroups":[{}]}',
            '{"dialogs":[{"id":"a","dialogs":[{}]}]}',
        ];

        for (const source of sources) {
            // Action / Assert
            await expect(GuiPersistence.importAquynzaGui(source, ".", reader), source).rejects.toBeInstanceOf(
                ExceptionWidgetBadName,
            );
        }
    });

    it("given_malformedDefinitions_when_importingThem_then_rejectsThem", async () => {
        // 1. Arrange
        // Jackson's JsonProcessingException is the SyntaxError of JSON.parse
        const sources = [
            '{"commands":[',
            "[x]",
            "{'messages':{}}",
            '{"commands":[],}',
            '{"messages":{"IDM_COUNT":01}}',
        ];

        for (const source of sources) {
            // Action / Assert
            await expect(GuiPersistence.importAquynzaGui(source, ".", reader), source).rejects.toBeInstanceOf(
                SyntaxError,
            );
        }
    });
});
