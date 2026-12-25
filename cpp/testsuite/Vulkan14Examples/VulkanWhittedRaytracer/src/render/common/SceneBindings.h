#ifndef __SCENE_BINDINGS__
#define __SCENE_BINDINGS__

/**
Scene descriptor set (set 1) of the rtx backend. Binding 0 held the camera
uniform buffer; the camera now travels in `PushConstantRay`.
*/
enum SceneBindings { eObjDescs = 1, eTextures = 2 };

#endif
