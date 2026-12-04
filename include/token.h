#pragma once
#include <string>

enum class TokenType {
    KW_BEGIN, KW_END, KW_IF, KW_ENDIF, KW_ELSE, KW_WHILE, KW_ENDWHILE,
    IDENT, NUMBER, STRING,
    ASSIGN, PLUS, MINUS, MUL, DIV,
    GT, LT, EQ, NEQ, GTE, LTE,
    LPAREN, RPAREN, SEMI, COMMA,
    END_OF_FILE, UNKNOWN
};

struct Token {
    TokenType type;
    std::string lexeme;
    int line;
    int col;
};