#include "AgentClientListener.h"

AgentClientListener::AgentClientListener()
    : lock(), changed(lock.newCondition()), connected(false), ended(false), answered(false), answer()
{
}

AgentClientListener::~AgentClientListener()
{
    delete changed;
}

void AgentClientListener::onOpen(java::net::http::WebSocket &)
{
    lock.lock();
    connected = true;
    changed->signalAll();
    lock.unlock();
}

void AgentClientListener::onText(java::net::http::WebSocket &, const java::String &text)
{
    lock.lock();
    answered = true;
    answer = text;
    changed->signalAll();
    lock.unlock();
}

void AgentClientListener::onClose(java::net::http::WebSocket &, int, const java::String &)
{
    end();
}

void AgentClientListener::onError(java::net::http::WebSocket &, const java::Throwable &)
{
    end();
}

void AgentClientListener::end()
{
    lock.lock();
    ended = true;
    changed->signalAll();
    lock.unlock();
}

bool AgentClientListener::waitForConnection()
{
    lock.lock();
    while (!connected && !ended)
    {
        changed->await();
    }
    const bool result = connected;
    lock.unlock();
    return result;
}

bool AgentClientListener::waitForAnswer(java::String &text)
{
    lock.lock();
    while (!answered && !ended)
    {
        changed->await();
    }
    const bool result = answered;
    answered = false;
    text = answer;
    lock.unlock();
    return result;
}
