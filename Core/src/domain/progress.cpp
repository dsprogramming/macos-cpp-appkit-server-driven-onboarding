#include "progress.h"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <optional>
#include <ranges>
#include <utility>
#include <variant>
#include <vector>

#include "routeready/domain/input.h"
#include "routeready/overloaded.h"

namespace routeready {

Path path_of(const Flow& flow, const Answers& answers) {
    Path path;
    const auto is_true = [&](const Condition& condition) {
        const bool on_path = std::ranges::contains(path, condition.step, [](const Step* step) { return step->id; });
        const auto found = answers.find(condition.step);
        if (!on_path || found == answers.end()) return false;
        const auto* answer = std::get_if<OptionAnswer>(&found->second);
        return answer != nullptr && std::ranges::contains(condition.is_one_of, answer->option);
    };
    for (const Step& step : flow.steps()) {
        if (std::ranges::all_of(step.when, is_true)) path.push_back(&step);
    }
    return path;
}

namespace {

bool is_offered(const std::vector<Option>& options, const OptionId& id) {
    return std::ranges::any_of(options, [&id](const Option& option) { return option.id == id; });
}

bool accepts_answer(const Step& step, const Answer& answer) {
    return std::visit(Overloaded{
                          [&](const OptionAnswer& option_answer) {
                              const auto* content = std::get_if<SingleChoiceContent>(&step.content);
                              return content != nullptr && is_offered(content->options, option_answer.option);
                          },
                          [&](const OptionsAnswer& options_answer) {
                              const auto* content = std::get_if<MultiChoiceContent>(&step.content);
                              if (content == nullptr) return false;
                              if (options_answer.options.size() < content->minimum_selected) return false;
                              return std::ranges::all_of(options_answer.options,
                                                         [&](const OptionId& id) { return is_offered(content->options, id); });
                          },
                          [&](const DecimalAnswer& decimal_answer) {
                              const auto* content = std::get_if<InputContent>(&step.content);
                              return content != nullptr && !problem_with(decimal_answer.number, *content).has_value();
                          },
                      },
                      answer);
}

bool asks_something(const Step& step) {
    return std::visit(Overloaded{
                          [](const InfoContent&) { return false; },
                          [](const SingleChoiceContent&) { return true; },
                          [](const MultiChoiceContent&) { return true; },
                          [](const InputContent&) { return true; },
                          [](const SummaryContent&) { return false; },
                      },
                      step.content);
}

}  // namespace

Progress Progress::continue_in(Flow flow, const Answers& earlier) {
    Progress progress(std::move(flow));
    for (const auto& [id, answer] : earlier) {
        const Step* step = nullptr;
        for (const Step& candidate : progress.flow_.steps()) {
            if (candidate.id == id) {
                step = &candidate;
                break;
            }
        }
        if (step != nullptr && accepts_answer(*step, answer)) progress.answers_.insert_or_assign(id, answer);
    }

    const Path path = path_of(progress.flow_, progress.answers_);
    assert(!path.empty());
    progress.position_ = path.size() - 1;
    for (std::size_t index = 0; index < path.size(); ++index) {
        if (asks_something(*path[index]) && progress.answers_.find(path[index]->id) == progress.answers_.end()) {
            progress.position_ = index;
            break;
        }
    }
    return progress;
}

const Answer* Progress::current_answer() const {
    const auto found = answers_.find(current_step().id);
    return found == answers_.end() ? nullptr : &found->second;
}

std::optional<std::size_t> Progress::position_behind(const StepId& step) const {
    const Path path = path_of(flow_, answers_);
    for (std::size_t index = 0; index < position_ && index < path.size(); ++index) {
        if (path[index]->id == step) return index;
    }
    return std::nullopt;
}

void Progress::advance(std::optional<Answer> answer) {
    if (answer) answers_.insert_or_assign(current_step().id, *std::move(answer));
    assert(position_ + 1 < path_of(flow_, answers_).size());
    ++position_;
}

void Progress::rewind(std::size_t position) {
    assert(position <= position_);
    position_ = position;
}

void Progress::restart() {
    answers_.clear();
    position_ = 0;
}

}  // namespace routeready
