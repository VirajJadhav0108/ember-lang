#include "parser.h"
#include <stdexcept>

Parser::Parser(std::vector<Token> tokens) : tokens(std::move(tokens)) {}

bool Parser::isAtEnd() {
    return peek().type == TokenType::END_OF_FILE;
}

Token Parser::peek() {
    return tokens[current];
}

Token Parser::previous() {
    return tokens[current - 1];
}

Token Parser::advance() {
    if (!isAtEnd()) current++;
    return previous();
}

bool Parser::check(TokenType type) {
    if (isAtEnd()) return false;
    return peek().type == type;
}

bool Parser::match(std::initializer_list<TokenType> types) {
    for (auto type : types) {
        if (check(type)) {
            advance();
            return true;
        }
    }
    return false;
}

Token Parser::consume(TokenType type, const std::string& errorMsg) {
    if (check(type)) return advance();
    throw std::runtime_error(
        "[Ember] Error at line " + std::to_string(peek().line) + ": " + errorMsg);
}
std::unique_ptr<Expr> Parser::expression() {
    return assignment();
}

std::unique_ptr<Expr> Parser::assignment() {
    auto expr = orExpr();

    if (match({TokenType::EQUAL})) {
        Token equals = previous();
        auto value = assignment(); // right-associative: a = b = c

        if (auto varExpr = dynamic_cast<VariableExpr*>(expr.get())) {
            auto assignExpr = std::make_unique<AssignExpr>();
            assignExpr->name = varExpr->name;
            assignExpr->value = std::move(value);
            return assignExpr;
        }
        throw std::runtime_error(
            "[Ember] Error at line " + std::to_string(equals.line) + ": invalid assignment target.");
    }
    return expr;
}

std::unique_ptr<Expr> Parser::orExpr() {
    auto expr = andExpr();
    while (match({TokenType::OR})) {
        Token op = previous();
        auto right = andExpr();
        auto binExpr = std::make_unique<BinaryExpr>();
        binExpr->left = std::move(expr);
        binExpr->op = op;
        binExpr->right = std::move(right);
        expr = std::move(binExpr);
    }
    return expr;
}

std::unique_ptr<Expr> Parser::andExpr() {
    auto expr = equality();
    while (match({TokenType::AND})) {
        Token op = previous();
        auto right = equality();
        auto binExpr = std::make_unique<BinaryExpr>();
        binExpr->left = std::move(expr);
        binExpr->op = op;
        binExpr->right = std::move(right);
        expr = std::move(binExpr);
    }
    return expr;
}

std::unique_ptr<Expr> Parser::equality() {
    auto expr = comparison();
    while (match({TokenType::EQUAL_EQUAL, TokenType::BANG_EQUAL})) {
        Token op = previous();
        auto right = comparison();
        auto binExpr = std::make_unique<BinaryExpr>();
        binExpr->left = std::move(expr);
        binExpr->op = op;
        binExpr->right = std::move(right);
        expr = std::move(binExpr);
    }
    return expr;
}

std::unique_ptr<Expr> Parser::comparison() {
    auto expr = term();
    while (match({TokenType::LESS, TokenType::LESS_EQUAL, TokenType::GREATER, TokenType::GREATER_EQUAL})) {
        Token op = previous();
        auto right = term();
        auto binExpr = std::make_unique<BinaryExpr>();
        binExpr->left = std::move(expr);
        binExpr->op = op;
        binExpr->right = std::move(right);
        expr = std::move(binExpr);
    }
    return expr;
}

std::unique_ptr<Expr> Parser::term() {
    auto expr = factor();
    while (match({TokenType::PLUS, TokenType::MINUS})) {
        Token op = previous();
        auto right = factor();
        auto binExpr = std::make_unique<BinaryExpr>();
        binExpr->left = std::move(expr);
        binExpr->op = op;
        binExpr->right = std::move(right);
        expr = std::move(binExpr);
    }
    return expr;
}

std::unique_ptr<Expr> Parser::factor() {
    auto expr = unary();
    while (match({TokenType::STAR, TokenType::SLASH})) {
        Token op = previous();
        auto right = unary();
        auto binExpr = std::make_unique<BinaryExpr>();
        binExpr->left = std::move(expr);
        binExpr->op = op;
        binExpr->right = std::move(right);
        expr = std::move(binExpr);
    }
    return expr;
}

std::unique_ptr<Expr> Parser::unary() {
    if (match({TokenType::BANG, TokenType::MINUS})) {
        Token op = previous();
        auto right = unary(); // recursive: handles "--5" or "!!true"
        auto unaryExpr = std::make_unique<UnaryExpr>();
        unaryExpr->op = op;
        unaryExpr->right = std::move(right);
        return unaryExpr;
    }
    return call();
}
std::unique_ptr<Expr> Parser::call() {
    auto expr = primary();
    while (true) {
        if (match({TokenType::LPAREN})) {
            expr = finishCall(std::move(expr));
        } else {
            break;
        }
    }
    return expr;
}

std::unique_ptr<Expr> Parser::finishCall(std::unique_ptr<Expr> callee) {
    auto callExpr = std::make_unique<CallExpr>();
    callExpr->callee = std::move(callee);

    if (!check(TokenType::RPAREN)) {
        do {
            callExpr->arguments.push_back(expression());
        } while (match({TokenType::COMMA}));
    }
    callExpr->closingParen = consume(TokenType::RPAREN, "expected ')' after arguments.");
    return callExpr;
}

std::unique_ptr<Expr> Parser::primary() {
    if (match({TokenType::NUMBER})) {
        auto expr = std::make_unique<LiteralExpr>();
        expr->numberValue = previous().numberValue;
        return expr;
    }
    if (match({TokenType::STRING})) {
        auto expr = std::make_unique<LiteralExpr>();
        expr->stringValue = previous().stringValue;
        expr->isString = true;
        return expr;
    }
    if (match({TokenType::TRUE})) {
        auto expr = std::make_unique<LiteralExpr>();
        expr->isBool = true;
        expr->boolValue = true;
        return expr;
    }
    if (match({TokenType::FALSE})) {
        auto expr = std::make_unique<LiteralExpr>();
        expr->isBool = true;
        expr->boolValue = false;
        return expr;
    }
    if (match({TokenType::NIL})) {
        auto expr = std::make_unique<LiteralExpr>();
        expr->isNil = true;
        return expr;
    }
    if (match({TokenType::IDENTIFIER})) {
        auto expr = std::make_unique<VariableExpr>();
        expr->name = previous();
        return expr;
    }
    if (match({TokenType::LPAREN})) {
        auto expr = expression();
        consume(TokenType::RPAREN, "expected ')' after expression.");
        return expr;
    }
    throw std::runtime_error(
        "[Ember] Error at line " + std::to_string(peek().line) + ": expected expression.");
}
std::unique_ptr<Stmt> Parser::declaration() {
    if (match({TokenType::VAR})) return varDeclaration();
    if (match({TokenType::FUNC})) return functionDeclaration();
    return statement();
}

std::unique_ptr<Stmt> Parser::varDeclaration() {
    Token name = consume(TokenType::IDENTIFIER, "expected variable name.");
    auto stmt = std::make_unique<VarStmt>();
    stmt->name = name;
    if (match({TokenType::EQUAL})) {
        stmt->initializer = expression();
    }
    consume(TokenType::SEMICOLON, "expected ';' after variable declaration.");
    return stmt;
}

std::unique_ptr<Stmt> Parser::functionDeclaration() {
    Token name = consume(TokenType::IDENTIFIER, "expected function name.");
    consume(TokenType::LPAREN, "expected '(' after function name.");

    auto stmt = std::make_unique<FunctionStmt>();
    stmt->name = name;

    if (!check(TokenType::RPAREN)) {
        do {
            stmt->params.push_back(consume(TokenType::IDENTIFIER, "expected parameter name."));
        } while (match({TokenType::COMMA}));
    }
    consume(TokenType::RPAREN, "expected ')' after parameters.");
    consume(TokenType::LBRACE, "expected '{' before function body.");

    auto body = block();
    stmt->body = std::move(body->statements);
    return stmt;
}

std::unique_ptr<Stmt> Parser::statement() {
    if (match({TokenType::IF})) return ifStatement();
    if (match({TokenType::WHILE})) return whileStatement();
    if (match({TokenType::PRINT})) return printStatement();
    if (match({TokenType::RETURN})) return returnStatement();
    if (match({TokenType::LBRACE})) return block();
    return expressionStatement();
}

std::unique_ptr<Stmt> Parser::ifStatement() {
    consume(TokenType::LPAREN, "expected '(' after 'if'.");
    auto stmt = std::make_unique<IfStmt>();
    stmt->condition = expression();
    consume(TokenType::RPAREN, "expected ')' after if condition.");
    stmt->thenBranch = statement();
    if (match({TokenType::ELSE})) {
        stmt->elseBranch = statement();
    }
    return stmt;
}

std::unique_ptr<Stmt> Parser::whileStatement() {
    consume(TokenType::LPAREN, "expected '(' after 'while'.");
    auto stmt = std::make_unique<WhileStmt>();
    stmt->condition = expression();
    consume(TokenType::RPAREN, "expected ')' after while condition.");
    stmt->body = statement();
    return stmt;
}

std::unique_ptr<Stmt> Parser::printStatement() {
    auto stmt = std::make_unique<PrintStmt>();
    stmt->expression = expression();
    consume(TokenType::SEMICOLON, "expected ';' after value.");
    return stmt;
}

std::unique_ptr<Stmt> Parser::returnStatement() {
    auto stmt = std::make_unique<ReturnStmt>();
    stmt->keyword = previous();
    if (!check(TokenType::SEMICOLON)) {
        stmt->value = expression();
    }
    consume(TokenType::SEMICOLON, "expected ';' after return value.");
    return stmt;
}

std::unique_ptr<Stmt> Parser::expressionStatement() {
    auto stmt = std::make_unique<ExpressionStmt>();
    stmt->expression = expression();
    consume(TokenType::SEMICOLON, "expected ';' after expression.");
    return stmt;
}

std::unique_ptr<BlockStmt> Parser::block() {
    auto stmt = std::make_unique<BlockStmt>();
    while (!check(TokenType::RBRACE) && !isAtEnd()) {
        stmt->statements.push_back(declaration());
    }
    consume(TokenType::RBRACE, "expected '}' after block.");
    return stmt;
}

std::vector<std::unique_ptr<Stmt>> Parser::parseProgram() {
    std::vector<std::unique_ptr<Stmt>> statements;
    while (!isAtEnd()) {
        statements.push_back(declaration());
    }
    return statements;
}