#include "vsdk/toolkit/media/sound/mpg123/Mpg123StreamDecoder.h"

#include "java/io/IOException.h"

Mpg123StreamDecoder::Mpg123StreamDecoder(bool isGapless) : handle(nullptr), sampleRate(0), channels(0)
{
    // From version 1.27 it does nothing, and before it can be called many times
    mpg123_init();
    int error = MPG123_OK;
    handle = mpg123_new(nullptr, &error);
    if (handle == nullptr)
    {
        throw java::IOException(mpg123_plain_strerror(error));
    }
    mpg123_param(handle, MPG123_ADD_FLAGS, MPG123_QUIET, 0.0);
    mpg123_param(handle, isGapless ? MPG123_ADD_FLAGS : MPG123_REMOVE_FLAGS, MPG123_GAPLESS, 0.0);
    const long *rates = nullptr;
    size_t rateCount = 0;
    mpg123_rates(&rates, &rateCount);
    mpg123_format_none(handle);
    for (size_t i = 0; i < rateCount; i++)
    {
        mpg123_format(handle, rates[i], MPG123_MONO | MPG123_STEREO, MPG123_ENC_SIGNED_16);
    }
    if (mpg123_open_feed(handle) != MPG123_OK)
    {
        const java::IOException problem(mpg123_strerror(handle));
        mpg123_delete(handle);
        throw problem;
    }
}

Mpg123StreamDecoder::~Mpg123StreamDecoder()
{
    mpg123_delete(handle);
}

void Mpg123StreamDecoder::throwError() const
{
    throw java::IOException(mpg123_strerror(handle));
}

void Mpg123StreamDecoder::open()
{
    if (mpg123_open_feed(handle) != MPG123_OK)
    {
        throwError();
    }
}

void Mpg123StreamDecoder::reset()
{
    mpg123_close(handle);
    sampleRate = 0;
    channels = 0;
    open();
}

void Mpg123StreamDecoder::feed(const unsigned char *bytesRef, int count)
{
    if (count > 0 && mpg123_feed(handle, bytesRef, static_cast<size_t>(count)) != MPG123_OK)
    {
        throwError();
    }
}

int Mpg123StreamDecoder::read(short *samplesRef, int maximumFrames)
{
    for (;;)
    {
        // Until the format is known there may be two channels
        const size_t frameSize = sizeof(short) * static_cast<size_t>(channels > 0 ? channels : MPG123_STEREO);
        size_t written = 0;
        const int status = mpg123_read(handle, samplesRef, frameSize * static_cast<size_t>(maximumFrames), &written);
        if (status == MPG123_NEW_FORMAT)
        {
            // It comes before the samples of that format
            long rate = 0;
            int encoding = 0;
            mpg123_getformat(handle, &rate, &channels, &encoding);
            sampleRate = static_cast<int>(rate);
            if (written == 0)
            {
                continue;
            }
        }
        else if (status != MPG123_OK && status != MPG123_NEED_MORE && status != MPG123_DONE)
        {
            throwError();
        }
        return static_cast<int>(written / (sizeof(short) * static_cast<size_t>(channels > 0 ? channels : 1)));
    }
}

int Mpg123StreamDecoder::getSampleRate() const
{
    return sampleRate;
}

int Mpg123StreamDecoder::getChannels() const
{
    return channels;
}
