#include "jocky_runtime.h"
#include <iostream>

int jocky_scan_processes() { return 0; }
std::string jocky_check_file_hashes(const std::string& filePath) { return ""; }
void jocky_inspect_system_logs() {}
void jocky_check_startup() {}
void jocky_generate_alert(const std::string& message) { std::cout << "[ALERT] " << message << "\n"; }
void jocky_generate_report() { std::cout << "[REPORT] Generated.\n"; }
