#include "localization.h"

#include <cstddef>
#include <format>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

#include "common.h"
#include "text_converter.h"

namespace
{

// A tag line ("$$$ID") and the lines after it, up to the next tag.
struct Property final
{
	std::string tag;
	std::string value;
	std::size_t line;
};

constexpr std::string_view tag_prefix{"$$$"};

std::vector<std::string_view> split_lines(std::string_view buffer)
{
	std::vector<std::string_view> lines;
	while (!buffer.empty())
	{
		const auto end = buffer.find('\n');
		auto line = buffer.substr(0, end);
		buffer.remove_prefix(end == std::string_view::npos ? buffer.size() : end + 1);

		if (line.ends_with('\r'))
		{
			line.remove_suffix(1);
		}
		lines.push_back(line);
	}

	return lines;
}

// The file's lines may end with CRLF or LF. The lines of a value are joined with CRLF, which
// the game's texts have.
std::vector<Property> read_properties(std::string_view buffer)
{
	constexpr std::string_view byte_order_mark{"\xEF\xBB\xBF"};
	if (buffer.starts_with(byte_order_mark))
	{
		buffer.remove_prefix(byte_order_mark.size());
	}

	std::vector<Property> properties;
	std::size_t line_number = 0;
	bool is_first = false;
	for (const auto line : split_lines(buffer))
	{
		line_number++;
		if (line.starts_with(tag_prefix))
		{
			properties.push_back({std::string(line.substr(tag_prefix.size())), std::string(), line_number});
			is_first = true;
			continue;
		}

		if (properties.empty())
		{
			throw std::runtime_error("the file doesn't start with $$$ID");
		}

		auto &value = properties.back().value;
		if (!is_first)
		{
			value += "\r\n";
		}
		value += line;
		is_first = false;
	}

	return properties;
}

}

using namespace text;

void Localization::Load(const std::filesystem::path &file_path, const ScriptKeys &keys)
{
	const auto file_name = file_path.filename().string();
	std::vector<std::string> errors;
	const auto add_error = [&](std::size_t line, std::string_view message) {
		errors.push_back(std::format("{}:{}: {}", file_name, line, message));
	};

	std::map<std::string, TextConverter, std::less<>> converters;
	for (const auto &codepage : common::codepages)
	{
		converters.emplace(codepage.language_code, codepage.codepage);
	}

	std::map<std::string, std::size_t, std::less<>> key_lines;
	std::optional<std::string> key;
	std::optional<std::string> language;
	for (const auto &property : read_properties(common::load_file(file_path)))
	{
		if (property.tag == "ID")
		{
			key.reset();
			language.reset();
			if (!keys.GetDefined().contains(property.value))
			{
				add_error(property.line, std::format("key={} is unknown", property.value));
			}
			else if (!key_lines.emplace(property.value, property.line).second)
			{
				add_error(property.line, std::format("key={} is already on line {}", property.value, key_lines.at(property.value)));
			}
			else
			{
				key = property.value;
				_text.emplace(property.value, Text());
			}
		}
		else if (property.tag == "LANGUAGE")
		{
			language = property.value;
			if (key && !converters.contains(*language))
			{
				add_error(property.line, std::format("key={}: language={} is unknown", *key, *language));
			}
		}
		else if (property.tag == "TEXT")
		{
			// Without a key there has been an error already.
			if (!key)
			{
				continue;
			}
			if (!language)
			{
				add_error(property.line, std::format("key={}: the text has no language", *key));
				continue;
			}

			const auto converter = converters.find(*language);
			if (converter != converters.end())
			{
				const auto add_text_error = [&](std::string_view message) {
					add_error(property.line, std::format("key={}, language={}: {}", *key, *language, message));
				};

				// The parser would take an empty text for no text and the next word of the script
				// for the text, a quote for the text's end, and a dollar sign for a key.
				if (property.value.empty())
				{
					add_text_error("the text is empty");
				}
				if (property.value.find('"') != std::string::npos)
				{
					add_text_error("the text has a double quote");
				}
				if (property.value.find('$') != std::string::npos)
				{
					add_text_error("the text has a dollar sign");
				}

				std::string value;
				try
				{
					value = converter->second.Convert(property.value);
				}
				catch (const std::runtime_error &e)
				{
					add_text_error(e.what());
				}

				if (!_text.at(*key).emplace(*language, std::format("\"{}\"", value)).second)
				{
					add_text_error("the language is given twice");
				}
			}
			language.reset();
		}
		else
		{
			add_error(property.line, std::format("tag {}{} is unknown", tag_prefix, property.tag));
			// The rest of the key is of no use.
			key.reset();
			language.reset();
		}
	}

	for (const auto &[text_key, text] : _text)
	{
		for (const auto &codepage : common::codepages)
		{
			if (!text.contains(codepage.language_code))
			{
				add_error(key_lines.at(text_key), std::format("key={} has no text for language={}", text_key, codepage.language_code));
			}
		}
	}

	for (const auto &used_key : keys.GetUsed())
	{
		if (!_text.contains(used_key))
		{
			errors.push_back(std::format("{}: key={} is missing", file_name, used_key));
		}
	}

	if (!errors.empty())
	{
		std::string message;
		for (const auto &error : errors)
		{
			message += error + "\n";
		}
		throw std::runtime_error(std::format("{}Nothing saved, errors: {}", message, errors.size()));
	}
}

void Localization::SetLanguage(std::string_view language)
{
	_language = language;
}

std::string_view Localization::GetLocalizedKey(std::string_view key) const
{
	const auto p = _text.find(key);
	return p == _text.end() ? std::string_view() : p->second.at(_language);
}
