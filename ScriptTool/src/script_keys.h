#pragma once

#include <functional>
#include <set>
#include <string>
#include <string_view>

struct scrDataBlock;

namespace text
{

// The keys of the texts in the game's scripts.
class ScriptKeys final
{
public:
	using Keys = std::set<std::string, std::less<>>;

	// Reads the scripts.
	ScriptKeys();

	// Keys that ACI_STR.INC defines.
	const Keys &GetDefined() const { return _defined; }
	// Keys whose texts get into the SCB files.
	const Keys &GetUsed() const { return _used; }

private:
	void LoadDefined();
	void LoadUsed(const scrDataBlock *block);

	Keys _defined;
	Keys _used;
};

}
