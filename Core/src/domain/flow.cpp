#include "routeready/domain/flow.h"

#include <algorithm>
#include <expected>
#include <set>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace routeready {

std::expected<Flow, FlowError> Flow::create(FlowHeader header, std::vector<StepDraft> drafts) {
    std::set<std::string> written_ids;
    for (const StepDraft& draft : drafts) {
        if (draft.written_id && !written_ids.insert(*draft.written_id).second) {
            return std::unexpected(FlowError{FlowError::Code::duplicate_id});
        }
    }

    Flow flow;
    flow.header_ = std::move(header);
    for (StepDraft& draft : drafts) {
        if (draft.step.has_value()) {
            flow.steps_.push_back(std::move(*draft.step));
            for (UnknownArtwork& unknown : draft.unknown_artwork) {
                flow.unknown_artwork_.push_back(std::move(unknown));
            }
            continue;
        }
        if (!draft.required) {
            if (draft.written_id && is_valid_id(*draft.written_id)) {
                flow.skipped_.push_back(SkippedStep{StepId{*draft.written_id}, draft.step.error()});
            }
            continue;
        }
        FlowError error{FlowError::Code::update_required};
        error.reason = draft.step.error();
        if (draft.written_id && is_valid_id(*draft.written_id)) {
            error.step = StepId{*draft.written_id};
        }
        return std::unexpected(std::move(error));
    }

    const auto is_summary = [](const Step& step) { return std::holds_alternative<SummaryContent>(step.content); };
    const auto summaries = std::count_if(flow.steps_.begin(), flow.steps_.end(), is_summary);
    if (flow.steps_.empty() || !is_summary(flow.steps_.back()) || !flow.steps_.back().when.empty() || summaries != 1) {
        return std::unexpected(FlowError{FlowError::Code::invalid_structure});
    }
    return flow;
}

}  // namespace routeready
