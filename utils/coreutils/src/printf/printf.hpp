#pragma once

#include <string>
#include <vector>

namespace anu::printf_util {

bool execute(const std::string &format, const std::vector<std::string> &arguments,
             bool &had_error);

} // namespace anu::printf_util
