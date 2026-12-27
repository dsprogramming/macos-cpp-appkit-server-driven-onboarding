#include "support/example_files.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#ifndef ROUTEREADY_SOURCE_DIR
#error "ROUTEREADY_SOURCE_DIR must point at the repository root"
#endif

namespace routeready::test_support {

namespace {

std::filesystem::path repository_root() {
    return std::filesystem::path(ROUTEREADY_SOURCE_DIR);
}

std::string read_text(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) throw std::runtime_error("cannot read " + path.string());
    std::ostringstream text;
    text << input.rdbuf();
    return text.str();
}

}  // namespace

std::vector<ExampleFile> examples_in(std::string_view folder) {
    const std::filesystem::path directory = repository_root() / "Specification" / "examples" / std::string(folder);
    if (!std::filesystem::is_directory(directory)) return {};

    std::vector<ExampleFile> examples;
    for (const std::filesystem::directory_entry& entry : std::filesystem::directory_iterator(directory)) {
        if (!entry.is_regular_file() || entry.path().extension() != ".json") continue;
        examples.push_back(ExampleFile{
            .name = entry.path().filename().string(),
            .path = entry.path().string(),
            .text = read_text(entry.path()),
        });
    }
    std::sort(examples.begin(), examples.end(), [](const ExampleFile& left, const ExampleFile& right) { return left.name < right.name; });
    return examples;
}

std::string built_in_flow() {
    return read_text(repository_root() / "Specification" / "contract" / "built-in-flow.json");
}

}  // namespace routeready::test_support
