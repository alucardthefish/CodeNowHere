#pragma once
#include <vector>
#include <tuple>
#include <filesystem>
#include <string>
#include <string_view>

#include "injawrap.h"

namespace fs = std::filesystem;

class CnhEngine {
    InjaWrap _inja;
    json _data;

public:
    void LoadDataValue(std::string_view name, const std::string& value);
    void LoadDataFile(std::string_view file);
    std::string GetValue(std::string_view name);

    // Renders the template file `name` and returns its lines without the "!!cnh"
    // header line, without line-ending characters ('\r' included) and without trailing
    // blank lines, so that writing each line followed by '\n' ends the file with exactly
    // one newline. Output that is blank throughout gives no lines. Throws runtime_error
    // naming the template if rendering fails.
    std::vector<std::string> RenderFile(const std::string& name);
    std::vector<std::tuple<fs::path, std::string>> FindTemplates(std::string_view fileName);
    bool IsFileExtensionTypeSupported(std::string ext);
};
