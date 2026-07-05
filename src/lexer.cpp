#include "lexer.h"
#include <unordered_map>
#include <cctype>
#include <stdexcept>

Lexer::Lexer(const std::string& source) : source(source) {}

bool Lexer::isAtEnd() {
    return current >= (int)source.size();
}

char Lexer::advance() {
    return source[current++];
}

char Lexer::peek() {
    if (isAtEnd()) return '\0';
    return source[current];
}

char Lexer::peekNext() {
    if (current + 1 >= (int)source.size()) return '\0';
    return source[current + 1];
}

bool Lexer::match(char expected) {
    if (isAtEnd()) return false;
    if (source[current] != expected) return false;
    current++;
    return true;
}

void Lexer::addToken(TokenType type) {
    std::string text = source.substr(start, current - start);
    tokens.push_back(Token{type, text, line});
}

std::vector<Token> Lexer::scanTokens() {
    while (!isAtEnd()) {
        start = current;
        scanToken();
    }
    tokens.push_back(Token{TokenType::END_OF_FILE, "", line});
    return tokens;
}

void Lexer::scanToken() {
    char c = advance();
    switch (c) {
        case '(': addToken(TokenType::LPAREN); break;
        case ')': addToken(TokenType::RPAREN); break;
        case '{': addToken(TokenType::LBRACE); break;
        case '}': addToken(TokenType::RBRACE); break;
        case ',': addToken(TokenType::COMMA); break;
        case ';': addToken(TokenType::SEMICOLON); break;
        case '+': addToken(TokenType::PLUS); break;
        case '-': addToken(TokenType::MINUS); break;
        case '*': addToken(TokenType::STAR); break;
        case '/':
            if (match('/')) {
                // line comment — consume until end of line
                while (peek() != '\n' && !isAtEnd()) advance();
            } else {
                addToken(TokenType::SLASH);
            }
            break;
        case '=':
            addToken(match('=') ? TokenType::EQUAL_EQUAL : TokenType::EQUAL);
            break;
        case '!':
            addToken(match('=') ? TokenType::BANG_EQUAL : TokenType::BANG);
            break;
        case '<':
            addToken(match('=') ? TokenType::LESS_EQUAL : TokenType::LESS);
            break;
        case '>':
            addToken(match('=') ? TokenType::GREATER_EQUAL : TokenType::GREATER);
            break;
        case ' ': case '\r': case '\t': break;
        case '\n': line++; break;
        case '"': string(); break;
        default:
            if (isdigit(c)) {
                number();
            } else if (isalpha(c) || c == '_') {
                identifier();
            } else {
                throw std::runtime_error(
                    "[Ember] Error: unexpected character '" + std::string(1, c) +
                    "' at line " + std::to_string(line));
            }
    }
}

void Lexer::number() {
    while (isdigit(peek())) advance();
    if (peek() == '.' && isdigit(peekNext())) {
        advance(); // consume the '.'
        while (isdigit(peek())) advance();
    }
    Token tok{TokenType::NUMBER, source.substr(start, current - start), line};
    tok.numberValue = std::stod(tok.lexeme);
    tokens.push_back(tok);
}

void Lexer::string() {
    while (peek() != '"' && !isAtEnd()) {
        if (peek() == '\n') line++;
        advance();
    }
    if (isAtEnd()) {
        throw std::runtime_error("[Ember] Error: unterminated string at line " + std::to_string(line));
    }
    advance(); // consume closing "

    // strip the surrounding quotes for the actual string value
    std::string value = source.substr(start + 1, current - start - 2);
    Token tok{TokenType::STRING, source.substr(start, current - start), line};
    tok.stringValue = value;
    tokens.push_back(tok);
}

void Lexer::identifier() {
    while (isalnum(peek()) || peek() == '_') advance();
    std::string text = source.substr(start, current - start);

    static const std::unordered_map<std::string, TokenType> keywords = {
        {"var", TokenType::VAR}, {"if", TokenType::IF}, {"else", TokenType::ELSE},
        {"while", TokenType::WHILE}, {"func", TokenType::FUNC},
        {"return", TokenType::RETURN}, {"true", TokenType::TRUE},
        {"false", TokenType::FALSE}, {"nil", TokenType::NIL},
        {"print", TokenType::PRINT}, {"and", TokenType::AND}, {"or", TokenType::OR}
    };

    auto it = keywords.find(text);
    TokenType type = (it != keywords.end()) ? it->second : TokenType::IDENTIFIER;
    addToken(type);
}