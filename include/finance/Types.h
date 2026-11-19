#pragma once

#include <string>

namespace finance {

using Id = long long;
using Money = long long;

Money checkedAdd(Money left, Money right);
void validateText(const std::string& text, const std::string& field);

} // namespace finance
