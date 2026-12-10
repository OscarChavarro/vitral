#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"

#include "vsdk/toolkit/environment/scene/doom/DoomSurface.h"
#include "vsdk/toolkit/media/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/doom/DoomMapMedia.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1ImageRenderer.h"
#include "vsdk/toolkit/render/opengl1/doom/OpenGL1DoomImageRenderer.h"

OpenGL1DoomImageRenderer::OpenGL1DoomImageRenderer(const DoomMapMedia &inMedia)
    : media(inMedia), images(), repeated()
{
    long i;
    for (i = 0; i < media.getTextureNames().size(); i++)
    {
        const DoomPicture &picture = media.getTexture(media.getTextureNames().get(i));
        images.add(picture.isEmpty() ? NULL : picture.exportToRgbImage(media.getPalette()));
    }
    for (i = 0; i < media.getFlatNames().size(); i++)
    {
        const DoomPicture &picture = media.getFlat(media.getFlatNames().get(i));
        images.add(picture.isEmpty() ? NULL : picture.exportToRgbImage(media.getPalette()));
    }
    for (i = 0; i < images.size(); i++)
    {
        repeated.add(FALSE);
    }
}

OpenGL1DoomImageRenderer::~OpenGL1DoomImageRenderer()
{
    for (long i = 0; i < images.size(); i++)
    {
        delete images.get(i);
    }
}

long OpenGL1DoomImageRenderer::imageOf(const DoomSurface &surface) const
{
    const ArrayList<String> &textures = media.getTextureNames();
    const ArrayList<String> &names = surface.isFlat() ? media.getFlatNames() : textures;
    for (long i = 0; i < names.size(); i++)
    {
        if (names.get(i).equalsIgnoreCase(surface.getImage()))
        {
            const long image = surface.isFlat() ? ((long)(textures.size())) + i : i;
            return images.get(image) == NULL ? -1 : image;
        }
    }
    return -1;
}

RGBImageUncompressed *OpenGL1DoomImageRenderer::activate(long image)
{
    RGBImageUncompressed *picture = image < 0 ? NULL : images.get(image);
    if (picture == NULL || repeated.get(image))
    {
        return picture;
    }
    repeated.set(image, TRUE);
    if (OpenGL1ImageRenderer::activate(picture) < 0)
    {
        return picture;
    }
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    OpenGL1ImageRenderer::deactivate(picture);
    return picture;
}
