#include "text_converter.h"

#include <format>
#include <stdexcept>

#include <iconv.h>

using namespace text;

// The table is made by converting the codepage's bytes to UTF-8. The other way iconv may
// replace a character that the codepage doesn't have instead of failing: on macOS "è"
// becomes "`e".
TextConverter::TextConverter(const char *codepage) : _codepage(codepage)
{
	const auto descriptor = iconv_open("utf-8", codepage);
	if (descriptor == reinterpret_cast<iconv_t>(-1))
	{
		throw std::runtime_error(std::format("unknown codepage={}", codepage));
	}

	for (int i = 0x80; i <= 0xFF; i++)
	{
		const char byte = static_cast<char>(i);

		char input = byte;
		char *input_data = &input;
		size_t input_length = 1;

		char output[8];
		char *output_data = output;
		size_t output_length = sizeof(output);

		iconv(descriptor, nullptr, nullptr, nullptr, nullptr);
		if (iconv(descriptor, &input_data, &input_length, &output_data, &output_length) != static_cast<size_t>(-1))
		{
			_characters.emplace(std::string(output, output_data), byte);
		}
	}

	iconv_close(descriptor);
}

std::string TextConverter::Convert(std::string_view input) const
{
	std::string result;
	while (!input.empty())
	{
		const auto lead = static_cast<unsigned char>(input[0]);
		if (lead < 0x80)
		{
			result += input[0];
			input.remove_prefix(1);
			continue;
		}

		size_t length = 0;
		if ((lead & 0xE0) == 0xC0)
		{
			length = 2;
		}
		else if ((lead & 0xF0) == 0xE0)
		{
			length = 3;
		}
		else if ((lead & 0xF8) == 0xF0)
		{
			length = 4;
		}

		if (length == 0 || length > input.size())
		{
			throw std::runtime_error("the text isn't UTF-8");
		}

		const std::string character(input.substr(0, length));
		const auto p = _characters.find(character);
		if (p == _characters.end())
		{
			throw std::runtime_error(std::format("\"{}\" isn't in {}", character, _codepage));
		}

		result += p->second;
		input.remove_prefix(length);
	}

	return result;
}
