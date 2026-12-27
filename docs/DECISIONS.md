# Decisions

Every decision with its reason, its price, and what was not chosen.
A decision is never edited to say something else: a new one names the one it replaces.
All of them were made in December 2026.

| # | Decision |
|---|---|
| [M1](#m1--appkit-in-objective-c) | The screens are AppKit in Objective-C++ |
| [M2](#m2--a-portable-core) | The product rules live in a portable C++ core |
| [M3](#m3--c23) | The language is C++23, limited to what Apple Clang, GCC, and MSVC share |
| [M4](#m4--macos-14-on-both-processors) | macOS 14 or later, on Apple silicon and Intel |
| [M5](#m5--the-contract-is-a-checked-copy) | The contract is a checked copy of a released tag |
| [M6](#m6--no-server-yet) | Until there is a server, a plan is accepted on the Mac and sent nowhere |
| [M7](#m7--the-earlier-demo-is-not-carried-over) | The earlier demo is not carried over |
| [M8](#m8--the-core-owns-the-whole-session) | The core owns the whole session, and the app draws a value |
| [M9](#m9--the-core-does-no-input-or-output) | The core does no input or output; it returns effects |
| [M10](#m10--expected-failures-are-values) | An expected failure is a value, and no exception crosses the boundary |
| [M11](#m11--an-exact-decimal-of-our-own) | Quantities use a small exact decimal of our own |
| [M12](#m12--nlohmannjson) | JSON is read and written by nlohmann/json, the only third-party code in the app |
| [M13](#m13--xcode-builds-the-app-cmake-builds-the-core-tests) | Xcode builds the app; CMake builds the core and its tests |
| [M14](#m14--googletest) | Core tests use GoogleTest, app and UI tests use XCTest |
| [M15](#m15--the-core-has-no-texts) | The core has no texts, no artwork, and no names of macOS |
| [M16](#m16--standard-mac-controls-with-the-routeready-identity) | Standard Mac controls, with the pictures, icons, and accent of RouteReady |
| [M17](#m17--one-window-one-step) | One window shows one step at a time |
| [M18](#m18--the-menu-bar-is-the-second-way-to-do-everything) | The menu bar is the second way to do everything |
| [M19](#m19--artwork-and-ui-fixtures-are-checked-copies-too) | Artwork and UI fixtures are checked copies of the iOS release |
| [M20](#m20--ci-on-macos-and-linux) | CI builds the core on macOS and Linux, and the app on macOS |
| [M21](#m21--a-signed-and-notarized-disk-image) | A release is a signed and notarized disk image on GitHub |
| [M22](#m22--rules-are-checked-by-a-script) | The architecture rules are checked by a script |
| [M23](#m23--one-session-instead-of-a-view-model-for-each-screen) | One session instead of a view model for each screen |
| [M24](#m24--a-sanitized-googletest-for-sanitized-tests) | The sanitize preset builds GoogleTest with the same sanitizers |
| [M25](#m25--the-core-is-shared-as-a-git-submodule) | The core is shared as a Git submodule when a second client starts |

## M1 — AppKit in Objective-C++

The app is a native Mac app that calls the C++ core directly.

- **Not SwiftUI:** it would put Swift between the screens and the core, and this repository exists to show AppKit and C++ together.
- **Not Qt or another shared toolkit:** the same screens everywhere would not look native anywhere, and the toolkit would be larger than the app.
- **Price:** more code for the layout than in SwiftUI.

## M2 — A portable core

Every rule that is not about drawing lives in `Core`, which compiles on Linux as well.
Windows and Linux clients can use the same core later, and the rules are tested in milliseconds without a window.

- **Not the rules in Objective-C++ classes:** they would work only here and could be tested only with AppKit.
- **Price:** values have to be converted at the boundary, for example `std::string` to `NSString`.

## M3 — C++23

`std::expected` puts every expected failure into the type, and `std::variant` describes a step or a screen without a class hierarchy.

A feature is allowed only when Apple Clang, GCC 14, and MSVC all have it.
Checked with Apple Clang 21 and a target of macOS 14 on 2026-12-26: `<expected>`, `<print>`, `<format>`, `<flat_map>`, `std::ranges::to`, and `std::ranges::contains` compile for both processors; `<generator>` and `std::move_only_function` are missing, so they are not used.
C++ modules are not used, because the three build systems do not treat them alike.

## M4 — macOS 14 on both processors

Xcode 27 recommends macOS 14, the parts of the C++ library above are available there, and `performAccessibilityAudit` for UI tests exists since macOS 14.
The app is one universal binary.

- **Price:** Intel has to be tested on its own, because GitHub's machine with Xcode 27 has Apple silicon ([M20](#m20--ci-on-macos-and-linux)).

## M5 — The contract is a checked copy

`Specification` is a copy of a released tag of `server-driven-app-contracts`, made and checked by `hb vendor`.
Builds and tests work offline, the version changes only on purpose, and `hb vendor --check` proves that the copy is the released one.

The Handbook compares this with a Git submodule, a monorepo, and a package: [shared files](https://github.com/dsprogramming/mobile-team-handbook/blob/v0.9.0/docs/process/shared-files.md).

## M6 — No server yet

The app builds the whole document of a plan, accepts it, and says on the completion screen that nothing was sent.
The document is real, so the tests prove today what a server will get later.

## M7 — The earlier demo is not carried over

Its questions and coefficients were written into the code, its decimals needed a compiler extension that MSVC does not have, and its view was built again after every action, which loses the keyboard focus.

## M8 — The core owns the whole session

One C++ type, `Session`, holds the flow, the answers, the position, the unfinished input, and the state of sending.
It takes actions and gives back a `Screen`, a plain value that says everything the window has to show.

On iOS this logic is a coordinator in the UI layer, with view models beside it, because UIKit owns the navigation stack there.
On the Mac nothing owns a stack but us, so the logic can move into the core, where Windows and Linux get it for free and every state is tested without a window.

- **Not a coordinator in Objective-C++:** late answers, repeated presses, and retries are the hardest part of the product, and they would be tested only through the UI.
- **Not a class for every screen in the core:** a set of objects that hold references to each other is harder to test and to reason about than one state and one value.
- **Price:** the whole screen value is made again after every action.
  It is a few hundred bytes, so this costs nothing a person can notice.

## M9 — The core does no input or output

The core never opens a file, waits, or starts a thread.
When it needs something, it returns an effect, such as "load a flow" or "send this document", and the app calls it back with the result.

- Tests need no fakes for files, clocks, or the network: they check the effect and call back with an answer, in any order.
- **Not interfaces with callbacks inside the core:** then the core would have to say on which thread they run.
- **Not coroutines or futures:** they add a runtime question on every platform and answer nothing here.

## M10 — Expected failures are values

A broken flow, a wrong number, and a plan that was not sent are ordinary events, so they are `std::expected` or a variant with a typed reason.
The core throws nothing of its own and calls the JSON library in the form that reports an error without an exception.
Running out of memory ends the app, as in most apps.
A broken promise inside the code, such as a missing step on the path, is an `assert`.

## M11 — An exact decimal of our own

`Decimal` keeps the digits as an array of numbers and the position of the point, without a limit on the length.
It can read, compare, multiply, round down, and write, and nothing else.

- **Not `double`:** `2.4 × 25 × 1.15` is 69, and binary fractions can give 68; [`exact-decimals.json`](../Specification/examples/plans/exact-decimals.json) proves it.
- **Not a scaled 64-bit integer:** the product of the built-in flow at six digits each does not fit.
- **Not `__int128`:** MSVC does not have it.
- **Not Boost.Multiprecision:** a large dependency for four operations.

## M12 — nlohmann/json

One header, release `v3.12.0`, kept in `ThirdParty/nlohmann` as a checked copy with its licence.
Only the two source files in `Core/src/json` use it, and none of its types appears in a public header.

Checked on 2026-12-26: broken JSON, broken UTF-8, text after the document, and a list nested 200 000 times are all reported or read without an exception or a crash.

- **Not our own parser:** it would need years of tests that the library already has.
- **Not Apple's `NSJSONSerialization`:** the core would not be portable, and the reading rules could not be tested on Linux.
- **Not a schema validator library:** the rules of tolerance in the contract are finer than valid or not valid, as [CORE.md](CORE.md#4-reading-a-flow) shows.
- **Price:** a slow header, about 950 KB. It is compiled in two files only.

## M13 — Xcode builds the app, CMake builds the core tests

`RouteReady.xcodeproj` compiles the core as a static library and the app on top of it, and nothing in it calls CMake.
`CMakeLists.txt` compiles the same core with its tests, on macOS and Linux, and later on Windows.

- A person with only Xcode can open the project and run the app.
- **Not CMake for everything:** a generated Xcode project makes signing, archives, previews of assets, and string catalogs harder.
- **Not Xcode for everything:** it does not exist on Linux and Windows.
- **Not Ninja:** a faster build tool for large projects; here the whole core compiles in seconds, and Unix Makefiles need no installation.
- **Price:** the core is described twice.
  Both descriptions take whole folders and not lists of files, so a new file needs no change in either.

## M14 — GoogleTest

It is the most widely known C++ test library, it has tests with parameters, which fit one test for each example of the contract, and it works with CTest and with sanitizers.
CMake takes an installed copy when there is one and otherwise downloads release `v1.18.0` by its exact commit, so CI needs no package manager.
GoogleTest is a tool for tests and never a part of the app.

- **Not XCTest for the core:** it does not run on Linux.
- **Not Conan or vcpkg:** a package manager for two libraries is more work than the libraries.

## M15 — The core has no texts

The core says `InputError::OutOfRange{5, 60}`, and the app says "Choose a number from 5 to 60."
Translation, artwork, and accessibility belong to the platform, and each has its own tools for them.
The texts of the flow pass through the core unchanged.

## M16 — Standard Mac controls with the RouteReady identity

Buttons, radio buttons, checkboxes, the text field, and the fonts are the system's.
The step pictures, the option icons, and the teal accent are the ones of RouteReady, so the product is recognizable.

The app must be able to take the full RouteReady look later at a low price, so three rules hold from the first screen:

1. A screen only shows what the core says; the look never depends on a rule and a rule never on the look.
2. Colours, fonts, and distances have one place, `Style`, whose values are the system's today.
3. A screen is built from our own components, such as `ChoiceList`, `StepButtons`, and `NumberField`, which have system controls inside today.

- **Not the full RouteReady look now:** custom drawn controls need their own focus, hover, pressed, and accessibility states, which is a stage of its own.

## M17 — One window, one step

The window shows one step with its buttons at the bottom, as Setup Assistant does.

- **Not a sidebar with all steps:** the path changes with the answers, so the list would change under the person's eyes.
- **Not one long form:** a condition would insert and remove questions in the middle of it.

## M18 — The menu bar is the second way to do everything

Tab reaches buttons and checkboxes on a Mac only when a system setting is on.
The menu named Step therefore has every action of the current screen, with a shortcut for each of the first nine options.
It also gives VoiceOver and the search in the Help menu every action for free.

## M19 — Artwork and UI fixtures are checked copies too

The asset catalog of the design system and the flows of the UI tests come from the iOS release `v0.1.0`, through the same `hb vendor`.
A tried copy of both takes a few seconds and passes the check.

- **Not files copied by hand:** nobody would know later which version they are.
- **Price:** the catalog also has colours that are not used before the RouteReady look; they are a few small files.

## M20 — CI on macOS and Linux

| Job | Machine | When |
|---|---|---|
| Core, GCC | `ubuntu-24.04` with GCC 14 | Every pull request and push |
| App and core, Xcode | `xcode-27`, Apple silicon | Every pull request and push |
| Core, Intel | `macos-26-intel` | Every push to `main` and every tag |

GCC finds what Clang accepts by accident, so the core is proved portable before a second client exists.
Windows joins when a Windows client starts.

## M21 — A signed and notarized disk image

A tag builds, signs with Developer ID, notarizes, and publishes a DMG on GitHub, so a downloaded app opens without a warning.
The keys live in a protected environment on GitHub; nobody else and no agent reads them.

- **Not the Mac App Store:** review and store pages bring nothing to a portfolio app; the app sandbox is on anyway, so this stays possible.
- **Not unsigned:** macOS blocks such a download, and a reviewer would have to change a security setting.

## M22 — Rules are checked by a script

`Scripts/check-structure.sh` fails when the core includes a platform header, the app includes a private header of the core or JSON, or an ID of the built-in flow appears in the code.
A rule that only a document knows is broken sooner or later.
The full list is in [ARCHITECTURE.md](ARCHITECTURE.md#9-rules-and-who-checks-them).

## M23 — One session instead of a view model for each screen

The architecture is a functional core with an imperative shell: `Session` takes an action and gives back a `Screen` value, and passive AppKit screens show it.

- **Not MVVM:** AppKit has no binding that fits C++ values, so every view model would need its own observers, and the rules between screens would still need a coordinator.
- **Not MVP:** a presenter for each screen holds a reference to its view, and the order of their calls becomes a thing to test.
- **Not the classic layers with a class for each use case and repository:** all actions here change one state, so those classes would only pass calls on.
- **Price:** `Session` can grow.
  Its parts, such as the path, the review, and the reader, are therefore types of their own, and `session.cpp` only connects them.

## M24 — A sanitized GoogleTest for sanitized tests

The `sanitize` preset builds GoogleTest through `FetchContent`, also when an installed copy exists, because the tests and the library must use the same sanitizers.
An installed GoogleTest is built without AddressSanitizer, and mixing it with sanitized libc++ containers reports a false container overflow in `GTestIsInitialized`.
This is the exception to [M14](#m14--googletest).

- **Not an installed copy:** Homebrew's GoogleTest gives that false report as soon as the test suite grows.
- **Not turning container checks off:** they stay part of the sanitizer run.

## M25 — The core is shared as a Git submodule

When the Windows or the Linux client starts, `Core` moves to a repository of its own, and every client takes it as a Git submodule fixed on a released tag.
Until then it stays here, because one client needs no second repository.
What moves and how versions work is in the [roadmap](ROADMAP.md#3-when-another-client-uses-the-core).

The contract stays a checked copy ([M5](#m5--the-contract-is-a-checked-copy)): it is a few data files that a client only reads.
The core is source code that is built, debugged, and often changed together with a client, and a submodule keeps its history and lets a fix be committed from the client's folder.

- **Not a checked copy of the core:** a fix made in a client would have to be carried back by hand, and the copies would drift apart.
- **Not all clients in one repository:** Windows and Linux clients would share the CI, the releases, and the history of the Mac app.
- **Not a package:** a C++ package manager is one more tool on every system, for a library that only our clients use.
- **Price:** a clone needs `--recurse-submodules`, CI has to fetch the submodule, and a change of the core takes two pull requests.
