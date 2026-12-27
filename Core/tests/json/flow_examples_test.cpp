#include "json/flow_reader.h"

#include "support/example_files.h"
#include "json/json.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace {

using nlohmann::json;

std::string error_code_text(routeready::FlowError::Code code) {
    using Code = routeready::FlowError::Code;
    switch (code) {
    case Code::unsupported_version:
        return "unsupported_version";
    case Code::malformed:
        return "malformed";
    case Code::duplicate_id:
        return "duplicate_id";
    case Code::invalid_structure:
        return "invalid_structure";
    case Code::update_required:
        return "update_required";
    }
    return "unknown";
}

std::string reason_text(routeready::SkipReason reason) {
    using Reason = routeready::SkipReason;
    switch (reason) {
    case Reason::unsupported:
        return "unsupported";
    case Reason::malformed:
        return "malformed";
    case Reason::dependency_skipped:
        return "dependency_skipped";
    }
    return "unknown";
}

class FlowExample : public ::testing::TestWithParam<routeready::test_support::ExampleFile> {};

TEST(FlowExamples, FindsAllSixtyTwoFiles) {
    EXPECT_EQ(routeready::test_support::examples_in("flows").size(), std::size_t{62});
}

TEST_P(FlowExample, MatchesItsExpectedRead) {
    const routeready::test_support::ExampleFile& file = GetParam();
    const json example = json::parse(file.text);
    SCOPED_TRACE(file.name + ": " + example.value("why", ""));
    const json& expected = example.at("read");
    const auto result = routeready::read_flow(example.at("document").dump());

    if (expected.contains("error")) {
        ASSERT_FALSE(result.has_value());
        EXPECT_EQ(error_code_text(result.error().code), expected.at("error").get<std::string>());
        if (expected.contains("step")) {
            ASSERT_TRUE(result.error().step.has_value());
            EXPECT_EQ(result.error().step->value, expected.at("step").get<std::string>());
        } else {
            EXPECT_FALSE(result.error().step.has_value());
        }
        if (expected.contains("reason")) {
            ASSERT_TRUE(result.error().reason.has_value());
            EXPECT_EQ(reason_text(*result.error().reason), expected.at("reason").get<std::string>());
        } else {
            EXPECT_FALSE(result.error().reason.has_value());
        }
        return;
    }

    ASSERT_TRUE(result.has_value());
    std::vector<std::string> actual_steps;
    for (const routeready::Step& step : result->steps())
        actual_steps.push_back(step.id.value);
    EXPECT_EQ(actual_steps, expected.at("steps").get<std::vector<std::string>>());

    std::vector<std::pair<std::string, std::string>> actual_skipped;
    for (const routeready::SkippedStep& step : result->skipped()) {
        actual_skipped.emplace_back(step.id.value, reason_text(step.reason));
    }
    std::vector<std::pair<std::string, std::string>> expected_skipped;
    for (const json& skipped : expected.at("skipped")) {
        expected_skipped.emplace_back(skipped.at("step").get<std::string>(), skipped.at("reason").get<std::string>());
    }
    EXPECT_EQ(actual_skipped, expected_skipped);
}

std::string example_param_name(const ::testing::TestParamInfo<routeready::test_support::ExampleFile>& info) {
    std::string name = info.param.name;
    name.erase(name.size() - 5);
    for (char& character : name) {
        if (character == '-') character = '_';
    }
    return name;
}

INSTANTIATE_TEST_SUITE_P(FlowFiles, FlowExample, ::testing::ValuesIn(routeready::test_support::examples_in("flows")), example_param_name);

}  // namespace
