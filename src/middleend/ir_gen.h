#pragma once
#include "ast.h"
#include "ir.h"
#include <string>

class IRGenerator {
public:
    IRGenerator() = default;

    IRProgram generate(const ProgramNode& program);

    // Helper for --ir and --opt-ir CLI flags
    static std::string formatIR(const IRProgram& ir);

private:
    IRProgram instructions_;
    int tempCount_ = 0;
    int labelCount_ = 0;

    std::string newTemp();
    std::string newLabel();
    void emit(OpCode op, const std::string& arg1 = "",
              const std::string& arg2 = "", const std::string& result = "");

    void genStmt(const Stmt* stmt);
    std::string genExpr(const Expr* expr);
    static OpCode mapBinaryOp(const std::string& op);
};
