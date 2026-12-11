#include <exception>
#include <filesystem>
#include <format>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <aci_parser.h>

#include "common.h"
#include "localization.h"
#include "script_keys.h"

namespace
{

void handle_scripts(const std::filesystem::path &localization_file, const std::filesystem::path &game_data)
{
	// The parser looks for its files with the game's file functions, which know nothing of "..".
	const auto languages_path = std::filesystem::absolute(game_data / "lang").lexically_normal();

	// The script parser's settings.
	scrSetVerbose(0);
	scrSetInputDir("");

	const text::ScriptKeys keys;
	text::Localization localization;
	localization.Load(localization_file, keys);

	// The files are saved when all of them are ready, so that an error leaves the old ones.
	getLocalizedKey = [&localization](const std::string_view key) -> std::string_view {
		return localization.GetLocalizedKey(key);
	};
	std::vector<std::pair<std::filesystem::path, common::ScriptPtr>> scripts;
	for (const auto &script_file : common::script_files)
	{
		for (const auto &codepage : common::codepages)
		{
			auto file_path = languages_path / codepage.language_code / script_file.script_binary_file;
			if (!std::filesystem::is_directory(file_path.parent_path()))
			{
				throw std::runtime_error(std::format("folder={} not found", file_path.parent_path().string()));
			}

			localization.SetLanguage(codepage.language_code);
			scripts.emplace_back(std::move(file_path), common::parse_script(script_file));
		}
	}
	getLocalizedKey = nullptr;

	for (const auto &[file_path, script] : scripts)
	{
		saveScript(file_path.string().c_str(), script.get());
	}
	std::cout << std::format("{} files saved to {}", scripts.size(), languages_path.string()) << std::endl;
}

}

int main(int argc, char const *argv[])
{
	if (argc != 4 || std::string_view(argv[1]) != "scripts")
	{
		std::cerr << "usage: script-tool scripts <localization file> <game data directory>" << std::endl;
		return 1;
	}

	try
	{
		handle_scripts(argv[2], argv[3]);
	}
	catch (const std::exception &e)
	{
		std::cerr << e.what() << std::endl;
		return 1;
	}

	return 0;
}
