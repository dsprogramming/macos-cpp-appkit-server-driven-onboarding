#pragma once

#include <cstddef>
#include <expected>
#include <map>
#include <optional>
#include <string>
#include <variant>
#include <vector>

#include "routeready/domain/artwork.h"
#include "routeready/domain/decimal.h"
#include "routeready/domain/ids.h"

namespace routeready {

enum class SkipReason { unsupported, malformed, dependency_skipped };

struct FlowError {
    enum class Code { unsupported_version, malformed, duplicate_id, invalid_structure, update_required };
    Code code;
    std::optional<StepId> step{};        // only with update_required, when the step has a valid ID
    std::optional<SkipReason> reason{};  // only with update_required
    bool operator==(const FlowError&) const = default;
};

struct Point {
    std::string title;
    std::optional<Icon> icon;
    bool operator==(const Point&) const = default;
};

struct Option {
    OptionId id;
    std::string title;
    std::optional<Icon> icon;
    bool operator==(const Option&) const = default;
};

struct Condition {
    StepId step;
    std::vector<OptionId> is_one_of;
    bool operator==(const Condition&) const = default;
};

struct Factor {
    StepId step;
    std::optional<std::map<OptionId, Decimal>> by;  // no "by": the answer is the multiplier
    bool operator==(const Factor&) const = default;
};

struct Unit {
    std::string one, other;
    bool operator==(const Unit&) const = default;
};

struct Estimate {
    std::string caption;
    Unit unit;
    Decimal base;
    std::vector<Factor> factors;
    bool operator==(const Estimate&) const = default;
};

struct Completion {
    std::string title;
    std::optional<std::string> text;
    std::optional<Picture> picture;
    std::optional<std::string> button;
    bool operator==(const Completion&) const = default;
};

struct InfoContent {
    std::vector<Point> points;
    std::optional<std::string> button;
    bool operator==(const InfoContent&) const = default;
};

struct SingleChoiceContent {
    std::string label;
    std::vector<Option> options;
    bool operator==(const SingleChoiceContent&) const = default;
};

struct MultiChoiceContent {
    std::string label;
    std::optional<Icon> icon;
    std::vector<Option> options;
    std::size_t minimum_selected;
    std::optional<std::string> change_button;
    bool operator==(const MultiChoiceContent&) const = default;
};

struct InputContent {
    std::string label;
    std::optional<Icon> icon;
    std::string field;
    std::optional<std::string> placeholder;
    std::string unit;
    Decimal minimum, maximum;
    std::size_t decimals;
    bool operator==(const InputContent&) const = default;
};

struct SummaryContent {
    std::optional<Estimate> estimate;
    std::optional<std::string> note;
    Completion completion;
    bool operator==(const SummaryContent&) const = default;
};

using StepContent = std::variant<InfoContent, SingleChoiceContent, MultiChoiceContent, InputContent, SummaryContent>;

struct Step {
    StepId id;
    std::string title;
    std::optional<std::string> text;
    std::optional<Picture> picture;
    std::vector<Condition> when;  // empty: everybody sees the step
    StepContent content;
    bool operator==(const Step&) const = default;
};

struct SkippedStep {
    StepId id;
    SkipReason reason;
    bool operator==(const SkippedStep&) const = default;
};

struct UnknownArtwork {
    enum class Kind { icon, picture };
    Kind kind;
    std::string name;
    bool operator==(const UnknownArtwork&) const = default;
};

struct StepDraft {
    std::optional<std::string> written_id;  // any text in "id", also an invalid one
    bool required;                          // true unless the step says "required": false
    std::expected<Step, SkipReason> step;
    std::vector<UnknownArtwork> unknown_artwork;
    bool operator==(const StepDraft&) const = default;
};

struct FlowHeader {
    std::string revision, language;
    bool operator==(const FlowHeader&) const = default;
};

class Flow {
public:
    [[nodiscard]] static std::expected<Flow, FlowError> create(FlowHeader header, std::vector<StepDraft> drafts);

    [[nodiscard]] const FlowHeader& header() const {
        return header_;
    }
    [[nodiscard]] const std::vector<Step>& steps() const {
        return steps_;
    }
    [[nodiscard]] const std::vector<SkippedStep>& skipped() const {
        return skipped_;
    }
    [[nodiscard]] const std::vector<UnknownArtwork>& unknown_artwork() const {
        return unknown_artwork_;
    }
    [[nodiscard]] const SummaryContent& summary() const {
        return std::get<SummaryContent>(steps_.back().content);
    }

private:
    Flow() = default;

    FlowHeader header_;
    std::vector<Step> steps_;
    std::vector<SkippedStep> skipped_;
    std::vector<UnknownArtwork> unknown_artwork_;
};

}  // namespace routeready
