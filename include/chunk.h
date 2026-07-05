#pragma once
#include <cstdint>
#include <vector>
#include "value.h"

enum class OpCode : uint8_t {
    OP_CONSTANT,
    OP_ADD, OP_SUBTRACT, OP_MULTIPLY, OP_DIVIDE,
    OP_NEGATE, OP_NOT,
    OP_EQUAL, OP_GREATER, OP_LESS,
    OP_PRINT, OP_POP,
    OP_DEFINE_GLOBAL, OP_GET_GLOBAL, OP_SET_GLOBAL,
    OP_GET_LOCAL, OP_SET_LOCAL,
    OP_GET_UPVALUE,   // new
    OP_SET_UPVALUE,   // new
    OP_CLOSE_UPVALUE, // new
    OP_JUMP_IF_FALSE, OP_JUMP, OP_LOOP,
    OP_CLOSURE,       // new — replaces OP_CONSTANT for function values
    OP_CALL,
    OP_RETURN
};

struct Chunk {
    std::vector<uint8_t> code;
    std::vector<Value> constants;
    std::vector<int> lines;

    void write(uint8_t byte, int line) {
        code.push_back(byte);
        lines.push_back(line);
    }
    void write(OpCode op, int line) {
        write(static_cast<uint8_t>(op), line);
    }

    size_t addConstant(Value value) {
        constants.push_back(std::move(value));
        return constants.size() - 1;
    }
};