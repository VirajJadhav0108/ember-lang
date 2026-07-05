#pragma once
#include <memory>
#include <vector>
#include <string>
#include "ast.h"
#include "chunk.h"
#include "value.h"

struct Local {
    std::string name;
    int depth;
    bool isCaptured = false; // true if a nested function captures this local as an upvalue
};

class Compiler {
public:
    std::shared_ptr<ObjFunction> compileProgram(std::vector<std::unique_ptr<Stmt>>& statements);

private:
    struct FunctionScope {
        std::shared_ptr<ObjFunction> function;
        std::vector<Local> locals;
        int scopeDepth = 0;
        FunctionScope* enclosing = nullptr;
    };

    FunctionScope* current = nullptr; // raw pointer into a chain of stack-allocated FunctionScopes

    Chunk& currentChunk();

    void compileStmt(Stmt* stmt);
    void compileExpr(Expr* expr);

    void compileExpressionStmt(ExpressionStmt* stmt);
    void compilePrintStmt(PrintStmt* stmt);
    void compileVarStmt(VarStmt* stmt);
    void compileBlockStmt(BlockStmt* stmt);
    void compileIfStmt(IfStmt* stmt);
    void compileWhileStmt(WhileStmt* stmt);
    void compileFunctionStmt(FunctionStmt* stmt);
    void compileReturnStmt(ReturnStmt* stmt);

    void compileLiteral(LiteralExpr* expr);
    void compileBinary(BinaryExpr* expr);
    void compileUnary(UnaryExpr* expr);
    void compileVariable(VariableExpr* expr);
    void compileAssign(AssignExpr* expr);
    void compileCall(CallExpr* expr);

    uint8_t identifierConstant(const Token& name);

    void beginScope();
    void endScope();
    void declareLocal(const Token& name);
    int resolveLocal(FunctionScope* scope, const Token& name);
    int resolveUpvalue(FunctionScope* scope, const Token& name);
    int addUpvalue(FunctionScope* scope, uint8_t index, bool isLocal);

    size_t emitJump(OpCode op, int line);
    void patchJump(size_t offset);
    void emitLoop(size_t loopStart, int line);

    std::shared_ptr<ObjFunction> compileFunctionBody(FunctionStmt* stmt, FunctionScope& scope);
};