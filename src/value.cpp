#include "value.h"
#include <sstream>

std::string stringifyValue(const Value& value) {
    if (std::holds_alternative<std::monostate>(value)) return "nil";
    if (std::holds_alternative<double>(value)) {
        double d = std::get<double>(value);
        std::ostringstream oss;
        oss << d;
        return oss.str();
    }
    if (std::holds_alternative<std::shared_ptr<ObjClosure>>(value)) {
    auto cl = std::get<std::shared_ptr<ObjClosure>>(value);
    return "<fn " + cl->function->name + ">";
    }
    if (std::holds_alternative<std::string>(value)) return std::get<std::string>(value);
    if (std::holds_alternative<std::shared_ptr<ObjFunction>>(value)) {
    auto fn = std::get<std::shared_ptr<ObjFunction>>(value);
    return "<fn " + fn->name + ">";
    }
    if (std::holds_alternative<bool>(value)) return std::get<bool>(value) ? "true" : "false";
    return "<function>";
}

bool isTruthy(const Value& value) {
    if (std::holds_alternative<std::monostate>(value)) return false;
    if (std::holds_alternative<bool>(value)) return std::get<bool>(value);
    return true; // numbers, strings, functions are all truthy in Ember
}