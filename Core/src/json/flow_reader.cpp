#include "flow_reader.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

#include "domain/text.h"
#include "json.h"
#include "names.h"
#include "routeready/overloaded.h"

namespace routeready {

namespace {

using nlohmann::json;

const json* member(const json& object, const char* key) {
    if (!object.is_object()) return nullptr;
    const auto found = object.find(key);
    if (found == object.end()) return nullptr;
    return &*found;
}

bool read_required_text(const json& object, const char* key, std::string& output) {
    const json* value = member(object, key);
    if (value == nullptr || !value->is_string()) return false;
    std::string text = value->get<std::string>();
    if (!has_non_white_space(text)) return false;
    output = std::move(text);
    return true;
}

bool read_optional_text(const json& object, const char* key, std::optional<std::string>& output) {
    output.reset();
    const json* value = member(object, key);
    if (value == nullptr) return true;
    if (!value->is_string()) return false;
    std::string text = value->get<std::string>();
    if (!has_non_white_space(text)) return false;
    output = std::move(text);
    return true;
}

bool is_ascii_letter(char character) {
    return (character >= 'A' && character <= 'Z') || (character >= 'a' && character <= 'z');
}

bool is_ascii_digit(char character) {
    return character >= '0' && character <= '9';
}

bool is_ascii_alphanumeric(char character) {
    return is_ascii_letter(character) || is_ascii_digit(character);
}

bool is_valid_revision(std::string_view text) {
    if (text.empty() || text.size() > 64) return false;
    if (!is_ascii_alphanumeric(text.front())) return false;
    for (const char character : text.substr(1)) {
        if (!is_ascii_alphanumeric(character) && character != '.' && character != '_' && character != '-') return false;
    }
    return true;
}

bool is_valid_language(std::string_view text) {
    std::size_t index = 0;
    while (index < text.size() && index < 3 && text[index] >= 'a' && text[index] <= 'z')
        ++index;
    if (index < 2) return false;
    while (index < text.size()) {
        if (text[index] != '-') return false;
        ++index;
        const std::size_t start = index;
        while (index < text.size() && is_ascii_alphanumeric(text[index]))
            ++index;
        const std::size_t length = index - start;
        if (length < 2 || length > 8) return false;
    }
    return true;
}

bool is_quantity_text(std::string_view text) {
    if (text.empty()) return false;
    std::size_t index = 0;
    if (text.front() == '0') {
        index = 1;
    } else if (text.front() >= '1' && text.front() <= '9') {
        do {
            ++index;
        } while (index < text.size() && is_ascii_digit(text[index]));
    } else {
        return false;
    }
    if (index == text.size()) return true;
    if (text[index] != '.') return false;
    ++index;
    if (index == text.size()) return false;
    for (; index < text.size(); ++index) {
        if (!is_ascii_digit(text[index])) return false;
    }
    return true;
}

std::optional<Decimal> read_quantity(const json& value) {
    if (!value.is_string()) return std::nullopt;
    const std::string text = value.get<std::string>();
    if (!is_quantity_text(text)) return std::nullopt;
    return Decimal::parse(text);
}

bool is_version_two(const json& value) {
    if (value.is_number_unsigned()) return value.get<std::uint64_t>() == 2;
    if (value.is_number_integer()) return value.get<std::int64_t>() == 2;
    if (value.is_number_float()) return value.get<nlohmann::json::number_float_t>() == 2;
    return false;
}

std::optional<std::size_t> integer_at_most(const json& value, std::size_t maximum) {
    if (value.is_number_unsigned()) {
        const std::uint64_t number = value.get<std::uint64_t>();
        if (number > maximum) return std::nullopt;
        return static_cast<std::size_t>(number);
    }
    if (value.is_number_integer()) {
        const std::int64_t number = value.get<std::int64_t>();
        if (number < 0) return std::nullopt;
        const auto converted = static_cast<std::uint64_t>(number);
        if (converted > maximum) return std::nullopt;
        return static_cast<std::size_t>(converted);
    }
    if (value.is_number_float()) {
        const nlohmann::json::number_float_t number = value.get<nlohmann::json::number_float_t>();
        if (number < 0) return std::nullopt;
        if (number > static_cast<nlohmann::json::number_float_t>(maximum)) return std::nullopt;
        if (std::trunc(number) != number) return std::nullopt;
        return static_cast<std::size_t>(number);
    }
    return std::nullopt;
}

std::optional<std::string> valid_id_field(const json& object, const char* key) {
    const json* value = member(object, key);
    if (value == nullptr || !value->is_string()) return std::nullopt;
    std::string text = value->get<std::string>();
    if (!is_valid_id(text)) return std::nullopt;
    return text;
}

std::optional<Icon> take_icon(const json& object, std::vector<UnknownArtwork>& unknown_artwork) {
    const json* value = member(object, "icon");
    if (value == nullptr || !value->is_string()) return std::nullopt;
    const std::string name = value->get<std::string>();
    if (!is_valid_id(name)) return std::nullopt;
    const std::optional<Icon> icon = icon_from_name(name);
    if (!icon) unknown_artwork.push_back({UnknownArtwork::Kind::icon, name});
    return icon;
}

std::optional<Picture> take_picture(const json& object, std::vector<UnknownArtwork>& unknown_artwork) {
    const json* value = member(object, "picture");
    if (value == nullptr || !value->is_string()) return std::nullopt;
    const std::string name = value->get<std::string>();
    if (!is_valid_id(name)) return std::nullopt;
    const std::optional<Picture> picture = picture_from_name(name);
    if (!picture) unknown_artwork.push_back({UnknownArtwork::Kind::picture, name});
    return picture;
}

std::optional<Condition> read_condition(const json& value) {
    if (!value.is_object()) return std::nullopt;
    const std::optional<std::string> step = valid_id_field(value, "step");
    if (!step) return std::nullopt;
    const json* list = member(value, "isOneOf");
    if (list == nullptr || !list->is_array() || list->empty()) return std::nullopt;

    Condition condition{.step = StepId{*step}, .is_one_of = {}};
    std::set<std::string> seen;
    for (const json& item : *list) {
        if (!item.is_string()) return std::nullopt;
        const std::string option = item.get<std::string>();
        if (!is_valid_id(option) || !seen.insert(option).second) return std::nullopt;
        condition.is_one_of.push_back(OptionId{option});
    }
    return condition;
}

std::optional<Point> read_point(const json& value, std::vector<UnknownArtwork>& unknown_artwork) {
    if (!value.is_object()) return std::nullopt;
    Point point;
    if (!read_required_text(value, "title", point.title)) return std::nullopt;
    point.icon = take_icon(value, unknown_artwork);
    return point;
}

std::optional<Option> read_option(const json& value, std::vector<UnknownArtwork>& unknown_artwork) {
    if (!value.is_object()) return std::nullopt;
    const std::optional<std::string> id = valid_id_field(value, "id");
    if (!id) return std::nullopt;
    Option option{.id = OptionId{*id}, .title = {}, .icon = std::nullopt};
    if (!read_required_text(value, "title", option.title)) return std::nullopt;
    option.icon = take_icon(value, unknown_artwork);
    return option;
}

std::optional<std::vector<Option>> read_options(const json& params, std::vector<UnknownArtwork>& unknown_artwork) {
    const json* options = member(params, "options");
    if (options == nullptr || !options->is_array() || options->empty()) return std::nullopt;
    std::vector<Option> result;
    result.reserve(options->size());
    for (const json& value : *options) {
        std::optional<Option> option = read_option(value, unknown_artwork);
        if (!option) return std::nullopt;
        result.push_back(std::move(*option));
    }
    return result;
}

std::optional<Unit> read_unit(const json& value) {
    if (!value.is_object()) return std::nullopt;
    Unit unit;
    if (!read_required_text(value, "one", unit.one)) return std::nullopt;
    if (!read_required_text(value, "other", unit.other)) return std::nullopt;
    return unit;
}

std::optional<Factor> read_factor(const json& value) {
    if (!value.is_object()) return std::nullopt;
    const std::optional<std::string> step = valid_id_field(value, "step");
    if (!step) return std::nullopt;
    Factor factor{.step = StepId{*step}, .by = std::nullopt};
    const json* by = member(value, "by");
    if (by == nullptr) return factor;
    if (!by->is_object()) return std::nullopt;
    std::map<OptionId, Decimal> multipliers;
    for (auto item = by->begin(); item != by->end(); ++item) {
        const std::string key = item.key();
        const std::optional<Decimal> multiplier = read_quantity(item.value());
        if (!multiplier) return std::nullopt;
        multipliers.emplace(OptionId{key}, *multiplier);
    }
    factor.by = std::move(multipliers);
    return factor;
}

std::optional<Estimate> read_estimate(const json& value) {
    if (!value.is_object()) return std::nullopt;
    std::string caption;
    if (!read_required_text(value, "caption", caption)) return std::nullopt;
    const json* unit = member(value, "unit");
    if (unit == nullptr) return std::nullopt;
    const std::optional<Unit> parsed_unit = read_unit(*unit);
    if (!parsed_unit) return std::nullopt;

    const json* base = member(value, "base");
    if (base == nullptr) return std::nullopt;
    const std::optional<Decimal> parsed_base = read_quantity(*base);
    if (!parsed_base) return std::nullopt;

    const json* factors = member(value, "factors");
    if (factors == nullptr || !factors->is_array() || factors->empty()) return std::nullopt;
    std::vector<Factor> parsed_factors;
    for (const json& value_factor : *factors) {
        std::optional<Factor> factor = read_factor(value_factor);
        if (!factor) return std::nullopt;
        parsed_factors.push_back(std::move(*factor));
    }
    return Estimate{std::move(caption), *parsed_unit, *parsed_base, std::move(parsed_factors)};
}

std::optional<Completion> read_completion(const json& value, std::vector<UnknownArtwork>& unknown_artwork) {
    if (!value.is_object()) return std::nullopt;
    Completion completion;
    if (!read_required_text(value, "title", completion.title)) return std::nullopt;
    if (!read_optional_text(value, "text", completion.text)) return std::nullopt;
    completion.picture = take_picture(value, unknown_artwork);
    if (!read_optional_text(value, "button", completion.button)) return std::nullopt;
    return completion;
}

std::optional<InfoContent> read_info_content(const json* params, std::vector<UnknownArtwork>& unknown_artwork) {
    InfoContent content;
    if (params == nullptr) return content;
    if (!params->is_object()) return std::nullopt;
    const json* points = member(*params, "points");
    if (points != nullptr) {
        if (!points->is_array() || points->empty()) return std::nullopt;
        for (const json& value : *points) {
            std::optional<Point> point = read_point(value, unknown_artwork);
            if (!point) return std::nullopt;
            content.points.push_back(std::move(*point));
        }
    }
    if (!read_optional_text(*params, "button", content.button)) return std::nullopt;
    return content;
}

std::optional<SingleChoiceContent> read_single_choice_content(const json* params, std::vector<UnknownArtwork>& unknown_artwork) {
    if (params == nullptr || !params->is_object()) return std::nullopt;
    SingleChoiceContent content;
    if (!read_required_text(*params, "label", content.label)) return std::nullopt;
    std::optional<std::vector<Option>> options = read_options(*params, unknown_artwork);
    if (!options) return std::nullopt;
    content.options = std::move(*options);
    return content;
}

std::optional<MultiChoiceContent> read_multi_choice_content(const json* params, std::vector<UnknownArtwork>& unknown_artwork) {
    if (params == nullptr || !params->is_object()) return std::nullopt;
    MultiChoiceContent content;
    if (!read_required_text(*params, "label", content.label)) return std::nullopt;
    content.icon = take_icon(*params, unknown_artwork);
    std::optional<std::vector<Option>> options = read_options(*params, unknown_artwork);
    if (!options) return std::nullopt;
    content.options = std::move(*options);
    const json* minimum = member(*params, "minimumSelected");
    if (minimum == nullptr) return std::nullopt;
    const std::optional<std::size_t> minimum_selected = integer_at_most(*minimum, content.options.size());
    if (!minimum_selected) return std::nullopt;
    content.minimum_selected = *minimum_selected;
    if (!read_optional_text(*params, "changeButton", content.change_button)) return std::nullopt;
    return content;
}

std::optional<InputContent> read_input_content(const json* params, std::vector<UnknownArtwork>& unknown_artwork) {
    if (params == nullptr || !params->is_object()) return std::nullopt;
    std::string label;
    if (!read_required_text(*params, "label", label)) return std::nullopt;
    const std::optional<Icon> icon = take_icon(*params, unknown_artwork);

    const json* format = member(*params, "format");
    if (format == nullptr || !format->is_string() || format->get<std::string>() != names::kDecimal) return std::nullopt;
    std::string field;
    if (!read_required_text(*params, "field", field)) return std::nullopt;
    std::optional<std::string> placeholder;
    if (!read_optional_text(*params, "placeholder", placeholder)) return std::nullopt;
    std::string unit;
    if (!read_required_text(*params, "unit", unit)) return std::nullopt;

    const json* minimum = member(*params, "minimum");
    const json* maximum = member(*params, "maximum");
    if (minimum == nullptr || maximum == nullptr) return std::nullopt;
    const std::optional<Decimal> parsed_minimum = read_quantity(*minimum);
    const std::optional<Decimal> parsed_maximum = read_quantity(*maximum);
    if (!parsed_minimum || !parsed_maximum) return std::nullopt;

    const json* decimals = member(*params, "decimals");
    if (decimals == nullptr) return std::nullopt;
    const std::optional<std::size_t> parsed_decimals = integer_at_most(*decimals, 6);
    if (!parsed_decimals) return std::nullopt;
    return InputContent{
        .label = std::move(label),
        .icon = icon,
        .field = std::move(field),
        .placeholder = std::move(placeholder),
        .unit = std::move(unit),
        .minimum = *parsed_minimum,
        .maximum = *parsed_maximum,
        .decimals = *parsed_decimals,
    };
}

std::optional<SummaryContent> read_summary_content(const json* params, std::vector<UnknownArtwork>& unknown_artwork) {
    if (params == nullptr || !params->is_object()) return std::nullopt;
    SummaryContent content;
    const json* estimate = member(*params, "estimate");
    if (estimate != nullptr) {
        std::optional<Estimate> parsed_estimate = read_estimate(*estimate);
        if (!parsed_estimate) return std::nullopt;
        content.estimate = std::move(*parsed_estimate);
    }
    if (!read_optional_text(*params, "note", content.note)) return std::nullopt;
    const json* completion = member(*params, "completion");
    if (completion == nullptr) return std::nullopt;
    std::optional<Completion> parsed_completion = read_completion(*completion, unknown_artwork);
    if (!parsed_completion) return std::nullopt;
    content.completion = std::move(*parsed_completion);
    return content;
}

enum class StepKind { info, single_choice, multi_choice, input, summary };

std::optional<StepKind> step_kind_of(std::string_view type) {
    if (type == names::kInfo) return StepKind::info;
    if (type == names::kSingleChoice) return StepKind::single_choice;
    if (type == names::kMultiChoice) return StepKind::multi_choice;
    if (type == names::kInput) return StepKind::input;
    if (type == names::kSummary) return StepKind::summary;
    return std::nullopt;
}

bool depends_on_skipped(const Step& step, const std::vector<SkippedStep>& skipped) {
    const auto is_skipped = [&skipped](const StepId& id) {
        for (const SkippedStep& skipped_step : skipped) {
            if (skipped_step.id == id) return true;
        }
        return false;
    };
    for (const Condition& condition : step.when) {
        if (is_skipped(condition.step)) return true;
    }
    if (const auto* summary = std::get_if<SummaryContent>(&step.content); summary != nullptr && summary->estimate) {
        for (const Factor& factor : summary->estimate->factors) {
            if (is_skipped(factor.step)) return true;
        }
    }
    return false;
}

const Step* find_earlier(const std::vector<StepDraft>& earlier, const StepId& id) {
    for (const StepDraft& draft : earlier) {
        if (draft.step.has_value() && draft.step->id == id) return &*draft.step;
    }
    return nullptr;
}

bool conditions_are_valid(const Step& step, const std::vector<StepDraft>& earlier) {
    for (const Condition& condition : step.when) {
        const Step* source = find_earlier(earlier, condition.step);
        if (source == nullptr) return false;
        const auto* single_choice = std::get_if<SingleChoiceContent>(&source->content);
        if (single_choice == nullptr) return false;
        for (const OptionId& option : condition.is_one_of) {
            bool offered = false;
            for (const Option& candidate : single_choice->options) {
                if (candidate.id == option) {
                    offered = true;
                    break;
                }
            }
            if (!offered) return false;
        }
    }
    return true;
}

bool options_are_distinct(const std::vector<Option>& options) {
    std::set<std::string> ids;
    for (const Option& option : options) {
        if (!ids.insert(option.id.value).second) return false;
    }
    return true;
}

bool factor_is_valid(const Step& source, const Factor& factor) {
    return std::visit(Overloaded{
                          [&](const InputContent&) { return !factor.by.has_value() && source.when.empty(); },
                          [&](const SingleChoiceContent& content) {
                              if (!factor.by.has_value()) return false;
                              for (const Option& option : content.options) {
                                  if (factor.by->find(option.id) == factor.by->end()) return false;
                              }
                              return true;
                          },
                          [](const InfoContent&) { return false; },
                          [](const MultiChoiceContent&) { return false; },
                          [](const SummaryContent&) { return false; },
                      },
                      source.content);
}

bool summary_content_is_valid(const SummaryContent& content, const std::vector<StepDraft>& earlier) {
    if (!content.estimate) return true;
    for (const Factor& factor : content.estimate->factors) {
        const Step* source = find_earlier(earlier, factor.step);
        if (source == nullptr || !factor_is_valid(*source, factor)) return false;
    }
    return true;
}

bool content_is_valid(const Step& step, const std::vector<StepDraft>& earlier) {
    return std::visit(Overloaded{
                          [](const InfoContent&) { return true; },
                          [](const SingleChoiceContent& content) { return options_are_distinct(content.options); },
                          [&](const MultiChoiceContent& content) {
                              return options_are_distinct(content.options) && content.minimum_selected <= content.options.size() &&
                                     (!content.change_button.has_value() || !step.when.empty());
                          },
                          [](const InputContent& content) { return content.minimum <= content.maximum; },
                          [&](const SummaryContent& content) { return summary_content_is_valid(content, earlier); },
                      },
                      step.content);
}

struct ReadStep {
    std::expected<Step, SkipReason> step;
    std::vector<UnknownArtwork> unknown_artwork;
};

ReadStep failed(SkipReason reason) {
    return ReadStep{std::unexpected(reason), {}};
}

ReadStep read_step(const json& raw, const std::vector<StepDraft>& earlier, const std::vector<SkippedStep>& skipped) {
    if (!raw.is_object()) return failed(SkipReason::malformed);

    const json* id_value = member(raw, "id");
    if (id_value == nullptr || !id_value->is_string()) return failed(SkipReason::malformed);
    const std::string id_text = id_value->get<std::string>();
    if (!is_valid_id(id_text)) return failed(SkipReason::malformed);

    const json* type_value = member(raw, "type");
    if (type_value == nullptr || !type_value->is_string()) return failed(SkipReason::malformed);
    const std::string type = type_value->get<std::string>();
    const std::optional<StepKind> kind = step_kind_of(type);
    if (!kind) return failed(SkipReason::unsupported);

    if (*kind == StepKind::input) {
        const json* params = member(raw, "params");
        if (params != nullptr && params->is_object()) {
            const json* format = member(*params, "format");
            if (format != nullptr && format->is_string() && format->get<std::string>() != names::kDecimal) {
                return failed(SkipReason::unsupported);
            }
        }
    }

    const json* required = member(raw, "required");
    if (required == nullptr || !required->is_boolean()) return failed(SkipReason::malformed);

    ReadStep output{std::unexpected(SkipReason::malformed), {}};
    Step step;
    step.id = StepId{id_text};
    if (!read_required_text(raw, "title", step.title)) return output;
    if (!read_optional_text(raw, "text", step.text)) return output;
    step.picture = take_picture(raw, output.unknown_artwork);

    if (const json* when = member(raw, "when")) {
        if (!when->is_array() || when->empty()) return output;
        for (const json& value : *when) {
            std::optional<Condition> condition = read_condition(value);
            if (!condition) return output;
            step.when.push_back(std::move(*condition));
        }
    }

    const json* params = member(raw, "params");
    switch (*kind) {
    case StepKind::info: {
        std::optional<InfoContent> content = read_info_content(params, output.unknown_artwork);
        if (!content) return output;
        step.content = std::move(*content);
        break;
    }
    case StepKind::single_choice: {
        std::optional<SingleChoiceContent> content = read_single_choice_content(params, output.unknown_artwork);
        if (!content) return output;
        step.content = std::move(*content);
        break;
    }
    case StepKind::multi_choice: {
        std::optional<MultiChoiceContent> content = read_multi_choice_content(params, output.unknown_artwork);
        if (!content) return output;
        step.content = std::move(*content);
        break;
    }
    case StepKind::input: {
        std::optional<InputContent> content = read_input_content(params, output.unknown_artwork);
        if (!content) return output;
        step.content = std::move(*content);
        break;
    }
    case StepKind::summary: {
        std::optional<SummaryContent> content = read_summary_content(params, output.unknown_artwork);
        if (!content) return output;
        step.content = std::move(*content);
        break;
    }
    }

    if (depends_on_skipped(step, skipped)) return failed(SkipReason::dependency_skipped);
    if (!conditions_are_valid(step, earlier)) return output;
    if (!content_is_valid(step, earlier)) return output;

    output.step = std::move(step);
    return output;
}

}  // namespace

std::expected<Flow, FlowError> read_flow(std::string_view text) {
    const json document = json::parse(text, nullptr, false);
    if (document.is_discarded() || !document.is_object()) {
        return std::unexpected(FlowError{FlowError::Code::malformed});
    }
    const json* version = member(document, "version");
    if (version == nullptr || !is_version_two(*version)) {
        return std::unexpected(FlowError{FlowError::Code::unsupported_version});
    }

    const json* revision = member(document, "revision");
    if (revision == nullptr || !revision->is_string() || !is_valid_revision(revision->get<std::string>())) {
        return std::unexpected(FlowError{FlowError::Code::malformed});
    }
    const json* language = member(document, "language");
    if (language == nullptr || !language->is_string() || !is_valid_language(language->get<std::string>())) {
        return std::unexpected(FlowError{FlowError::Code::malformed});
    }
    const json* steps = member(document, "steps");
    if (steps == nullptr || !steps->is_array()) {
        return std::unexpected(FlowError{FlowError::Code::malformed});
    }

    std::set<std::string> written_ids;
    for (const json& raw : *steps) {
        const json* id = raw.is_object() ? member(raw, "id") : nullptr;
        if (id != nullptr && id->is_string() && !written_ids.insert(id->get<std::string>()).second) {
            return std::unexpected(FlowError{FlowError::Code::duplicate_id});
        }
    }

    std::vector<StepDraft> drafts;
    drafts.reserve(steps->size());
    std::vector<SkippedStep> skipped;
    for (const json& raw : *steps) {
        std::optional<std::string> written_id;
        if (raw.is_object()) {
            const json* id = member(raw, "id");
            if (id != nullptr && id->is_string()) written_id = id->get<std::string>();
        }
        bool required = true;
        if (raw.is_object()) {
            const json* flag = member(raw, "required");
            if (flag != nullptr && flag->is_boolean() && !flag->get<bool>()) required = false;
        }
        ReadStep read = read_step(raw, drafts, skipped);
        if (!read.step.has_value() && !required && written_id && is_valid_id(*written_id)) {
            skipped.push_back(SkippedStep{StepId{*written_id}, read.step.error()});
        }
        drafts.push_back(StepDraft{std::move(written_id), required, std::move(read.step), std::move(read.unknown_artwork)});
    }

    return Flow::create(FlowHeader{revision->get<std::string>(), language->get<std::string>()}, std::move(drafts));
}

}  // namespace routeready
