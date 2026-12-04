#pragma once
#include <string>
#include <vector>

enum class OpCode {
    ASSIGN,
    ADD, SUB, MUL, DIV,
    GT, LT, EQ, NEQ, GTE, LTE,
    LABEL,
    JMP,
    JMP_IF_FALSE,
    PARAM,
    CALL
};

struct IRInstruction {
    OpCode op;
    std::string arg1;
    std::string arg2;
    std::string result;
};

using IRProgram = std::vector<IRInstruction>;