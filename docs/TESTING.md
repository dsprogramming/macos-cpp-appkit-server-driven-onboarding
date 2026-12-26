# Testing

What is tested, where, and how it is run.
Tests marked with a block number are planned and do not exist yet; the mark goes away in the commit that adds the test.

## 1. Layers

| Layer | Tool | Where | Runs on | What it proves | Block |
|---|---|---|---|---|---|
| Core | GoogleTest | `Core/tests` | macOS and Linux, in milliseconds | Every rule of the product, and every state of a session | 1 to 4 |
| Contract | GoogleTest | `Core/tests`, over `Specification/examples` | The same | This app reads a flow and writes a plan exactly as the contract says | 2, 3 |
| App | XCTest | `RouteReadyTests` | macOS, in seconds | Texts, artwork, colours, and the debug sources | 4 |
| UI | XCUITest | `RouteReadyUITests` | macOS, in minutes | The parts work together in the real app, with mouse, keyboard, and accessibility | 5 |
| Structure | Shell | `Scripts/check-structure.sh` | Anywhere | The rules of [ARCHITECTURE.md](ARCHITECTURE.md#9-rules-and-who-checks-them) | 1 |

A rule is tested in the lowest layer that can prove it.
A UI test does not repeat a core test; it proves that a click reaches the rule and that the result reaches the window.
A percentage of coverage is not a goal, and an uncovered behavior in section 4 is.

## 2. Commands

| Command | What it does |
|---|---|
| `Scripts/test.sh` | Builds the core and runs its tests |
| `Scripts/test.sh --sanitize` | The same with the address and undefined-behavior sanitizers |
| `Scripts/test.sh --filter 'Decimal*'` | Only the tests whose names match |
| `Scripts/build.sh` | Builds the app for both processors |
| `Scripts/check-structure.sh` | Checks the rules; `--self-test` proves that each of them can fail |
| `Scripts/verify.sh` | Everything above, the formatting, the copies, and the app tests; it has to pass before a commit |
| `Scripts/uitest.sh` | The UI tests; they take over the mouse and the keyboard while they run |

Today `Scripts/build.sh`, `Scripts/test.sh`, `Scripts/check-structure.sh`, and `Scripts/verify.sh` exist; `Scripts/uitest.sh` comes in block 5.

`--filter` takes a GoogleTest filter, and both options may be used together.
A filter that matches no test fails.

## 3. Core tests

```cpp
TEST(Decimal, MultipliesWithoutLosingAStop) {
    const auto product = decimal("2.4") * decimal("25") * decimal("1.15");
    EXPECT_EQ(product.floor(), 69U);
}
```

A test of the session plays the app: it performs actions, reads the effects, and answers them.

```cpp
TEST(Session, IgnoresAnAnswerThatComesAfterBack) {
    Run run(built_in_flow());                 // support: starts a session and answers LoadFlow with this text
    run.answer_everything();
    run.perform(Continue{});
    const auto sent = std::get<SendPlan>(run.effects().back());

    run.perform(Back{});
    EXPECT_EQ(std::get<CancelSending>(run.effects().at(0)).id, sent.id);

    const auto before = run.session().screen();
    EXPECT_TRUE(run.session().plan_answered(sent.id, Accepted{}).empty());
    EXPECT_EQ(run.session().screen(), before);
}
```

- The name says the behavior and not the function.
- One test proves one thing, and a table of values is a test with parameters.
- There are no mocks: the core has nothing to replace.
  A test of the session performs actions, checks the effects, and answers them itself.
- No test waits, sleeps, or reads the clock.
- An assertion compares whole values where that is possible, because every value type has `==`.

The folders are the ones of the layers: `domain`, `json`, and `session`; `support` has the reader of the examples and `Run`.

| File | What it proves | Block |
|---|---|---|
| `artwork_test.cpp` | Every name of the icon and picture vocabulary matches its value, and other names are absent | — |
| `decimal_test.cpp` | Reading, the shortest text, comparison, multiplication over the border of one part, rounding down, and numbers of 100 digits | — |
| `flow_types_test.cpp` | The flow value types, their variants, `InputError`, and `Overloaded` | — |
| `ids_test.cpp` | `StepId` and `OptionId` compare and equate by value | — |
| `text_test.cpp` | Every white-space character of the contract is found and trimmed, and other characters stay | — |
| `flow_examples_test.cpp` | Each of the 62 files in `examples/flows`: the steps and the skipped steps, or the error with its step and reason | 2 |
| `flow_reader_test.cpp` | What the examples do not show: broken JSON, broken UTF-8, a repeated key, `4.0` and a huge number as an integer, a title of a no-break space, unknown artwork, and the built-in flow | 2 |
| `flow_damage_test.cpp` | Every example with bytes removed, changed, and repeated by a fixed sequence: the reader answers and never crashes; it matters most with sanitizers | 2 |
| `progress_test.cpp` | The path, Back past a skipped step, an answer that comes back, and the move to a newer flow, also one with its options in another order | 2 |
| `input_test.cpp` | Every kind of typed text, both limits, and precision | 3 |
| `plan_examples_test.cpp` | Each of the 24 files in `examples/plans`: the path, and exactly the same document | 3 |
| `review_test.cpp` | The rows, one stop and two stops, and a flow without an estimate | 3 |
| `session_test.cpp` | Every line of the table of transitions, every case under it, and the ID of a plan that is sent again | 4 |
| `session_stale_test.cpp` | Every action and answer with an old ID | 4 |

The files in `examples/submissions` are for a server, so this app does not use them.
The tests count the examples they found and fail when a folder is empty, so a wrong path cannot pass as a success.

An example names `ios` as its client, and the document has to repeat it, so the test gives the writer the client of the example.

## 4. Behaviors and their tests

The behaviors are described in [PRODUCT.md](PRODUCT.md#4-behaviors).
A dash means that a lower layer proves it completely.

| ID | Core | App | UI | Block |
|---|---|---|---|---|
| B1 | Session: start and the first step | — | Every scenario | 4, 5 |
| B2 | Flow examples | — | Another order of steps; new questions | 2, 5 |
| B3 | Flow examples; session: update and Try again | — | An unknown required step | 2, 5 |
| B4 | Session: every error gives the built-in flow | The bundled flow is the one of the contract | An unsupported version | 4, 5 |
| B5 | Flow reader: unknown artwork | Every name of the vocabulary has an image | — | 2, 4 |
| B6, B7 | Session: when a choice can continue | — | Continue is disabled, then enabled | 4, 5 |
| B8 | Progress: an answer comes back; session: the change button | — | Change the transport and return | 2, 4, 5 |
| B9 | Input | The words for each error | Too few hours, too many hours, a comma | 3, 5 |
| B10 | Decimal; plan examples | — | The exact number of stops | 1, 3, 5 |
| B11 | Progress; session | — | Back; Start over | 2, 4, 5 |
| B12 | Session with old IDs | — | — | 4 |
| B13, B14 | Session: accepted; plan again | — | Finish, then plan another week | 4, 5 |
| B15 | — | — | A long list in the smallest window | 5 |
| B16 | Review | The words of a row | — | 3, 4 |
| B17 | — | — | Every scenario | 5 |
| B18, B29 | — | The two debug variables | Every scenario with another flow or answer | 4, 5 |
| B19 | — | — | The accessibility audit of every screen; VoiceOver by hand | 5 |
| B20 | — | The contrast of our own colours | The audit | 4, 5 |
| B21 | — | — | Resizing in the middle of typing | 5 |
| B22, B23 | Flow and plan examples; progress | — | A question with two conditions | 2, 5 |
| B24 | Plan examples | — | — | 3 |
| B25 to B28 | Session: every reply, and a reply that comes late | — | Not sent; rejected; out of date; Back while sending | 4, 5 |
| MB1 | — | — | The whole flow without the mouse | 5 |
| MB2 | — | The menu made from each kind of screen | One action from the menu | 4, 5 |
| MB3 | — | The view stays the same object after an action | The focus stays after a selection | 4, 5 |
| MB4, MB5 | — | — | By hand | 5 |

## 5. UI tests

They are written in Objective-C, in the same three parts as on iOS: a scenario says what a courier does, a step does it, and a page finds the elements.
Elements are found by the [identifiers](DESIGN.md#identifiers-for-ui-tests) and never by their texts.

A scenario can start the debug app with other content:

| Variable | Value |
|---|---|
| `ROUTEREADY_RESOURCE_FLOW` | The JSON text of a flow, used instead of the bundled file |
| `ROUTEREADY_PLAN_RESULTS` | Answers to the first plans, separated by commas: `failed`, `rejected:<step>`, `flow_out_of_date`, `waiting`; later plans are accepted |
| `ROUTEREADY_ANIMATIONS` | `off` shows a new screen at once |

The flows are a checked copy of the ones of the iOS app.

| Flow | What is different |
|---|---|
| `flow-area-first.json` | The area comes before the transport |
| `flow-new-questions.json` | The area comes before the equipment, a question about parking needs two conditions, and an optional step is unknown |
| `flow-unknown-step.json` | A required step is unknown |
| `flow-unsupported-version.json` | Version 3 |
| `flow-narrow-hours.json` | At most 10 hours, and the estimate is the hours times two |
| `flow-long-list.json` | Eight items for a bicycle |

Rules:

- A scenario waits for a state and never for a time.
- A disabled button is followed by the action that enables it, and a wrong value by a right one, so a broken control cannot pass.
- The number of stops is written in the test with its arithmetic in a comment.
- Every screen passes `performAccessibilityAudit`; an exception is written down with its reason.

## 6. What is checked by hand

VoiceOver, another accent colour, Increase Contrast, the window that remembers its place, and the first launch of the downloaded disk image on a Mac that never saw the app.
The list for a release is in [DELIVERY.md](DELIVERY.md#6-making-a-release).
