# Script Tool

Makes the game's localized scripts (SCB files) from the script sources (SCR files) and a localization file with the texts in all languages. The localization file is `localization.txt` in the Samogonki-Steam repository.

## Build

On macOS and Linux, with CMake, zlib and iconv:

```bash
cmake -S ScriptTool -B build-script-tool -DCMAKE_BUILD_TYPE=Release
cmake --build build-script-tool
```

Or with the game: `-DBUILD_SCRIPT_TOOL=ON`.

## Usage

The working directory must be `Samogonki/MechoSoma`.

```bash
script-tool scripts <localization file> <game data directory>
```

It saves four SCB files in `<game data directory>/lang/<language>/RESOURCE` for each language. Before that it checks the localization file, and if there are mistakes, it lists them all and saves nothing.

## Localization file

UTF-8 text. Every key has a text in every language:

```
$$$ID
mchA_LapStr
$$$LANGUAGE
cz
$$$TEXT
Kolo 
$$$LANGUAGE
en
$$$TEXT
Lap 
```

- Keys are defined in `iScreen/SCRIPTS/ACI_STR.INC`.
- A text can have several lines. Spaces at its ends count, as in this example: the game adds the number.
- A text can't be empty and can't have `"` or `$`.
- The characters have to be in the codepage of the language's fonts, see `src/common.h`.
