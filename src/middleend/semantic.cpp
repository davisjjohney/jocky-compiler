#include "semantic.h"

SemanticAnalyzer::SemanticAnalyzer() {
    symTable_.registerBuiltins();
}

bool SemanticAnalyzer::analyze(ProgramNode& program) {
    errors_.clear();
    for (auto& stmt : program.statements) {
        analyzeStmt(stmt.get());
    }
    return errors_.empty();
}

void SemanticAnalyzer::analyzeStmt(Stmt* stmt) {
    if (!stmt) return;

    if (auto* assign = dynamic_cast<AssignStmt*>(stmt)) {
        DataType rhsType = analyzeExpr(assign->value.get());
        if (rhsType == DataType::VOID) {
            reportError(assign->line, "Cannot assign VOID result to variable '" + assign->varName + "'.");
            return;
        }
        if (rhsType == DataType::UNKNOWN) {
            return; // Downstream of an earlier expression error
        }

        if (symTable_.exists(assign->varName)) {
            Symbol existing = symTable_.lookup(assign->varName);
            if (existing.isFunction) {
                reportError(assign->line, "Cannot assign to built-in function '" + assign->varName + "'.");
            } else if (existing.type != rhsType) {
                reportError(assign->line, "Type mismatch in assignment to '" + assign->varName +
                            "': expected " + typeToString(existing.type) +
                            ", got " + typeToString(rhsType) + ".");
            }
        } else {
            symTable_.defineVar(assign->varName, rhsType);
        }
    }
    else if (auto* exprStmt = dynamic_cast<ExprStmt*>(stmt)) {
        analyzeExpr(exprStmt->expr.get());
    }
    else if (auto* ifStmt = dynamic_cast<IfStmt*>(stmt)) {
        DataType condType = analyzeExpr(ifStmt->condition.get());
        if (condType != DataType::BOOL && condType != DataType::INT && condType != DataType::UNKNOWN) {
            reportError(ifStmt->line, "IF condition must evaluate to BOOL or INT, got " +
                        typeToString(condType) + ".");
        }
        for (auto& s : ifStmt->thenBranch) {
            analyzeStmt(s.get());
        }
        for (auto& s : ifStmt->elseBranch) {
            analyzeStmt(s.get());
        }
    }
    else if (auto* whileStmt = dynamic_cast<WhileStmt*>(stmt)) {
        DataType condType = analyzeExpr(whileStmt->condition.get());
        if (condType != DataType::BOOL && condType != DataType::INT && condType != DataType::UNKNOWN) {
            reportError(whileStmt->line, "WHILE condition must evaluate to BOOL or INT, got " +
                        typeToString(condType) + ".");
        }
        for (auto& s : whileStmt->body) {
            analyzeStmt(s.get());
        }
    }
}

DataType SemanticAnalyzer::analyzeExpr(Expr* expr) {
    if (!expr) return DataType::UNKNOWN;

    if (auto* num = dynamic_cast<NumberExpr*>(expr)) {
        num->inferredType = DataType::INT;
        return num->inferredType;
    }

    if (auto* str = dynamic_cast<StringExpr*>(expr)) {
        str->inferredType = DataType::STRING;
        return str->inferredType;
    }

    if (auto* var = dynamic_cast<VarExpr*>(expr)) {
        if (!symTable_.exists(var->name)) {
            reportError(var->line, "Use of undeclared variable '" + var->name + "'.");
            var->inferredType = DataType::UNKNOWN;
            return DataType::UNKNOWN;
        }
        Symbol sym = symTable_.lookup(var->name);
        if (sym.isFunction) {
            reportError(var->line, "'" + var->name + "' is a function and must be called with '()'.");
            var->inferredType = DataType::UNKNOWN;
            return DataType::UNKNOWN;
        }
        var->inferredType = sym.type;
        return sym.type;
    }

    if (auto* bin = dynamic_cast<BinaryExpr*>(expr)) {
        DataType lhs = analyzeExpr(bin->left.get());
        DataType rhs = analyzeExpr(bin->right.get());

        if (lhs == DataType::UNKNOWN || rhs == DataType::UNKNOWN) {
            bin->inferredType = DataType::UNKNOWN;
            return DataType::UNKNOWN;
        }

        const std::string& op = bin->op;
        if (op == "+" || op == "-" || op == "*" || op == "/") {
            if (lhs != DataType::INT || rhs != DataType::INT) {
                reportError(bin->line, "Arithmetic operator '" + op + "' requires INT operands, got " +
                            typeToString(lhs) + " and " + typeToString(rhs) + ".");
                bin->inferredType = DataType::UNKNOWN;
                return DataType::UNKNOWN;
            }
            bin->inferredType = DataType::INT;
            return DataType::INT;
        }

        if (op == ">" || op == "<" || op == ">=" || op == "<=") {
            if (lhs != DataType::INT || rhs != DataType::INT) {
                reportError(bin->line, "Relational operator '" + op + "' requires INT operands, got " +
                            typeToString(lhs) + " and " + typeToString(rhs) + ".");
                bin->inferredType = DataType::UNKNOWN;
                return DataType::UNKNOWN;
            }
            bin->inferredType = DataType::BOOL;
            return DataType::BOOL;
        }

        if (op == "==" || op == "!=") {
            if (lhs != rhs) {
                reportError(bin->line, "Equality operator '" + op + "' requires matching types, got " +
                            typeToString(lhs) + " and " + typeToString(rhs) + ".");
                bin->inferredType = DataType::UNKNOWN;
                return DataType::UNKNOWN;
            }
            bin->inferredType = DataType::BOOL;
            return DataType::BOOL;
        }

        reportError(bin->line, "Unknown binary operator '" + op + "'.");
        bin->inferredType = DataType::UNKNOWN;
        return DataType::UNKNOWN;
    }

    if (auto* call = dynamic_cast<CallExpr*>(expr)) {
        if (!symTable_.exists(call->callee)) {
            reportError(call->line, "Call to undefined function '" + call->callee + "'.");
            call->inferredType = DataType::UNKNOWN;
            return DataType::UNKNOWN;
        }

        Symbol fn = symTable_.lookup(call->callee);
        if (!fn.isFunction) {
            reportError(call->line, "'" + call->callee + "' is a variable, not a function.");
            call->inferredType = DataType::UNKNOWN;
            return DataType::UNKNOWN;
        }

        if (call->args.size() != fn.paramTypes.size()) {
            reportError(call->line, "Function '" + call->callee + "' expects " +
                        std::to_string(fn.paramTypes.size()) + " argument(s), got " +
                        std::to_string(call->args.size()) + ".");
        } else {
            for (size_t i = 0; i < call->args.size(); ++i) {
                DataType argType = analyzeExpr(call->args[i].get());
                if (argType != DataType::UNKNOWN && argType != fn.paramTypes[i]) {
                    reportError(call->line, "Argument " + std::to_string(i + 1) + " of '" + call->callee +
                                "' expects " + typeToString(fn.paramTypes[i]) +
                                ", got " + typeToString(argType) + ".");
                }
            }
        }

        call->inferredType = fn.type;
        return fn.type;
    }

    return DataType::UNKNOWN;
}

void SemanticAnalyzer::reportError(int line, const std::string& msg) {
    if (line > 0) {
        errors_.push_back("[Line " + std::to_string(line) + "] Semantic Error: " + msg);
    } else {
        errors_.push_back("Semantic Error: " + msg);
    }
}

std::string SemanticAnalyzer::typeToString(DataType type) {
    switch (type) {
        case DataType::INT:     return "INT";
        case DataType::STRING:  return "STRING";
        case DataType::BOOL:    return "BOOL";
        case DataType::VOID:    return "VOID";
        case DataType::UNKNOWN: return "UNKNOWN";
    }
    return "UNKNOWN";
}
