#ifndef __TEST_RESOURCE_LIMIT__
#define __TEST_RESOURCE_LIMIT__

#include <fcntl.h>
#include <sys/resource.h>
#include <unistd.h>

// Test support: a lower limit of a resource of this process, which has its
// former value again when the object goes out of scope.
class ResourceLimit {
  private:
#ifdef __USE_GNU
    __rlimit_resource resource;
#else
    int resource;
#endif
    struct rlimit former;

  public:
    ResourceLimit(decltype(resource) resource, rlim_t value) : resource(resource), former()
    {
        getrlimit(resource, &former);
        struct rlimit lower = former;
        lower.rlim_cur = value;
        setrlimit(resource, &lower);
    }

    ResourceLimit(const ResourceLimit &) = delete;
    ResourceLimit &operator=(const ResourceLimit &) = delete;
    ~ResourceLimit() { setrlimit(resource, &former); }
};

// Test support: only `count` descriptors more can be opened in the scope of
// the object.
class FreeDescriptors {
  private:
    ResourceLimit limit;

    static rlim_t
    limitFor(int count)
    {
        rlim_t next = 0;
        while ( true ) {
            if ( fcntl(static_cast<int>(next), F_GETFD) == -1 && count-- == 0 ) {
                return next;
            }
            next++;
        }
    }

  public:
    explicit FreeDescriptors(int count) : limit(RLIMIT_NOFILE, limitFor(count)) {}
};

#endif
