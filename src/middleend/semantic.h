#pragma once
#include "ast.h"
#include "symbol_table.h"
#include <string>
#include <vector>

class SemanticAnalyzer {
public:
    SemanticAnalyzer();

    // Returns true if the program has zero semantic errors.
    bool analyze(ProgramNode& program);

    const std::vector<std::string>& getErrors() const { return errors_; }
    const SymbolTable& getSymbolTable() const { return symTable_; }

private:
    SymbolTable symTable_;
    std::vector<std::string> errors_;

    void analyzeStmt(Stmt* stmt);
    DataType analyzeExpr(Expr* expr);

    void reportError(int line, const std::string& msg);
    static std::string typeToString(DataType type);
};
