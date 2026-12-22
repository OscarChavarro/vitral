import { IOException } from "@vitral/base/java/io/IOException";
import { ArrayList } from "@vitral/base/java/util/ArrayList";
import { GlslSourceReader } from "@vitral/base/vsdk/toolkit/render/glsl/GlslSourceReader";
import { Files } from "../../../../java/nio/file/Files.js";
import { Path } from "../../../../java/nio/file/Path.js";

/**
Reads the GLSL files from the first of its folders that has them.

Node counterpart of the browser's `WebGlslSourceReader` (`@vitral/webgl`):
the folders are relative to the working directory, as in C++.
*/
export class GlslFolderSourceReader extends GlslSourceReader {
    private readonly folders: ArrayList<string> = new ArrayList<string>();

    /**
    `new GlslFolderSourceReader()`: a reader of `etc/glslShaders`, looked
    for from the usual working directories of the examples and applications
    (the folder itself, its parent and up to four levels above).
    `new GlslFolderSourceReader(folder)`: a reader of `folder` alone.
    */
    public constructor(folder?: string) {
        super();
        if (folder === undefined) {
            this.folders.add("../../../../etc/glslShaders/");
            this.folders.add("../../../etc/glslShaders/");
            this.folders.add("../../etc/glslShaders/");
            this.folders.add("../etc/glslShaders/");
            this.folders.add("etc/glslShaders/");
        } else if (folder.endsWith("/")) {
            this.folders.add(folder);
        } else {
            this.folders.add(folder + "/");
        }
    }

    public read(name: string, outSource: string[]): Promise<boolean> {
        for (let i = 0; i < this.folders.size(); i++) {
            const path: string = this.folders.get(i) + name;
            let text: string;
            try {
                text = Files.readString(Path.of(path));
            } catch (e) {
                if (!(e instanceof IOException)) {
                    throw e;
                }
                continue;
            }
            outSource[0] = text;
            return Promise.resolve(true);
        }
        return Promise.resolve(false);
    }
}
