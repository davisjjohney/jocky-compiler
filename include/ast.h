#pragma once
#include <string>
#include <vector>
#include <memory>

enum class DataType { INT, STRING, BOOL, VOID, UNKNOWN };

struct ASTNode {
    int line = 0;
    virtual ~ASTNode() = default;
};

struct Expr : ASTNode {
    DataType inferredType = DataType::UNKNOWN;
};

struct Stmt : ASTNode {};

struct NumberExpr : Expr {
    int value;
    explicit NumberExpr(int v, int l = 0) : value(v) { line = l; inferredType = DataType::INT; }
};

struct StringExpr : Expr {
    std::string value;
    explicit StringExpr(std::string v, int l = 0) : value(std::move(v)) { line = l; inferredType = DataType::STRING; }
};

struct VarExpr : Expr {
    std::string name;
    explicit VarExpr(std::string n, int l = 0) : name(std::move(n)) { line = l; }
};

struct BinaryExpr : Expr {
    std::string op;
    std::unique_ptr<Expr> left, right;
    BinaryExpr(std::string o, std::unique_ptr<Expr> lhs, std::unique_ptr<Expr> rhs, int l = 0)
        : op(std::move(o)), left(std::move(lhs)), right(std::move(rhs)) { line = l; }
};

struct CallExpr : Expr {
    std::string callee;
    std::vector<std::unique_ptr<Expr>> args;
    CallExpr(std::string c, std::vector<std::unique_ptr<Expr>> a, int l = 0)
        : callee(std::move(c)), args(std::move(a)) { line = l; }
};

struct AssignStmt : Stmt {
    std::string varName;
    std::unique_ptr<Expr> value;
    AssignStmt(std::string name, std::unique_ptr<Expr> val, int l = 0)
        : varName(std::move(name)), value(std::move(val)) { line = l; }
};

struct ExprStmt : Stmt {
    std::unique_ptr<Expr> expr;
    explicit ExprStmt(std::unique_ptr<Expr> e, int l = 0) : expr(std::move(e)) { line = l; }
};

struct IfStmt : Stmt {
    std::unique_ptr<Expr> condition;
    std::vector<std::unique_ptr<Stmt>> thenBranch;
    std::vector<std::unique_ptr<Stmt>> elseBranch;
    IfStmt(std::unique_ptr<Expr> cond, std::vector<std::unique_ptr<Stmt>> t,
           std::vector<std::unique_ptr<Stmt>> e = {}, int l = 0)
        : condition(std::move(cond)), thenBranch(std::move(t)), elseBranch(std::move(e)) { line = l; }
};

struct WhileStmt : Stmt {
    std::unique_ptr<Expr> condition;
    std::vector<std::unique_ptr<Stmt>> body;
    WhileStmt(std::unique_ptr<Expr> cond, std::vector<std::unique_ptr<Stmt>> b, int l = 0)
        : condition(std::move(cond)), body(std::move(b)) { line = l; }
};

struct ProgramNode : ASTNode {
    std::vector<std::unique_ptr<Stmt>> statements;
};