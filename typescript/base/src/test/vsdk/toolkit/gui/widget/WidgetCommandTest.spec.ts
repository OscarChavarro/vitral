import { describe, expect, it } from "vitest";
import { WidgetCommand } from "vsdk/toolkit/gui/widget/WidgetCommand.js";
import { RGBAImageUncompressed } from "vsdk/toolkit/media/image/RGBAImageUncompressed.js";
import { RGBImageUncompressed } from "vsdk/toolkit/media/image/RGBImageUncompressed.js";

/** Translation of `java/base/src/test/vsdk/toolkit/gui/widget/WidgetCommandTest.java`. */
describe("WidgetCommandTest", () => {
    /// An opaque icon of the size given, of a dark red
    function icon(xSize: number, ySize: number): RGBAImageUncompressed {
        const image = new RGBAImageUncompressed();
        image.init(xSize, ySize);
        for (let y = 0; y < ySize; y++) {
            for (let x = 0; x < xSize; x++) {
                image.putPixel(x, y, 100, 0, 0, 255);
            }
        }
        return image;
    }

    /// A mask whose pixel (x, y) is (30 x, 60 y, 90)
    function mask(xSize: number, ySize: number): RGBImageUncompressed {
        const image = new RGBImageUncompressed();
        image.init(xSize, ySize);
        for (let y = 0; y < ySize; y++) {
            for (let x = 0; x < xSize; x++) {
                image.putPixel(x, y, 30 * x, 60 * y, 90);
            }
        }
        return image;
    }

    function alpha(image: RGBAImageUncompressed, x: number, y: number): number {
        return image.getPixel(x, y).getA() & 0xff;
    }

    it("given_iconsAndMasks_when_applyingTheTransparencies_then_alphaIsTheGrayOfTheMask", () => {
        // 1. Arrange
        // The masks are smaller than the icons: the rest of the icon is kept
        const command = new WidgetCommand();
        command.setIcon(icon(3, 2));
        command.setIconTransparency(mask(2, 2));
        command.setSecondaryIcon(icon(2, 3));
        command.setSecondaryIconTransparency(mask(2, 1));

        // Action
        command.applyTransparency();
        command.applySecondTransparency();

        // Assert
        const first = command.getIcon()!;
        expect(alpha(first, 0, 0)).toBe(30);
        expect(alpha(first, 1, 0)).toBe(40);
        expect(alpha(first, 0, 1)).toBe(50);
        expect(alpha(first, 1, 1)).toBe(60);
        expect(alpha(first, 2, 1)).toBe(255);
        expect(first.getPixel(1, 1).getR() & 0xff).toBe(100);
        const second = command.getSecondaryIcon()!;
        expect(alpha(second, 1, 0)).toBe(40);
        expect(alpha(second, 1, 1)).toBe(255);
    });

    it("given_commandWithoutIconsOrMasks_when_applyingTheTransparencies_then_doesNothing", () => {
        // 1. Arrange
        const withoutMasks = new WidgetCommand();
        withoutMasks.setIcon(icon(1, 1));
        withoutMasks.setSecondaryIcon(icon(1, 1));
        const withoutIcons = new WidgetCommand();
        withoutIcons.setIconTransparency(mask(1, 1));
        withoutIcons.setSecondaryIconTransparency(mask(1, 1));

        // Action
        withoutMasks.applyTransparency();
        withoutMasks.applySecondTransparency();
        withoutIcons.applyTransparency();
        withoutIcons.applySecondTransparency();

        // Assert
        expect(alpha(withoutMasks.getIcon()!, 0, 0)).toBe(255);
        expect(alpha(withoutMasks.getSecondaryIcon()!, 0, 0)).toBe(255);
        expect(withoutIcons.getIcon()).toBeNull();
        expect(withoutIcons.getSecondaryIcon()).toBeNull();
    });

    it("given_texts_when_settingThem_then_areKeptAndTheHelpGrows", () => {
        // 1. Arrange
        const command = new WidgetCommand();

        // Action
        command.setId("IDC_OPEN");
        command.setName("Open");
        command.setBrief("Opens a scene");
        command.appendToHelp("<b>Open</b>");
        command.appendToHelp(" a file");

        // Assert
        expect(command.getId()).toBe("IDC_OPEN");
        expect(command.getName()).toBe("Open");
        expect(command.getBriefDescription()).toBe("Opens a scene");
        expect(command.getHelp()).toBe("<b>Open</b> a file");

        // Action
        command.setHelp("Replaced");

        // Assert
        expect(command.getHelp()).toBe("Replaced");
    });

    it("given_commandsWithAndWithoutIcon_when_printingThem_then_describeTheIcon", () => {
        // 1. Arrange
        const command = new WidgetCommand();
        command.setId("IDC_OPEN");
        command.setName("Open");
        command.setBrief("Opens a scene");

        // Action
        const withoutIcon = command.toString();
        command.setIcon(icon(16, 8));
        const withIcon = command.toString();

        // Assert
        expect(withoutIcon).toBe(
            "  - Command [IDC_OPEN]:\n" +
                "    . Name: Open\n" +
                "    . Brief description: Opens a scene\n" +
                "    . No icon image\n",
        );
        expect(withIcon.endsWith("    . Icon image of size (16, 8)\n")).toBe(true);
    });
});
