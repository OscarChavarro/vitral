import { GlslSourceReader } from "@vitral/base";

/**
Browser counterpart of `GlslFolderSourceReader` (`@vitral/fs`): reads the
GLSL files of the shader root over `fetch`, from the copy of
`etc/glslShaders` that the Vitral testsuite container publishes verbatim
(`WebGLShaderLoader.SHADER_BASE_URL`). A browser has no file system and no
working directory, so there is one location instead of the list of folders
that C++ walks.

Each file is fetched once per base URL; the composed shaders of every
program then share it.
*/
export class WebGlslSourceReader extends GlslSourceReader {
    private static readonly texts = new Map<string, Promise<string | null>>();

    private readonly baseUrl: string;

    /** @param baseUrl URL of the shader root, without the final slash */
    public constructor(baseUrl: string) {
        super();
        this.baseUrl = baseUrl.endsWith("/") ? baseUrl.substring(0, baseUrl.length - 1) : baseUrl;
    }

    public async read(name: string, outSource: string[]): Promise<boolean> {
        const url: string = this.baseUrl + "/" + name;
        let pending: Promise<string | null> | undefined = WebGlslSourceReader.texts.get(url);
        if (pending === undefined) {
            pending = WebGlslSourceReader.fetchText(url);
            WebGlslSourceReader.texts.set(url, pending);
        }
        const text: string | null = await pending;
        if (text === null) {
            // Not kept: a later request may find the file
            WebGlslSourceReader.texts.delete(url);
            return false;
        }
        outSource[0] = text;
        return true;
    }

    private static async fetchText(url: string): Promise<string | null> {
        try {
            const response: Response = await fetch(url);
            if (!response.ok) {
                return null;
            }
            return await response.text();
        } catch {
            return null;
        }
    }
}
