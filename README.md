# RouteReady for macOS

A native Mac client of RouteReady, a server-driven onboarding flow for independent couriers.
The screens are AppKit in Objective-C++, and the product rules will live in a portable C++23 core.

**Status:** the repository holds an app with an empty window and a copy of the contract.
[docs/PLAN.md](docs/PLAN.md) has the decisions and the order of work.

## Contract

What a flow and a plan look like is decided in [server-driven-app-contracts](https://github.com/dsprogramming/server-driven-app-contracts).
This repository uses its release [`v1.0.0`](https://github.com/dsprogramming/server-driven-app-contracts/tree/v1.0.0):

- [the flow](https://github.com/dsprogramming/server-driven-app-contracts/blob/v1.0.0/docs/FLOW.md): the questions, the texts, the order, and the conditions;
- [the answers](https://github.com/dsprogramming/server-driven-app-contracts/blob/v1.0.0/docs/ANSWERS.md): what the app sends and what it may get back.

[`Specification`](Specification) is a copy of the schemas, the built-in flow, and the examples of that release, so the build and the tests need no network.
The release is named by `tag` in [`handbook.toml`](handbook.toml), and `vendor.lock.json` holds its commit and the hash of every file.
The copy is never edited by hand; to take another release, change the tag and run:

```bash
Scripts/handbook/hb vendor --update
```

`Scripts/handbook/hb vendor --check` compares the copy with the release on GitHub.
Why it is a checked copy and not a Git submodule or a package: [shared files](https://github.com/dsprogramming/mobile-team-handbook/blob/v0.9.0/docs/process/shared-files.md) in the Mobile Team Handbook.

## Build

The project needs Xcode 27, and the app is made for macOS 14 and later, on Apple silicon and Intel.

```bash
Scripts/build.sh
```

The app is then in `build/Build/Products/Debug/RouteReady.app`.

## Layout

| Path | What it holds |
|---|---|
| `RouteReady` | The AppKit app |
| `Specification` | The copy of the contract |
| `Scripts` | The build command, and the scripts of the Mobile Team Handbook in `Scripts/handbook` |
| `docs` | The plan |
