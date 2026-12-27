#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace routeready::test_support {

struct ExampleFile {
    std::string name;
    std::string path;
    std::string text;
};

/// Every JSON file in Specification/examples/<folder>, by name.
[[nodiscard]] std::vector<ExampleFile> examples_in(std::string_view folder);

/// The text of Specification/contract/built-in-flow.json.
[[nodiscard]] std::string built_in_flow();

}  // namespace routeready::test_support
