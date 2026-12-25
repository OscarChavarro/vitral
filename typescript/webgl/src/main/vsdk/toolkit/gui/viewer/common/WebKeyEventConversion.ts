import { KeyEvent } from "@vitral/base";
import type { WebKeyEvent } from "../../WebSystem.js";

/**
The `vsdk.toolkit.gui.KeyEvent` a `WebKeyEvent` stands for. Viewers receive
key events as `WebKeyEvent`s (`WebSystem.web2vsdkKeyEvent`), whose key code
is the name of a `KeyEvent.KEY_*` constant and whose modifier mask uses the
`MASK_*` bits of `KeyEvent`; the Vitral controllers take the `KeyEvent`.
*/
export class WebKeyEventConversion {
    public static toVitralKeyEvent(webEvent: WebKeyEvent): KeyEvent {
        const keyEvent: KeyEvent = new KeyEvent();
        const code: unknown = (KeyEvent as unknown as Record<string, unknown>)[webEvent.keycode];
        keyEvent.setKeycode(typeof code === "number" ? code : KeyEvent.KEY_NONE);
        keyEvent.setUnicodeId(webEvent.unicodeId.length > 0 ? webEvent.unicodeId.charCodeAt(0) : KeyEvent.KEY_NONE);
        keyEvent.setModifierMask(webEvent.modifierMask);
        return keyEvent;
    }
}
