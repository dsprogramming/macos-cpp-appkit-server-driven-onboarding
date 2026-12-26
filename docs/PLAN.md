# Plan

## Decisions

| # | Decision | Why |
|---|---|---|
| M1 | The screens are AppKit in Objective-C++ | A native Mac app that calls the C++ core directly |
| M2 | The product rules live in a portable C++ core | Windows and Linux can use the same core later |
| M3 | The language is C++23 | `std::expected` makes every expected failure visible in the type; a feature is used only when Apple Clang, GCC, and MSVC all have it |
| M4 | The app needs macOS 14 or later, on Apple silicon and Intel | Xcode 27 recommends macOS 14, and the parts of the C++ library the core needs are available there |
| M5 | The contract is a copy of a released tag of `server-driven-app-contracts` | Builds and tests work offline, the version changes only on purpose, and `hb vendor --check` proves that the copy is the released one |
| M6 | Until there is a server, a plan is checked on the Mac and sent nowhere | The same behavior as the iOS app |
| M7 | The earlier demo is not carried over | Its questions and coefficients were written into the code |

## Order of work

| Block | What | Done when |
|---|---|---|
| 0 | Empty app and the contract | The app builds and opens an empty window |
| 1 | Core: build, tests, exact decimals, JSON | The core builds on its own, and its tests run with one command, also under the address and undefined-behavior sanitizers |
| 2 | Core: reading a flow and the path through its steps | Every file in `Specification/examples/flows` gives the expected result |
| 3 | Core: the estimate, the answers, and the replies | Every file in `Specification/examples/plans` gives the same JSON |
| 4 | App: one screen for each type of step, the summary, and the completion | The built-in flow can be finished with the mouse and with the keyboard alone |
| 5 | UI tests, accessibility, CI, and the first release | The checks, `hb vendor --check` among them, pass on GitHub, and a tag publishes a release |

## Open questions

- How the core is built and tested: the earlier roadmap names CMake and GoogleTest; decide at the start of block 1.
- How the app is signed for people who download it: decide before block 5.
