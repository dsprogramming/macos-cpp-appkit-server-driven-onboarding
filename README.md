# RouteReady for macOS

A native Mac client of RouteReady, a server-driven onboarding flow for independent couriers.
The screens are AppKit in Objective-C++, and the product rules will live in a portable C++23 core.

**Status:** the app has an empty window; it links the core, which builds with exact decimals and passing tests.
The repository holds the app, the beginning of the core, a copy of the contract and of nlohmann/json, and the complete design; [docs/PLAN.md](docs/PLAN.md) says what comes next.

## The idea

A server decides what a courier is asked, in which words, in which order, and under which condition.
The app knows five types of steps and never a particular question, so a new question needs no new app.

```mermaid
flowchart LR
    flow[Flow, a JSON document] --> core
    subgraph core [Core, C++23]
        session[Session]
    end
    core -->|Screen, a value| app[App, AppKit]
    app -->|Action| core
    core --> plan[Plan, a JSON document]
```

- **The core decides, the app shows.** The core turns a flow and the actions of a person into a value that says everything the window has to show.
- **The core has no window, file, thread, or clock**, so late answers, retries, and conditions are designed to be tested in milliseconds, on macOS and Linux.
- **The contract proves itself.** The core has to pass the same 86 examples of flows and plans as every other client.
- **One third-party library**, nlohmann/json, is a checked copy in `ThirdParty/nlohmann`.

[docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) has the whole design, and [docs/DECISIONS.md](docs/DECISIONS.md) has the reasons with what was not chosen.

## Contract

What a flow and a plan look like is decided in [server-driven-app-contracts](https://github.com/dsprogramming/server-driven-app-contracts).
This repository uses its release [`v0.1.0`](https://github.com/dsprogramming/server-driven-app-contracts/tree/v0.1.0):

- [the flow](https://github.com/dsprogramming/server-driven-app-contracts/blob/v0.1.0/docs/FLOW.md): the questions, the texts, the order, and the conditions;
- [the answers](https://github.com/dsprogramming/server-driven-app-contracts/blob/v0.1.0/docs/ANSWERS.md): what the app sends and what it may get back.

[`Specification`](Specification) is a copy of the schemas, the built-in flow, and the examples of that release, so the build and the tests need no network.
The release is named by `tag` in [`handbook.toml`](handbook.toml), and `vendor.lock.json` holds its commit and the hash of every file.
The copy is never edited by hand; to take another release, change the tag and run:

```bash
Scripts/handbook/hb vendor --update
```

`Scripts/handbook/hb vendor --check` compares the copy with the release on GitHub.
Why it is a checked copy and not a Git submodule or a package: [shared files](https://github.com/dsprogramming/mobile-team-handbook/blob/v0.9.0/docs/process/shared-files.md) in the Mobile Team Handbook.

## Build

The project needs Xcode 27.2 or later, and the app is made for macOS 14 and later, on Apple silicon and Intel.
The core and its tests need CMake 3.28 or later.

```bash
Scripts/build.sh
```

The app is then in `build/Build/Products/Debug/RouteReady.app`.

To build the core and run its tests:

```bash
Scripts/test.sh
```

The tests are built in `build/debug`.
`Scripts/test.sh --sanitize` does the same with the address and undefined-behavior sanitizers, and `Scripts/test.sh --filter 'Decimal*'` runs only the tests whose names match.
`Scripts/verify.sh` runs everything that must pass before a commit.

A new computer is set up in [docs/DEVELOPMENT.md](docs/DEVELOPMENT.md).

## Layout

| Path | What it holds |
|---|---|
| `RouteReady` | The AppKit app |
| `Core` | The portable C++23 core and its tests |
| `CMakeLists.txt`, `CMakePresets.json` | The build of the core, with the `debug` and `sanitize` presets |
| `Specification` | The copy of the contract |
| `ThirdParty` | The checked copy of nlohmann/json |
| `Scripts` | The build and test commands, and the scripts of the Mobile Team Handbook in `Scripts/handbook` |
| `docs` | The documentation |

## Documentation

| Document | What it answers |
|---|---|
| [Plan](docs/PLAN.md) | Where does the work stand, and what is next? |
| [Roadmap](docs/ROADMAP.md) | What comes after the first release? |
| [Development](docs/DEVELOPMENT.md) | How do I start on a new computer? |
| [Product](docs/PRODUCT.md) | What does the app do? |
| [Architecture](docs/ARCHITECTURE.md) | How is it put together? |
| [Code guide](docs/CODE.md) | Where does a file go, and how is code written? |
| [Core](docs/CORE.md) | Which types and rules does the core have? |
| [Design](docs/DESIGN.md) | How does it look, and how is it used? |
| [Testing](docs/TESTING.md) | How is it tested? |
| [Delivery](docs/DELIVERY.md) | How does it reach a person's Mac? |
| [Decisions](docs/DECISIONS.md) | Why is it done this way? |

The iOS and Android apps are tested together by one [Appium suite in six languages](https://github.com/dsprogramming/appium-multiplatform-e2e), which this app joins once it has its screens and a release.
