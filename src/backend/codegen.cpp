#include "codegen.h"
#include <sstream>
#include <unordered_map>
#include <vector>
#include <cctype>

namespace {
    bool isIntegerLiteral(const std::string& s) {
        if (s.empty()) return false;
        size_t start = (s[0] == '-') ? 1 : 0;
        if (start == s.size()) return false;
        for (size_t i = start; i < s.size(); ++i) {
            if (!std::isdigit(static_cast<unsigned char>(s[i]))) return false;
        }
        return true;
    }

    bool isStringLiteral(const std::string& s) {
        return s.size() >= 2 && s.front() == '"' && s.back() == '"';
    }

    std::string inferFuncReturnType(const std::string& func) {
        if (func == "CHECK_FILE_HASHES") return "std::string";
        if (func == "SCAN_PROCESSES") return "int";
        return "void";
    }

    std::string mapBuiltinCall(const std::string& jockyFunc, const std::vector<std::string>& args) {
        std::ostringstream call;
        if (jockyFunc == "SCAN_PROCESSES") {
            call << "jocky_scan_processes()";
        } else if (jockyFunc == "CHECK_FILE_HASHES") {
            call << "jocky_check_file_hashes(" << (args.empty() ? "\"\"" : args[0]) << ")";
        } else if (jockyFunc == "INSPECT_SYSTEM_LOGS") {
            call << "jocky_inspect_system_logs()";
        } else if (jockyFunc == "CHECK_STARTUP") {
            call << "jocky_check_startup()";
        } else if (jockyFunc == "GENERATE_ALERT") {
            call << "jocky_generate_alert(" << (args.empty() ? "\"\"" : args[0]) << ")";
        } else if (jockyFunc == "GENERATE_REPORT") {
            call << "jocky_generate_report()";
        } else {
            call << jockyFunc << "(";
            for (size_t i = 0; i < args.size(); ++i) {
                call << args[i] << (i + 1 < args.size() ? ", " : "");
            }
            call << ")";
        }
        return call.str();
    }
}

std::string CodeGenerator::generateCpp(const IRProgram& program) {
    std::unordered_map<std::string, std::string> varTypes; // varName -> "int" or "std::string"

    auto getOperandType = [&](const std::string& operand) -> std::string {
        if (isStringLiteral(operand)) return "std::string";
        if (isIntegerLiteral(operand)) return "int";
        auto it = varTypes.find(operand);
        if (it != varTypes.end()) return it->second;
        return "int";
    };

    // Pass 1: Pre-scan IR to infer accurate variable types (handles forward/string assignments)
    for (const auto& inst : program) {
        switch (inst.op) {
            case OpCode::ASSIGN: {
                std::string rhsType = getOperandType(inst.arg1);
                varTypes[inst.result] = rhsType;
                break;
            }
            case OpCode::ADD: {
                // Support string concatenation if either side is std::string
                if (getOperandType(inst.arg1) == "std::string" || getOperandType(inst.arg2) == "std::string") {
                    varTypes[inst.result] = "std::string";
                } else {
                    varTypes[inst.result] = "int";
                }
                break;
            }
            case OpCode::SUB:
            case OpCode::MUL:
            case OpCode::DIV:
            case OpCode::GT:
            case OpCode::LT:
            case OpCode::EQ:
            case OpCode::NEQ:
            case OpCode::GTE:
            case OpCode::LTE: {
                varTypes[inst.result] = "int";
                break;
            }
            case OpCode::CALL: {
                std::string retType = inferFuncReturnType(inst.arg1);
                if (!inst.result.empty() && retType != "void") {
                    varTypes[inst.result] = retType;
                }
                break;
            }
            default:
                break;
        }
    }

    // Pass 2: Emit C++ statements
    std::ostringstream body;
    std::vector<std::string> pendingParams;

    for (const auto& inst : program) {
        switch (inst.op) {
            case OpCode::ASSIGN: {
                body << "    " << inst.result << " = " << inst.arg1 << ";\n";
                break;
            }
            case OpCode::ADD:
            case OpCode::SUB:
            case OpCode::MUL:
            case OpCode::DIV:
            case OpCode::GT:
            case OpCode::LT:
            case OpCode::EQ:
            case OpCode::NEQ:
            case OpCode::GTE:
            case OpCode::LTE: {
                std::string opStr;
                switch (inst.op) {
                    case OpCode::ADD: opStr = "+"; break;
                    case OpCode::SUB: opStr = "-"; break;
                    case OpCode::MUL: opStr = "*"; break;
                    case OpCode::DIV: opStr = "/"; break;
                    case OpCode::GT:  opStr = ">"; break;
                    case OpCode::LT:  opStr = "<"; break;
                    case OpCode::EQ:  opStr = "=="; break;
                    case OpCode::NEQ: opStr = "!="; break;
                    case OpCode::GTE: opStr = ">="; break;
                    case OpCode::LTE: opStr = "<="; break;
                    default: break;
                }
                body << "    " << inst.result << " = (" << inst.arg1 << " " << opStr << " " << inst.arg2 << ");\n";
                break;
            }
            case OpCode::LABEL: {
                const std::string& lbl = !inst.result.empty() ? inst.result : inst.arg1;
                body << lbl << ":;\n";
                break;
            }
            case OpCode::JMP: {
                const std::string& target = !inst.result.empty() ? inst.result : inst.arg1;
                body << "    goto " << target << ";\n";
                break;
            }
            case OpCode::JMP_IF_FALSE: {
                const std::string& target = !inst.result.empty() ? inst.result : inst.arg2;
                body << "    if (!(" << inst.arg1 << ")) goto " << target << ";\n";
                break;
            }
            case OpCode::PARAM: {
                pendingParams.push_back(inst.arg1);
                break;
            }
            case OpCode::CALL: {
                std::string callExpr = mapBuiltinCall(inst.arg1, pendingParams);
                pendingParams.clear();
                std::string retType = inferFuncReturnType(inst.arg1);
                if (!inst.result.empty() && retType != "void") {
                    body << "    " << inst.result << " = " << callExpr << ";\n";
                } else {
                    body << "    " << callExpr << ";\n";
                }
                break;
            }
        }
    }

    std::ostringstream out;
    out << "// Auto-generated by JOCKY Compiler\n";
    out << "#include \"jocky_runtime.h\"\n";
    out << "#include <string>\n\n";
    out << "int main() {\n";
    for (const auto& [name, type] : varTypes) {
        out << "    " << type << " " << name << (type == "int" ? " = 0;\n" : ";\n");
    }
    if (!varTypes.empty()) out << "\n";
    out << body.str();
    out << "    return 0;\n";
    out << "}\n";
    return out.str();
}