#include "common.h"

#include <format>
#include <fstream>
#include <stdexcept>

#include <aci_parser.h>

namespace common
{

std::string load_file(const std::filesystem::path &file_path)
{
	const auto file_size = std::filesystem::file_size(file_path);
	std::ifstream file(file_path, std::ios::in | std::ios::binary);
	if (!file)
	{
		throw std::runtime_error(std::format("open file={}", file_path.string()));
	}

	std::string buffer(file_size, 0);
	file.read(buffer.data(), file_size);
	if (!file)
	{
		throw std::runtime_error(std::format("read file={}", file_path.string()));
	}

	return buffer;
}

void ScriptDeleter::operator()(scrDataBlock *script) const
{
	delete script;
}

ScriptPtr parse_script(const ScriptFile &script_file)
{
	ScriptPtr script(parseScript(script_file.script_file, script_file.set_file));
	if (script == nullptr)
	{
		throw std::runtime_error(std::format("failed to parse script={}", script_file.script_file));
	}

	return script;
}

}
