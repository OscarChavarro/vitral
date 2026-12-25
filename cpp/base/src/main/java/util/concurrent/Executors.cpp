#include "java/util/ArrayDeque.h"
#include "java/util/ArrayList.txx"
#include "java/util/concurrent/Executors.h"
#include "java/util/concurrent/locks/ReentrantLock.h"

namespace java {

namespace {

class DefaultThreadFactory : public ThreadFactory {
  public:
    /// BORROW: `taskRef`: task of the caller; must live until its `run` ends; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    virtual Thread *newThread(Runnable *taskRef)
    {
        return new Thread(taskRef);
    }
};

}

/**
The executor of `Executors::newFixedThreadPool`. Its threads run the executor
itself, whose `run` takes the tasks of the queue until the shutdown.

Without POSIX threads (`VITRAL_WITH_POSIX_THREADS`), each task runs when it is
submitted, in the thread of the caller.
*/
class FixedThreadPoolExecutor : public ExecutorService, public Runnable {
  private:
    ReentrantLock lock;
    // There is a task in the queue, or the threads have to end
    /// OWN: deleted in `FixedThreadPoolExecutor::~FixedThreadPoolExecutor`.
    Condition *workAvailable;
    /// OWN: elements deleted after they run in `run`, or without running in `shutdownNow`.
    ArrayDeque<TaskBase *> tasks;
    /// OWN: elements joined and deleted in `shutdownNow`, called by the destructor.
    ArrayList<Thread *> workers;
    bool stopped;

    FixedThreadPoolExecutor(const FixedThreadPoolExecutor &other);
    FixedThreadPoolExecutor &operator=(const FixedThreadPoolExecutor &other);

  public:
    /// BORROW: `threadFactoryRef`: valid during the call; never deleted here.
    FixedThreadPoolExecutor(int numberOfThreads, ThreadFactory *threadFactoryRef)
        : workAvailable(lock.newCondition()), tasks(), workers(), stopped(false)
    {
#ifdef VITRAL_WITH_POSIX_THREADS
        const int count = numberOfThreads < 1 ? 1 : numberOfThreads;
        for ( int i = 0; i < count; i++ ) {
            workers.add(threadFactoryRef->newThread(this));
        }
        try {
            for ( long int j = 0; j < workers.size(); j++ ) {
                workers.get(j)->start();
            }
        }
        catch ( ... ) {
            // The destructor does not run: the threads that did start use
            // this object, so they have to end here
            shutdownNow();
            delete workAvailable;
            throw;
        }
#else
        (void)numberOfThreads;
        (void)threadFactoryRef;
#endif
    }

    virtual ~FixedThreadPoolExecutor()
    {
        shutdownNow();
        delete workAvailable;
    }

    /**
    Body of the threads of the pool.
    */
    virtual void run()
    {
        while ( true ) {
            lock.lock();
            while ( tasks.isEmpty() && !stopped ) {
                workAvailable->await();
            }
            if ( tasks.isEmpty() ) {
                lock.unlock();
                return;
            }
            /// OWN: task taken out of the queue; deleted in this function after it runs.
            TaskBase *task = tasks.peekFirst();
            tasks.removeFirst();
            lock.unlock();

            task->run();
            delete task;
        }
    }

    virtual void shutdownNow()
    {
        lock.lock();
        const bool first = !stopped;
        stopped = true;
        // As in Java, the tasks that did not start never run
        while ( !tasks.isEmpty() ) {
            delete tasks.peekFirst();
            tasks.removeFirst();
        }
        workAvailable->signalAll();
        lock.unlock();
        if ( !first ) {
            return;
        }

        for ( long int i = 0; i < workers.size(); i++ ) {
            workers.get(i)->join();
            delete workers.get(i);
        }
        workers.clear();
    }

  protected:
    /// BORROW: `taskRef`: valid during the call; never deleted here.
    virtual bool enqueue(TaskBase *taskRef)
    {
        lock.lock();
        if ( stopped ) {
            lock.unlock();
            return false;
        }
#ifdef VITRAL_WITH_POSIX_THREADS
        tasks.addLast(taskRef);
        lock.unlock();
        // Out of the lock, so that the thread that wakes up finds it free
        workAvailable->signal();
#else
        lock.unlock();
        taskRef->run();
        delete taskRef;
#endif
        return true;
    }
};

ExecutorService *
Executors::newFixedThreadPool(int numberOfThreads)
{
    DefaultThreadFactory threadFactory;
    return newFixedThreadPool(numberOfThreads, &threadFactory);
}

ExecutorService *
Executors::newFixedThreadPool(int numberOfThreads, ThreadFactory *threadFactoryRef)
{
    return new FixedThreadPoolExecutor(numberOfThreads, threadFactoryRef);
}

}
