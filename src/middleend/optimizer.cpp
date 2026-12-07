#include "optimizer.h"
#include <unordered_map>
#include <unordered_set>

IRProgram IROptimizer::optimize(const IRProgram& input) {
    IRProgram ir = input;
    bool changed = true;
    int maxIterations = 10;

    while (changed && maxIterations-- > 0) {
        changed = false;
        if (constantFoldingPass(ir)) changed = true;
        if (deadCodeEliminationPass(ir)) changed = true;
    }
    return ir;
}

bool IROptimizer::isIntLiteral(const std::string& s, int& outVal) {
    if (s.empty()) return false;
    size_t idx = 0;
    if (s[0] == '-' || s[0] == '+') {
        if (s.size() == 1) return false;
        idx = 1;
    }
    for (; idx < s.size(); ++idx) {
        if (s[idx] < '0' || s[idx] > '9') return false;
    }
    try {
        outVal = std::stoi(s);
        return true;
    } catch (...) {
        return false;
    }
}

bool IROptimizer::isTempVar(const std::string& s) {
    if (s.size() < 2 || s[0] != 't') return false;
    for (size_t i = 1; i < s.size(); ++i) {
        if (s[i] < '0' || s[i] > '9') return false;
    }
    return true;
}

bool IROptimizer::constantFoldingPass(IRProgram& ir) {
    bool changed = false;
    std::unordered_map<std::string, std::string> constMap;
    IRProgram nextIR;
    nextIR.reserve(ir.size());

    auto resolve = [&](const std::string& operand) -> std::string {
        auto it = constMap.find(operand);
        return (it != constMap.end()) ? it->second : operand;
    };

    for (auto inst : ir) {
        // Basic block boundary: clear constant map at labels or jumps
        if (inst.op == OpCode::LABEL) {
            constMap.clear();
            nextIR.push_back(inst);
            continue;
        }

        // Substitute known constants into arg1 and arg2
        if (!inst.arg1.empty() && inst.op != OpCode::CALL) {
            std::string sub1 = resolve(inst.arg1);
            if (sub1 != inst.arg1) {
                inst.arg1 = sub1;
                changed = true;
            }
        }
        if (!inst.arg2.empty() && inst.op != OpCode::CALL) {
            std::string sub2 = resolve(inst.arg2);
            if (sub2 != inst.arg2) {
                inst.arg2 = sub2;
                changed = true;
            }
        }

        int lhs = 0, rhs = 0;
        bool lhsConst = isIntLiteral(inst.arg1, lhs);
        bool rhsConst = isIntLiteral(inst.arg2, rhs);

        switch (inst.op) {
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
                if (lhsConst && rhsConst) {
                    if (inst.op == OpCode::DIV && rhs == 0) {
                        // Leave division by zero untouched
                        constMap.erase(inst.result);
                        nextIR.push_back(inst);
                        break;
                    }
                    int folded = 0;
                    switch (inst.op) {
                        case OpCode::ADD: folded = lhs + rhs; break;
                        case OpCode::SUB: folded = lhs - rhs; break;
                        case OpCode::MUL: folded = lhs * rhs; break;
                        case OpCode::DIV: folded = lhs / rhs; break;
                        case OpCode::GT:  folded = (lhs > rhs) ? 1 : 0; break;
                        case OpCode::LT:  folded = (lhs < rhs) ? 1 : 0; break;
                        case OpCode::EQ:  folded = (lhs == rhs) ? 1 : 0; break;
                        case OpCode::NEQ: folded = (lhs != rhs) ? 1 : 0; break;
                        case OpCode::GTE: folded = (lhs >= rhs) ? 1 : 0; break;
                        case OpCode::LTE: folded = (lhs <= rhs) ? 1 : 0; break;
                        default: break;
                    }
                    std::string valStr = std::to_string(folded);
                    inst = IRInstruction{OpCode::ASSIGN, valStr, "", inst.result};
                    constMap[inst.result] = valStr;
                    changed = true;
                }
                // Algebraic simplifications
                else if (inst.op == OpCode::ADD && rhsConst && rhs == 0) {
                    inst = IRInstruction{OpCode::ASSIGN, inst.arg1, "", inst.result};
                    constMap.erase(inst.result);
                    changed = true;
                }
                else if (inst.op == OpCode::ADD && lhsConst && lhs == 0) {
                    inst = IRInstruction{OpCode::ASSIGN, inst.arg2, "", inst.result};
                    constMap.erase(inst.result);
                    changed = true;
                }
                else if (inst.op == OpCode::SUB && rhsConst && rhs == 0) {
                    inst = IRInstruction{OpCode::ASSIGN, inst.arg1, "", inst.result};
                    constMap.erase(inst.result);
                    changed = true;
                }
                else if (inst.op == OpCode::MUL && rhsConst && rhs == 1) {
                    inst = IRInstruction{OpCode::ASSIGN, inst.arg1, "", inst.result};
                    constMap.erase(inst.result);
                    changed = true;
                }
                else if (inst.op == OpCode::MUL && lhsConst && lhs == 1) {
                    inst = IRInstruction{OpCode::ASSIGN, inst.arg2, "", inst.result};
                    constMap.erase(inst.result);
                    changed = true;
                }
                else if (inst.op == OpCode::MUL && ((lhsConst && lhs == 0) || (rhsConst && rhs == 0))) {
                    inst = IRInstruction{OpCode::ASSIGN, "0", "", inst.result};
                    constMap[inst.result] = "0";
                    changed = true;
                }
                else {
                    constMap.erase(inst.result);
                }
                nextIR.push_back(inst);
                break;
            }

            case OpCode::ASSIGN: {
                int dummy = 0;
                bool isStr = inst.arg1.size() >= 2 && inst.arg1.front() == '"' && inst.arg1.back() == '"';
                if (isIntLiteral(inst.arg1, dummy) || isStr) {
                    constMap[inst.result] = inst.arg1;
                } else {
                    constMap.erase(inst.result);
                }
                nextIR.push_back(inst);
                break;
            }

            case OpCode::JMP_IF_FALSE: {
                if (lhsConst) {
                    changed = true;
                    if (lhs == 0) {
                        // Condition is always false -> unconditional jump
                        nextIR.push_back(IRInstruction{OpCode::JMP, "", "", inst.result});
                    }
                    // If lhs != 0, branch is never taken -> omit jump completely
                } else {
                    nextIR.push_back(inst);
                }
                break;
            }

            case OpCode::CALL: {
                if (!inst.result.empty()) {
                    constMap.erase(inst.result);
                }
                nextIR.push_back(inst);
                break;
            }

            default:
                nextIR.push_back(inst);
                break;
        }
    }

    ir = std::move(nextIR);
    return changed;
}

bool IROptimizer::deadCodeEliminationPass(IRProgram& ir) {
    bool changed = false;

    // Step 1: Strip unreachable code immediately after an unconditional JMP until the next LABEL
    IRProgram reachableIR;
    reachableIR.reserve(ir.size());
    bool unreachable = false;

    for (const auto& inst : ir) {
        if (inst.op == OpCode::LABEL) {
            unreachable = false;
            reachableIR.push_back(inst);
        } else if (unreachable) {
            changed = true;
            continue;
        } else {
            reachableIR.push_back(inst);
            if (inst.op == OpCode::JMP) {
                unreachable = true;
            }
        }
    }

    // Step 2: Collect all used variables/temporaries and referenced labels
    std::unordered_set<std::string> usedVars;
    std::unordered_set<std::string> referencedLabels;

    for (const auto& inst : reachableIR) {
        if (inst.op == OpCode::JMP || inst.op == OpCode::JMP_IF_FALSE) {
            referencedLabels.insert(inst.result);
        }
        if (inst.op != OpCode::CALL && inst.op != OpCode::LABEL && inst.op != OpCode::JMP) {
            if (!inst.arg1.empty()) usedVars.insert(inst.arg1);
            if (!inst.arg2.empty()) usedVars.insert(inst.arg2);
        }
    }

    // Step 3: Remove dead assignments (pure instructions whose result is never read)
    // and unreferenced labels
    IRProgram cleanedIR;
    cleanedIR.reserve(reachableIR.size());

    for (const auto& inst : reachableIR) {
        if (inst.op == OpCode::LABEL) {
            if (referencedLabels.find(inst.result) == referencedLabels.end()) {
                changed = true;
                continue;
            }
            cleanedIR.push_back(inst);
            continue;
        }

        bool isPureDef = (inst.op == OpCode::ASSIGN ||
                          inst.op == OpCode::ADD || inst.op == OpCode::SUB ||
                          inst.op == OpCode::MUL || inst.op == OpCode::DIV ||
                          inst.op == OpCode::GT  || inst.op == OpCode::LT  ||
                          inst.op == OpCode::EQ  || inst.op == OpCode::NEQ ||
                          inst.op == OpCode::GTE || inst.op == OpCode::LTE);

        if (isPureDef && !inst.result.empty() && usedVars.find(inst.result) == usedVars.end()) {
            changed = true;
            continue;
        }

        cleanedIR.push_back(inst);
    }

    ir = std::move(cleanedIR);
    return changed;
}
