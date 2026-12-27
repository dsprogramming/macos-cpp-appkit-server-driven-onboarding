# The core

The technical specification of `Core`: its types, its rules, and the order in which it applies them.
Declarations are written as they should look in the headers; a detail that turns out better in code is changed here in the same commit.
They leave out `#include`, the namespace, and the line `bool operator==(const T&) const = default;` that every value type has.

The rules were tried on 2026-12-26 in a prototype that was thrown away: it read all 62 flows and wrote all 24 plans of the contract, and it went through the transitions of section 7 with sanitizers on.

When this page and the contract disagree, the contract is right: [the flow](https://github.com/dsprogramming/server-driven-app-contracts/blob/v0.1.0/docs/FLOW.md), [the answers](https://github.com/dsprogramming/server-driven-app-contracts/blob/v0.1.0/docs/ANSWERS.md), and for a question the words leave open, the [reference program](https://github.com/dsprogramming/server-driven-app-contracts/tree/v0.1.0/reference).

## 1. Files

The core has three layers, `domain`, `json`, and `session`; [CODE.md](CODE.md#2-layers-of-the-core) has every file.

| Block | What is added |
|---|---|
| 1 | `overloaded.h`, `domain/decimal`, `json/json.h` |
| 2 | `domain/ids`, `text`, `artwork`, `flow`, `answers`, `input`, `progress`; `json/names`, `flow_reader` |
| 3 | `domain/estimate`; `session/review`; `json/plan_writer` |
| 4 | `session/ids`, `screen`, `action`, `effect`, `session` |

Everything is in the namespace `routeready`.
Tests may include private headers; the app may not.

## 2. Style of the code

- Types are `PascalCase`; functions, variables, and files are `snake_case`; private members end with `_`.
- Every value type is a struct with a defaulted `==`, and has no invariant that somebody could break by writing to a member; a type with an invariant is a class with a function that makes it.
- A function that can fail returns `std::expected`; a value that can be absent is `std::optional`.
- A variant is taken apart with `std::visit` and a set of lambdas, without a `default`, so a new alternative does not compile until every place knows it.
- Parameters that are only read are `const&` or `std::string_view`; results are returned by value.
- `[[nodiscard]]` is on every function whose result is the point of calling it.
  The one exception is a pair of variants, such as a step and an answer: there a last lambda for "every other pair" is allowed.
- No global state, no singletons, no macros, and no inheritance, except in the helper for `std::visit`:

```cpp
template <class... Functions>
struct Overloaded : Functions... {
    using Functions::operator()...;
};
```

## 3. Decimal

```cpp
class Decimal {
public:
    /// Reads digits with at most one point, such as "0.85"; anything else is absent.
    [[nodiscard]] static std::optional<Decimal> parse(std::string_view text);

    /// The shortest way to write the number: 7.50 becomes 7.5, and 20.0 becomes 20.
    [[nodiscard]] std::string text() const;

    /// How many digits stand after the point in the shortest way to write it.
    [[nodiscard]] std::size_t fraction_digits() const;

    /// The number without its fraction, or nothing when it does not fit.
    [[nodiscard]] std::optional<std::uint64_t> floor() const;

    friend Decimal operator*(const Decimal& left, const Decimal& right);
    friend std::strong_ordering operator<=>(const Decimal& left, const Decimal& right);
    friend bool operator==(const Decimal& left, const Decimal& right);
};
```

- The number is `coefficient / 10^scale`; there is no sign, because the contract has no negative quantity.
- The coefficient is a `std::vector<std::uint32_t>` in base 10⁹, the lowest part first, so a product of two parts fits into `std::uint64_t` on every compiler.
- The number is kept in its shortest form, without zeros at the end of the fraction, so equal numbers are equal member by member.
- Multiplication is the one from school.
  Its cost is the product of the lengths, and the lengths here are one or two parts.
- `parse` is strict about what a digit is: only `0` to `9`.
- Nothing ever rounds except `floor`, which is called once, for the estimate.

## 4. Reading a flow

```cpp
struct StepId   { std::string value; auto operator<=>(const StepId&) const = default; };
struct OptionId { std::string value; auto operator<=>(const OptionId&) const = default; };

enum class SkipReason { unsupported, malformed, dependency_skipped };

struct FlowError {
    enum class Code { unsupported_version, malformed, duplicate_id, invalid_structure, update_required };
    Code code;
    std::optional<StepId> step{};        // only with update_required, when the step has a valid ID
    std::optional<SkipReason> reason{};  // only with update_required
};
```

`[[nodiscard]] std::expected<Flow, FlowError> read_flow(std::string_view json)` is the only function of the reader.
The order matters, because the first problem is the answer.

1. The text is JSON and its top is an object, otherwise `malformed`.
2. `version` is the number 2, otherwise `unsupported_version`.
   This comes before every other field, because the rest of another version can look different.
3. `revision` matches `^[A-Za-z0-9][A-Za-z0-9._-]{0,63}$` and `language` matches `^[a-z]{2,3}(-[A-Za-z0-9]{2,8})*$`, otherwise `malformed`.
4. `steps` is a list, otherwise `malformed`.
5. No two steps have the same `id`, among all steps whose `id` is text, otherwise `duplicate_id`.
6. The steps are read one after another, as below.
   A step that cannot be used and is not marked `"required": false` stops the flow with `update_required`; the others go into `skipped`, when they have a valid ID.
7. The last step that is left is the only `summary` and has no `when`, otherwise `invalid_structure`.

### One step

| Order | Check | When it fails |
|---|---|---|
| 1 | It is an object with a valid `id` and a `type` that is text | `malformed` |
| 2 | The type is one of the five | `unsupported` |
| 3 | An input whose `format` is text has a known one, which is `decimal` | `unsupported` |
| 4 | An `icon` or a `picture` that is not a valid name is treated as absent | Never fails |
| 5 | Every field has the shape of the schema; unknown fields are ignored | `malformed` |
| 6 | No step named in `when` or in `factors` was skipped | `dependency_skipped` |
| 7 | Every line of `when` names an earlier choice of one and only options it offers | `malformed` |
| 8 | The rules of the type, below | `malformed` |

| Type | Rules |
|---|---|
| `single_choice` | The IDs of the options are different |
| `multi_choice` | The same, `minimumSelected` is not more than the options, and a `changeButton` needs a `when` |
| `input` | `minimum` is not more than `maximum` |
| `summary` | A factor is an earlier input without `by` and without `when`, or an earlier choice of one whose `by` has every option |

### Details that are easy to miss

- An ID matches `^[a-z][a-z0-9_-]{0,63}$`.
  The patterns are written as small functions; `std::regex` is not used, because it is slow and its behavior differs between libraries.
  `is_valid_id` in `ids.h` answers this question.
- The schema is the full list of shapes: a `when`, an `isOneOf`, `options`, `points`, and `factors` have at least one item, and the IDs in `isOneOf` are different.
- A text needs at least one character that is not white space.
  White space is what `\s` means in the contract, so a no-break space counts too; `domain/text.h` has the one list, and a typed number uses it as well.
- A quantity is text that matches `^(0|[1-9][0-9]*)(\.[0-9]+)?$`; a JSON number in its place is `malformed`.
- An integer may be written as `4` or `4.0`, because JSON has one kind of number.
  The reader compares the JSON value with its limits first, then takes it as `std::size_t` and compares again, so no `double` appears in our code and a huge number is `malformed`.
- The keys of `by` are option IDs, and an option may be called `icon`, so step 4 of the table does not look inside `by`.
- `params` may be absent only for `info`.
- A name that is valid but unknown, such as `"icon": "rocket"`, becomes an absent icon and a line in `Flow::unknown_artwork`, which the session reports.
  Names from a step that was skipped are not reported, because nobody would have seen them.
- When a key is repeated in an object, the last one counts, as in JavaScript.

`domain/text.h` holds the one list and the two questions the core asks of a text:

```cpp
[[nodiscard]] bool has_non_white_space(std::string_view text);
[[nodiscard]] std::string_view trim_white_space(std::string_view text);
```

### The result

```cpp
enum class Icon { bag, bicycle, car, city, clock, document, helmet, house, map, mix, phone, privacy, scooter, sliders, vest };
enum class Picture { welcome, parcel, town, clock, ready };

[[nodiscard]] std::optional<Icon> icon_from_name(std::string_view name);
[[nodiscard]] std::optional<Picture> picture_from_name(std::string_view name);

struct Point     { std::string title; std::optional<Icon> icon; };
struct Option    { OptionId id; std::string title; std::optional<Icon> icon; };
struct Condition { StepId step; std::vector<OptionId> is_one_of; };

struct Factor     { StepId step; std::optional<std::map<OptionId, Decimal>> by; };  // no "by": the answer is the multiplier
struct Unit       { std::string one, other; };
struct Estimate   { std::string caption; Unit unit; Decimal base; std::vector<Factor> factors; };
struct Completion { std::string title; std::optional<std::string> text; std::optional<Picture> picture; std::optional<std::string> button; };

struct InfoContent         { std::vector<Point> points; std::optional<std::string> button; };
struct SingleChoiceContent { std::string label; std::vector<Option> options; };
struct MultiChoiceContent  { std::string label; std::optional<Icon> icon; std::vector<Option> options;
                             std::size_t minimum_selected; std::optional<std::string> change_button; };
struct InputContent        { std::string label; std::optional<Icon> icon; std::string field; std::optional<std::string> placeholder;
                             std::string unit; Decimal minimum, maximum; std::size_t decimals; };
struct SummaryContent      { std::optional<Estimate> estimate; std::optional<std::string> note; Completion completion; };

using StepContent = std::variant<InfoContent, SingleChoiceContent, MultiChoiceContent, InputContent, SummaryContent>;

struct Step {
    StepId id;
    std::string title;
    std::optional<std::string> text;
    std::optional<Picture> picture;
    std::vector<Condition> when;   // empty: everybody sees the step
    StepContent content;
};
```

The work is divided between two layers, and `StepDraft` is what passes between them:

```cpp
struct SkippedStep    { StepId id; SkipReason reason; };
struct UnknownArtwork { enum class Kind { icon, picture }; Kind kind; std::string name; };

struct StepDraft {
    std::optional<std::string> written_id;     // any text in "id", also an invalid one
    bool required;                             // true unless the step says "required": false
    std::expected<Step, SkipReason> step;
    std::vector<UnknownArtwork> unknown_artwork;
};

struct FlowHeader { std::string revision, language; };

class Flow {
public:
    [[nodiscard]] static std::expected<Flow, FlowError> create(FlowHeader header, std::vector<StepDraft> drafts);

    [[nodiscard]] const FlowHeader& header() const { return header_; }
    [[nodiscard]] const std::vector<Step>& steps() const { return steps_; }
    [[nodiscard]] const std::vector<SkippedStep>& skipped() const { return skipped_; }
    [[nodiscard]] const std::vector<UnknownArtwork>& unknown_artwork() const { return unknown_artwork_; }
    [[nodiscard]] const SummaryContent& summary() const { return std::get<SummaryContent>(steps_.back().content); }

private:
    Flow() = default;
    FlowHeader header_;
    std::vector<Step> steps_;
    std::vector<SkippedStep> skipped_;
    std::vector<UnknownArtwork> unknown_artwork_;
};
```

- `json/flow_reader` does points 1 to 4 of the first list and checks 1 to 5 of a step, and makes the drafts.
- `Flow::create` in `domain` does the rest: repeated IDs, checks 6 to 8, `required`, and the summary.

`Flow` is a class whose only maker is `Flow::create`, so a flow that exists follows every rule.
Nothing after it checks a flow again.

### Example: from JSON to a value

This step of the built-in flow

```json
{
  "id": "transport", "type": "single_choice", "required": true,
  "title": "Choose your transport", "picture": "parcel",
  "params": { "label": "Transport", "options": [
    { "id": "bicycle", "title": "Bicycle", "icon": "bicycle" },
    { "id": "car", "title": "Car", "icon": "rocket" }
  ] }
}
```

becomes the same value as this, and the name `rocket` goes into `unknown_artwork`:

```cpp
const Step example{
    .id = {"transport"},
    .title = "Choose your transport",
    .text = std::nullopt,
    .picture = Picture::parcel,
    .when = {},
    .content = SingleChoiceContent{
        .label = "Transport",
        .options = {{{"bicycle"}, "Bicycle", Icon::bicycle}, {{"car"}, "Car", std::nullopt}},
    },
};
```

The step has no `required` any more: it decided whether the flow could be used, and nobody needs it afterwards.
IDs of a flow appear only in documents and tests like here, never in the code ([R4](ARCHITECTURE.md#9-rules-and-who-checks-them)).

## 5. Path, answers, and position

```cpp
struct OptionAnswer  { OptionId option; };
struct OptionsAnswer { std::set<OptionId> options; };   // no order: whoever shows or writes them goes through the step
struct DecimalAnswer { Decimal number; };
using Answer  = std::variant<OptionAnswer, OptionsAnswer, DecimalAnswer>;
using Answers = std::map<StepId, Answer>;
```

The order of selected options is always the order of the options in the step.
A list inside the answer could keep the order of the clicks, or of an older flow, so the answer is a set.

**The path** is worked out from the start each time: walk the steps in order, and take a step when every line of its `when` is true.
A line is true when its step is already on the path and its answer is one of the named options.
An answer left behind by an earlier choice therefore opens nothing.

```cpp
using Path = std::vector<const Step*>;   // points into the flow, and is never kept

[[nodiscard]] Path path_of(const Flow& flow, const Answers& answers) {
    Path path;
    const auto is_true = [&](const Condition& condition) {
        const bool on_path = std::ranges::contains(path, condition.step, [](const Step* step) { return step->id; });
        const auto found = answers.find(condition.step);
        if (!on_path || found == answers.end()) return false;
        const auto* answer = std::get_if<OptionAnswer>(&found->second);
        return answer != nullptr && std::ranges::contains(condition.is_one_of, answer->option);
    };
    for (const auto& step : flow.steps()) {
        if (std::ranges::all_of(step.when, is_true)) path.push_back(&step);
    }
    return path;
}
```

### What is kept between the steps

`Progress` is the whole memory of the way through a flow: the flow, the answers, and one number.
There is no list of visited screens and no stack.

```cpp
class Progress {
public:
    explicit Progress(Flow flow) : flow_(std::move(flow)) {}
    [[nodiscard]] static Progress continue_in(Flow flow, const Answers& earlier);

    [[nodiscard]] const Flow& flow() const { return flow_; }
    [[nodiscard]] const Answers& answers() const { return answers_; }
    [[nodiscard]] std::size_t position() const { return position_; }
    [[nodiscard]] const Step& current_step() const { return *path_of(flow_, answers_)[position_]; }
    [[nodiscard]] const Answer* current_answer() const;                                 // null: not answered yet
    [[nodiscard]] std::optional<std::size_t> position_behind(const StepId& step) const; // absent: not on the path behind us

    void advance(std::optional<Answer> answer);   // no answer: an info step
    void rewind(std::size_t position);
    void restart();

private:
    Flow flow_;
    Answers answers_;
    std::size_t position_ = 0;
};
```

| Operation | What it does |
|---|---|
| `advance(answer)` | Keeps the answer to the current step and moves to the next one on the new path; it is never called on the summary |
| `rewind(position)` | Moves back and keeps every answer; it never moves forward |
| `restart()` | The first step and no answers |
| `continue_in(new flow, answers)` | Keeps the answers the new flow still accepts, and stands on the first step on the path that asks something and has no answer, or on the summary |

**The next step** is therefore two lines, because the path is worked out again with the new answer:

```cpp
void Progress::advance(std::optional<Answer> answer) {
    if (answer) answers_.insert_or_assign(current_step().id, *std::move(answer));
    assert(position_ + 1 < path_of(flow_, answers_).size());
    ++position_;
}
```

An example with the built-in flow:

| What the person does | Answers | Path | Position |
|---|---|---|---|
| Opens the choice of transport | None | welcome, **transport**, area, availability, plan | 1 |
| Selects the car and continues | transport: car | welcome, transport, **equipment-car**, area, availability, plan | 2 |
| Confirms the equipment | and equipment-car | The same, at **area** | 3 |
| Goes back twice | The same | The same, at **transport** | 1 |
| Selects the bicycle and continues | transport: bicycle; equipment-car is kept | welcome, transport, **equipment-bicycle**, area, availability, plan | 2 |

The answer about the car stays in `answers`, is not on the path, and is neither shown nor sent; it is there again when the person returns to the car.

**A new flow accepts an answer** when its step exists, has the matching type, and:

| Answer | Condition |
|---|---|
| `OptionAnswer` | The option is offered |
| `OptionsAnswer` | Every option is offered, and there are at least `minimum_selected`; otherwise the whole answer is dropped, not only a part |
| `DecimalAnswer` | The number is inside the limits and the precision of the new step |

A condition looks only back, so an answer never changes the part of the path in front of the current step, and the position stays right.

**The estimate** is the base multiplied by the factors that are on the path, then `floor`.
A factor that is not on the path is left out.
A flow may have no estimate, and then the review has none either.

```cpp
[[nodiscard]] std::optional<Decimal> estimate_of(const Flow& flow, const Answers& answers) {
    const auto& estimate = flow.summary().estimate;
    if (!estimate) return std::nullopt;
    const auto path = path_of(flow, answers);
    auto product = estimate->base;
    for (const auto& factor : estimate->factors) {
        if (!std::ranges::contains(path, factor.step, [](const Step* step) { return step->id; })) continue;
        const auto& answer = answers.at(factor.step);
        product = product * (factor.by ? factor.by->at(std::get<OptionAnswer>(answer).option) : std::get<DecimalAnswer>(answer).number);
    }
    return product;   // exact; floor() is called once, by the review and by the writer
}
```

`at` and `std::get` cannot fail here: `Flow::create` checked every factor, and the estimate is asked for only on the summary, where every step on the path has its answer.

An estimate that does not fit into `std::uint64_t` is treated as no estimate and is reported; the contract has no limit for a quantity, which is [an open question](PLAN.md#6-open-questions).

## 6. A typed number

```cpp
struct Empty {};
struct NotANumber {};
struct OutOfRange { Decimal minimum, maximum; };
struct TooPrecise { std::size_t decimals; };
using InputError = std::variant<Empty, NotANumber, OutOfRange, TooPrecise>;

/// Precision and limits: steps 3 and 4 below; continue_in asks the same question about an earlier answer.
[[nodiscard]] std::optional<InputError> problem_with(const Decimal& number, const InputContent& content);

[[nodiscard]] std::expected<Decimal, InputError> parse_input(std::string_view text, const InputContent& content);
```

1. White space at both ends is removed, as section 4 defines it; nothing left is `Empty`.
2. Digits and at most one point or comma, with at least one digit, otherwise `NotANumber`.
   `.5`, `7.`, and `007` are numbers; `1 000`, `-5`, and `1e3` are not.
3. More digits after the point than allowed, counted in the shortest form, is `TooPrecise`; `7.500` is 7.5.
4. Outside the limits is `OutOfRange`; both limits are allowed values.

The order of 3 and 4 is the order of the contract's reference program.

## 7. Session

```cpp
class Session {
public:
    struct Config {
        std::string built_in_flow;                       // JSON
        std::string platform;                            // "macos"
        std::string app_version;                         // "0.1.0"
        std::function<std::string()> make_submission_id; // a new lowercase UUID
    };

    /// Fails only when the built-in flow cannot be used.
    [[nodiscard]] static std::expected<Session, FlowError> create(Config config);

    [[nodiscard]] Effects start();
    [[nodiscard]] Effects perform(ScreenId from, const Action& action);
    [[nodiscard]] Effects flow_loaded(LoadId id, const std::expected<std::string, LoadFailure>& flow);
    [[nodiscard]] Effects plan_answered(SendId id, const PlanReply& reply);

    [[nodiscard]] const Screen& screen() const;
};
```

`Session` can be moved and not copied.
Its state is behind a `std::unique_ptr` to a type that only `session.cpp` knows, so the progress and the reader stay private.

```cpp
struct SelectOption { OptionId option; };
struct EnterText    { std::string text; };
struct Continue {};
struct Back {};
struct ChangeChoice {};
struct StartOver {};
struct TryAgain {};
struct PlanAgain {};
using Action = std::variant<SelectOption, EnterText, Continue, Back, ChangeChoice, StartOver, TryAgain, PlanAgain>;

struct LoadFlow      { LoadId id; };
struct SendPlan      { SendId id; std::string document; };
struct CancelSending { SendId id; };
struct Report        { Diagnostic diagnostic; };        // section 10
using Effect  = std::variant<LoadFlow, SendPlan, CancelSending, Report>;
using Effects = std::vector<Effect>;

struct LoadFailure {};                                  // no flow arrived; the app has no more to say

struct Accepted {};
struct Rejected { StepId step; };
struct FlowOutOfDate {};
struct Failed {};
using PlanReply = std::variant<Accepted, Rejected, FlowOutOfDate, Failed>;
```

### The state inside

One variant holds everything that changes, so a state that makes no sense, such as sending while loading, cannot be written down.

```cpp
struct Selection { std::set<OptionId> options; };
struct TypedText { std::string text; std::optional<InputError> error; };
using Draft = std::variant<std::monostate, Selection, TypedText>;   // selected or typed, and not confirmed yet

struct Loading        { std::optional<LoadId> load; std::optional<Answers> earlier; };   // no load: before start()
struct UpdateRequired { std::optional<Answers> earlier; };
struct OnStep         { Progress progress; Draft draft; std::optional<Message> message; std::optional<SendId> sending; };
struct Completed      { Progress progress; };
using Phase = std::variant<Loading, UpdateRequired, OnStep, Completed>;
```

`earlier` has the answers of a plan that was out of date, until a flow arrives that can take them.
Beside the phase, the state has the built-in flow, the configuration, the last numbers of the three IDs, the present `Screen`, and the plan that was not accepted yet: its ID and its document.

A function that opens another phase takes `Progress` out of the old one with `std::move` first; no reference into the old phase is used after that.

| Action | Possible on |
|---|---|
| `SelectOption{option}` | A choice; in a choice of several it also takes the selection back |
| `EnterText{text}` | An input |
| `Continue` | Every step; on the summary it sends the plan |
| `Back` | Every step except the first |
| `ChangeChoice` | A choice of several with a `change_button` |
| `StartOver` | The summary, when it is not the first step |
| `TryAgain` | Update required |
| `PlanAgain` | Completion |

An action with another `ScreenId`, or one that is not possible on this screen, changes nothing and returns no effects.

### Transitions

| Where | Event | Then |
|---|---|---|
| Before the start | `start` | Loading; `LoadFlow` |
| Loading | A flow that can be read | Its first step, or `continue_in` when a plan was out of date, with the message `flow_changed` |
| Loading | `update_required` | Update required; `Report`; a plan that was out of date is kept for the next load |
| Loading | A failure, or any other error | The built-in flow, in the same way; `Report` |
| Update required | `TryAgain` | Loading; `LoadFlow` |
| Choice | `SelectOption` that changes the selection | The same screen with another selection; the message goes away |
| Input | `EnterText` with another text | The same screen with the text; the error and the message go away |
| Input | `Continue` with a wrong number | The same screen with the error |
| A step that may continue | `Continue` | The answer is kept, and the next step on the path |
| Step | `Back` | The step before it, with its answer; what was not continued is dropped |
| Choice of several | `ChangeChoice` | The step in the first line of `when` |
| Summary | `Continue` | Sending; `SendPlan` |
| Sending | `Back`, `StartOver` | `CancelSending`, then as usual |
| Sending | `Accepted` | Completion |
| Sending | `Rejected{step}` | That step with the message `answer_rejected`; when the step is not behind the summary, the same as `Failed` |
| Sending | `FlowOutOfDate` | Loading, with the progress kept; `LoadFlow` |
| Sending | `Failed` | The summary with the message `not_sent` |
| Summary | `StartOver` | The first step, with every answer kept |
| Completion | `PlanAgain` | The first step of the same flow, with no answers |

**The selection and the text of the current step are a draft.**
They become an answer only with Continue, and a step that is opened again starts from its answer.

### Cases that are easy to miss

- Selecting the selected option of a choice of one, an option that is not offered, or entering the same text changes nothing, and a message stays.
- A message also goes away when the person leaves the step or sends the plan.
- `Continue` on the summary does nothing while the plan is sent.
- A `ScreenId` is new for every step, load, update, and completion that is opened, also when the same step is opened again; a selection, a text, an error, sending, and `Failed` keep it.
- Before `start`, the screen is already Loading; a second `start` does nothing.
- `EstimateTooLarge` is reported each time the summary opens.
- When a flow is used, also the built-in one, its skipped steps and unknown artwork are reported once, after the reason why another flow was refused.

**The ID of a plan** is made at the first `Continue` on the summary.
It is used again as long as the flow and the answers on the path are the same, also after a visit to an earlier step that changed nothing, and it is forgotten when the plan is accepted.
The session compares documents: it writes the plan with the earlier ID, and when the text is the same as the earlier document, it sends that one again.

## 8. Screen

```cpp
struct ChosenOption { std::string title; };
struct ChosenCount  { std::size_t selected, offered; };
struct TypedNumber  { Decimal number; std::string unit; };
struct ReviewRow    { std::string label; std::optional<Icon> icon; std::variant<ChosenOption, ChosenCount, TypedNumber> value; };
struct ReviewTotal  { std::string caption; std::uint64_t number; std::string unit; };
struct Review       { std::vector<ReviewRow> rows; std::optional<ReviewTotal> total; };

struct ChoiceRow { OptionId id; std::string title; std::optional<Icon> icon; bool selected; };

struct InfoBody    { std::vector<Point> points; std::optional<std::string> button; };
struct ChoiceBody  { bool several; std::vector<ChoiceRow> rows; bool can_continue; std::optional<std::string> change_button; };
struct InputBody   { std::string field; std::optional<std::string> placeholder; std::string unit; std::optional<Icon> icon;
                     std::string text; std::optional<InputError> error; };
struct SummaryBody { Review review; std::optional<std::string> note; bool sending; };

struct LoadingScreen    { ScreenId id; };
struct UpdateScreen     { ScreenId id; };
struct CompletionScreen { ScreenId id; Completion texts; Review review; };   // the review without counts
struct StepScreen {
    ScreenId id;
    StepId step;                          // for the identifiers of UI tests
    std::string title;
    std::optional<std::string> text;
    std::optional<Picture> picture;
    bool can_go_back;
    std::optional<Message> message;
    std::variant<InfoBody, ChoiceBody, InputBody, SummaryBody> body;
};

using Screen = std::variant<LoadingScreen, UpdateScreen, StepScreen, CompletionScreen>;

[[nodiscard]] ScreenId id_of(const Screen& screen);
```

`enum class Message { not_sent, answer_rejected, flow_changed }` stands in the same header.
The app reads the rest from these values and keeps no state for it:

| On the summary | When |
|---|---|
| Sending… | `sending` |
| Try again | `message` is `not_sent` |
| Send plan | Otherwise |
| Start over is offered | `can_go_back` |

`Review` has one row for each answered step on the path:

| Step | Value of the row | Icon |
|---|---|---|
| `single_choice` | `ChosenOption`: the title of the option | The option's |
| `multi_choice` | `ChosenCount`: how many are selected, and how many are offered | The step's |
| `input` | `TypedNumber`: the number and its `unit` | The step's |

The label of a row is the `label` of its step.
A count makes no sense without its label, so the core leaves such rows out of the completion screen.
The total has the caption, the number, and the unit, `one` for exactly 1 and `other` for the rest.

## 9. Writing a plan

The document has the fields of the contract in this order: `version`, `submissionId`, `flow`, `client`, `answers`, `skipped`, `shown`.

- `answers` has one entry for each step on the path that asks something, in the order of the path.
- Selected options are in the order of the flow and not of the clicks.
- A number is in its shortest form.
- `skipped` lists what the reader left out, in the order of the flow; `shown` is empty when there is no estimate.
- The writer uses the type of the library that keeps the order of keys, so the same plan is the same text, without spaces between the parts.

A courier with a car, all three confirmed items, the city center, and twenty hours gives this document, written here on several lines:

```json
{
  "version": 1,
  "submissionId": "3f1c9a52-6a0e-4a0f-9d53-0c1f6c0b7a11",
  "flow": { "version": 2, "revision": "built-in-1", "language": "en" },
  "client": { "platform": "macos", "appVersion": "0.1.0" },
  "answers": [
    { "step": "transport", "type": "single_choice", "value": { "option": "car" } },
    { "step": "equipment-car", "type": "multi_choice", "value": { "options": ["insulated_delivery_bag", "phone_mount", "vehicle_documents"] } },
    { "step": "area", "type": "single_choice", "value": { "option": "city_center" } },
    { "step": "availability", "type": "input", "value": { "decimal": "20" } }
  ],
  "skipped": [],
  "shown": { "estimate": 66 }
}
```

The estimate is `2.4 × 20 × 1.15 × 1.2 = 66.24`, rounded down.

`client` is `{"platform": "macos", "appVersion": "…"}` and says nothing about the person or the Mac.

## 10. Diagnostics

```cpp
struct LoadFailed {};
struct FlowRefused { FlowError error; };
struct EstimateTooLarge {};
struct UnexpectedRejection { StepId step; };
using Diagnostic = std::variant<LoadFailed, FlowRefused, SkippedStep, UnknownArtwork, EstimateTooLarge, UnexpectedRejection>;
```

| `Diagnostic` | When |
|---|---|
| `LoadFailed` | No flow arrived, and the built-in one is shown |
| `FlowRefused{error}` | A flow could not be used: with `update_required` the person is asked to update, with any other error the built-in one is shown |
| `SkippedStep{step, reason}` | The reader left a step out |
| `UnknownArtwork{kind, name}` | The app does not have a picture or an icon |
| `EstimateTooLarge` | The estimate does not fit |
| `UnexpectedRejection{step}` | A rejected step is not behind the summary |

None of them has an answer or a typed text in it.
