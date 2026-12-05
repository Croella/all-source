#pragma once
#include <unordered_map>
#include <string>

extern std::unordered_map<std::string, unsigned> function_map;
extern std::unordered_map<std::string, unsigned int> token_map;
extern std::unordered_map<std::string, unsigned> file_map;
extern std::unordered_map<std::string, unsigned> method_map;
extern void createTokenMap();