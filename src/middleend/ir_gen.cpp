#include "ir_gen.h"
#include <sstream>
#include <stdexcept>

IRProgram IRGenerator::generate(const ProgramNode& program) {
    instructions_.clear();
    tempCount_ = 0;
    labelCount_ = 0;

    for (const auto& stmt : program.statements) {
        genStmt(stmt.get());
    }
    return instructions_;
}

std::string IRGenerator::newTemp() {
    return "t" + std::to_string(tempCount_++);
}

std::string IRGenerator::newLabel() {
    return "L" + std::to_string(labelCount_++);
}

void IRGenerator::emit(OpCode op, const std::string& arg1,
                       const std::string& arg2, const std::string& result) {
    instructions_.push_back(IRInstruction{op, arg1, arg2, result});
}

void IRGenerator::genStmt(const Stmt* stmt) {
    if (!stmt) return;

    if (const auto* assign = dynamic_cast<const AssignStmt*>(stmt)) {
        std::string rhsVal = genExpr(assign->value.get());
        emit(OpCode::ASSIGN, rhsVal, "", assign->varName);
    }
    else if (const auto* exprStmt = dynamic_cast<const ExprStmt*>(stmt)) {
        genExpr(exprStmt->expr.get());
    }
    else if (const auto* ifStmt = dynamic_cast<const IfStmt*>(stmt)) {
        std::string condVal = genExpr(ifStmt->condition.get());
        std::string elseLabel = newLabel();

        emit(OpCode::JMP_IF_FALSE, condVal, "", elseLabel);

        for (const auto& s : ifStmt->thenBranch) {
            genStmt(s.get());
        }

        if (!ifStmt->elseBranch.empty()) {
            std::string endLabel = newLabel();
            emit(OpCode::JMP, "", "", endLabel);
            emit(OpCode::LABEL, "", "", elseLabel);

            for (const auto& s : ifStmt->elseBranch) {
                genStmt(s.get());
            }
            emit(OpCode::LABEL, "", "", endLabel);
        } else {
            emit(OpCode::LABEL, "", "", elseLabel);
        }
    }
    else if (const auto* whileStmt = dynamic_cast<const WhileStmt*>(stmt)) {
        std::string startLabel = newLabel();
        std::string endLabel = newLabel();

        emit(OpCode::LABEL, "", "", startLabel);
        std::string condVal = genExpr(whileStmt->condition.get());
        emit(OpCode::JMP_IF_FALSE, condVal, "", endLabel);

        for (const auto& s : whileStmt->body) {
            genStmt(s.get());
        }

        emit(OpCode::JMP, "", "", startLabel);
        emit(OpCode::LABEL, "", "", endLabel);
    }
}

std::string IRGenerator::genExpr(const Expr* expr) {
    if (!expr) return "";

    if (const auto* num = dynamic_cast<const NumberExpr*>(expr)) {
        return std::to_string(num->value);
    }

    if (const auto* str = dynamic_cast<const StringExpr*>(expr)) {
        return "\"" + str->value + "\"";
    }

    if (const auto* var = dynamic_cast<const VarExpr*>(expr)) {
        return var->name;
    }

    if (const auto* bin = dynamic_cast<const BinaryExpr*>(expr)) {
        std::string lhs = genExpr(bin->left.get());
        std::string rhs = genExpr(bin->right.get());
        std::string dest = newTemp();
        emit(mapBinaryOp(bin->op), lhs, rhs, dest);
        return dest;
    }

    if (const auto* call = dynamic_cast<const CallExpr*>(expr)) {
        // Evaluate arguments first, then emit PARAM instructions
        std::vector<std::string> evaluatedArgs;
        evaluatedArgs.reserve(call->args.size());
        for (const auto& arg : call->args) {
            evaluatedArgs.push_back(genExpr(arg.get()));
        }
        for (const auto& argVal : evaluatedArgs) {
            emit(OpCode::PARAM, argVal, "", "");
        }

        if (call->inferredType == DataType::VOID) {
            emit(OpCode::CALL, call->callee, std::to_string(call->args.size()), "");
            return "";
        } else {
            std::string dest = newTemp();
            emit(OpCode::CALL, call->callee, std::to_string(call->args.size()), dest);
            return dest;
        }
    }

    return "";
}

OpCode IRGenerator::mapBinaryOp(const std::string& op) {
    if (op == "+")  return OpCode::ADD;
    if (op == "-")  return OpCode::SUB;
    if (op == "*")  return OpCode::MUL;
    if (op == "/")  return OpCode::DIV;
    if (op == ">")  return OpCode::GT;
    if (op == "<")  return OpCode::LT;
    if (op == "==") return OpCode::EQ;
    if (op == "!=") return OpCode::NEQ;
    if (op == ">=") return OpCode::GTE;
    if (op == "<=") return OpCode::LTE;
    throw std::runtime_error("Unsupported binary operator in IR generation: " + op);
}

std::string IRGenerator::formatIR(const IRProgram& ir) {
    std::ostringstream out;
    for (const auto& inst : ir) {
        switch (inst.op) {
            case OpCode::ASSIGN:
                out << "  " << inst.result << " = " << inst.arg1 << "\n";
                break;
            case OpCode::ADD:
                out << "  " << inst.result << " = " << inst.arg1 << " + " << inst.arg2 << "\n";
                break;
            case OpCode::SUB:
                out << "  " << inst.result << " = " << inst.arg1 << " - " << inst.arg2 << "\n";
                break;
            case OpCode::MUL:
                out << "  " << inst.result << " = " << inst.arg1 << " * " << inst.arg2 << "\n";
                break;
            case OpCode::DIV:
                out << "  " << inst.result << " = " << inst.arg1 << " / " << inst.arg2 << "\n";
                break;
            case OpCode::GT:
                out << "  " << inst.result << " = " << inst.arg1 << " > " << inst.arg2 << "\n";
                break;
            case OpCode::LT:
                out << "  " << inst.result << " = " << inst.arg1 << " < " << inst.arg2 << "\n";
                break;
            case OpCode::EQ:
                out << "  " << inst.result << " = " << inst.arg1 << " == " << inst.arg2 << "\n";
                break;
            case OpCode::NEQ:
                out << "  " << inst.result << " = " << inst.arg1 << " != " << inst.arg2 << "\n";
                break;
            case OpCode::GTE:
                out << "  " << inst.result << " = " << inst.arg1 << " >= " << inst.arg2 << "\n";
                break;
            case OpCode::LTE:
                out << "  " << inst.result << " = " << inst.arg1 << " <= " << inst.arg2 << "\n";
                break;
            case OpCode::LABEL:
                out << inst.result << ":\n";
                break;
            case OpCode::JMP:
                out << "  JMP " << inst.result << "\n";
                break;
            case OpCode::JMP_IF_FALSE:
                out << "  JMP_IF_FALSE " << inst.arg1 << ", " << inst.result << "\n";
                break;
            case OpCode::PARAM:
                out << "  PARAM " << inst.arg1 << "\n";
                break;
            case OpCode::CALL:
                if (!inst.result.empty()) {
                    out << "  " << inst.result << " = CALL " << inst.arg1 << ", " << inst.arg2 << "\n";
                } else {
                    out << "  CALL " << inst.arg1 << ", " << inst.arg2 << "\n";
                }
                break;
        }
    }
    return out.str();
}
