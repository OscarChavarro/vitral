#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"

#include "vsdk/toolkit/environment/scene/doom/DoomSurface.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/doom/DoomMapMedia.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1ImageRenderer.h"
#include "vsdk/toolkit/render/opengl1/doom/OpenGL1DoomImageRenderer.h"

OpenGL1DoomImageRenderer::OpenGL1DoomImageRenderer(const DoomMapMedia &inMedia)
    : media(inMedia), images(), repeated(), frames(), ticsPerFrame()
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
    for (i = 0; i < images.size(); i++)
    {
        addFrames(i);
    }
}

OpenGL1DoomImageRenderer::~OpenGL1DoomImageRenderer()
{
    for (long i = 0; i < images.size(); i++)
    {
        delete images.get(i);
    }
}

void OpenGL1DoomImageRenderer::addFrames(long image)
{
    long i;
    const ArrayList<String> &textures = media.getTextureNames();
    const BOOLEAN flat = image >= textures.size();
    const String &name = flat ? media.getFlatNames().get(image - textures.size()) : textures.get(image);
    const DoomPictureAnimation *animation = media.findAnimation(name, flat);
    ArrayList<long> numbers;
    long tics = 1;
    if (animation != NULL)
    {
        tics = animation->getTicsPerFrame();
        for (i = 0; i < animation->getNames().size(); i++)
        {
            const long frame = indexOf(animation->getNameAt(name, i * tics), flat);
            numbers.add(frame < 0 ? image : frame);
        }
    }
    frames.add(numbers);
    ticsPerFrame.add(tics);
}

long OpenGL1DoomImageRenderer::frameAt(long image, long tic) const
{
    if (image < 0 || frames.get(image).size() == 0)
    {
        return image;
    }
    const ArrayList<long> &numbers = frames.get(image);
    return numbers.get(tic / ticsPerFrame.get(image) % (long)numbers.size());
}

long OpenGL1DoomImageRenderer::imageOf(const DoomSurface &surface) const
{
    return indexOf(surface.getImage(), surface.isFlat());
}

long OpenGL1DoomImageRenderer::indexOf(const String &name, BOOLEAN flat) const
{
    const ArrayList<String> &textures = media.getTextureNames();
    const ArrayList<String> &names = flat ? media.getFlatNames() : textures;
    for (long i = 0; i < names.size(); i++)
    {
        if (names.get(i).equalsIgnoreCase(name))
        {
            const long image = flat ? ((long)(textures.size())) + i : i;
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
