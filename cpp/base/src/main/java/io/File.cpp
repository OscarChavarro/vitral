#include <cerrno>
#include <cstdio>
#include <cstring>

#include "java/io/File.h"
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include "java/nio/file/Path.h"
#include "java/util/ArrayList.txx"
namespace java {

bool
File::isValidPath(const char *rawPathRef) {
    return rawPathRef != nullptr && rawPathRef[0] != '\0';
}

bool
File::canOpenWithMode(const char *rawPathRef, const char *modeRef, int *errorCodeRef) {
    errno = 0;
    /// BORROW: result of `fopen`; valid in this function; never deleted here.
    FILE *probeRef = std::fopen(rawPathRef, modeRef);
    if ( probeRef == nullptr ) {
        if ( errorCodeRef != nullptr ) {
            *errorCodeRef = errno;
        }
        return false;
    }
    std::fclose(probeRef);
    if ( errorCodeRef != nullptr ) {
        *errorCodeRef = 0;
    }
    return true;
}

bool
File::isDirectoryByReadProbe(const char *rawPathRef) {
    int openError = 0;
    if ( canOpenWithMode(rawPathRef, "rb", &openError) ) {
        errno = 0;
        /// BORROW: result of `fopen`; valid in this function; never deleted here.
        FILE *probeRef = std::fopen(rawPathRef, "rb");
        if ( probeRef == nullptr ) {
            return false;
        }
        unsigned char byteProbe = 0;
        errno = 0;
        const std::size_t readCount = std::fread(&byteProbe, 1, 1, probeRef);
        const bool isDirectory = (readCount == 0) && (std::ferror(probeRef) != 0) && (errno == EISDIR);
        std::fclose(probeRef);
        return isDirectory;
    }

    if ( openError == EISDIR ) {
        return true;
    }

    const std::size_t pathLength = std::strlen(rawPathRef);
    /// OWN: deleted in this function.
    char *slashPath = new char[pathLength + 2];
    std::memcpy(slashPath, rawPathRef, pathLength);
    slashPath[pathLength] = '/';
    slashPath[pathLength + 1] = '\0';

    int slashError = 0;
    const bool slashOpenOk = canOpenWithMode(slashPath, "rb", &slashError);
    delete[] slashPath;
    if ( slashOpenOk ) {
        return true;
    }
    return slashError == EISDIR || slashError == EACCES || slashError == EPERM;
}

File::File(const char *pathRef):
    path(pathRef)
{
}

File::File(const java::String &path):
    path(path)
{
}

File::~File() {
    dispose();
}

void
File::dispose() {
    path.dispose();
}

java::String
File::getPath() const {
    return path;
}

java::String
File::getAbsolutePath() const {
    if ( path.length() > 0 && path.charAt(0) == '/' ) {
        return path;
    }
    char buffer[4096];
    if ( getcwd(buffer, sizeof(buffer)) == nullptr ) {
        return path;
    }
    java::String cwd(buffer);
    if ( path.length() == 0 ) {
        return cwd;
    }
    return cwd + "/" + path;
}

java::String
File::getName() const {
    const int separator = path.indexOf('/');
    if ( separator < 0 ) {
        return path;
    }
    int tailStart = separator + 1;
    int lastSeparator = separator;
    while ( true ) {
        const int nextSeparator = path.indexOf('/', tailStart);
        if ( nextSeparator < 0 ) {
            break;
        }
        lastSeparator = nextSeparator;
        tailStart = nextSeparator + 1;
    }
    return path.substring(lastSeparator + 1);
}

bool
File::exists() const {
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char *rawPathRef = path.c_str();
    if ( !isValidPath(rawPathRef) ) {
        return false;
    }

    int readError = 0;
    if ( canOpenWithMode(rawPathRef, "rb", &readError) ) {
        return true;
    }
    if ( readError == EACCES || readError == EPERM || readError == EISDIR ) {
        return true;
    }
    return isDirectoryByReadProbe(rawPathRef);
}

bool
File::isDirectory() const {
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char *rawPathRef = path.c_str();
    if ( !isValidPath(rawPathRef) ) {
        return false;
    }

    return isDirectoryByReadProbe(rawPathRef);
}

bool
File::isFile() const {
    if ( !exists() ) {
        return false;
    }
    return !isDirectory();
}

bool
File::canRead() const {
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char *rawPathRef = path.c_str();
    if ( !isValidPath(rawPathRef) ) {
        return false;
    }
    // As Java, the permission of the file or the directory, which must exist
    return access(rawPathRef, R_OK) == 0;
}

bool
File::canWrite() const {
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char *rawPathRef = path.c_str();
    if ( !isValidPath(rawPathRef) ) {
        return false;
    }
    // As Java, the permission of the file or the directory, which must
    // exist. Opening it to append would create it, and fails on a directory
    return access(rawPathRef, W_OK) == 0;
}

bool
File::mkdirs() const {
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char *rawPathRef = path.c_str();
    if ( !isValidPath(rawPathRef) ) {
        return false;
    }

    if ( isDirectoryByReadProbe(rawPathRef) ) {
        return true;
    }

    const std::size_t len = std::strlen(rawPathRef);
    /// OWN: deleted in this function.
    char *tmp = new char[len + 1];
    std::memcpy(tmp, rawPathRef, len + 1);

    for ( std::size_t i = 1; i < len; i++ ) {
        if ( tmp[i] == '/' ) {
            tmp[i] = '\0';
            mkdir(tmp, 0775);
            tmp[i] = '/';
        }
    }

    errno = 0;
    const bool created = (mkdir(tmp, 0775) == 0);
    delete[] tmp;

    return created || isDirectoryByReadProbe(rawPathRef);
}

bool
File::renameTo(const File &dest) const {
    const java::String from = toPath().toString();
    const java::String to = dest.toPath().toString();
    return std::rename(from.c_str(), to.c_str()) == 0;
}

java::Path
File::toPath() const {
    return Path::of(path);
}

java::ArrayList<java::String>
File::list() const {
    java::ArrayList<java::String> names;
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char *rawPathRef = path.c_str();
    if ( !isValidPath(rawPathRef) ) {
        return names;
    }
    /// BORROW: result of `opendir`; valid in this function; never deleted here.
    DIR *dirRef = opendir(rawPathRef);
    if ( dirRef == nullptr ) {
        return names;
    }
    /// BORROW: result of `readdir`; valid in this function; never deleted here.
    struct dirent *entryRef;
    while ( (entryRef = readdir(dirRef)) != nullptr ) {
        if ( std::strcmp(entryRef->d_name, ".") == 0 || std::strcmp(entryRef->d_name, "..") == 0 ) {
            continue;
        }
        names.add(java::String(entryRef->d_name));
    }
    closedir(dirRef);
    return names;
}

java::ArrayList<java::File*>
File::listFiles() const {
    java::ArrayList<java::File*> files;
    java::ArrayList<java::String> names = list();
    const java::String base = path;
    const bool needsSlash = base.length() > 0 && base.charAt(base.length() - 1) != '/';
    for ( long int i = 0; i < names.size(); i++ ) {
        std::size_t total = std::strlen(base.c_str()) + std::strlen(names.get(i).c_str()) + 2;
        /// OWN: deleted in this function.
        char *full = new char[total];
        std::snprintf(full, total, "%s%s%s", base.c_str(), needsSlash ? "/" : "", names.get(i).c_str());
        files.add(new File(full));
        delete[] full;
    }
    return files;
}

}
