#include <locale>
#include <stdexcept>

#include "../headers/cnhengine.h"
#include "../headers/Helper.h"
#include <algorithm>
#include <fstream>
#include <sstream>

using std::string;
using std::string_view;
using std::tuple;
using std::vector;

void CnhEngine::LoadDataValue(string_view name, const string& value) {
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
    std::getline(ss, line);  // the "!!cnh" header line is not part of the output

    vector<string> reply;
    while (std::getline(ss, line)) {
        // inja reads templates in text mode, which keeps the '\r' of CRLF line endings on
        // Linux and macOS. Drop it, and any more of them (a file converted to CRLF twice):
        // the line ending is chosen when the file is written.
        while (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        reply.push_back(line);
    }

    // A generated file ends with exactly one newline: drop trailing blank lines, which come
    // from blank lines at the end of a template or from a final block that renders to nothing.
    // Output that is blank throughout leaves no lines, and so an empty file.
    // A line of only spaces, tabs, form feeds or vertical tabs counts as blank.
    while (!reply.empty() && reply.back().find_first_not_of(" \t\f\v") == string::npos) {
        reply.pop_back();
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
            suffix[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(suffix[i])));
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
                    for (const auto& sf : head_suff) {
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
            ext[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(ext[i])));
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
                    if (std::any_of(head_suff.begin(), head_suff.end(),
                                    [&ext](const json& sf) { return sf == ext; })) {
                        return true;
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
