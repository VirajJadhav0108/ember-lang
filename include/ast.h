#pragma once
#include <memory>
#include <vector>
#include <string>
#include "token.h"

// ---------- Expressions ----------

struct Expr {
    virtual ~Expr() = default;
};

struct LiteralExpr : Expr {
    double numberValue = 0;
    std::string stringValue;
    bool isString = false;
    bool isBool = false;
    bool boolValue = false;
    bool isNil = false;
};

struct BinaryExpr : Expr {
    std::unique_ptr<Expr> left;
    Token op;
    std::unique_ptr<Expr> right;
};

struct UnaryExpr : Expr {
    Token op;
    std::unique_ptr<Expr> right;
};

struct VariableExpr : Expr {
    Token name;
};

struct AssignExpr : Expr {
    Token name;
    std::unique_ptr<Expr> value;
};

struct CallExpr : Expr {
    std::unique_ptr<Expr> callee;
    std::vector<std::unique_ptr<Expr>> arguments;
    Token closingParen; // kept for error line reporting
};

// ---------- Statements ----------

struct Stmt {
    virtual ~Stmt() = default;
};

struct ExpressionStmt : Stmt {
    std::unique_ptr<Expr> expression;
};

struct PrintStmt : Stmt {
    std::unique_ptr<Expr> expression;
};

struct VarStmt : Stmt {
    Token name;
    std::unique_ptr<Expr> initializer; // nullable
};

struct BlockStmt : Stmt {
    std::vector<std::unique_ptr<Stmt>> statements;
};

struct IfStmt : Stmt {
    std::unique_ptr<Expr> condition;
    std::unique_ptr<Stmt> thenBranch;
    std::unique_ptr<Stmt> elseBranch; // nullable
};

struct WhileStmt : Stmt {
    std::unique_ptr<Expr> condition;
    std::unique_ptr<Stmt> body;
};

struct FunctionStmt : Stmt {
    Token name;
    std::vector<Token> params;
    std::vector<std::unique_ptr<Stmt>> body;
};

struct ReturnStmt : Stmt {
    Token keyword; // for error line reporting
    std::unique_ptr<Expr> value; // nullable
};