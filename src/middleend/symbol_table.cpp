#include "symbol_table.h"
#include <stdexcept>

void SymbolTable::defineVar(const std::string& name, DataType type) {
    table_[name] = Symbol{name, type, false, {}};
}

bool SymbolTable::exists(const std::string& name) const {
    return table_.find(name) != table_.end();
}

Symbol SymbolTable::lookup(const std::string& name) const {
    auto it = table_.find(name);
    if (it == table_.end()) {
        throw std::runtime_error("Undefined symbol: " + name);
    }
    return it->second;
}

void SymbolTable::registerBuiltins() {
    // Matches the built-in signatures used in tests/sample.jky
    table_["SCAN_PROCESSES"] = Symbol{"SCAN_PROCESSES", DataType::INT, true, {}};
    table_["CHECK_FILE_HASHES"] = Symbol{"CHECK_FILE_HASHES", DataType::STRING, true, {DataType::STRING}};
    table_["INSPECT_SYSTEM_LOGS"] = Symbol{"INSPECT_SYSTEM_LOGS", DataType::VOID, true, {}};
    table_["CHECK_STARTUP"] = Symbol{"CHECK_STARTUP", DataType::VOID, true, {}};
    table_["GENERATE_ALERT"] = Symbol{"GENERATE_ALERT", DataType::VOID, true, {DataType::STRING}};
    table_["GENERATE_REPORT"] = Symbol{"GENERATE_REPORT", DataType::VOID, true, {}};
}
