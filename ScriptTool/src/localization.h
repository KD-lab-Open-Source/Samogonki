#pragma once

#include <filesystem>
#include <functional>
#include <map>
#include <string>
#include <string_view>

#include "script_keys.h"

namespace text
{

// The texts of the localization file, in the codepages of their languages.
class Localization final
{
public:
	// Throws std::runtime_error that lists every mistake in the file.
	void Load(const std::filesystem::path &file_path, const ScriptKeys &keys);
	void SetLanguage(std::string_view language);
	// Returns an empty string if the file doesn't have the key.
	std::string_view GetLocalizedKey(std::string_view key) const;

private:
	using Text = std::map<std::string, std::string, std::less<>>;
	std::map<std::string, Text, std::less<>> _text;
	std::string _language;
};

}
