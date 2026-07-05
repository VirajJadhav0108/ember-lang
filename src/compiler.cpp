#include "compiler.h"
#include <stdexcept>

Chunk& Compiler::currentChunk() {
    return *current->function->chunk;
}

std::shared_ptr<ObjFunction> Compiler::compileProgram(std::vector<std::unique_ptr<Stmt>>& statements) {
    FunctionScope scope;
    scope.function = std::make_shared<ObjFunction>();
    scope.function->name = "<script>";
    scope.function->arity = 0;
    scope.function->chunk = std::make_shared<Chunk>();
    scope.enclosing = nullptr;
    current = &scope;

    for (auto& stmt : statements) {
        compileStmt(stmt.get());
    }

    size_t idx = currentChunk().addConstant(Value(std::monostate{}));
    currentChunk().write(OpCode::OP_CONSTANT, 0);
    currentChunk().write(static_cast<uint8_t>(idx), 0);
    currentChunk().write(OpCode::OP_RETURN, 0);

    return scope.function;
}

uint8_t Compiler::identifierConstant(const Token& name) {
    return static_cast<uint8_t>(currentChunk().addConstant(Value(name.lexeme)));
}

// ---------- scope management ----------

void Compiler::beginScope() {
    current->scopeDepth++;
}

void Compiler::endScope() {
    current->scopeDepth--;
    while (!current->locals.empty() && current->locals.back().depth > current->scopeDepth) {
        if (current->locals.back().isCaptured) {
            currentChunk().write(OpCode::OP_CLOSE_UPVALUE, 0);
        } else {
            currentChunk().write(OpCode::OP_POP, 0);
        }
        current->locals.pop_back();
    }
}

void Compiler::declareLocal(const Token& name) {
    if (current->scopeDepth == 0) return;
    current->locals.push_back(Local{name.lexeme, current->scopeDepth, false});
}

int Compiler::resolveLocal(FunctionScope* scope, const Token& name) {
    for (int i = static_cast<int>(scope->locals.size()) - 1; i >= 0; i--) {
        if (scope->locals[i].name == name.lexeme) return i;
    }
    return -1;
}

int Compiler::addUpvalue(FunctionScope* scope, uint8_t index, bool isLocal) {
    auto& descriptors = scope->function->upvalueDescriptors;
    // reuse an existing upvalue slot if this exact capture was already registered
    for (size_t i = 0; i < descriptors.size(); i++) {
        if (descriptors[i].index == index && descriptors[i].isLocal == isLocal) {
            return static_cast<int>(i);
        }
    }
    descriptors.push_back(UpvalueDescriptor{isLocal, index});
    return static_cast<int>(descriptors.size() - 1);
}

int Compiler::resolveUpvalue(FunctionScope* scope, const Token& name) {
    if (scope->enclosing == nullptr) return -1; // no enclosing function -> not an upvalue, must be global

    int localSlot = resolveLocal(scope->enclosing, name);
    if (localSlot != -1) {
        scope->enclosing->locals[localSlot].isCaptured = true;
        return addUpvalue(scope, static_cast<uint8_t>(localSlot), true);
    }

    int upvalueSlot = resolveUpvalue(scope->enclosing, name); // recurse outward for deeper nesting
    if (upvalueSlot != -1) {
        return addUpvalue(scope, static_cast<uint8_t>(upvalueSlot), false);
    }

    return -1;
}

// ---------- statements ----------

void Compiler::compileStmt(Stmt* stmt) {
    if (auto s = dynamic_cast<ExpressionStmt*>(stmt)) { compileExpressionStmt(s); return; }
    if (auto s = dynamic_cast<PrintStmt*>(stmt))      { compilePrintStmt(s); return; }
    if (auto s = dynamic_cast<VarStmt*>(stmt))        { compileVarStmt(s); return; }
    if (auto s = dynamic_cast<BlockStmt*>(stmt))      { compileBlockStmt(s); return; }
    if (auto s = dynamic_cast<IfStmt*>(stmt))         { compileIfStmt(s); return; }
    if (auto s = dynamic_cast<WhileStmt*>(stmt))      { compileWhileStmt(s); return; }
    if (auto s = dynamic_cast<FunctionStmt*>(stmt))   { compileFunctionStmt(s); return; }
    if (auto s = dynamic_cast<ReturnStmt*>(stmt))     { compileReturnStmt(s); return; }
    throw std::runtime_error("[Ember/Compiler] Unsupported statement type.");
}

void Compiler::compileExpressionStmt(ExpressionStmt* stmt) {
    compileExpr(stmt->expression.get());
    currentChunk().write(OpCode::OP_POP, 0);
}

void Compiler::compilePrintStmt(PrintStmt* stmt) {
    compileExpr(stmt->expression.get());
    currentChunk().write(OpCode::OP_PRINT, 0);
}

void Compiler::compileVarStmt(VarStmt* stmt) {
    if (stmt->initializer) {
        compileExpr(stmt->initializer.get());
    } else {
        size_t idx = currentChunk().addConstant(Value(std::monostate{}));
        currentChunk().write(OpCode::OP_CONSTANT, stmt->name.line);
        currentChunk().write(static_cast<uint8_t>(idx), stmt->name.line);
    }

    if (current->scopeDepth > 0) {
        declareLocal(stmt->name);
    } else {
        uint8_t nameConst = identifierConstant(stmt->name);
        currentChunk().write(OpCode::OP_DEFINE_GLOBAL, stmt->name.line);
        currentChunk().write(nameConst, stmt->name.line);
    }
}

void Compiler::compileBlockStmt(BlockStmt* stmt) {
    beginScope();
    for (auto& s : stmt->statements) {
        compileStmt(s.get());
    }
    endScope();
}

void Compiler::compileIfStmt(IfStmt* stmt) {
    compileExpr(stmt->condition.get());
    size_t thenJump = emitJump(OpCode::OP_JUMP_IF_FALSE, 0);
    currentChunk().write(OpCode::OP_POP, 0);
    compileStmt(stmt->thenBranch.get());
    size_t elseJump = emitJump(OpCode::OP_JUMP, 0);
    patchJump(thenJump);
    currentChunk().write(OpCode::OP_POP, 0);
    if (stmt->elseBranch) compileStmt(stmt->elseBranch.get());
    patchJump(elseJump);
}

void Compiler::compileWhileStmt(WhileStmt* stmt) {
    size_t loopStart = currentChunk().code.size();
    compileExpr(stmt->condition.get());
    size_t exitJump = emitJump(OpCode::OP_JUMP_IF_FALSE, 0);
    currentChunk().write(OpCode::OP_POP, 0);
    compileStmt(stmt->body.get());
    emitLoop(loopStart, 0);
    patchJump(exitJump);
    currentChunk().write(OpCode::OP_POP, 0);
}

void Compiler::compileReturnStmt(ReturnStmt* stmt) {
    if (stmt->value) {
        compileExpr(stmt->value.get());
    } else {
        size_t idx = currentChunk().addConstant(Value(std::monostate{}));
        currentChunk().write(OpCode::OP_CONSTANT, 0);
        currentChunk().write(static_cast<uint8_t>(idx), 0);
    }
    currentChunk().write(OpCode::OP_RETURN, 0);
}

// ---------- functions / closures ----------

std::shared_ptr<ObjFunction> Compiler::compileFunctionBody(FunctionStmt* stmt, FunctionScope& scope) {
    scope.function = std::make_shared<ObjFunction>();
    scope.function->name = stmt->name.lexeme;
    scope.function->arity = static_cast<int>(stmt->params.size());
    scope.function->chunk = std::make_shared<Chunk>();
    scope.enclosing = current;

    FunctionScope* previous = current;
    current = &scope;

    beginScope();
    for (auto& param : stmt->params) {
        declareLocal(param);
    }
    for (auto& bodyStmt : stmt->body) {
        compileStmt(bodyStmt.get());
    }
    size_t idx = currentChunk().addConstant(Value(std::monostate{}));
    currentChunk().write(OpCode::OP_CONSTANT, 0);
    currentChunk().write(static_cast<uint8_t>(idx), 0);
    currentChunk().write(OpCode::OP_RETURN, 0);

    auto compiledFunction = scope.function;
    current = previous;
    return compiledFunction;
}

void Compiler::compileFunctionStmt(FunctionStmt* stmt) {
    FunctionScope newScope;
    auto function = compileFunctionBody(stmt, newScope);

    size_t idx = currentChunk().addConstant(Value(function));
    currentChunk().write(OpCode::OP_CLOSURE, stmt->name.line);
    currentChunk().write(static_cast<uint8_t>(idx), stmt->name.line);

    // emit one (isLocal, index) pair per upvalue this function needs,
    // so the VM can build the ObjClosure's upvalues vector at instantiation time
    for (auto& desc : function->upvalueDescriptors) {
        currentChunk().write(static_cast<uint8_t>(desc.isLocal ? 1 : 0), stmt->name.line);
        currentChunk().write(desc.index, stmt->name.line);
    }

    if (current->scopeDepth > 0) {
        declareLocal(stmt->name);
    } else {
        uint8_t nameConst = identifierConstant(stmt->name);
        currentChunk().write(OpCode::OP_DEFINE_GLOBAL, stmt->name.line);
        currentChunk().write(nameConst, stmt->name.line);
    }
}

// ---------- expressions ----------

void Compiler::compileExpr(Expr* expr) {
    if (auto e = dynamic_cast<LiteralExpr*>(expr))  { compileLiteral(e); return; }
    if (auto e = dynamic_cast<BinaryExpr*>(expr))   { compileBinary(e); return; }
    if (auto e = dynamic_cast<UnaryExpr*>(expr))    { compileUnary(e); return; }
    if (auto e = dynamic_cast<VariableExpr*>(expr)) { compileVariable(e); return; }
    if (auto e = dynamic_cast<AssignExpr*>(expr))   { compileAssign(e); return; }
    if (auto e = dynamic_cast<CallExpr*>(expr))     { compileCall(e); return; }
    throw std::runtime_error("[Ember/Compiler] Unsupported expression type.");
}

void Compiler::compileLiteral(LiteralExpr* expr) {
    Value v;
    if (expr->isNil) v = std::monostate{};
    else if (expr->isBool) v = expr->boolValue;
    else if (expr->isString) v = expr->stringValue;
    else v = expr->numberValue;

    size_t idx = currentChunk().addConstant(v);
    currentChunk().write(OpCode::OP_CONSTANT, 0);
    currentChunk().write(static_cast<uint8_t>(idx), 0);
}

void Compiler::compileBinary(BinaryExpr* expr) {
    compileExpr(expr->left.get());
    compileExpr(expr->right.get());
    int line = expr->op.line;
    switch (expr->op.type) {
        case TokenType::PLUS:          currentChunk().write(OpCode::OP_ADD, line); break;
        case TokenType::MINUS:         currentChunk().write(OpCode::OP_SUBTRACT, line); break;
        case TokenType::STAR:          currentChunk().write(OpCode::OP_MULTIPLY, line); break;
        case TokenType::SLASH:         currentChunk().write(OpCode::OP_DIVIDE, line); break;
        case TokenType::GREATER:       currentChunk().write(OpCode::OP_GREATER, line); break;
        case TokenType::LESS:          currentChunk().write(OpCode::OP_LESS, line); break;
        case TokenType::EQUAL_EQUAL:   currentChunk().write(OpCode::OP_EQUAL, line); break;
        case TokenType::BANG_EQUAL:    currentChunk().write(OpCode::OP_EQUAL, line);
                                        currentChunk().write(OpCode::OP_NOT, line); break;
        case TokenType::GREATER_EQUAL: currentChunk().write(OpCode::OP_LESS, line);
                                        currentChunk().write(OpCode::OP_NOT, line); break;
        case TokenType::LESS_EQUAL:    currentChunk().write(OpCode::OP_GREATER, line);
                                        currentChunk().write(OpCode::OP_NOT, line); break;
        default: throw std::runtime_error("[Ember/Compiler] Unsupported binary operator.");
    }
}

void Compiler::compileUnary(UnaryExpr* expr) {
    compileExpr(expr->right.get());
    switch (expr->op.type) {
        case TokenType::MINUS: currentChunk().write(OpCode::OP_NEGATE, expr->op.line); break;
        case TokenType::BANG:  currentChunk().write(OpCode::OP_NOT, expr->op.line); break;
        default: throw std::runtime_error("[Ember/Compiler] Unsupported unary operator.");
    }
}

void Compiler::compileVariable(VariableExpr* expr) {
    int slot = resolveLocal(current, expr->name);
    if (slot != -1) {
        currentChunk().write(OpCode::OP_GET_LOCAL, expr->name.line);
        currentChunk().write(static_cast<uint8_t>(slot), expr->name.line);
        return;
    }
    int upvalSlot = resolveUpvalue(current, expr->name);
    if (upvalSlot != -1) {
        currentChunk().write(OpCode::OP_GET_UPVALUE, expr->name.line);
        currentChunk().write(static_cast<uint8_t>(upvalSlot), expr->name.line);
        return;
    }
    uint8_t nameConst = identifierConstant(expr->name);
    currentChunk().write(OpCode::OP_GET_GLOBAL, expr->name.line);
    currentChunk().write(nameConst, expr->name.line);
}

void Compiler::compileAssign(AssignExpr* expr) {
    compileExpr(expr->value.get());
    int slot = resolveLocal(current, expr->name);
    if (slot != -1) {
        currentChunk().write(OpCode::OP_SET_LOCAL, expr->name.line);
        currentChunk().write(static_cast<uint8_t>(slot), expr->name.line);
        return;
    }
    int upvalSlot = resolveUpvalue(current, expr->name);
    if (upvalSlot != -1) {
        currentChunk().write(OpCode::OP_SET_UPVALUE, expr->name.line);
        currentChunk().write(static_cast<uint8_t>(upvalSlot), expr->name.line);
        return;
    }
    uint8_t nameConst = identifierConstant(expr->name);
    currentChunk().write(OpCode::OP_SET_GLOBAL, expr->name.line);
    currentChunk().write(nameConst, expr->name.line);
}

void Compiler::compileCall(CallExpr* expr) {
    compileExpr(expr->callee.get());
    for (auto& arg : expr->arguments) {
        compileExpr(arg.get());
    }
    currentChunk().write(OpCode::OP_CALL, expr->closingParen.line);
    currentChunk().write(static_cast<uint8_t>(expr->arguments.size()), expr->closingParen.line);
}

// jump helpers

size_t Compiler::emitJump(OpCode op, int line) {
    currentChunk().write(op, line);
    currentChunk().write(static_cast<uint8_t>(0xFF), line);
    currentChunk().write(static_cast<uint8_t>(0xFF), line);
    return currentChunk().code.size() - 2;
}

void Compiler::patchJump(size_t offset) {
    size_t jump = currentChunk().code.size() - offset - 2;
    if (jump > 0xFFFF) throw std::runtime_error("[Ember/Compiler] Jump distance too large.");
    currentChunk().code[offset]     = static_cast<uint8_t>((jump >> 8) & 0xFF);
    currentChunk().code[offset + 1] = static_cast<uint8_t>(jump & 0xFF);
}

void Compiler::emitLoop(size_t loopStart, int line) {
    currentChunk().write(OpCode::OP_LOOP, line);
    size_t offset = currentChunk().code.size() - loopStart + 2;
    if (offset > 0xFFFF) throw std::runtime_error("[Ember/Compiler] Loop body too large.");
    currentChunk().write(static_cast<uint8_t>((offset >> 8) & 0xFF), line);
    currentChunk().write(static_cast<uint8_t>(offset & 0xFF), line);
}