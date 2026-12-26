# AGENTS.md — RouteReady for macOS

These are the rules for any coding agent working in this repository.

## Start here

1. [docs/PLAN.md](docs/PLAN.md), sections 1 and 2: what exists and what the next step is.
2. The document of the part you change, from the table below.
3. `git status` and `git log`: when they disagree with the plan, the repository is right and the plan is corrected.

| Before you change | Read |
|---|---|
| Behavior or a text | [docs/PRODUCT.md](docs/PRODUCT.md) |
| The core | [docs/CORE.md](docs/CORE.md) |
| Any code: where a file goes, its name, and the style | [docs/CODE.md](docs/CODE.md) |
| The boundary, a target, or a folder | [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) |
| A screen, the menu, or the keyboard | [docs/DESIGN.md](docs/DESIGN.md) |
| A test | [docs/TESTING.md](docs/TESTING.md) |
| CI, signing, or a release | [docs/DELIVERY.md](docs/DELIVERY.md) |
| Anything already decided | [docs/DECISIONS.md](docs/DECISIONS.md) |

## Process

- Code, comments, documents, and commit messages are written in English.
- Read [docs/DECISIONS.md](docs/DECISIONS.md) before a non-trivial choice, and record a new decision there.
- A change of behavior and the change of its document are one commit; a finished step changes sections 1 and 2 of the plan.
- One sentence stands on one line, in documents, comments, and commit messages.
- Say what was not checked; a planned script or test is not described as an existing one.
- Never read or commit secrets, keys, or signing material, and use synthetic test data only.
- Never run `git commit` or `git push`; show the person a ready command instead.
- Commit messages contain no AI attribution or co-author footer.

## Handbook scripts

- The scripts in `Scripts/handbook` come from the Mobile Team Handbook: do not edit them here, take a newer version with `Scripts/handbook/hb update`.
- Before a new branch run `Scripts/handbook/hb chain`: the branch starts from the tip, and its PR targets the tip.
- Inside a chain write `Related: #N`, not `Closes #N`; the chain is merged from the bottom with merge commits.
- `Scripts/handbook/hb ci` shows what CI is doing, and `--report` explains a failure.

## Contract

- The contract belongs to `server-driven-app-contracts`; when a new rule is needed, it changes there first.
- `Specification` is never edited by hand; change `tag` in `handbook.toml` and run `Scripts/handbook/hb vendor --update`.
- The app knows the types of steps and never a particular question: no step ID or option ID of a flow appears in the code.

## Architecture

- The dependency goes one way: the app uses the core, and the core knows nothing about the app.
- The core is portable C++23: it contains no AppKit, no Foundation, and no names that belong to macOS.
- The app contains no product rules; it shows what the core says and passes the person's actions back.
- Values cross the boundary by value, so no Objective-C object holds a pointer into the core.
- The core does no input or output and has no texts for people; it returns a `Screen` and effects.
- JSON is included only inside `Core/src/json`, and no other third-party library is added without a decision.
- `Session` is the view model of the whole flow: do not add a view model, a presenter, or a use case class.
- A colour, a font, or a distance of a screen comes from `Style`.

## Code

- An expected failure is a value, `std::expected` with a typed error; an exception never crosses the boundary between the core and the app.
- Ownership is visible in the type: values and `std::unique_ptr`, no owning raw pointers and no shared mutable state.
- Quantities are exact decimals and never pass through `double`.
- A warning is an error.
- A rule of the core comes together with its test.
- A screen is updated in place and never rebuilt after an action, so the keyboard focus and VoiceOver keep their place.
