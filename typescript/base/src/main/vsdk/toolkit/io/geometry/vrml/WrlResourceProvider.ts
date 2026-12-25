import type { Image } from "../../../media/image/Image.js";
import type { PersistenceElement } from "../../PersistenceElement.js";

/**
Where the VRML package gets the files that a document names by URL
(Inline, EXTERNPROTO) and their images (ImageTexture, the Background
panorama). The package itself never opens nor decodes anything: an
application gives a provider over files, memory or a network, with the
image decoders it has. URLs are resolved by the package, with `resolve`,
before `open` and `readImage`.
*/
export abstract class WrlResourceProvider {
    /**
    @param url a resolved URL, without fragment
    @return the data, to be deleted by the caller, or nullptr when it can
    not be had
    */
    /// OWN (return): new element, or null when it can not be had; the caller owns it
    public abstract open(url: string): PersistenceElement | null;

    /**
    The image of a file, as image decoders give it: row 0 is the top row of
    the picture. This one gives none: a provider without image decoders
    need not override it.
    @param url a resolved URL, without fragment
    @return the image, to be deleted by the caller, or nullptr when it can
    not be had or decoded
    */
    /// OWN (return): new image, or null when it can not be had; the caller owns it
    public readImage(_url: string): Image | null {
        return null;
    }

    /**
    The URL without its fragment, relative to the URL of the file that
    names it: a URL with a scheme ("http:", "file:", "urn:") or a leading
    "/" is kept, any other is taken from the folder of `baseUrl`
    */
    public static resolve(url: string, baseUrl: string): string {
        let hash: number = url.indexOf("#");
        let path: string = hash >= 0 ? url.substring(0, hash) : url;
        if (path.length === 0) {
            return baseUrl;
        }
        if (WrlResourceProvider.hasScheme(path) || path.charAt(0) === "/") {
            return path;
        }
        let slash: number = -1;
        for (let i: number = 0; i < baseUrl.length; i++) {
            if (baseUrl.charAt(i) === "/") {
                slash = i;
            }
        }
        return slash < 0 ? path : baseUrl.substring(0, slash + 1) + path;
    }

    /**
    What follows "#" in the URL, or an empty text
    */
    public static getFragment(url: string): string {
        let hash: number = url.indexOf("#");
        return hash >= 0 ? url.substring(hash + 1) : "";
    }

    private static hasScheme(url: string): boolean {
        for (let i: number = 0; i < url.length; i++) {
            let c: string = url.charAt(i);
            if (c === ":") {
                return i > 1;
            }
            let letter: boolean = (c >= "a" && c <= "z") || (c >= "A" && c <= "Z");
            let other: boolean = i > 0 && ((c >= "0" && c <= "9") || c === "+" || c === "-" || c === ".");
            if (!letter && !other) {
                return false;
            }
        }
        return false;
    }
}
