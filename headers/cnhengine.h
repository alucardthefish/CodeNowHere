#pragma once
#include <vector>
#include <filesystem>
#include <functional>
#include <iostream>
#include <map>
#include <optional>
#include <string>
#include <string_view>

#include "injawrap.h"

namespace fs = std::filesystem;

class CnhEngine {
public:
    // A usable template and the suffixes its header declares.
    struct TemplateInfo {
        fs::path file;
        std::vector<std::string> suffixes;
    };

    // Returns the first line of a template file, or throws runtime_error with the reason it
    // has none. Tests pass their own to count the reads.
    using HeaderReader = std::function<std::string(const fs::path&)>;

private:
    InjaWrap _inja;
    json _data;
    HeaderReader _readHeader;
    // Lower-case suffix -> template, built on first use. The directory is scanned once per
    // engine, so each header is read once and a bad template is reported once, however many
    // files are created.
    std::optional<std::map<std::string, fs::path>> _index;

    const std::map<std::string, fs::path>& templateIndex();

public:
    explicit CnhEngine(HeaderReader readHeader = ReadHeaderLine);

    // Reads only the first line of `file`, not its body.
    static std::string ReadHeaderLine(const fs::path& file);

    // Removes every data value loaded so far. The template index is kept.
    void ClearData();
    void LoadDataValue(std::string_view name, const std::string& value);
    void LoadDataFile(std::string_view file);
    std::string GetValue(std::string_view name);

    // Renders the template file `name` and returns its lines without the "!!cnh"
    // header line, without line-ending characters ('\r' included) and without trailing
    // blank lines, so that writing each line followed by '\n' ends the file with exactly
    // one newline. Output that is blank throughout gives no lines. Throws runtime_error
    // naming the template if rendering fails.
    std::vector<std::string> RenderFile(const std::string& name);

    // Reads the header of every .tpl file in `templateDir`, in file-name order (by character
    // code: upper case before lower case), which is also the order of the result. A template whose header is not
    // usable is left out, with a one-line warning naming it on `warnings`. Throws
    // runtime_error if `templateDir` is not a directory or cannot be read.
    static std::vector<TemplateInfo> ScanTemplates(const fs::path& templateDir, std::ostream& warnings = std::cerr,
                                                   const HeaderReader& readHeader = ReadHeaderLine);
    // The template for the extension of `fileName`, compared without regard to case; nullopt
    // when it has none. If templates share a suffix, the first in file-name order is used.
    // Throws runtime_error if there is no template directory.
    std::optional<fs::path> FindTemplate(std::string_view fileName);
    // True when FindTemplate finds a template for `fileName`, which may be only ".ext".
    bool IsFileExtensionTypeSupported(std::string_view fileName);
};
