#pragma once

#include <string>
#include <string_view>
#include <unordered_map>

namespace text
{

// Converts UTF-8 text to a codepage.
class TextConverter final
{
public:
	explicit TextConverter(const char *codepage);
	// Throws std::runtime_error that names the character if the codepage doesn't have it.
	std::string Convert(std::string_view input) const;

private:
	const std::string _codepage;
	std::unordered_map<std::string, char> _characters;
};

}
