#pragma once
#include <vector>
#include <tuple>
#include <filesystem>
#include <iostream>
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

private:
    InjaWrap _inja;
    json _data;
    // Result of the first scan. The directory is scanned once per engine, so a bad
    // template is reported once, however many files are created.
    std::optional<std::vector<TemplateInfo>> _templates;

public:
    // Removes every data value loaded so far. The result of the template scan is kept.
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
    static std::vector<TemplateInfo> ScanTemplates(const fs::path& templateDir, std::ostream& warnings = std::cerr);
    // The templates for the extension of `fileName` (compared in lower case), in file-name
    // order; empty when it has none. Callers use the first one. Throws runtime_error if there is no template directory.
    std::vector<std::tuple<fs::path, std::string>> FindTemplates(std::string_view fileName);
    // True when FindTemplates finds a template for `fileName`, which may be only ".ext".
    bool IsFileExtensionTypeSupported(std::string_view fileName);
};
