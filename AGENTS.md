# AGENTS.md — RouteReady for macOS

These are the rules for any coding agent working in this repository.

## Process

- Code, comments, documents, and commit messages are written in English.
- Read [docs/PLAN.md](docs/PLAN.md) before a non-trivial choice, and record a new decision there.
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

## Code

- An expected failure is a value, `std::expected` with a typed error; an exception never crosses the boundary between the core and the app.
- Ownership is visible in the type: values and `std::unique_ptr`, no owning raw pointers and no shared mutable state.
- Quantities are exact decimals and never pass through `double`.
- A warning is an error.
- A rule of the core comes together with its test.
- A screen is updated in place and never rebuilt after an action, so the keyboard focus and VoiceOver keep their place.
