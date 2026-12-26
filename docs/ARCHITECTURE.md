# Architecture

How RouteReady for macOS is put together: the two parts, what may pass between them, and what happens from a click to a new screen.
The reasons are in [DECISIONS.md](DECISIONS.md), and the inside of the core is in [CORE.md](CORE.md).
This is the design the code follows; [PLAN.md](PLAN.md) says which parts of it exist.

## 1. The idea

The core decides, and the app shows.
This is a functional core with an imperative shell and a one-way flow of data: an action goes in, and a new `Screen` value comes out.
The screens are as simple as they can be; there is no view model or presenter for each of them, because `Session` does that work for all.
[CODE.md](CODE.md#1-the-architecture-in-familiar-words) compares this with MVVM and its usual parts.

```mermaid
flowchart LR
    person((Person)) -->|click, key, menu| app
    subgraph app [App: Objective-C++ and AppKit]
        views[Screens] --> controller[OnboardingController]
        controller --> views
        controller --> services[FlowSource, PlanSender]
        services --> controller
    end
    subgraph core [Core: portable C++23]
        session[Session] --> reader[Flow reader]
        session --> rules[Path, answers, estimate]
        session --> writer[Plan writer]
    end
    controller -->|Action| session
    session -->|Screen and effects| controller
```

- **The core** is one object, `Session`, that changes only when it is asked to.
  It has no thread, file, clock, or window.
- **The app** turns the `Screen` value into AppKit views, and does the work the core asks for.

## 2. Folders and targets

```text
.
├── Core/
│   ├── include/routeready/    public headers, the only ones the app can include
│   ├── src/                   domain, json, and session
│   └── tests/                 GoogleTest
├── RouteReady/                the app: App, Flow, Screens, Components, Style, Services, Text
├── RouteReadyTests/           XCTest for the app layer
├── RouteReadyUITests/         XCUITest and its flows
├── Specification/             checked copy of the contract
├── ThirdParty/nlohmann/       checked copy of the JSON library
├── Scripts/                   commands of this project, and the Handbook scripts
├── CMakeLists.txt             the core and its tests, for every platform
└── RouteReady.xcodeproj       the core, the app, and its tests, for macOS
```

Every file with its name and its job is in [CODE.md](CODE.md#2-layers-of-the-core).

| Target | Built by | Depends on | Must not contain |
|---|---|---|---|
| `RouteReadyCore`, a static library | Xcode and CMake | The C++ library, `ThirdParty/nlohmann` | Objective-C, AppKit, Foundation, files, threads, texts for people |
| `RouteReady`, the app | Xcode | `RouteReadyCore`, Cocoa | Product rules, JSON, names of steps |
| `RouteReadyCoreTests` | CMake | `RouteReadyCore`, GoogleTest | Anything of macOS |
| `RouteReadyTests` | Xcode | The app | Rules already proved in the core |
| `RouteReadyUITests` | Xcode | Nothing but identifiers | Texts of the app, except those a test sets itself |

The app target has `Core/include` in its search paths and nothing else of the core, so a private header or the JSON library cannot be included even by mistake.

## 3. The boundary

Everything that crosses it is a value.

| Direction | What | Type |
|---|---|---|
| App to core | What the person did | `Action`, with the `ScreenId` it was made on |
| App to core | A flow arrived or could not be loaded | `Session::flow_loaded` |
| App to core | A plan was answered | `Session::plan_answered` |
| Core to app | What to show | `Screen` |
| Core to app | What to do | `Effect` |

Rules of the boundary:

1. No pointer, reference, or view into the core is kept by an Objective-C object after the call; it copies the value.
2. Text is UTF-8 in `std::string` and becomes `NSString` in one helper.
   The core reads only valid UTF-8, so the conversion cannot fail for a text of a flow.
3. No exception crosses in either direction.
4. The core is used from the main thread only.
   `OnboardingController` checks this with `NSAssert` in a debug build, and the services come back to the main queue before they call it.
5. A number for a person crosses as `Decimal` or `std::uint64_t`, never as `double`.

## 4. From a click to a new screen

```mermaid
sequenceDiagram
    participant V as ChoiceViewController
    participant C as OnboardingController
    participant S as Session
    V->>C: perform(SelectOption)
    C->>S: perform(screen ID, SelectOption)
    S-->>C: effects, here none
    C->>S: screen()
    C->>V: the same ID: update in place
    V->>C: perform(Continue)
    C->>S: perform(screen ID, Continue)
    C->>S: screen()
    C->>C: another ID: ask ScreenFactory for a view controller and replace the old one
```

`OnboardingController` has one method that every event goes through:

1. call the session with the ID that belongs to the event;
2. carry out the effects;
3. read `screen()`;
4. give it to `OnboardingWindowController`, which updates the view controller when the `ScreenId` is the same and replaces it when it is another one;
5. update the menu.

The ID of a screen is taken when the screen is shown and not when the button is pressed.
A handler that asked the session for the present ID at the moment of the press would make every late press look right, and the ID would protect from nothing.
The code of this controller is in [CODE.md](CODE.md#the-controller-between-the-core-and-the-screens).

A screen is therefore never built again while the person is on it, which keeps the focus and VoiceOver in place (MB3).

A view controller has no state of its own that matters.
It gets a value, shows it, and reports actions.
The one exception is the text field, which the system edits; the controller sends every change to the core and writes to the field only when the text differs, so the cursor does not jump.

## 5. The session

`Session` is a state machine.

| State | Screen | Leaves it on |
|---|---|---|
| Loading | Loading | `flow_loaded` with the ID of this load |
| Update required | Update | Try again |
| On a step | Step | Continue, Back, Start over, the change button |
| Sending, on the summary | Step with `sending` | `plan_answered` with the ID of this sending, Back, Start over |
| Completed | Completion | Plan another week |

Three kinds of IDs make late events harmless.
Each is a type of its own, so one cannot be passed for another.

| ID | Made | Protects from |
|---|---|---|
| `ScreenId` | Every time another screen is shown | A second press, or a press on a screen that has just been left (B12) |
| `LoadId` | Every load | A flow that arrives after another load has started |
| `SendId` | Every sending | An answer that arrives after Back, Start over, or a second sending (B25) |

An event with an old ID returns no effects and changes nothing.

The full table of transitions is in [CORE.md](CORE.md#7-session).

### Where each piece of state lives

| What | Owner | Lives until |
|---|---|---|
| The flow, the answers, and the position on the path | `Progress`, inside `Session` | The app quits; plan another week clears the answers and the position |
| The selection or the text that is not confirmed yet, and its error | `Session`, as the draft of the current step | Continue makes it an answer; leaving the step drops it |
| The message above the content | `Session` | The answer changes, the plan is sent, or the step is left |
| Whether a plan is being sent, and its `SendId` | `Session` | The reply, Back, or Start over |
| The ID and the document of a plan that was not accepted | `Session` | The plan is accepted, or its content changes |
| What the window shows | `Screen`, made again by `Session` after every event | The next event |
| Focus, scroll position, and the cursor in the text field | AppKit views | The screen is replaced |
| Size and place of the window | AppKit, in the user defaults | Always; it is the only thing written to the disk |

Screens pass nothing to each other: a screen reports an action, and the next screen is made from the `Session` alone.

## 6. Effects

| Effect | What the app does | How it answers |
|---|---|---|
| `LoadFlow{id}` | Asks `FlowSource` for the bytes of a flow | `flow_loaded(id, text or LoadFailure)` |
| `SendPlan{id, document}` | Gives the JSON text to `PlanSender` | `plan_answered(id, reply)` |
| `CancelSending{id}` | Stops the sending when that is possible | Nothing; a late answer is ignored anyway |
| `Report{diagnostic}` | Writes a line to the system log | Nothing |

`FlowSource` and `PlanSender` are Objective-C protocols whose methods answer through a completion block; `PlanSender` also has `cancelSending`, because only one plan is sent at a time.
An answer always comes on the main queue and never before the method returns, so the controller cannot be entered again in the middle of its own work.

| Protocol | Release build | Debug build |
|---|---|---|
| `FlowSource` | `BundledFlowSource` reads `built-in-flow.json` from the app | `EnvironmentFlowSource`, when `ROUTEREADY_RESOURCE_FLOW` is set |
| `PlanSender` | `DevicePlanSender` accepts every plan | `EnvironmentPlanSender`, when `ROUTEREADY_PLAN_RESULTS` is set |

The debug versions are compiled only with `DEBUG`, so a launch setting can never change a release (B18, B29).
[TESTING.md](TESTING.md#5-ui-tests) has the format of the two variables.

## 7. When something goes wrong

| What | Who notices | What the person sees |
|---|---|---|
| The flow cannot be loaded or read | The app says that no bytes came; the core judges the bytes | The built-in flow; the reason is in the log |
| A required step is unknown | Core | The request to update, with Try again |
| The built-in flow itself cannot be read | Core, at the start | The app stops with a message in the log; a test proves that the shipped file is good |
| A plan was not sent | App, then core | The summary with a message and Try again |
| An action that is not possible now | Core | Nothing; the button was disabled anyway |
| A picture or an icon is unknown | Core | The step without it, or with a general icon; the name is in the log |

The log uses `os_log` with the subsystem `io.routeready.desktop`.
It names steps, pictures, and reasons, and never an answer or a typed text.

## 8. When there is a server

Two classes are added, a `FlowSource` and a `PlanSender` that use `NSURLSession`, and the entitlement for outgoing connections.
The mapping of HTTP answers to `PlanReply` belongs to the sender, because the contract leaves addresses and status codes to the backend.
The core, the screens, and their tests stay as they are.

## 9. Rules and who checks them

| # | Rule | Checked by |
|---|---|---|
| R1 | The core includes only the C++ library, its own headers, and the JSON library | `check-structure.sh`, and the Linux build |
| R2 | JSON is included only in `Core/src/json`; `domain` includes nothing of the other layers, and `json` nothing of `session` | `check-structure.sh` |
| R3 | The app includes only `<routeready/…>` of the core | The search paths of the target, and `check-structure.sh` |
| R4 | No step or option ID of the built-in flow appears in `Core/include`, `Core/src`, or `RouteReady` | `check-structure.sh`, which reads the IDs from the built-in flow |
| R5 | No `float` or `double` in the core | `check-structure.sh` |
| R6 | Colours, fonts, and distances of a screen come from `Style` | `check-structure.sh` looks for `NSColor`, `NSFont`, and raw constants of constraints in `Screens` |
| R7 | A warning is an error, on both compilers | The two builds |
| R8 | Memory and undefined behavior are clean | The tests with sanitizers |
| R9 | `Specification`, `Artwork.xcassets`, the UI flows, and `ThirdParty` are unchanged copies | `hb vendor`, and `hb vendor --check` in CI |
| R10 | The app target has no rules of the product | Review, with the table in [CODE.md](CODE.md#what-the-screen-may-decide) |
| R11 | Debug sources and senders are not in a release build | A step of the release script looks for the names of the variables in the binary |

A name of an option can also be an ordinary word, such as "car" as the name of an icon.
Names of icons and pictures are part of the contract's vocabulary and not of a flow, so R4 allows them in the one file that lists the vocabulary.

## 10. Privacy and security

- The app is sandboxed, has the hardened runtime, and asks for no entitlement beyond the sandbox.
  It cannot open a file of the person, because it never needs one.
- Answers live in memory only and are gone when the app quits.
- A flow is input from outside, even when it comes from the bundle: the reader checks every field, and the tests feed it damaged documents under sanitizers.
- Secrets for signing exist only on GitHub, as [DELIVERY.md](DELIVERY.md#4-secrets) says.
