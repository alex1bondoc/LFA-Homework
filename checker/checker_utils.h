#pragma once

#include <algorithm>
#include <iostream>
#include <optional>
#include <fstream>
#include <utility>
#include <iomanip>
#include <vector>
#include <string>
#include <chrono>
#include <regex>
#include <cassert>
#include <cstdlib>
#include <cstdio>
#include <cmath>
#include <unistd.h>
#include <boost/tokenizer.hpp>
#include <sys/resource.h>
#include <sys/wait.h>

#define aaa system("read -r -p \"Press enter to continue...\" key");

std::pair<int, std::string> readInt(std::ifstream& in, int l, int r, const std::string& name);
std::pair<std::string, std::string> readString(std::ifstream& in, const std::vector<std::string>& allowed, const std::string& name);
std::string execute_with_string_io(std::string command, const std::string& input_data);
