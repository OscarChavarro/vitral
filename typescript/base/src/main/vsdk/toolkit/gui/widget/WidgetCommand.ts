import { VSDK } from "../../common/VSDK.js";
import type { RGBAImageUncompressed } from "../../media/image/RGBAImageUncompressed.js";
import type { RGBAPixel } from "../../media/image/RGBAPixel.js";
import type { RGBImageUncompressed } from "../../media/image/RGBImageUncompressed.js";
import type { RGBPixel } from "../../media/image/RGBPixel.js";
import { WidgetElement } from "./WidgetElement.js";

/**
This class plays a role of leaf on an n-ary tree in the composite design
pattern.
*/
export class WidgetCommand extends WidgetElement {
    private id: string | null;
    private name: string | null;
    private briefDescription: string | null;
    private help: string | null; // Could contain HTML tags
    /// OWN: part of this object until `WidgetCommand.setIcon`
    private icon: RGBAImageUncompressed | null;
    /// OWN: part of this object until `WidgetCommand.setIconTransparency`
    private iconTransparency: RGBImageUncompressed | null;
    /// OWN: part of this object until `WidgetCommand.setSecondaryIcon`
    private secondaryIcon: RGBAImageUncompressed | null;
    /// OWN: part of this object until `WidgetCommand.setSecondaryIconTransparency`
    private secondaryIconTransparency: RGBImageUncompressed | null;
    // Outline of a drawn icon, as the data of an SVG path in a square of 24 units
    private iconOutline: string | null;
    // Keys that execute it, as "Ctrl+Z"
    private shortcut: string | null;
    private active: boolean;
    private disabledReason: string | null;

    public constructor() {
        super();
        this.id = null;
        this.name = null;
        this.briefDescription = null;
        this.help = null;
        this.icon = null;
        this.iconTransparency = null;
        this.secondaryIcon = null;
        this.secondaryIconTransparency = null;
        this.iconOutline = null;
        this.shortcut = null;
        this.active = false;
        this.disabledReason = null;
    }

    public getId(): string | null {
        return this.id;
    }

    public getName(): string | null {
        return this.name;
    }

    public getBriefDescription(): string | null {
        return this.briefDescription;
    }

    public getHelp(): string | null {
        return this.help;
    }

    /// BORROW (return): attribute `icon`
    public getIcon(): RGBAImageUncompressed | null {
        return this.icon;
    }

    /// BORROW (return): attribute `iconTransparency`
    public getIconTransparency(): RGBImageUncompressed | null {
        return this.iconTransparency;
    }

    public getIconOutline(): string | null {
        return this.iconOutline;
    }

    public setIconOutline(outline: string | null): void {
        this.iconOutline = outline;
    }

    public getShortcut(): string | null {
        return this.shortcut;
    }

    public setShortcut(keys: string | null): void {
        this.shortcut = keys;
    }

    /**
    @return whether it is the one in use, as the tool of an editor
    */
    public isActive(): boolean {
        return this.active;
    }

    public setActive(flag: boolean): void {
        this.active = flag;
    }

    public isEnabled(): boolean {
        return this.disabledReason === null;
    }

    /**
    @return why it can not be executed now, or null when it can
    */
    public getDisabledReason(): string | null {
        return this.disabledReason;
    }

    public setDisabledReason(reason: string | null): void {
        this.disabledReason = reason;
    }

    public applyTransparency(): void {
        if (this.icon === null || this.iconTransparency === null) {
            return;
        }
        WidgetCommand.applyMask(this.icon, this.iconTransparency);
    }

    public applySecondTransparency(): void {
        if (this.secondaryIcon === null || this.secondaryIconTransparency === null) {
            return;
        }
        WidgetCommand.applyMask(this.secondaryIcon, this.secondaryIconTransparency);
    }

    /**
    Java repeats this loop in `applyTransparency` and
    `applySecondTransparency`; it is shared here, unchanged.
    */
    /// BORROW: `iconRef`, `maskRef`: valid during the call
    private static applyMask(iconRef: RGBAImageUncompressed, maskRef: RGBImageUncompressed): void {
        let x: number;
        let y: number;

        const xlimit: number = Math.min(iconRef.getXSize(), maskRef.getXSize());
        const ylimit: number = Math.min(iconRef.getYSize(), maskRef.getYSize());

        /// OWN: released at the end of this function
        let pixelIn: RGBPixel;
        /// OWN: released at the end of this function
        let pixelOut: RGBAPixel;
        let r: number;
        let g: number;
        let b: number;
        let a: number;

        for (y = 0; y < ylimit; y++) {
            for (x = 0; x < xlimit; x++) {
                pixelIn = maskRef.getPixel(x, y);
                r = VSDK.signedByte2unsignedInteger(pixelIn.getR());
                g = VSDK.signedByte2unsignedInteger(pixelIn.getG());
                b = VSDK.signedByte2unsignedInteger(pixelIn.getB());
                a = Math.trunc((r + g + b) / 3);
                pixelOut = iconRef.getPixel(x, y);
                pixelOut.setA(VSDK.unsigned8BitInteger2signedByte(a));
                iconRef.putPixel(x, y, pixelOut);
            }
        }
    }

    public setId(i: string | null): void {
        this.id = i;
    }

    public setName(n: string | null): void {
        this.name = n;
    }

    public setBrief(b: string | null): void {
        this.briefDescription = b;
    }

    public setHelp(h: string | null): void {
        this.help = h;
    }

    public appendToHelp(h: string): void {
        if (this.help !== null) {
            this.help = this.help + h;
        } else {
            this.help = h;
        }
    }

    /// OWN: `i`: ownership passes to this command; held until it is replaced or released with it
    public setIcon(i: RGBAImageUncompressed | null): void {
        this.icon = i;
    }

    /// OWN: `i`: ownership passes to this command; held until it is replaced or released with it
    public setIconTransparency(i: RGBImageUncompressed | null): void {
        this.iconTransparency = i;
    }

    public override toString(): string {
        let msg = "  - Command [" + this.id + "]:\n";
        msg = msg + "    . Name: " + this.name + "\n";
        msg = msg + "    . Brief description: " + this.briefDescription + "\n";
        if (this.icon === null) {
            msg = msg + "    . No icon image\n";
        } else {
            msg = msg + "    . Icon image of size (" + this.icon.getXSize() + ", " + this.icon.getYSize() + ")\n";
        }
        return msg;
    }

    /**
    @return the secondaryIcon
    */
    /// BORROW (return): attribute `secondaryIcon`
    public getSecondaryIcon(): RGBAImageUncompressed | null {
        return this.secondaryIcon;
    }

    /**
    @param secondaryIcon the secondaryIcon to set
    */
    /// OWN: `secondaryIcon`: ownership passes to this command; held until it is replaced or released with it
    public setSecondaryIcon(secondaryIcon: RGBAImageUncompressed | null): void {
        this.secondaryIcon = secondaryIcon;
    }

    /**
    @return the secondaryIconTransparency
    */
    /// BORROW (return): attribute `secondaryIconTransparency`
    public getSecondaryIconTransparency(): RGBImageUncompressed | null {
        return this.secondaryIconTransparency;
    }

    /**
    @param secondaryIconTransparency the secondaryIconTransparency to set
    */
    /// OWN: `secondaryIconTransparency`: ownership passes to this command; held until it is replaced or released with
    /// it
    public setSecondaryIconTransparency(secondaryIconTransparency: RGBImageUncompressed | null): void {
        this.secondaryIconTransparency = secondaryIconTransparency;
    }
}
