#pragma once
#include <string>
#include <string_view>
#include <inja/inja.hpp>

using json = nlohmann::json;

class InjaWrap {
    inja::Environment _env;
    json _data;

public:
    InjaWrap();
    // Removes every value set so far.
    void ClearData();
    void LoadJson(std::string_view fileName);
    void SetValue(std::string_view name, const std::string& value);
    std::string GetValue(std::string_view name);
    std::string RenderFile(const std::string& file);
};
