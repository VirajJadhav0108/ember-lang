#include "interpreter.h"
#include <iostream>
#include <stdexcept>
struct ReturnException {
    Value value;
};
Interpreter::Interpreter() {
    environment = std::make_shared<Environment>();
}

void Interpreter::interpret(std::vector<std::unique_ptr<Stmt>>& statements) {
    for (auto& stmt : statements) {
        execute(stmt.get());
    }
}

// ---------- Expression evaluation ----------

Value Interpreter::evaluate(Expr* expr) {
    if (auto e = dynamic_cast<LiteralExpr*>(expr)) return evaluateLiteral(e);
    if (auto e = dynamic_cast<BinaryExpr*>(expr)) return evaluateBinary(e);
    if (auto e = dynamic_cast<UnaryExpr*>(expr)) return evaluateUnary(e);
    if (auto e = dynamic_cast<VariableExpr*>(expr)) return evaluateVariable(e);
    if (auto e = dynamic_cast<AssignExpr*>(expr)) return evaluateAssign(e);
    if (auto e = dynamic_cast<CallExpr*>(expr)) return evaluateCall(e);
    throw std::runtime_error("[Ember] Error: unknown expression type.");
}

Value Interpreter::evaluateLiteral(LiteralExpr* expr) {
    if (expr->isNil) return std::monostate{};
    if (expr->isBool) return expr->boolValue;
    if (expr->isString) return expr->stringValue;
    return expr->numberValue;
}

Value Interpreter::evaluateBinary(BinaryExpr* expr) {
    Value left = evaluate(expr->left.get());
    Value right = evaluate(expr->right.get());
    int line = expr->op.line;

    switch (expr->op.type) {
        case TokenType::PLUS:
            // support both number addition AND string concatenation
            if (std::holds_alternative<double>(left) && std::holds_alternative<double>(right)) {
                return std::get<double>(left) + std::get<double>(right);
            }
            if (std::holds_alternative<std::string>(left) && std::holds_alternative<std::string>(right)) {
                return std::get<std::string>(left) + std::get<std::string>(right);
            }
            throw std::runtime_error("[Ember] Error at line " + std::to_string(line) + ": operands must be two numbers or two strings.");

        case TokenType::MINUS:
            return std::get<double>(left) - std::get<double>(right);
        case TokenType::STAR:
            return std::get<double>(left) * std::get<double>(right);
        case TokenType::SLASH:
            if (std::get<double>(right) == 0) {
                throw std::runtime_error("[Ember] Error at line " + std::to_string(line) + ": division by zero.");
            }
            return std::get<double>(left) / std::get<double>(right);

        case TokenType::GREATER:
            return std::get<double>(left) > std::get<double>(right);
        case TokenType::GREATER_EQUAL:
            return std::get<double>(left) >= std::get<double>(right);
        case TokenType::LESS:
            return std::get<double>(left) < std::get<double>(right);
        case TokenType::LESS_EQUAL:
            return std::get<double>(left) <= std::get<double>(right);

        case TokenType::EQUAL_EQUAL:
            return left == right;
        case TokenType::BANG_EQUAL:
            return !(left == right);

        case TokenType::AND:
            return isTruthy(left) ? right : left;
        case TokenType::OR:
            return isTruthy(left) ? left : right;

        default:
            throw std::runtime_error("[Ember] Error at line " + std::to_string(line) + ": unknown binary operator.");
    }
}

Value Interpreter::evaluateUnary(UnaryExpr* expr) {
    Value right = evaluate(expr->right.get());
    switch (expr->op.type) {
        case TokenType::MINUS:
            return -std::get<double>(right);
        case TokenType::BANG:
            return !isTruthy(right);
        default:
            throw std::runtime_error("[Ember] Error: unknown unary operator.");
    }
}

Value Interpreter::evaluateVariable(VariableExpr* expr) {
    return environment->get(expr->name);
}

Value Interpreter::evaluateAssign(AssignExpr* expr) {
    Value value = evaluate(expr->value.get());
    environment->assign(expr->name, value);
    return value;
}

// ---------- Statement execution ----------

void Interpreter::execute(Stmt* stmt) {
    if (auto s = dynamic_cast<ExpressionStmt*>(stmt)) { executeExpressionStmt(s); return; }
    if (auto s = dynamic_cast<PrintStmt*>(stmt)) { executePrintStmt(s); return; }
    if (auto s = dynamic_cast<VarStmt*>(stmt)) { executeVarStmt(s); return; }
    if (auto s = dynamic_cast<BlockStmt*>(stmt)) { executeBlockStmt(s); return; }
    if (auto s = dynamic_cast<IfStmt*>(stmt)) { executeIfStmt(s); return; }
    if (auto s = dynamic_cast<WhileStmt*>(stmt)) { executeWhileStmt(s); return; }
    if (auto s = dynamic_cast<FunctionStmt*>(stmt)) { executeFunctionStmt(s); return; }
    if (auto s = dynamic_cast<ReturnStmt*>(stmt)) { executeReturnStmt(s); return; }
    throw std::runtime_error("[Ember] Error: unknown statement type.");
}
void Interpreter::executeFunctionStmt(FunctionStmt* stmt) {
    auto func = std::make_shared<FunctionValue>();
    func->declaration = stmt;
    func->closure = environment; // capture the CURRENT scope at definition time
    environment->define(stmt->name.lexeme, func);
}

void Interpreter::executeReturnStmt(ReturnStmt* stmt) {
    Value value = std::monostate{};
    if (stmt->value) {
        value = evaluate(stmt->value.get());
    }
    throw ReturnException{value};
}

Value Interpreter::evaluateCall(CallExpr* expr) {
    Value calleeVal = evaluate(expr->callee.get());

    if (!std::holds_alternative<std::shared_ptr<FunctionValue>>(calleeVal)) {
        throw std::runtime_error(
            "[Ember] Error at line " + std::to_string(expr->closingParen.line) +
            ": can only call functions.");
    }
    auto func = std::get<std::shared_ptr<FunctionValue>>(calleeVal);

    std::vector<Value> arguments;
    for (auto& argExpr : expr->arguments) {
        arguments.push_back(evaluate(argExpr.get()));
    }

    if (arguments.size() != func->declaration->params.size()) {
        throw std::runtime_error(
            "[Ember] Error at line " + std::to_string(expr->closingParen.line) +
            ": expected " + std::to_string(func->declaration->params.size()) +
            " arguments but got " + std::to_string(arguments.size()) + ".");
    }

    // new environment for this call — enclosed by the function's CLOSURE, not the caller's scope
    auto callEnv = std::make_shared<Environment>(func->closure);
    for (size_t i = 0; i < func->declaration->params.size(); i++) {
        callEnv->define(func->declaration->params[i].lexeme, arguments[i]);
    }

    try {
        executeBlock(func->declaration->body, callEnv);
    } catch (ReturnException& ret) {
        return ret.value;
    }
    return std::monostate{}; // nil, if the function had no explicit return
}

void Interpreter::executeExpressionStmt(ExpressionStmt* stmt) {
    evaluate(stmt->expression.get());
}

void Interpreter::executePrintStmt(PrintStmt* stmt) {
    Value value = evaluate(stmt->expression.get());
    std::cout << stringifyValue(value) << "\n";
}

void Interpreter::executeVarStmt(VarStmt* stmt) {
    Value value = std::monostate{};
    if (stmt->initializer) {
        value = evaluate(stmt->initializer.get());
    }
    environment->define(stmt->name.lexeme, value);
}

void Interpreter::executeBlock(std::vector<std::unique_ptr<Stmt>>& statements, std::shared_ptr<Environment> newEnv) {
    auto previous = environment;
    environment = newEnv;
    try {
        for (auto& stmt : statements) {
            execute(stmt.get());
        }
    } catch (...) {
        environment = previous; // restore scope even if an exception propagates
        throw;
    }
    environment = previous;
}

void Interpreter::executeBlockStmt(BlockStmt* stmt) {
    executeBlock(stmt->statements, std::make_shared<Environment>(environment));
}

void Interpreter::executeIfStmt(IfStmt* stmt) {
    Value cond = evaluate(stmt->condition.get());
    if (isTruthy(cond)) {
        execute(stmt->thenBranch.get());
    } else if (stmt->elseBranch) {
        execute(stmt->elseBranch.get());
    }
}

void Interpreter::executeWhileStmt(WhileStmt* stmt) {
    while (isTruthy(evaluate(stmt->condition.get()))) {
        execute(stmt->body.get());
    }
}