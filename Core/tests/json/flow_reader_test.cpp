#include "json/flow_reader.h"

#include "support/example_files.h"
#include "json/json.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace {

using nlohmann::json;

std::string minimal_flow() {
    return R"({"version":2,"revision":"revision-1","language":"en","steps":[)"
           R"({"id":"one","type":"info","required":true,"title":"One","params":{}},)"
           R"({"id":"plan","type":"summary","required":true,"title":"Done","params":{"completion":{"title":"Done"}}}]})";
}

void replace_once(std::string& text, std::string_view from, std::string_view to) {
    const std::size_t position = text.find(from);
    ASSERT_NE(position, std::string::npos);
    text.replace(position, from.size(), to);
}

json built_in_document() {
    return json::parse(routeready::test_support::built_in_flow());
}

}  // namespace

TEST(FlowReader, RejectsBrokenJson) {
    const std::string valid = minimal_flow();
    const std::vector<std::string> broken = {
        "", "{", "not json", "[]", "null", valid.substr(0, valid.size() - 1), valid + " trailing",
    };
    for (const std::string& text : broken) {
        SCOPED_TRACE(text);
        const auto result = routeready::read_flow(text);
        ASSERT_FALSE(result.has_value());
        EXPECT_EQ(result.error().code, routeready::FlowError::Code::malformed);
    }
}

TEST(FlowReader, RejectsBrokenUtf8) {
    std::string text = minimal_flow();
    const std::size_t position = text.find("One");
    ASSERT_NE(position, std::string::npos);
    text[position] = static_cast<char>(0xFF);

    const auto result = routeready::read_flow(text);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().code, routeready::FlowError::Code::malformed);
}

TEST(FlowReader, KeepsTheLastRepeatedKey) {
    std::string text = minimal_flow();
    replace_once(text, R"("revision":"revision-1")", R"("revision":"first","revision":"last")");
    const auto result = routeready::read_flow(text);
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->header().revision, "last");

    std::string versioned = minimal_flow();
    replace_once(versioned, R"("version":2)", R"("version":1,"version":2)");
    EXPECT_TRUE(routeready::read_flow(versioned).has_value());
}

TEST(FlowReader, ReadsAWholeNumberWrittenWithAFraction) {
    json document = built_in_document();
    json* input = nullptr;
    for (json& step : document["steps"]) {
        if (step["type"] == "input") {
            input = &step;
            break;
        }
    }
    ASSERT_NE(input, nullptr);
    (*input)["params"]["decimals"] = 4.0;

    const auto result = routeready::read_flow(document.dump());
    ASSERT_TRUE(result.has_value());
    bool checked = false;
    for (const routeready::Step& step : result->steps()) {
        if (const auto* content = std::get_if<routeready::InputContent>(&step.content); content != nullptr) {
            EXPECT_EQ(content->decimals, std::size_t{4});
            checked = true;
        }
    }
    EXPECT_TRUE(checked);
}

TEST(FlowReader, RejectsAHugeNumberOfAnIntegerField) {
    json document = built_in_document();
    std::string input_id;
    for (json& step : document["steps"]) {
        if (step["type"] == "input") {
            input_id = step["id"].get<std::string>();
            step["params"]["decimals"] = json::parse("100000000000000000000000000");
            break;
        }
    }
    ASSERT_FALSE(input_id.empty());

    const auto result = routeready::read_flow(document.dump());
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().code, routeready::FlowError::Code::update_required);
    ASSERT_TRUE(result.error().step.has_value());
    EXPECT_EQ(result.error().step->value, input_id);
    ASSERT_TRUE(result.error().reason.has_value());
    EXPECT_EQ(*result.error().reason, routeready::SkipReason::malformed);
}

TEST(FlowReader, RejectsATitleOfOnlyNoBreakSpace) {
    std::string text = minimal_flow();
    replace_once(text, R"("title":"One")", R"("title":"\u00A0")");

    const auto result = routeready::read_flow(text);
    ASSERT_FALSE(result.has_value());
    const routeready::FlowError expected{routeready::FlowError::Code::update_required, routeready::StepId{"one"},
                                         routeready::SkipReason::malformed};
    EXPECT_EQ(result.error(), expected);
}

TEST(FlowReader, RecordsUnknownArtworkAndLeavesItAbsent) {
    json document = built_in_document();
    document["steps"][0]["picture"] = "satellite";
    document["steps"][0]["params"]["points"][0]["icon"] = "rocket";

    const auto result = routeready::read_flow(document.dump());
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->steps()[0].picture, std::nullopt);
    const auto* info = std::get_if<routeready::InfoContent>(&result->steps()[0].content);
    ASSERT_NE(info, nullptr);
    EXPECT_EQ(info->points[0].icon, std::nullopt);

    EXPECT_EQ(result->unknown_artwork().size(), std::size_t{2});
    bool saw_picture = false;
    bool saw_icon = false;
    for (const routeready::UnknownArtwork& unknown : result->unknown_artwork()) {
        if (unknown.kind == routeready::UnknownArtwork::Kind::picture && unknown.name == "satellite") saw_picture = true;
        if (unknown.kind == routeready::UnknownArtwork::Kind::icon && unknown.name == "rocket") saw_icon = true;
    }
    EXPECT_TRUE(saw_picture);
    EXPECT_TRUE(saw_icon);
}

TEST(FlowReader, IgnoresAnArtworkNameThatIsNotAValidId) {
    json document = built_in_document();
    document["steps"][0]["picture"] = "not a name";

    const auto result = routeready::read_flow(document.dump());
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->steps()[0].picture, std::nullopt);
    EXPECT_TRUE(result->unknown_artwork().empty());
}

TEST(FlowReader, DoesNotReportArtworkOfASkippedStep) {
    json document = built_in_document();
    json extra = json::parse(R"({"id":"optional-picture","type":"map_point","required":false,"picture":"rocket"})");
    document["steps"].insert(document["steps"].end() - 1, extra);

    const auto result = routeready::read_flow(document.dump());
    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->skipped().size(), std::size_t{1});
    EXPECT_EQ(result->skipped()[0].id.value, "optional-picture");
    EXPECT_EQ(result->skipped()[0].reason, routeready::SkipReason::unsupported);
    EXPECT_TRUE(result->unknown_artwork().empty());
}

TEST(FlowReader, ReadsTheBuiltInFlowWithoutSkippedSteps) {
    const auto result = routeready::read_flow(routeready::test_support::built_in_flow());
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->steps().size(), std::size_t{8});
    EXPECT_TRUE(result->skipped().empty());
    EXPECT_TRUE(result->unknown_artwork().empty());
    EXPECT_EQ(result->header().revision, "built-in-1");
    EXPECT_EQ(result->header().language, "en");
    ASSERT_TRUE(std::holds_alternative<routeready::SummaryContent>(result->steps().back().content));
    EXPECT_TRUE(result->steps().back().when.empty());
}
