#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/Thread.h"

/**
Uses more stack than the system gives by default, usually 8 MB.
*/
class ThreadTestStackUser : public Runnable {
  private:
    long sum;

  public:
    ThreadTestStackUser(): sum(0) {}

    long
    getSum() const
    {
        return sum;
    }

    void
    run()
    {
#ifndef VITRAL_WITHOUT_PTHREADS
        volatile unsigned char room[24 * 1024 * 1024];
        for ( unsigned long i = 0; i < sizeof(room); i += 4096 ) {
            room[i] = 1;
            sum += room[i];
        }
#endif
    }
};

/*
C++ port note: without POSIX threads (VITRAL_WITHOUT_PTHREADS) no thread
starts, so only the name is tested.
*/
TEST(ThreadTest, threadHasTheStackThatWasAsked)
{
    // 1. Arrange
    ThreadTestStackUser user;
    Thread thread(NULL, &user, "stack", 32L * 1024L * 1024L);

    // Action
    thread.start();
    thread.join();

    // Assert
#ifndef VITRAL_WITHOUT_PTHREADS
    EXPECT_EQ(24 * 256, user.getSum());
#endif
    EXPECT_STREQ("stack", thread.getName().c_str());
}

VITRAL_TEST_MAIN()
