#include "domain/progress.h"

#include "support/example_files.h"
#include "json/flow_reader.h"
#include "json/json.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace {

using nlohmann::json;

routeready::Flow load_flow(std::string_view text) {
    auto result = routeready::read_flow(text);
    if (!result) throw std::runtime_error("the test flow is not readable");
    return std::move(*result);
}

routeready::Flow built_in() {
    return load_flow(routeready::test_support::built_in_flow());
}

std::string example_document(std::string_view name) {
    for (const routeready::test_support::ExampleFile& file : routeready::test_support::examples_in("flows")) {
        if (std::string_view(file.name) == name) return json::parse(file.text).at("document").dump();
    }
    throw std::runtime_error("no flow example named " + std::string(name));
}

const routeready::Step& step_by_id(const routeready::Flow& flow, std::string_view id) {
    for (const routeready::Step& step : flow.steps()) {
        if (step.id.value == id) return step;
    }
    throw std::runtime_error("no step named " + std::string(id));
}

std::vector<std::string> path_ids(const routeready::Flow& flow, const routeready::Answers& answers) {
    std::vector<std::string> ids;
    for (const routeready::Step* step : routeready::path_of(flow, answers))
        ids.push_back(step->id.value);
    return ids;
}

routeready::OptionsAnswer all_options(const routeready::MultiChoiceContent& content) {
    routeready::OptionsAnswer answer;
    for (const routeready::Option& option : content.options)
        answer.options.insert(option.id);
    return answer;
}

}  // namespace

TEST(Progress, ThePathFollowsTheAnswers) {
    const routeready::Flow flow = built_in();
    EXPECT_EQ(path_ids(flow, routeready::Answers{}), (std::vector<std::string>{"welcome", "transport", "area", "availability", "plan"}));

    routeready::Answers answers;
    answers[routeready::StepId{"transport"}] = routeready::OptionAnswer{routeready::OptionId{"car"}};
    EXPECT_EQ(path_ids(flow, answers), (std::vector<std::string>{"welcome", "transport", "equipment-car", "area", "availability", "plan"}));

    answers[routeready::StepId{"transport"}] = routeready::OptionAnswer{routeready::OptionId{"bicycle"}};
    EXPECT_EQ(path_ids(flow, answers),
              (std::vector<std::string>{"welcome", "transport", "equipment-bicycle", "area", "availability", "plan"}));

    const routeready::Step& car = step_by_id(flow, "equipment-car");
    answers[car.id] = all_options(std::get<routeready::MultiChoiceContent>(car.content));
    EXPECT_EQ(path_ids(flow, answers),
              (std::vector<std::string>{"welcome", "transport", "equipment-bicycle", "area", "availability", "plan"}));
}

TEST(Progress, AnAnswerThatLeftThePathComesBack) {
    routeready::Progress progress(built_in());
    EXPECT_EQ(progress.position(), std::size_t{0});
    EXPECT_EQ(progress.current_step().id.value, "welcome");

    progress.advance(std::nullopt);
    ASSERT_EQ(progress.current_step().id.value, "transport");
    progress.advance(routeready::Answer{routeready::OptionAnswer{routeready::OptionId{"car"}}});
    ASSERT_EQ(progress.current_step().id.value, "equipment-car");

    const auto& equipment = std::get<routeready::MultiChoiceContent>(progress.current_step().content);
    const routeready::Answer stored_equipment = all_options(equipment);
    progress.advance(stored_equipment);
    ASSERT_EQ(progress.current_step().id.value, "area");
    progress.advance(routeready::Answer{routeready::OptionAnswer{routeready::OptionId{"residential"}}});
    ASSERT_EQ(progress.current_step().id.value, "availability");
    EXPECT_EQ(progress.answers().size(), std::size_t{3});

    const std::optional<std::size_t> transport_position = progress.position_behind(routeready::StepId{"transport"});
    ASSERT_TRUE(transport_position.has_value());
    EXPECT_EQ(*transport_position, std::size_t{1});
    progress.rewind(*transport_position);
    EXPECT_EQ(progress.current_step().id.value, "transport");
    ASSERT_NE(progress.current_answer(), nullptr);
    EXPECT_EQ(std::get<routeready::OptionAnswer>(*progress.current_answer()).option, routeready::OptionId{"car"});

    progress.advance(routeready::Answer{routeready::OptionAnswer{routeready::OptionId{"bicycle"}}});
    ASSERT_EQ(progress.current_step().id.value, "equipment-bicycle");
    EXPECT_FALSE(progress.position_behind(routeready::StepId{"equipment-car"}).has_value());
    EXPECT_TRUE(progress.answers().contains(routeready::StepId{"equipment-car"}));

    const std::optional<std::size_t> transport_again = progress.position_behind(routeready::StepId{"transport"});
    ASSERT_TRUE(transport_again.has_value());
    progress.rewind(*transport_again);
    progress.advance(routeready::Answer{routeready::OptionAnswer{routeready::OptionId{"car"}}});
    ASSERT_EQ(progress.current_step().id.value, "equipment-car");
    ASSERT_NE(progress.current_answer(), nullptr);
    EXPECT_EQ(*progress.current_answer(), stored_equipment);
}

TEST(Progress, BackGoesPastASkippedStep) {
    routeready::Progress progress(load_flow(example_document("optional-step-malformed.json")));
    progress.advance(std::nullopt);
    progress.advance(routeready::Answer{routeready::OptionAnswer{routeready::OptionId{"bicycle"}}});
    ASSERT_EQ(progress.current_step().id.value, "equipment-bicycle");
    const auto& equipment = std::get<routeready::MultiChoiceContent>(progress.current_step().content);
    progress.advance(routeready::Answer{all_options(equipment)});
    ASSERT_EQ(progress.current_step().id.value, "area");
    progress.advance(routeready::Answer{routeready::OptionAnswer{routeready::OptionId{"residential"}}});
    ASSERT_EQ(progress.current_step().id.value, "availability");

    EXPECT_EQ(path_ids(progress.flow(), progress.answers()),
              (std::vector<std::string>{"welcome", "transport", "equipment-bicycle", "area", "availability", "plan"}));
    EXPECT_FALSE(progress.position_behind(routeready::StepId{"parking"}).has_value());
    const std::optional<std::size_t> area_position = progress.position_behind(routeready::StepId{"area"});
    ASSERT_TRUE(area_position.has_value());
    EXPECT_EQ(*area_position, progress.position() - 1);
    progress.rewind(*area_position);
    EXPECT_EQ(progress.current_step().id.value, "area");
    ASSERT_NE(progress.current_answer(), nullptr);
    EXPECT_EQ(std::get<routeready::OptionAnswer>(*progress.current_answer()).option, routeready::OptionId{"residential"});
}

TEST(Progress, RestartClearsTheAnswers) {
    routeready::Progress progress(built_in());
    progress.advance(std::nullopt);
    progress.advance(routeready::Answer{routeready::OptionAnswer{routeready::OptionId{"car"}}});
    ASSERT_EQ(progress.current_step().id.value, "equipment-car");

    progress.restart();
    EXPECT_EQ(progress.position(), std::size_t{0});
    EXPECT_EQ(progress.current_step().id.value, "welcome");
    EXPECT_TRUE(progress.answers().empty());
    EXPECT_EQ(progress.current_answer(), nullptr);
}

TEST(Progress, ContinueInKeepsTheAnswersItAccepts) {
    const routeready::Flow flow = built_in();
    const routeready::Step& equipment = step_by_id(flow, "equipment-car");

    routeready::Answers earlier;
    earlier[routeready::StepId{"transport"}] = routeready::OptionAnswer{routeready::OptionId{"car"}};
    earlier[equipment.id] = all_options(std::get<routeready::MultiChoiceContent>(equipment.content));
    earlier[routeready::StepId{"area"}] = routeready::OptionAnswer{routeready::OptionId{"city_center"}};
    earlier[routeready::StepId{"availability"}] = routeready::DecimalAnswer{*routeready::Decimal::parse("20")};

    routeready::Progress next = routeready::Progress::continue_in(built_in(), earlier);
    EXPECT_EQ(next.answers(), earlier);
    EXPECT_EQ(next.current_step().id.value, "plan");
    EXPECT_EQ(next.position(), std::size_t{5});
}

TEST(Progress, ContinueInStandsOnTheFirstUnansweredQuestion) {
    const routeready::Flow flow = built_in();
    const routeready::Step& equipment = step_by_id(flow, "equipment-car");

    routeready::Answers answers;
    answers[routeready::StepId{"transport"}] = routeready::OptionAnswer{routeready::OptionId{"car"}};
    routeready::Progress next = routeready::Progress::continue_in(flow, answers);
    EXPECT_EQ(next.current_step().id.value, "equipment-car");
    EXPECT_EQ(next.position(), std::size_t{2});

    answers[equipment.id] = all_options(std::get<routeready::MultiChoiceContent>(equipment.content));
    next = routeready::Progress::continue_in(flow, answers);
    EXPECT_EQ(next.current_step().id.value, "area");

    answers[routeready::StepId{"area"}] = routeready::OptionAnswer{routeready::OptionId{"mixed"}};
    next = routeready::Progress::continue_in(flow, answers);
    EXPECT_EQ(next.current_step().id.value, "availability");

    answers[routeready::StepId{"availability"}] = routeready::DecimalAnswer{*routeready::Decimal::parse("20")};
    next = routeready::Progress::continue_in(flow, answers);
    EXPECT_EQ(next.current_step().id.value, "plan");
}

TEST(Progress, ContinueInAcceptsAnswersAfterTheOptionsAreReordered) {
    json document = json::parse(routeready::test_support::built_in_flow());
    for (json& step : document["steps"]) {
        if (step.contains("params") && step["params"].contains("options")) {
            std::reverse(step["params"]["options"].begin(), step["params"]["options"].end());
        }
    }
    const routeready::Flow original = built_in();
    const routeready::Step& equipment = step_by_id(original, "equipment-car");

    routeready::Answers earlier;
    earlier[routeready::StepId{"transport"}] = routeready::OptionAnswer{routeready::OptionId{"car"}};
    earlier[equipment.id] = all_options(std::get<routeready::MultiChoiceContent>(equipment.content));
    earlier[routeready::StepId{"area"}] = routeready::OptionAnswer{routeready::OptionId{"mixed"}};
    earlier[routeready::StepId{"availability"}] = routeready::DecimalAnswer{*routeready::Decimal::parse("20")};

    const routeready::Progress next = routeready::Progress::continue_in(load_flow(document.dump()), earlier);
    EXPECT_EQ(next.answers(), earlier);
    EXPECT_EQ(next.current_step().id.value, "plan");
}

TEST(Progress, ContinueInDropsWhatTheNewFlowDoesNotAccept) {
    json document = json::parse(routeready::test_support::built_in_flow());
    for (json& step : document["steps"]) {
        if (step["id"] == "equipment-car") {
            json& options = step["params"]["options"];
            options.erase(
                std::remove_if(options.begin(), options.end(), [](const json& option) { return option["id"] == "vehicle_documents"; }),
                options.end());
            step["params"]["minimumSelected"] = 2;
        }
        if (step["id"] == "availability") step["params"]["maximum"] = "15";
    }

    const routeready::Flow original = built_in();
    const routeready::Step& equipment = step_by_id(original, "equipment-car");
    routeready::Answers earlier;
    earlier[routeready::StepId{"transport"}] = routeready::OptionAnswer{routeready::OptionId{"car"}};
    earlier[equipment.id] = all_options(std::get<routeready::MultiChoiceContent>(equipment.content));
    earlier[routeready::StepId{"area"}] = routeready::OptionAnswer{routeready::OptionId{"residential"}};
    earlier[routeready::StepId{"availability"}] = routeready::DecimalAnswer{*routeready::Decimal::parse("20")};
    earlier[routeready::StepId{"forgotten"}] = routeready::OptionAnswer{routeready::OptionId{"car"}};
    earlier[routeready::StepId{"welcome"}] = routeready::OptionAnswer{routeready::OptionId{"car"}};

    const routeready::Progress next = routeready::Progress::continue_in(load_flow(document.dump()), earlier);
    EXPECT_TRUE(next.answers().contains(routeready::StepId{"transport"}));
    EXPECT_TRUE(next.answers().contains(routeready::StepId{"area"}));
    EXPECT_FALSE(next.answers().contains(routeready::StepId{"equipment-car"}));
    EXPECT_FALSE(next.answers().contains(routeready::StepId{"availability"}));
    EXPECT_FALSE(next.answers().contains(routeready::StepId{"forgotten"}));
    EXPECT_FALSE(next.answers().contains(routeready::StepId{"welcome"}));
    EXPECT_EQ(next.current_step().id.value, "equipment-car");
}

TEST(Progress, ContinueInDropsAPartialOrForeignMultipleChoiceAnswer) {
    const routeready::Flow flow = built_in();
    const auto& equipment = std::get<routeready::MultiChoiceContent>(step_by_id(flow, "equipment-car").content);
    const routeready::OptionsAnswer complete = all_options(equipment);

    routeready::OptionsAnswer partial;
    partial.options.insert(*complete.options.begin());
    routeready::Answers answers;
    answers[routeready::StepId{"equipment-car"}] = partial;
    routeready::Progress next = routeready::Progress::continue_in(flow, answers);
    EXPECT_FALSE(next.answers().contains(routeready::StepId{"equipment-car"}));

    routeready::OptionsAnswer foreign = complete;
    foreign.options.erase(*complete.options.begin());
    foreign.options.insert(routeready::OptionId{"not_an_option"});
    answers[routeready::StepId{"equipment-car"}] = foreign;
    next = routeready::Progress::continue_in(flow, answers);
    EXPECT_FALSE(next.answers().contains(routeready::StepId{"equipment-car"}));

    answers[routeready::StepId{"equipment-car"}] = complete;
    next = routeready::Progress::continue_in(flow, answers);
    EXPECT_TRUE(next.answers().contains(routeready::StepId{"equipment-car"}));
}

TEST(Progress, ContinueInChecksTheLimitsAndPrecision) {
    const routeready::Flow flow = built_in();
    const std::pair<std::string_view, bool> cases[] = {
        {"5", true}, {"60", true}, {"4.99", false}, {"60.01", false}, {"7.500", true}, {"20.555", false},
    };
    for (const auto& [text, accepted] : cases) {
        SCOPED_TRACE(text);
        routeready::Answers answers;
        answers[routeready::StepId{"availability"}] = routeready::DecimalAnswer{*routeready::Decimal::parse(text)};
        const routeready::Progress next = routeready::Progress::continue_in(flow, answers);
        EXPECT_EQ(next.answers().contains(routeready::StepId{"availability"}), accepted);
    }
}
