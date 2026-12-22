#include <glad/gl.h>

#include "vsdk/toolkit/environment/scene/doom/DoomSurface.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/doom/DoomMapMedia.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4ImageRenderer.h"
#include "vsdk/toolkit/render/opengl4/doom/OpenGL4DoomImageRenderer.h"

OpenGL4DoomImageRenderer::OpenGL4DoomImageRenderer(const DoomMapMedia &inMedia)
    : media(inMedia), images(), repeated(), frames(), ticsPerFrame()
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
    for (int i = 0; i < images.size(); i++)
    {
        addFrames(i);
    }
}

void OpenGL4DoomImageRenderer::addFrames(int image)
{
    const java::ArrayList<java::String> &textures = media.getTextureNames();
    const bool flat = image >= textures.size();
    const java::String &name =
        flat ? media.getFlatNames().get(image - static_cast<int>(textures.size())) : textures.get(image);
    const DoomPictureAnimation *animation = media.findAnimation(name, flat);
    java::ArrayList<int> numbers;
    if (animation != nullptr)
    {
        for (int i = 0; i < animation->getNames().size(); i++)
        {
            const int frame = indexOf(animation->getNameAt(name, i * animation->getTicsPerFrame()), flat);
            numbers.add(frame < 0 ? image : frame);
        }
    }
    frames.add(numbers);
    ticsPerFrame.add(animation == nullptr ? 1 : animation->getTicsPerFrame());
}

int OpenGL4DoomImageRenderer::frameAt(int image, int tic) const
{
    if (image < 0 || frames.get(image).isEmpty())
    {
        return image;
    }
    const java::ArrayList<int> &numbers = frames.get(image);
    return numbers.get((tic / ticsPerFrame.get(image)) % numbers.size());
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
    return indexOf(surface.getImage(), surface.isFlat());
}

int OpenGL4DoomImageRenderer::indexOf(const java::String &name, bool flat) const
{
    const java::ArrayList<java::String> &textures = media.getTextureNames();
    const java::ArrayList<java::String> &names = flat ? media.getFlatNames() : textures;
    for (int i = 0; i < names.size(); i++)
    {
        if (names.get(i).equalsIgnoreCase(name))
        {
            const int image = flat ? static_cast<int>(textures.size()) + i : i;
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
