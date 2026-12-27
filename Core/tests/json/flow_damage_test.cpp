#include "json/flow_reader.h"

#include "support/example_files.h"
#include "json/json.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace {

using nlohmann::json;

class FlowDamage : public ::testing::TestWithParam<routeready::test_support::ExampleFile> {};

std::vector<std::size_t> damage_positions(std::size_t length) {
    constexpr std::size_t kSamples = 16;
    const std::size_t count = std::min(kSamples, length);
    if (count <= 1) return {0};
    std::vector<std::size_t> positions;
    positions.reserve(count);
    for (std::size_t index = 0; index < count; ++index) {
        positions.push_back(index * (length - 1) / (count - 1));
    }
    return positions;
}

TEST_P(FlowDamage, AnswersEveryDamagedDocument) {
    const routeready::test_support::ExampleFile& file = GetParam();
    const json example = json::parse(file.text);
    const std::string document = example.at("document").dump();
    std::size_t attempts = 0;

    const auto expect_an_answer = [](const std::string& text) {
        const auto result = routeready::read_flow(text);
        if (result) {
            EXPECT_FALSE(result->steps().empty());
            EXPECT_TRUE(std::holds_alternative<routeready::SummaryContent>(result->steps().back().content));
        } else if (result.error().code == routeready::FlowError::Code::update_required) {
            EXPECT_TRUE(result.error().reason.has_value());
        } else {
            EXPECT_FALSE(result.error().step.has_value());
            EXPECT_FALSE(result.error().reason.has_value());
        }
    };

    for (const std::size_t position : damage_positions(document.size())) {
        SCOPED_TRACE(file.name + " at byte " + std::to_string(position));

        std::string removed = document;
        removed.erase(position, 1);
        expect_an_answer(removed);
        ++attempts;

        std::string changed = document;
        const unsigned char byte = static_cast<unsigned char>(changed[position]);
        changed[position] = static_cast<char>(byte ^ 0x01U);
        expect_an_answer(changed);
        ++attempts;

        std::string repeated = document;
        repeated.insert(position, 1, repeated[position]);
        expect_an_answer(repeated);
        ++attempts;
    }

    EXPECT_EQ(attempts, damage_positions(document.size()).size() * 3);
}

std::string example_param_name(const ::testing::TestParamInfo<routeready::test_support::ExampleFile>& info) {
    std::string name = info.param.name;
    name.erase(name.size() - 5);
    for (char& character : name) {
        if (character == '-') character = '_';
    }
    return name;
}

INSTANTIATE_TEST_SUITE_P(FlowFiles, FlowDamage, ::testing::ValuesIn(routeready::test_support::examples_in("flows")), example_param_name);

}  // namespace
