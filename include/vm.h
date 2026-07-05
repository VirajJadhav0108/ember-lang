#pragma once
#include <unordered_map>
#include <string>
#include <vector>
#include "chunk.h"
#include "value.h"

struct CallFrame {
    std::shared_ptr<ObjClosure> closure;
    size_t ip;
    size_t slotsBase;
};

class VM {
public:
    void run(std::shared_ptr<ObjFunction> script);

private:
    std::vector<Value> stack;
    std::vector<CallFrame> frames;
    std::unordered_map<std::string, Value> globals;
    std::vector<std::shared_ptr<ObjUpvalue>> openUpvalues; // upvalues still pointing into the live stack

    Value pop();
    void push(Value v);
    Value& peek(int distanceFromTop = 0);
    bool isTruthy(const Value& v);
    void runtimeError(const std::string& msg);

    void callValue(Value callee, int argCount);
    void callClosure(std::shared_ptr<ObjClosure> closure, int argCount);
    std::shared_ptr<ObjUpvalue> captureUpvalue(size_t stackIndex);
    void closeUpvalues(size_t fromStackIndex);
    Value& getUpvalueValue(std::shared_ptr<ObjUpvalue> uv);
};