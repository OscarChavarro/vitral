import type { Shader } from "../shaders/Shader.js";

/**
Package-private in Java; TypeScript has no package visibility, so the class is
exported but is not re-exported from the package index.
*/
export class RenderContext {
    private readonly localLightingEnabled: boolean;
    private readonly textureEnabled: boolean;
    private readonly bumpMappingEnabled: boolean;
    /// BORROW: shader of the render pass; released at the end of `SimpleRaytracer.execute`
    private readonly localShaderRef: Shader;

    /// BORROW: `localShaderRef`: kept in attribute `localShaderRef`
    public constructor(
        localLightingEnabled: boolean,
        textureEnabled: boolean,
        bumpMappingEnabled: boolean,
        localShaderRef: Shader,
    ) {
        this.localLightingEnabled = localLightingEnabled;
        this.textureEnabled = textureEnabled;
        this.bumpMappingEnabled = bumpMappingEnabled;
        this.localShaderRef = localShaderRef;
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

    /// BORROW (return): shader of the render pass; only `SimpleRaytracer.execute` releases it, at the end of the pass
    public getLocalShader(): Shader {
        return this.localShaderRef;
    }
}
