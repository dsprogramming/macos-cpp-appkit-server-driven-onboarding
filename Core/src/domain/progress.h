#pragma once

#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

#include "routeready/domain/answers.h"
#include "routeready/domain/flow.h"

namespace routeready {

using Path = std::vector<const Step*>;  // points into the flow, and is never kept

[[nodiscard]] Path path_of(const Flow& flow, const Answers& answers);

class Progress {
public:
    explicit Progress(Flow flow) : flow_(std::move(flow)) {
    }

    [[nodiscard]] static Progress continue_in(Flow flow, const Answers& earlier);

    [[nodiscard]] const Flow& flow() const {
        return flow_;
    }
    [[nodiscard]] const Answers& answers() const {
        return answers_;
    }
    [[nodiscard]] std::size_t position() const {
        return position_;
    }
    [[nodiscard]] const Step& current_step() const {
        return *path_of(flow_, answers_)[position_];
    }
    [[nodiscard]] const Answer* current_answer() const;                                  // null: not answered yet
    [[nodiscard]] std::optional<std::size_t> position_behind(const StepId& step) const;  // absent: not on the path behind us

    void advance(std::optional<Answer> answer);  // no answer: an info step
    void rewind(std::size_t position);
    void restart();

private:
    Flow flow_;
    Answers answers_;
    std::size_t position_ = 0;
};

}  // namespace routeready
