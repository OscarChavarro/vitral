import type { Shader } from "../shaders/Shader.js";

/**
Package-private in Java; TypeScript has no package visibility, so the class is
exported but is not re-exported from the package index.
*/
export class RenderContext {
    private readonly localLightingEnabled: boolean;
    private readonly textureEnabled: boolean;
    private readonly bumpMappingEnabled: boolean;
    private readonly localShader: Shader;

    public constructor(
        localLightingEnabled: boolean,
        textureEnabled: boolean,
        bumpMappingEnabled: boolean,
        localShader: Shader,
    ) {
        this.localLightingEnabled = localLightingEnabled;
        this.textureEnabled = textureEnabled;
        this.bumpMappingEnabled = bumpMappingEnabled;
        this.localShader = localShader;
    }

    public isLocalLightingEnabled(): boolean {
        return this.localLightingEnabled;
    }

    public isTextureEnabled(): boolean {
        return this.textureEnabled;
    }

    public isBumpMappingEnabled(): boolean {
        return this.bumpMappingEnabled;
    }

    public getLocalShader(): Shader {
        return this.localShader;
    }
}
