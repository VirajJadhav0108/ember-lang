#pragma once
#include <variant>
#include <string>
#include <memory>
#include <vector>
#include <cstdint>

struct FunctionStmt;
class Environment;
struct Chunk;
struct ObjClosure; // forward declare only — shared_ptr can hold an incomplete type

struct FunctionValue {
    FunctionStmt* declaration;
    std::shared_ptr<Environment> closure;
};

struct UpvalueDescriptor {
    bool isLocal;
    uint8_t index;
};

struct ObjFunction {
    std::string name;
    int arity = 0;
    std::shared_ptr<Chunk> chunk;
    std::vector<UpvalueDescriptor> upvalueDescriptors;
};

// Value is fully defined here, BEFORE ObjUpvalue needs it
using Value = std::variant<std::monostate, double, std::string, bool,
                            std::shared_ptr<FunctionValue>,
                            std::shared_ptr<ObjFunction>,
                            std::shared_ptr<ObjClosure>>;

struct ObjUpvalue {
    size_t stackIndex;
    std::shared_ptr<Value> closed; // Value is complete by this point, no issue
    bool isClosed = false;
};

struct ObjClosure {
    std::shared_ptr<ObjFunction> function;
    std::vector<std::shared_ptr<ObjUpvalue>> upvalues;
};

std::string stringifyValue(const Value& value);
bool isTruthy(const Value& value);