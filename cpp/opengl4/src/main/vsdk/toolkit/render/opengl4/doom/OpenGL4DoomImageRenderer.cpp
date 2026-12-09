#include <glad/gl.h>

#include "vsdk/toolkit/environment/scene/doom/DoomSurface.h"
#include "vsdk/toolkit/media/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/doom/DoomMapMedia.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4ImageRenderer.h"
#include "vsdk/toolkit/render/opengl4/doom/OpenGL4DoomImageRenderer.h"

OpenGL4DoomImageRenderer::OpenGL4DoomImageRenderer(const DoomMapMedia &inMedia)
    : media(inMedia), images(), repeated()
{
    for (int i = 0; i < media.getTextureNames().size(); i++)
    {
        const DoomPicture &picture = media.getTexture(media.getTextureNames().get(i));
        images.add(picture.isEmpty() ? nullptr : picture.exportToRgbImage(media.getPalette()));
    }
    for (int i = 0; i < media.getFlatNames().size(); i++)
    {
        const DoomPicture &picture = media.getFlat(media.getFlatNames().get(i));
        images.add(picture.isEmpty() ? nullptr : picture.exportToRgbImage(media.getPalette()));
    }
    for (int i = 0; i < images.size(); i++)
    {
        repeated.add(false);
    }
}

OpenGL4DoomImageRenderer::~OpenGL4DoomImageRenderer()
{
    for (int i = 0; i < images.size(); i++)
    {
        delete images.get(i);
    }
}

int OpenGL4DoomImageRenderer::imageOf(const DoomSurface &surface) const
{
    const java::ArrayList<java::String> &textures = media.getTextureNames();
    const java::ArrayList<java::String> &names = surface.isFlat() ? media.getFlatNames() : textures;
    for (int i = 0; i < names.size(); i++)
    {
        if (names.get(i).equalsIgnoreCase(surface.getImage()))
        {
            const int image = surface.isFlat() ? static_cast<int>(textures.size()) + i : i;
            return images.get(image) == nullptr ? -1 : image;
        }
    }
    return -1;
}

RGBImageUncompressed *OpenGL4DoomImageRenderer::activate(int image)
{
    RGBImageUncompressed *picture = image < 0 ? nullptr : images.get(image);
    if (picture == nullptr || repeated.get(image))
    {
        return picture;
    }
    repeated.set(image, true);
    if (OpenGL4ImageRenderer::activate(picture) < 0)
    {
        return picture;
    }
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    OpenGL4ImageRenderer::deactivate(picture);
    return picture;
}
