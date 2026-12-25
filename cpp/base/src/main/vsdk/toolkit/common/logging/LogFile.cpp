#include "java/io/FileOutputStream.h"
#include "java/io/IOException.h"
#include "java/io/OutputStream.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/common/logging/LogFile.h"
#include "vsdk/toolkit/common/logging/Logger.h"

LogFile::LogFile():
    ownedStream(nullptr),
    streamRef(nullptr)
{
}

LogFile::~LogFile()
{
    Logger::forgetOutput(this);
    close();
}

bool LogFile::open(const java::String &fileName)
{
    close();
    /// OWN: deleted in this function, handed to `ownedStream`.
    java::FileOutputStream *file = new java::FileOutputStream(fileName.c_str());
    if ( !file->getFD().valid() ) {
        delete file;
        return false;
    }
    ownedStream = file;
    streamRef = file;
    return true;
}

bool LogFile::open(java::OutputStream *outputStreamRef)
{
    close();
    streamRef = outputStreamRef;
    return streamRef != nullptr;
}

bool LogFile::isOpen() const
{
    return streamRef != nullptr;
}

void LogFile::write(const java::String &text)
{
    if ( streamRef == nullptr || text.length() == 0 ) {
        return;
    }
    try {
        streamRef->write(reinterpret_cast<const unsigned char *>(text.c_str()), 0, text.length());
        streamRef->flush();
    }
    catch ( const java::IOException & ) {
        close();
    }
}

void LogFile::close()
{
    if ( streamRef == nullptr ) {
        return;
    }
    /// BORROW: the stream that this log leaves; valid in this function; never deleted through this
    /// pointer.
    java::OutputStream *closingRef = streamRef;
    /// OWN: the same stream when this log made it, else null; deleted in this function.
    java::OutputStream *closingOwned = ownedStream;
    streamRef = nullptr;
    ownedStream = nullptr;
    try {
        closingRef->close();
    }
    catch ( const java::IOException & ) {
        // The log is closed anyway: nothing more is written to it
    }
    delete closingOwned;
}
