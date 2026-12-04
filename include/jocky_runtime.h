#pragma once
#include <string>

int jocky_scan_processes();
std::string jocky_check_file_hashes(const std::string& filePath);
void jocky_inspect_system_logs();
void jocky_check_startup();
void jocky_generate_alert(const std::string& message);
void jocky_generate_report();