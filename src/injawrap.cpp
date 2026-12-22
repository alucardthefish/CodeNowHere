#include <string>
#include "../headers/injawrap.h"
#include <inja/inja.hpp>
#include <fstream>

using std::string;
using std::string_view;

namespace {
// Number of spaces that widen `str` to `width` bytes. A text that is already that
// wide needs none, so the helpers below return it unchanged, never truncated. A
// negative width counts as 0.
size_t paddingFor(const string& str, int width) {
    const size_t target = width > 0 ? static_cast<size_t>(width) : 0;
    return str.length() >= target ? 0 : target - str.length();
}
} // namespace

InjaWrap::InjaWrap() {
    _env.set_trim_blocks(true);
    _env.set_lstrip_blocks(true);

    _env.add_callback("rpad", 2, [](inja::Arguments& args) {
        const string str = args.at(0)->get<string>();
        return str + string(paddingFor(str, args.at(1)->get<int>()), ' ');
    });

    _env.add_callback("lpad", 2, [](inja::Arguments& args) {
        const string str = args.at(0)->get<string>();
        return string(paddingFor(str, args.at(1)->get<int>()), ' ') + str;
    });

    // When the padding is odd, the extra space goes on the right.
    _env.add_callback("center", 2, [](inja::Arguments& args) {
        const string str = args.at(0)->get<string>();
        const size_t pad = paddingFor(str, args.at(1)->get<int>());
        const size_t left = pad / 2;
        return string(left, ' ') + str + string(pad - left, ' ');
    });
}

void InjaWrap::ClearData() {
    _data = json();
}

void InjaWrap::LoadJson(string_view fileName) {
    std::ifstream jf(fileName.data());
    _data = json::parse(jf);
}

void InjaWrap::SetValue(string_view name, const string& value) {
    _data[name] = value;
}

string InjaWrap::GetValue(string_view name)
{
    return _data[name];
}
string InjaWrap::RenderFile(const string& file) {
    auto result = _env.render_file(file, _data);
    return result;
}
