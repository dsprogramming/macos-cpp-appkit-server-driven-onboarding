#include <routeready/domain/flow.h>
#include <routeready/domain/input.h>
#include <routeready/overloaded.h>

#include <expected>
#include <optional>
#include <string>
#include <variant>

#include <gtest/gtest.h>

TEST(FlowTypes, HoldsAStepAndItsDraft) {
    const routeready::Step step{
        .id = {"fixture"},
        .title = "A title",
        .text = std::nullopt,
        .picture = routeready::Picture::parcel,
        .when = {},
        .content = routeready::InfoContent{.points = {{"A point", std::nullopt}}, .button = std::nullopt},
    };
    const routeready::Step same = step;
    EXPECT_EQ(step, same);

    const routeready::StepDraft draft{
        .written_id = "fixture",
        .required = true,
        .step = step,
        .unknown_artwork = {},
    };
    EXPECT_EQ(draft.step.value(), step);
    EXPECT_EQ(draft, draft);

    const routeready::FlowError error{.code = routeready::FlowError::Code::malformed};
    EXPECT_EQ(error, error);
    const routeready::FlowHeader header{"revision-1", "en"};
    const routeready::FlowHeader same_header = header;
    EXPECT_EQ(header, same_header);
}

TEST(FlowTypes, HoldsAnUnfinishedStepAsAValue) {
    const routeready::StepDraft skipped{
        .written_id = "fixture",
        .required = false,
        .step = std::unexpected(routeready::SkipReason::unsupported),
        .unknown_artwork = {{routeready::UnknownArtwork::Kind::icon, "rocket"}},
    };
    EXPECT_EQ(skipped.step.error(), routeready::SkipReason::unsupported);
    EXPECT_EQ(skipped.unknown_artwork.front().name, "rocket");
}

TEST(FlowTypes, HoldsTheContentsOfTheEstimateAndTheCompletion) {
    const routeready::Estimate estimate{
        .caption = "A caption",
        .unit = routeready::Unit{"stop", "stops"},
        .base = *routeready::Decimal::parse("2.4"),
        .factors = {{{"first"}, std::nullopt}},
    };
    const routeready::SummaryContent summary{
        .estimate = estimate,
        .note = std::nullopt,
        .completion = routeready::Completion{.title = "Done", .text = std::nullopt, .picture = std::nullopt, .button = std::nullopt},
    };
    EXPECT_EQ(summary.estimate, estimate);
}

TEST(InputErrors, CompareByTheirAlternativeAndValues) {
    const routeready::InputError empty = routeready::Empty{};
    const routeready::InputError not_a_number = routeready::NotANumber{};
    const routeready::InputError out_of_range = routeready::OutOfRange{*routeready::Decimal::parse("5"), *routeready::Decimal::parse("60")};
    const routeready::InputError too_precise = routeready::TooPrecise{2};

    EXPECT_EQ(empty, routeready::InputError{routeready::Empty{}});
    EXPECT_FALSE(empty == not_a_number);
    EXPECT_EQ(out_of_range,
              (routeready::InputError{routeready::OutOfRange{*routeready::Decimal::parse("5"), *routeready::Decimal::parse("60")}}));
    EXPECT_EQ(too_precise, (routeready::InputError{routeready::TooPrecise{2}}));
}

TEST(Overloaded, VisitsTheChosenAlternative) {
    const std::variant<int, bool> answer = true;
    const int visited = std::visit(routeready::Overloaded{
                                       [](int value) { return value; },
                                       [](bool value) { return value ? 1 : 0; },
                                   },
                                   answer);
    EXPECT_EQ(visited, 1);
}
