#include "script_keys.h"

#include <filesystem>
#include <format>
#include <regex>
#include <stdexcept>

#include <aci_parser.h>

#include "common.h"

using namespace text;

ScriptKeys::ScriptKeys()
{
	LoadDefined();

	// Every text is replaced with its key, so the keys are what the parsed scripts have for
	// texts.
	getLocalizedKey = [this](const std::string_view key) -> std::string_view {
		return _defined.contains(key) ? key : std::string_view();
	};
	for (const auto &script_file : common::script_files)
	{
		LoadUsed(common::parse_script(script_file).get());
	}
	getLocalizedKey = nullptr;
}

void ScriptKeys::LoadDefined()
{
	const std::filesystem::path strings_file("iScreen/SCRIPTS/ACI_STR.INC");
	if (!std::filesystem::exists(strings_file))
	{
		throw std::runtime_error(std::format("{} not found: the working directory must be Samogonki/MechoSoma",
			strings_file.string()));
	}

	const auto buffer = common::load_file(strings_file);
	const std::regex expression("(#define|#text)\\s+(\\S+)");
	for (std::sregex_iterator i(buffer.cbegin(), buffer.cend(), expression), end; i != end; ++i)
	{
		_defined.insert((*i)[2].str());
	}
}

void ScriptKeys::LoadUsed(const scrDataBlock *block)
{
	if (block->dataType == SCR_CHAR_DATA)
	{
		const std::string_view value(block->c_dataPtr, block->dataSize - 1);
		if (_defined.contains(value))
		{
			_used.emplace(value);
		}
	}

	if (block->nextLevel != nullptr)
	{
		for (auto child = block->nextLevel->first(); child != nullptr; child = child->next)
		{
			LoadUsed(child);
		}
	}
}
