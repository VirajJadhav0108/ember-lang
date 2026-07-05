#pragma once
#include <unordered_map>
#include <string>
#include <memory>
#include <stdexcept>
#include "token.h"
#include "value.h"

class Environment : public std::enable_shared_from_this<Environment> {
public:
    Environment(std::shared_ptr<Environment> enclosing = nullptr) : enclosing(enclosing) {}

    void define(const std::string& name, Value value) {
        values[name] = value;
    }

    Value get(const Token& name) {
        auto it = values.find(name.lexeme);
        if (it != values.end()) return it->second;
        if (enclosing) return enclosing->get(name);
        throw std::runtime_error(
            "[Ember] Error at line " + std::to_string(name.line) +
            ": undefined variable '" + name.lexeme + "'.");
    }

    void assign(const Token& name, Value value) {
        auto it = values.find(name.lexeme);
        if (it != values.end()) { it->second = value; return; }
        if (enclosing) { enclosing->assign(name, value); return; }
        throw std::runtime_error(
            "[Ember] Error at line " + std::to_string(name.line) +
            ": undefined variable '" + name.lexeme + "'.");
    }

private:
    std::shared_ptr<Environment> enclosing;
    std::unordered_map<std::string, Value> values;
};