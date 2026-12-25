#include <stdexcept>

#include "../headers/cnhengine.h"
#include "../headers/Helper.h"
#include <algorithm>
#include <fstream>
#include <sstream>
#include <system_error>

using std::string;
using std::string_view;
using std::tuple;
using std::vector;

namespace {

// The suffixes declared in the header of a template, its first line: "!!cnh", one
// separator character and a JSON object whose "suffix" is a string or an array of
// strings. Throws runtime_error with the reason when the header is not usable.
vector<string> readTemplateSuffixes(const fs::path& file) {
    const string marker = "!!cnh";

    std::ifstream in(file);
    string header;
    if (!std::getline(in, header)) {
        throw std::runtime_error("the file is empty or cannot be read");
    }
    while (!header.empty() && header.back() == '\r') {    // CRLF file on Linux or macOS
        header.pop_back();
    }
    if (!header.starts_with(marker)) {
        throw std::runtime_error("the first line does not start with " + marker);
    }
    if (header.size() < marker.size() + 2) {
        throw std::runtime_error("the first line has nothing after " + marker);
    }

    // Without exceptions: a syntax error gives a discarded value
    const json parsed = json::parse(header.substr(marker.size() + 1), nullptr, false);
    if (parsed.is_discarded()) {
        throw std::runtime_error("the header is not valid JSON");
    }

    vector<string> suffixes;
    if (parsed.contains("suffix")) {    // false when parsed is not an object
        const json& suffix = parsed["suffix"];
        if (suffix.is_string()) {
            suffixes.push_back(suffix.get<string>());
        }
        else if (suffix.is_array()) {
            for (const auto& item : suffix) {
                if (item.is_string()) {
                    suffixes.push_back(item.get<string>());
                }
            }
        }
    }
    if (suffixes.empty()) {
        throw std::runtime_error("the header declares no \"suffix\"");
    }
    return suffixes;
}

} // namespace

void CnhEngine::ClearData() {
    _inja.ClearData();
}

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

vector<CnhEngine::TemplateInfo> CnhEngine::ScanTemplates(const fs::path& templateDir, std::ostream& warnings) {
    std::error_code ec;
    if (!fs::is_directory(templateDir, ec)) {
        throw std::runtime_error("template directory not found: " + Helper::displayPath(templateDir));
    }

    vector<fs::path> files;
    auto entry = fs::directory_iterator(templateDir, ec);
    // increment(ec) instead of ++, which throws. On an error it moves to the end.
    for (; !ec && entry != fs::directory_iterator(); entry.increment(ec)) {
        if (entry->path().extension() == ".tpl") {
            files.push_back(entry->path());
        }
    }
    if (ec) {
        throw std::runtime_error("cannot read the template directory " + Helper::displayPath(templateDir) +
                                 ": " + ec.message());
    }

    // The order of directory_iterator is unspecified. Sort by file name, so that when
    // templates share a suffix the same one comes first on every machine.
    std::sort(files.begin(), files.end(), [](const fs::path& a, const fs::path& b) {
        return a.filename().native() < b.filename().native();
    });

    vector<TemplateInfo> templates;
    for (const fs::path& file : files) {
        try {
            templates.push_back({ file, readTemplateSuffixes(file) });
        }
        catch (const std::exception& e) {
            // One bad template must not stop the others from being used
            warnings << "cnh: warning: ignoring template '" << Helper::displayPath(file) << "': " << e.what() << '\n';
        }
    }
    return templates;
}

vector<tuple<fs::path, string>> CnhEngine::FindTemplates(string_view fileName) {
    vector<tuple<fs::path, string>> found;

    const string suffix = Helper::getExtension(string(fileName));
    if (suffix.empty()) {
        return found;
    }

    if (!_templates) {
        _templates = ScanTemplates(Helper::getTemplatePath());
    }
    for (const auto& [file, suffixes] : *_templates) {
        if (std::find(suffixes.begin(), suffixes.end(), suffix) != suffixes.end()) {
            found.emplace_back(file, "");
        }
    }
    return found;
}

bool CnhEngine::IsFileExtensionTypeSupported(string_view fileName) {
    return !FindTemplates(fileName).empty();
}
