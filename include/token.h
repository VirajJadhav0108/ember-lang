#pragma once
#include <string>

enum class TokenType {
    NUMBER, STRING, IDENTIFIER,
    VAR, IF, ELSE, WHILE, FUNC, RETURN, TRUE, FALSE, NIL, PRINT,
    PLUS, MINUS, STAR, SLASH,
    EQUAL, EQUAL_EQUAL, BANG, BANG_EQUAL,
    LESS, LESS_EQUAL, GREATER, GREATER_EQUAL,
    AND, OR,
    LPAREN, RPAREN, LBRACE, RBRACE, COMMA, SEMICOLON,
    END_OF_FILE
};

struct Token {
    TokenType type;
    std::string lexeme;
    int line;
    double numberValue = 0;
    std::string stringValue;
};