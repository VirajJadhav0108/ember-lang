#pragma once
#include <memory>
#include <vector>
#include "ast.h"
#include "environment.h"
#include "value.h"
class Interpreter {
public:
    Interpreter();
    void interpret(std::vector<std::unique_ptr<Stmt>>& statements);

private:
    std::shared_ptr<Environment> environment;

    // --- expression evaluation ---
    Value evaluateCall(CallExpr* expr);
    Value evaluate(Expr* expr);
    Value evaluateLiteral(LiteralExpr* expr);
    Value evaluateBinary(BinaryExpr* expr);
    Value evaluateUnary(UnaryExpr* expr);
    Value evaluateVariable(VariableExpr* expr);
    Value evaluateAssign(AssignExpr* expr);

    // --- statement execution ---
    void execute(Stmt* stmt);
    void executeExpressionStmt(ExpressionStmt* stmt);
    void executePrintStmt(PrintStmt* stmt);
    void executeVarStmt(VarStmt* stmt);
    void executeBlockStmt(BlockStmt* stmt);
    void executeIfStmt(IfStmt* stmt);
    void executeFunctionStmt(FunctionStmt* stmt);
    void executeReturnStmt(ReturnStmt* stmt);
    void executeWhileStmt(WhileStmt* stmt);

    void executeBlock(std::vector<std::unique_ptr<Stmt>>& statements, std::shared_ptr<Environment> newEnv);
};