#include "vm.h"
#include <iostream>
#include <stdexcept>

Value VM::pop() {
    Value v = stack.back();
    stack.pop_back();
    return v;
}

void VM::push(Value v) {
    stack.push_back(std::move(v));
}

Value& VM::peek(int distanceFromTop) {
    return stack[stack.size() - 1 - distanceFromTop];
}

bool VM::isTruthy(const Value& v) {
    if (std::holds_alternative<std::monostate>(v)) return false;
    if (std::holds_alternative<bool>(v)) return std::get<bool>(v);
    return true;
}

void VM::runtimeError(const std::string& msg) {
    int line = -1;
    if (!frames.empty()) {
        CallFrame& frame = frames.back();
        auto& lines = frame.closure->function->chunk->lines;
        if (frame.ip > 0 && frame.ip - 1 < lines.size()) line = lines[frame.ip - 1];
    }
    throw std::runtime_error("[Ember/VM] Error at line " + std::to_string(line) + ": " + msg);
}
Value& VM::getUpvalueValue(std::shared_ptr<ObjUpvalue> uv) {
    if (uv->isClosed) return *uv->closed;
    return stack[uv->stackIndex];
}
std::shared_ptr<ObjUpvalue> VM::captureUpvalue(size_t stackIndex) {
    for (auto& uv : openUpvalues) {
        if (!uv->isClosed && uv->stackIndex == stackIndex) return uv;
    }
    auto upvalue = std::make_shared<ObjUpvalue>();
    upvalue->stackIndex = stackIndex;
    openUpvalues.push_back(upvalue);
    return upvalue;
}

void VM::closeUpvalues(size_t fromStackIndex) {
    for (auto it = openUpvalues.begin(); it != openUpvalues.end(); ) {
        if (!(*it)->isClosed && (*it)->stackIndex >= fromStackIndex) {
            (*it)->closed = std::make_shared<Value>(stack[(*it)->stackIndex]);
            (*it)->isClosed = true;
            it = openUpvalues.erase(it);
        } else {
            ++it;
        }
    }
}

void VM::callClosure(std::shared_ptr<ObjClosure> closure, int argCount) {
    if (argCount != closure->function->arity) {
        runtimeError("expected " + std::to_string(closure->function->arity) +
                      " arguments but got " + std::to_string(argCount) + ".");
        return;
    }
    CallFrame frame;
    frame.closure = closure;
    frame.ip = 0;
    frame.slotsBase = stack.size() - argCount;
    frames.push_back(frame);
}

void VM::callValue(Value callee, int argCount) {
    if (!std::holds_alternative<std::shared_ptr<ObjClosure>>(callee)) {
        runtimeError("can only call functions.");
        return;
    }
    callClosure(std::get<std::shared_ptr<ObjClosure>>(callee), argCount);
}

void VM::run(std::shared_ptr<ObjFunction> script) {
    auto scriptClosure = std::make_shared<ObjClosure>();
    scriptClosure->function = script;
    callClosure(scriptClosure, 0);

    while (true) {
        CallFrame* frame = &frames.back();
        Chunk& chunk = *frame->closure->function->chunk;

        OpCode instruction = static_cast<OpCode>(chunk.code[frame->ip++]);
        switch (instruction) {
            case OpCode::OP_CONSTANT: {
                uint8_t idx = chunk.code[frame->ip++];
                push(chunk.constants[idx]);
                break;
            }
            case OpCode::OP_ADD: {
                Value b = pop(), a = pop();
                if (std::holds_alternative<double>(a) && std::holds_alternative<double>(b)) {
                    push(std::get<double>(a) + std::get<double>(b));
                } else if (std::holds_alternative<std::string>(a) && std::holds_alternative<std::string>(b)) {
                    push(std::get<std::string>(a) + std::get<std::string>(b));
                } else {
                    runtimeError("operands must be two numbers or two strings.");
                }
                break;
            }
            case OpCode::OP_SUBTRACT: { Value b = pop(), a = pop(); push(std::get<double>(a) - std::get<double>(b)); break; }
            case OpCode::OP_MULTIPLY: { Value b = pop(), a = pop(); push(std::get<double>(a) * std::get<double>(b)); break; }
            case OpCode::OP_DIVIDE: {
                Value b = pop(), a = pop();
                if (std::get<double>(b) == 0) runtimeError("division by zero.");
                push(std::get<double>(a) / std::get<double>(b));
                break;
            }
            case OpCode::OP_NEGATE: { Value a = pop(); push(-std::get<double>(a)); break; }
            case OpCode::OP_NOT: { Value a = pop(); push(!isTruthy(a)); break; }
            case OpCode::OP_EQUAL: { Value b = pop(), a = pop(); push(a == b); break; }
            case OpCode::OP_GREATER: { Value b = pop(), a = pop(); push(std::get<double>(a) > std::get<double>(b)); break; }
            case OpCode::OP_LESS: { Value b = pop(), a = pop(); push(std::get<double>(a) < std::get<double>(b)); break; }
            case OpCode::OP_PRINT: { Value v = pop(); std::cout << stringifyValue(v) << "\n"; break; }
            case OpCode::OP_POP: { pop(); break; }
            case OpCode::OP_DEFINE_GLOBAL: {
                uint8_t idx = chunk.code[frame->ip++];
                globals[std::get<std::string>(chunk.constants[idx])] = pop();
                break;
            }
            case OpCode::OP_GET_GLOBAL: {
                uint8_t idx = chunk.code[frame->ip++];
                std::string name = std::get<std::string>(chunk.constants[idx]);
                auto it = globals.find(name);
                if (it == globals.end()) { runtimeError("undefined variable '" + name + "'."); break; }
                push(it->second);
                break;
            }
            case OpCode::OP_SET_GLOBAL: {
                uint8_t idx = chunk.code[frame->ip++];
                std::string name = std::get<std::string>(chunk.constants[idx]);
                if (globals.find(name) == globals.end()) { runtimeError("undefined variable '" + name + "'."); break; }
                globals[name] = stack.back();
                break;
            }
            case OpCode::OP_GET_LOCAL: {
                uint8_t slot = chunk.code[frame->ip++];
                push(stack[frame->slotsBase + slot]);
                break;
            }
            case OpCode::OP_SET_LOCAL: {
                uint8_t slot = chunk.code[frame->ip++];
                stack[frame->slotsBase + slot] = stack.back();
                break;
            }
            case OpCode::OP_GET_UPVALUE: {
                uint8_t slot = chunk.code[frame->ip++];
                push(getUpvalueValue(frame->closure->upvalues[slot]));
                break;
            }
            case OpCode::OP_SET_UPVALUE: {
                uint8_t slot = chunk.code[frame->ip++];
                getUpvalueValue(frame->closure->upvalues[slot]) = stack.back();
                break;
            }
            case OpCode::OP_CLOSE_UPVALUE: {
                closeUpvalues(stack.size() - 1);
                pop();
                break;
            }
            case OpCode::OP_JUMP_IF_FALSE: {
                uint8_t hi = chunk.code[frame->ip++], lo = chunk.code[frame->ip++];
                uint16_t offset = (static_cast<uint16_t>(hi) << 8) | lo;
                if (!isTruthy(stack.back())) frame->ip += offset;
                break;
            }
            case OpCode::OP_JUMP: {
                uint8_t hi = chunk.code[frame->ip++], lo = chunk.code[frame->ip++];
                frame->ip += (static_cast<uint16_t>(hi) << 8) | lo;
                break;
            }
            case OpCode::OP_LOOP: {
                uint8_t hi = chunk.code[frame->ip++], lo = chunk.code[frame->ip++];
                frame->ip -= (static_cast<uint16_t>(hi) << 8) | lo;
                break;
            }
            case OpCode::OP_CLOSURE: {
                uint8_t idx = chunk.code[frame->ip++];
                auto function = std::get<std::shared_ptr<ObjFunction>>(chunk.constants[idx]);
                auto closure = std::make_shared<ObjClosure>();
                closure->function = function;
                for (auto& desc : function->upvalueDescriptors) {
                    bool isLocal = chunk.code[frame->ip++] != 0;
                    uint8_t index = chunk.code[frame->ip++];
                    if (isLocal) {
                        closure->upvalues.push_back(captureUpvalue(frame->slotsBase + index));
                    } else {
                        closure->upvalues.push_back(frame->closure->upvalues[index]);
                    }
                }
                push(closure);
                break;
            }
            case OpCode::OP_CALL: {
                uint8_t argCount = chunk.code[frame->ip++];
                Value callee = peek(argCount);
                callValue(callee, argCount);
                continue; // frames vector may have reallocated — re-fetch frame at loop top
            }
            case OpCode::OP_RETURN: {
                Value result = pop();
                CallFrame finishedFrame = frames.back();
                frames.pop_back();

                closeUpvalues(finishedFrame.slotsBase); // close any upvalues into the frame that's disappearing

                if (frames.empty()) {
                    return;
                }

                stack.resize(finishedFrame.slotsBase - 1);
                push(result);
                continue;
            }
            default:
                runtimeError("unknown opcode.");
        }
    }
}