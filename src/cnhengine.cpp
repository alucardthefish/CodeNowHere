#include <locale>
#include <stdexcept>

#include "../headers/cnhengine.h"
#include "../headers/Helper.h"
#include "cnhengine.h"

void CnhEngine::LoadDataValue(string_view name, string value) {
    _inja.SetValue(name, value);
}

void CnhEngine::LoadDataFile(string_view file) {
    _inja.LoadJson(file);
}

string CnhEngine::GetValue(string_view name)
{
    return _inja.GetValue(name);
}

vector<string> CnhEngine::RenderFile(const string& name) {
    string rendered;

    try
    {
        rendered = _inja.RenderFile(name);
    }
    catch(const std::exception& e)
    {
        // inja's messages give a line and column but not the file: name it here
        throw std::runtime_error("cannot render template '" + name + "': " + e.what());
    }

    auto ss = std::stringstream(rendered);

    string line;

    getline(ss, line);
    vector<string> reply;
    while (ss)
    {
        std::getline(ss, line);
        reply.push_back(line);
    }

    return reply;
}

vector<tuple<fs::path, string>> CnhEngine::FindTemplates(string_view fileName) {
    auto templateDir = fs::path(Helper::getTemplatePath());
    auto templates = vector<tuple<fs::path, string>>{};

    // extract file type suffix

    auto off = fileName.rfind('.');
    string suffix;
    if (off != string::npos) {
        suffix = fileName.substr(off + 1);
        // Fixed: Use size_t for loop counter to match string::length() return type
        for (size_t i = 0; i < suffix.length(); ++i) {
            suffix[i] = std::tolower(static_cast<unsigned char>(suffix[i]));
        }
    }
    if (suffix.empty()) {
        return templates;
    }

    for (auto const& dir_entry : fs::directory_iterator{ templateDir })
    {
        if (!dir_entry.path().string().ends_with(".tpl"))
            continue;

        auto tf = std::ifstream(dir_entry.path());

        if (tf) {
            string header;
            std::getline(tf, header);
            // quick check
            if (header.find(suffix) == string::npos || !header.starts_with("!!cnh"))
                continue;

                auto parsed = json::parse(header.substr(6));
                if (parsed.contains("suffix")) {
                    auto head_suff = parsed["suffix"];
                    if (head_suff.is_array()) {
                        for (auto& sf : head_suff) {
                            if (sf == suffix) {
                                {
                                    templates.push_back({ dir_entry.path(), "" });
                                }
                            }
                        }
                    }
                    else {
                        if (head_suff == suffix) {
                            templates.push_back({ dir_entry.path(), "" });
                        }
                    }
                }
        }
    }

    return templates;
}

bool CnhEngine::IsFileExtensionTypeSupported(string ext)
{
    auto templateDir = fs::path(Helper::getTemplatePath());

    auto off = ext.rfind('.');

    if (off != string::npos) {
        ext = ext.substr(off + 1);
        // Fixed: Use size_t for loop counter to match string::length() return type
        for (size_t i = 0; i < ext.length(); ++i) {
            ext[i] = std::tolower(static_cast<unsigned char>(ext[i]));
        }
    }

    if (ext.empty()) {
        return false;
    }

    for (auto const& dir_entry : fs::directory_iterator{ templateDir })
    {
        if (!dir_entry.path().string().ends_with(".tpl"))
            continue;

        auto tf = std::ifstream(dir_entry.path());

        if (tf) {
            string header;
            std::getline(tf, header);
            // quick check
            if (header.find(ext) == string::npos || !header.starts_with("!!cnh"))
                continue;

                auto parsed = json::parse(header.substr(6));
                if (parsed.contains("suffix")) {
                    auto head_suff = parsed["suffix"];
                    if (head_suff.is_array()) {
                        for (auto& sf : head_suff) {
                            if (sf == ext) {
                                return true;
                            }
                        }
                    }
                    else {
                        if (head_suff == ext) {
                            return true;
                        }
                    }
                }
        }
    }

    return false;
}
