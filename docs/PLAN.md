# Plan

Where the work stands, what comes next, and when a piece of it is finished.
The person or agent who continues starts with sections 1 and 2.
The reasons for everything chosen so far are in [DECISIONS.md](DECISIONS.md), and what follows the first release is in [ROADMAP.md](ROADMAP.md).

## 1. Now

Updated on 2026-12-27.

| Block | What | State |
|---|---|---|
| 0 | Empty app, the contract, and the documentation | Done |
| 1 | Core: build, tests, exact decimals, and CI for the core | Done |
| **2** | **Core: reading a flow, and the path** | Done |
| **3** | **Core: typed numbers, the estimate, and the plan** | **In progress: 3.1 is done** |
| 4 | Core session and the app | |
| 5 | UI tests, accessibility, signing, and release `0.1.0` | |

What exists: an app with a menu and an empty window, which builds in Debug and Release; `Core` with the static library `RouteReadyCore` and the tests `RouteReadyCoreTests`, built by CMake as C++23 with the warnings of the Xcode project as errors and run through GoogleTest; `RouteReadyCore` is also a target of the Xcode project, and the app links it and has `Core/include` in its header search paths; `Decimal` with its tests; `StepId`, `OptionId`, the `Icon` and `Picture` names, the flow value types, `InputError`, and the white-space helpers with their tests; the flow reader and `Flow::create`, with the tests of the 62 flow examples, the missing cases, and the damaged documents; the answer types, `path_of`, `Progress` with its tests, `problem_with`, and `parse_input` with its tests; the `debug` and `sanitize` presets; `Scripts/test.sh` with `--sanitize` and `--filter`; `.clang-format`; `Scripts/check-structure.sh` with `--self-test`; `Scripts/verify.sh`; the core jobs `core-linux` and `core-intel` in `.github/workflows/ci.yml`; the Dependabot file for actions; the copy of contract `v0.1.0`; the checked copy of nlohmann/json `v3.12.0` in `ThirdParty/nlohmann`, with `Core/src/json/json.h` around it; the Handbook scripts; `Scripts/build.sh`; and these documents.
CI is green on Linux and Intel, and there is no release yet.

## 2. The next step

Block 3, step 3.2: the estimate and `Review`.
What has to be on the computer is in [DEVELOPMENT.md](DEVELOPMENT.md).

## 3. The blocks

A block is one branch and one pull request, unless it says otherwise.
Every step leaves the project building and its tests passing.

### Block 1 — The core can be built and tested

| Step | What |
|---|---|
| 1.1 | `CMakeLists.txt` with the library `RouteReadyCore` and `RouteReadyCoreTests`, C++23 without extensions, the warnings of the Xcode project as errors; `CMakePresets.json` with `debug` and `sanitize`, both with Unix Makefiles and their results in `build/` |
| 1.2 | GoogleTest through `FetchContent` with `FIND_PACKAGE_ARGS`, so an installed copy is used first, and otherwise the commit in [DELIVERY.md](DELIVERY.md#2-supply-chain) |
| 1.3 | `Scripts/test.sh` with `--sanitize` and `--filter` |
| 1.4 | nlohmann/json `v3.12.0` as the section `[vendor-json]` of `handbook.toml`, and `Core/src/json/json.h` around it |
| 1.5 | `Decimal` with its tests |
| 1.6 | `RouteReadyCore` as a static library in the Xcode project, linked into the app; the language, the oldest macOS, and the warnings are settings of the project, so a new target has them already |
| 1.7 | `.clang-format`, `Scripts/check-structure.sh` with `--self-test`, and `Scripts/verify.sh` |
| 1.8 | `.github/workflows/ci.yml` with `core-linux` and `core-intel`, and the Dependabot file for actions |

The section for step 1.4, already tried in an empty project:

```toml
[vendor-json]
source = "https://github.com/nlohmann/json"
tag = "v3.12.0"
copy = [
  "single_include/nlohmann/json.hpp -> ThirdParty/nlohmann/json.hpp",
  "LICENSE.MIT -> ThirdParty/nlohmann/LICENSE.MIT",
]
```

Done when:

- [x] A fresh clone runs `Scripts/test.sh` and `Scripts/test.sh --sanitize` successfully.
- [x] `2.4 × 25 × 1.15` is 69 in a test.
- [x] The app builds for both processors and links the core.
- [x] `check-structure.sh --self-test` shows that each rule can fail.
- [x] CI is green with GCC on Linux and with Clang on Intel.

### Block 2 — A flow can be read

| Step | What |
|---|---|
| 2.1 | IDs, white space, artwork names, the types of a flow, and `InputError` |
| 2.2 | The reader, in the order of [CORE.md](CORE.md#4-reading-a-flow) |
| 2.3 | A test for each file in `examples/flows`, the tests of what the examples leave out, and the damaged documents |
| 2.4 | `Progress` with the path, Back, a restart, and the move to a newer flow |

Done when:

- [x] All 62 examples give the expected steps, skipped steps, or error with its step and reason.
- [x] The built-in flow is read without a skipped step.
- [x] No damaged document crashes the reader with sanitizers on.
- [x] `check-structure.sh` finds no ID of the built-in flow in the code.

### Block 3 — A plan can be written

| Step | What |
|---|---|
| 3.1 | `parse_input`, on top of the check of limits and precision that step 2.4 already has |
| 3.2 | The estimate and `Review` |
| 3.3 | The writer, with a test for each file in `examples/plans` |

Done when:

- [ ] All 24 examples give the same path and the same document.
- [ ] `exact-decimals.json` gives 69.
- [ ] One stop is singular in a test.

### Block 4 — The flow can be finished in the app

Two pull requests: the session in the core first, then the app.

| Step | What |
|---|---|
| 4.1 | `Screen` and `Session` with a test for each line of the [table of transitions](CORE.md#transitions); its own pull request |
| 4.2 | The iOS artwork as the section `[vendor-ios]` of `handbook.toml` |
| 4.3 | `Style`, `Artwork`, `Words`, and the string catalog |
| 4.4 | `AppComposition`, `OnboardingController`, `OnboardingWindowController`, `ScreenFactory`, `FlowSource`, and `PlanSender` with their two versions |
| 4.5 | `StepLayoutView` and `StepButtons`, then the loading and update screens |
| 4.6 | The screens for `info`, the two choices, `input`, `summary`, and the completion |
| 4.7 | The menu Step and the shortcuts |
| 4.8 | `RouteReadyTests`, added to the shared scheme, and the job `app-macos` in CI |

The section for step 4.2, already tried in an empty project:

```toml
[vendor-ios]
source = "https://github.com/dsprogramming/swiftui-uikit-server-driven-onboarding-claude-code"
tag = "v0.1.0"
copy = [
  "LocalPackages/DesignSystem/Sources/DesignSystem/Resources/DesignSystem.xcassets -> RouteReady/Artwork.xcassets",
  "RouteReadyUITests/Fixtures -> RouteReadyUITests/Fixtures",
]
```

Done when:

- [ ] The built-in flow can be finished with the mouse, and with the keyboard alone.
- [ ] Every state of the summary can be seen with `ROUTEREADY_PLAN_RESULTS`.
- [ ] A selection keeps the keyboard focus where it was.
- [ ] The screens match [DESIGN.md](DESIGN.md) in light and dark, or DESIGN.md says what has changed and why.
- [ ] Every line of [section 7](#7-to-check-while-building) that belongs to this block has its answer.

### Block 5 — The first release

| Step | What |
|---|---|
| 5.1 | `RouteReadyUITests` and `Scripts/uitest.sh`, with every scenario of [TESTING.md](TESTING.md#4-behaviors-and-their-tests) |
| 5.2 | The accessibility audit of every screen, and a pass with VoiceOver by hand |
| 5.3 | The app icon |
| 5.4 | `Scripts/release.sh`, first with `--unsigned` |
| 5.5 | The owner makes the certificate, the key, and the environment `release` on GitHub |
| 5.6 | The job `release`, `CHANGELOG.md`, the README with pictures of the app, and the tag `v0.1.0` |

Done when:

- [ ] A Mac that never saw the app opens the downloaded disk image without a warning.
- [ ] Every row of the table of behaviors has its tests, and no block number is left in TESTING.md.
- [ ] The [list for a release](DELIVERY.md#6-making-a-release) is complete.

## 4. Done, for every change

- [ ] `Scripts/verify.sh` passes; after a change of a screen, `Scripts/uitest.sh` too, as soon as they exist.
- [ ] A changed rule has a test that failed before the change.
- [ ] The documents say what the code does now, and a new choice is in [DECISIONS.md](DECISIONS.md).
- [ ] The table in [section 1](#1-now) and the next step in [section 2](#2-the-next-step) are true.
- [ ] No secret, build result, or personal setting is in the commit.
- [ ] The pull request is small enough to read in one sitting, and says what was not checked.

## 5. Deferred

| # | What | Starts when |
|---|---|---|
| T1 | A flow from a server, and plans sent to it | The backend is there |
| T2 | Saved progress | After T1, for every platform together |
| T3 | The RouteReady look | After release `0.1.0` |
| T4 | Ukrainian | The first customer needs it, as on iOS |
| T5 | Windows and Linux clients | After the backend, Android, and the web have the new flow |
| T6 | A fuzzer that searches for damaged input by itself | GitHub's Linux machine has a Clang that accepts the core; `ubuntu-24.04` has Clang 18, which is expected to be too old for `std::expected` with GCC's library |
| T7 | Updates from inside the app | People other than reviewers use it |
| T8 | Analytics | It is decided what may be collected and for how long |

## 6. Open questions

None of them stops block 1.

| # | Question | Needed by | Proposal |
|---|---|---|---|
| Q1 | The contract has no limit for the length of a quantity, so an estimate can be larger than any integer type | Block 3 | Add a limit to the contract in its next minor release; until then such an estimate is left out and reported |
| Q2 | Which licence does the repository have | The first release | MIT; the owner decides |

## 7. To check while building

These are expectations that only the running app or a run on GitHub can confirm.

| What | Block | If it is not so |
|---|---|---|
| Arrows move between radio buttons, and VoiceOver reads their number, when all of them are direct children of one view with one action | 4 | `ChoiceList` handles the arrows and sets the group itself |
| The system writes a readable label on a button in our accent, in both appearances and in an inactive window | 4 | Change the dark accent |
| The iOS vector pictures look right on macOS 14 at both scales | 4 | Correct them in the iOS design system and take a newer copy |
| XCUITest may control the app on the machine `xcode-27` | 5 | Run the UI tests on the owner's Mac before a release, and say so in TESTING.md |
| The checks of the release script accept the signed app and the image | 5 | The log of the notary service names the reason |

## 8. Risks

| Risk | What keeps it small |
|---|---|
| CMake and the Xcode project are two descriptions of one core | Both take whole folders, and CI builds both |
| GitHub removes Xcode 27.2 from its machine | The version is written in one place of the workflow, and the change is one line |
| The iOS and Mac apps drift apart | The same examples, the same IDs of behaviors, and the same flows in the UI tests |
| The app layer grows rules of its own | The core returns a finished `Screen`, so a condition about the product in a view controller is a sign of a mistake |
| The documents describe more than the code does | Section 1 says what exists, and a finished step corrects the documents in the same pull request |
