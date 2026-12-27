<div align="center">

# 🖥️ RouteReady for macOS

### A native Mac app: AppKit screens over a portable C++23 core

RouteReady helps an independent courier plan a delivery week: a few short questions, then an estimate of weekly stops.<br/>
The server decides what is asked; the core holds the rules, and the app only shows them.

**[The idea](#-the-idea)** ·
**[Build](#-build)** ·
**[Architecture](docs/ARCHITECTURE.md)** ·
**[Decisions](docs/DECISIONS.md)** ·
**[Plan](docs/PLAN.md)**

[![CI](https://github.com/dsprogramming/macos-cpp-appkit-server-driven-onboarding/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/dsprogramming/macos-cpp-appkit-server-driven-onboarding/actions/workflows/ci.yml)
[![Status](https://img.shields.io/badge/status-in%20progress-F2734E)](docs/PLAN.md)
[![C++](https://img.shields.io/badge/C%2B%2B-23-00599C?logo=cplusplus&logoColor=white)](docs/CORE.md)
[![AppKit](https://img.shields.io/badge/UI-AppKit%20in%20Objective--C%2B%2B-1575F9?logo=apple&logoColor=white)](docs/ARCHITECTURE.md)
[![macOS](https://img.shields.io/badge/macOS-14%2B-lightgrey?logo=apple&logoColor=white)](#-build)
[![Processors](https://img.shields.io/badge/runs%20on-Apple%20silicon%20%C2%B7%20Intel-555555)](#-build)
[![Xcode](https://img.shields.io/badge/Xcode-27.2%2B-147EFB?logo=xcode&logoColor=white)](#-build)
[![CMake](https://img.shields.io/badge/CMake-3.28%2B-064F8C?logo=cmake&logoColor=white)](CMakePresets.json)
[![GoogleTest](https://img.shields.io/badge/tests-GoogleTest-4285F4?logo=google&logoColor=white)](docs/TESTING.md)
[![Sanitizers](https://img.shields.io/badge/sanitizers-address%20%C2%B7%20undefined-2EA44F)](docs/TESTING.md)
[![Flow contract](https://img.shields.io/badge/flow%20contract-v2-blue)](#-contract)
[![Third-party library](https://img.shields.io/badge/third--party-nlohmann%2Fjson-7B5EA7?logo=json&logoColor=white)](ThirdParty/nlohmann)

</div>

<!-- product-map:start, written by product/map.mjs of server-driven-app-contracts -->
> 🌍 **One product on every platform:** [iOS](https://github.com/dsprogramming/swiftui-uikit-server-driven-onboarding-claude-code) · [Android](https://github.com/dsprogramming/kotlin-compose-server-driven-onboarding-maestro) · [Web](https://github.com/dsprogramming/typescript-server-driven-onboarding-playwright) · **macOS (this repository)** 🚧 · Windows, Linux and a server 📋<br/>
> **What they share:** [one contract](https://github.com/dsprogramming/server-driven-app-contracts) · [one Appium suite](https://github.com/dsprogramming/appium-multiplatform-e2e) in Java, Kotlin, Python, TypeScript, Ruby and C# · [the Mobile Team Handbook](https://github.com/dsprogramming/mobile-team-handbook)<br/>
> **[See the whole product →](https://github.com/dsprogramming/server-driven-app-contracts#-the-whole-product)**
<!-- product-map:end -->

<div align="center">

<img src="docs/images/window.svg" width="760" alt="A drawing of the Mac window with the transport step: a parcel in a town on the left, three options with Car selected on the right, and the label In progress">

<sub>A drawing of <a href="docs/DESIGN.md#9-the-routeready-look-later">the look the app is going to</a>, not a screenshot: the first release has standard Mac controls.</sub>

</div>

> [!NOTE]
> **The app is in progress, and its window is still empty.**
> The core already reads a flow, checks it, and finds the path through it; the estimate and the plan come next.
> [docs/PLAN.md](docs/PLAN.md) says what exists and what the next step is.

## 📑 Contents

- [💡 The idea](#-the-idea)
- [🧩 Contract](#-contract)
- [🚀 Build](#-build)
- [📁 Layout](#-layout)
- [📚 Documentation](#-documentation)
- [📄 License](#-license)

## 💡 The idea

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

## 🧩 Contract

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

## 🚀 Build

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

## 📁 Layout

| Path | What it holds |
|---|---|
| `RouteReady` | The AppKit app |
| `Core` | The portable C++23 core and its tests |
| `CMakeLists.txt`, `CMakePresets.json` | The build of the core, with the `debug` and `sanitize` presets |
| `Specification` | The copy of the contract |
| `ThirdParty` | The checked copy of nlohmann/json |
| `Scripts` | The build and test commands, and the scripts of the Mobile Team Handbook in `Scripts/handbook` |
| `docs` | The documentation |

## 📚 Documentation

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

## 📄 License

No license has been chosen yet, so all rights are reserved by default.
