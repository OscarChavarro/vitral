#ifndef __MCP_TEST_TOOLS__
#define __MCP_TEST_TOOLS__

#include <pthread.h>

#include "java/lang/RuntimeException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/network/mcp/McpTool.h"

/**
Tool of the tests: adds two numbers.
*/
class McpAddTestTool : public McpTool {
private:
    int calls;
    pthread_t lastThread;

public:
    McpAddTestTool()
        : McpTool("add", "Adds two numbers",
              "{\"type\":\"object\",\"properties\":{"
              "\"a\":{\"type\":\"number\",\"minimum\":-1000,\"maximum\":1000},"
              "\"b\":{\"type\":\"number\"}},\"required\":[\"a\",\"b\"]}", true, false),
          calls(0), lastThread(pthread_self()) {}

    McpToolResult call(const jackson::databind::JsonNode &arguments) override
    {
        calls++;
        lastThread = pthread_self();
        jackson::databind::JsonNode data = jackson::databind::JsonNode::newObject();
        data.put("sum", jackson::databind::JsonNode::newNumber(
            arguments.path("a").asDouble() + arguments.path("b").asDouble()));
        return McpToolResult::json(data);
    }

    int getCalls() const { return calls; }
    pthread_t getLastThread() const { return lastThread; }
};

/**
Tool of the tests that throws an exception.
*/
class McpFailingTestTool : public McpTool {
public:
    McpFailingTestTool() : McpTool("fail", "Always fails", "", false, true) {}

    McpToolResult call(const jackson::databind::JsonNode &) override
    {
        throw java::RuntimeException("There is no picture with id 7");
    }
};

#endif
