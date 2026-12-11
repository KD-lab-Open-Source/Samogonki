#pragma once

#include <array>
#include <filesystem>
#include <memory>
#include <string>
#include <string_view>

struct scrDataBlock;

namespace common
{

struct ScriptFile final
{
	const char *script_file;
	const char *set_file;
	std::string_view script_binary_file;
};

constexpr std::array<ScriptFile, 4> script_files{
	ScriptFile{
		.script_file = "iScreen/SCRIPTS/ISCREEN.SCR",
		.set_file = "iScreen/SCRIPTS/acs_scr.set",
		.script_binary_file = "RESOURCE/iScreen/iscreen.scb"
	},
	ScriptFile{
		.script_file = "iScreen/SCRIPTS/doggy.scr",
		.set_file = "iScreen/SCRIPTS/acs_scr.set",
		.script_binary_file = "RESOURCE/iScreen/doggy.scb"
	},
	ScriptFile{
		.script_file = "iScreen/SCRIPTS/iText.scr",
		.set_file = "iScreen/SCRIPTS/acs_scr.set",
		.script_binary_file = "RESOURCE/iScreen/iText.scb"
	},
	ScriptFile{
		.script_file = "RUNTIME/Scripts/mch_tracks.scr",
		.set_file = "RUNTIME/Scripts/mch_script.set",
		.script_binary_file = "RESOURCE/mch_tracks.scb"
	}
};

// The codepage of a language's texts in the SCB files. The game draws the bytes with the
// language's own fonts, so it has to be the fonts' codepage.
struct Codepage final
{
	const char *language_code;
	const char *codepage;
};

constexpr std::array<Codepage, 6> codepages{
	Codepage{"cz", "cp1250"},
	Codepage{"en", "cp1250"},
	Codepage{"fr", "cp1252"},
	Codepage{"it", "cp1252"},
	Codepage{"lt", "cp1257"},
	Codepage{"ru", "cp1251"}
};

std::string load_file(const std::filesystem::path &file_path);

struct ScriptDeleter final
{
	void operator()(scrDataBlock *script) const;
};
using ScriptPtr = std::unique_ptr<scrDataBlock, ScriptDeleter>;

// Texts are taken from getLocalizedKey.
ScriptPtr parse_script(const ScriptFile &script_file);

}
