# Code guide

Where every piece of code goes, what it is called, and how it is written.
It is meant for a developer who joins the project: with this page and the step from [PLAN.md](PLAN.md), nobody has to guess a folder or a name.
The reasons are in [DECISIONS.md](DECISIONS.md), and the rules between the parts are in [ARCHITECTURE.md](ARCHITECTURE.md).

The files are planned names, so [PLAN.md](PLAN.md#1-now) says which of them exist.
A name that turns out wrong is changed here in the same commit; a new layer or folder needs a decision first.

## 1. The architecture in familiar words

It is a **functional core with an imperative shell** and a **one-way flow of data**: an action goes in, a new screen value comes out.
People who know MVI, Redux, or the Elm architecture will recognize it; people who know MVVM will find its parts under these names:

| Familiar name | Here | Difference |
|---|---|---|
| Domain model | `Core/…/domain`: `Flow`, `Step`, `Answer`, `Decimal` | None |
| Use case | A function of `Session`: `start`, `perform`, `flow_loaded`, `plan_answered` | One object, because all of them change one state |
| View model or presenter | `Session` with the value `Screen` | One for the whole flow and not one for each screen; it is in C++ and has no observation |
| View | `Screens` and `Components` | Passive: it shows a value and reports an action |
| Coordinator | `Session` decides which screen is next; `OnboardingWindowController` puts it on the window | The decision and the drawing are apart |
| Repository | `FlowSource` gets the bytes; `Session` chooses between them and the built-in flow | The choice is a rule, so it is in the core |
| Data transfer object, mapper | `Core/src/json`: `flow_reader`, `plan_writer` | JSON becomes a domain type directly |
| Dependency container | `AppComposition`, one function that makes the objects | Written by hand |

**There is no view model, presenter, or use case class to add.**
A new rule goes into the core, and a new look goes into a component.

### What the screen may decide

| The core decides | The app decides |
|---|---|
| Which screen is shown, and with which texts of the flow | The words of the app for a typed value |
| Which option is selected, and whether Continue is possible | Colours, fonts, distances, movement |
| Whether a number is right, and what is wrong with it | Where the keyboard focus goes |
| What is sent, and what an answer means | Whether a picture fits into the window |

A test for a doubtful case: if Windows would need the same line, it belongs to the core.

## 2. Layers of the core

```mermaid
flowchart TD
    session[session: what happens now] --> json[json: the format]
    session --> domain[domain: what is true]
    json --> domain
```

`domain` depends on nothing, `json` only on `domain`, and `session` on both.
`Scripts/check-structure.sh` checks the includes.

```text
Core/
├── include/routeready/          what the app may include
│   ├── overloaded.h             the helper for std::visit
│   ├── domain/
│   │   ├── decimal.h            Decimal
│   │   ├── ids.h                StepId, OptionId
│   │   ├── artwork.h            Icon, Picture
│   │   ├── flow.h               Flow, Step, StepDraft, the content of each type, Estimate, FlowError, SkippedStep, UnknownArtwork
│   │   ├── answers.h            Answer, Answers
│   │   └── input.h              InputError, problem_with, parse_input
│   └── session/
│       ├── ids.h                ScreenId, LoadId, SendId
│       ├── review.h             Review
│       ├── screen.h             Screen and its bodies
│       ├── action.h             Action
│       ├── effect.h             Effect, PlanReply, LoadFailure, Diagnostic
│       └── session.h            Session
├── src/
│   ├── domain/
│   │   ├── decimal.cpp
│   │   ├── ids.cpp
│   │   ├── text.h, .cpp         white space, the one list of it
│   │   ├── artwork.cpp          the only file that lists the names of icons and pictures
│   │   ├── flow.cpp             the rules between the steps
│   │   ├── input.cpp
│   │   ├── estimate.h, .cpp     the multiplication
│   │   └── progress.h, .cpp     the path and the position on it
│   ├── json/
│   │   ├── json.h               the only include of nlohmann/json, with its warnings switched off
│   │   ├── names.h              the words of the contract that both files below use, such as "single_choice"
│   │   ├── flow_reader.h, .cpp  text to Flow
│   │   └── plan_writer.h, .cpp  answers to text
│   └── session/
│       ├── review.cpp
│       └── session.cpp
└── tests/
    ├── core_test.cpp            the trivial test of the build
    ├── domain/                  artwork_test, decimal_test, flow_types_test, ids_test, input_test, progress_test, text_test
    ├── json/                    flow_examples_test, flow_reader_test, flow_damage_test, plan_examples_test
    ├── session/                 review_test, session_test, session_stale_test
    └── support/                 example_files.h, .cpp: finds and reads the examples
```

## 3. The app

```text
RouteReady/
├── App/
│   ├── main.mm
│   ├── AppDelegate              starts the app, and nothing else
│   ├── AppComposition           makes the session, the services, and the controllers
│   └── MainMenu                 the menus that never change
├── Flow/
│   ├── OnboardingController     owns the Session, carries out its effects
│   ├── OnboardingWindowController  owns the window, updates or replaces its screen
│   ├── ScreenFactory            a Screen value to a new view controller
│   └── StepMenu                 the menu Step, from the same Screen value
├── Screens/
│   ├── ScreenViewController.h   the protocol all of them follow
│   ├── LoadingViewController, UpdateViewController
│   ├── InfoViewController, ChoiceViewController, InputViewController, SummaryViewController
│   └── CompletionViewController
├── Components/
│   ├── StepLayoutView           title, text, picture, scrolling content, button bar
│   ├── StepButtons              Back, the main button, the second action
│   ├── ChoiceList               radio buttons or checkboxes with icons
│   ├── NumberField              label, text field, unit, error
│   ├── PointList                the statements of an info step
│   ├── AnswerList               the rows of a review
│   ├── EstimateView             the large number with its caption
│   └── MessageView              a message with the warning symbol
├── Style/
│   ├── Style                    colours, fonts, distances
│   └── Artwork                  Icon and Picture to NSImage
├── Services/
│   ├── FlowSource.h, PlanSender.h             the protocols
│   ├── BundledFlowSource, DevicePlanSender    the release versions
│   ├── EnvironmentFlowSource, EnvironmentPlanSender    debug only
│   └── DiagnosticLog            Diagnostic to os_log
├── Text/
│   ├── Words                    typed values of the core to texts of the app
│   └── StringConversion         std::string to NSString and back
├── Resources/Localizable.xcstrings
├── Artwork.xcassets             checked copy
└── Assets.xcassets              app icon, accent colour
```

A name without an ending is a pair of `.h` and `.mm`.
The arrows go down only: `App` → `Flow` → `Screens` → `Components` → `Style`; `Text` may be used by all of them, and `Services` only by `App` and `Flow`.

```text
RouteReadyTests/       WordsTests, ArtworkTests, StyleContrastTests, StepMenuTests, ScreenUpdateTests, EnvironmentServicesTests
RouteReadyUITests/     Scenarios, Steps, Pages, Fixtures (checked copy)
```

## 4. A screen, as a pattern

Every view controller has these parts and no others.

```objc
/// Shows one Screen value and reports what the person did.
@protocol ScreenViewController <NSObject>
/// Called at first and after every change, always with the same kind of screen.
- (void)showScreen:(const routeready::Screen &)screen;
@end

using ActionHandler = void (^)(routeready::Action action);
```

```objc
@interface ChoiceViewController : NSViewController <ScreenViewController>
- (instancetype)initWithActionHandler:(ActionHandler)perform;
@end

@implementation ChoiceViewController {
    ActionHandler _perform;
    StepLayoutView *_layout;
    ChoiceList *_choices;
}

- (void)showScreen:(const routeready::Screen &)screen {
    const auto &step = std::get<routeready::StepScreen>(screen);
    const auto &body = std::get<routeready::ChoiceBody>(step.body);
    [_layout showStep:step];
    [_choices showRows:body.rows several:body.several];
}
@end
```

- It keeps no copy of the value and asks no question about the product.
- Its handler already knows the `ScreenId` of the screen it was made for, so a screen neither sees nor chooses an ID.
- Its views are made once, in `loadView`, and only change afterwards.

### The controller between the core and the screens

`OnboardingController` is the only object that talks to `Session`.
The services answer it later, on the main queue:

```objc
@protocol FlowSource <NSObject>
/// Gives the bytes of a flow, or nil when there are none; always on the main queue and after this method has returned.
- (void)loadFlowWithCompletion:(void (^)(NSData *_Nullable flow))completion;
@end
@protocol PlanSender <NSObject>
/// Sends one document; the answer comes on the main queue and after this method has returned.
- (void)sendPlan:(NSData *)document completion:(void (^)(routeready::PlanReply reply))completion;
/// Stops the sending that is going on; its answer may still come and is ignored by the core.
- (void)cancelSending;
@end
```

This is the whole controller without its initializer.

```objc
@implementation OnboardingController {
    std::unique_ptr<routeready::Session> _session;
    id<FlowSource> _flowSource;
    id<PlanSender> _planSender;
    OnboardingWindowController *_window;
    StepMenu *_stepMenu;
    DiagnosticLog *_log;
}

- (void)start {
    [self finishWithEffects:_session->start()];
}

/// The handler belongs to one screen: it keeps the ID the screen had when it was shown.
- (ActionHandler)handlerForScreen:(routeready::ScreenId)screenId {
    __weak OnboardingController *weakSelf = self;
    return ^(routeready::Action action) {
        OnboardingController *controller = weakSelf;
        if (controller == nil) return;
        [controller finishWithEffects:controller->_session->perform(screenId, action)];
    };
}

/// Every event ends here: first the work, then the picture.
- (void)finishWithEffects:(const routeready::Effects &)effects {
    NSAssert(NSThread.isMainThread, @"The core is used from the main thread only.");
    for (const auto &effect : effects) {
        std::visit(routeready::Overloaded{
            [&](const routeready::LoadFlow &load) { [self loadFlow:load.id]; },
            [&](const routeready::SendPlan &plan) { [self sendPlan:plan]; },
            [&](const routeready::CancelSending &) { [_planSender cancelSending]; },
            [&](const routeready::Report &report) { [_log write:report.diagnostic]; },
        }, effect);
    }
    const auto &screen = _session->screen();
    ActionHandler perform = [self handlerForScreen:routeready::id_of(screen)];
    [_window showScreen:screen perform:perform];
    [_stepMenu showScreen:screen perform:perform];
}

- (void)loadFlow:(routeready::LoadId)loadId {
    __weak OnboardingController *weakSelf = self;
    [_flowSource loadFlowWithCompletion:^(NSData *data) {
        OnboardingController *controller = weakSelf;
        if (controller == nil) return;
        std::expected<std::string, routeready::LoadFailure> flow = std::unexpected(routeready::LoadFailure{});
        if (data != nil) flow = std::string(static_cast<const char *>(data.bytes), data.length);
        [controller finishWithEffects:controller->_session->flow_loaded(loadId, flow)];
    }];
}

- (void)sendPlan:(const routeready::SendPlan &)plan {
    const auto sendId = plan.id;
    __weak OnboardingController *weakSelf = self;
    NSData *document = [NSData dataWithBytes:plan.document.data() length:plan.document.size()];
    [_planSender sendPlan:document completion:^(routeready::PlanReply reply) {
        OnboardingController *controller = weakSelf;
        if (controller == nil) return;
        [controller finishWithEffects:controller->_session->plan_answered(sendId, reply)];
    }];
}
@end
```

- A handler, a load, and a sending each keep the ID they were started with, so the core can tell an old event from a new one.
- `OnboardingWindowController` compares the `ScreenId` with the one it shows: the same means `showScreen:`, and another one means a new view controller from `ScreenFactory`.
- `Session` has no empty state, so the controller holds it in a `std::unique_ptr`, which can wait for the initializer.

### A value of the core as a text

```objc
NSString *words(const routeready::InputError &error) {
    return std::visit(routeready::Overloaded{
        [](const routeready::Empty &) { return NSLocalizedString(@"Enter a number.", nil); },
        [](const routeready::NotANumber &) { return NSLocalizedString(@"Use digits only, such as 20 or 12.5.", nil); },
        …
    }, error);
}
```

A new kind of error does not compile until it has its words.

## 5. How Objective-C++ is written here

C++ inside the core follows [CORE.md](CORE.md#2-style-of-the-code).

- Classes have no prefix, because this is an app and not a library.
- Headers have `NS_ASSUME_NONNULL_BEGIN`; every collection says what it contains.
- ARC owns Objective-C objects, and `std::unique_ptr` or a value owns C++ objects; `new`, `delete`, and `malloc` do not appear.
- C++ objects are private instance variables in the `.mm` file and never properties.
- A block that is kept uses `self` weakly.
- C++ values inside a method, AppKit objects at its edge: a text becomes `NSString` in the line that gives it to a view.
- Views are laid out in code with Auto Layout: `NSStackView` for rows and columns, anchors for the rest; there is no storyboard and no xib.
- A designated initializer takes everything the object needs; the others are `NS_UNAVAILABLE`.
- A comment says why; a name says what.
- A file that grows over about 300 lines probably has two jobs.

## 6. Usual changes

| I want to | Where |
|---|---|
| Change a colour, a font, or a distance | `Style` |
| Change how options look | `ChoiceList` |
| Change a text of the app | `Localizable.xcstrings`, and `Words` when the value is new |
| Add an icon or a picture | The contract, then the iOS design system, then `artwork.cpp` and `Artwork` |
| Add a rule | A test in the layer of the core it belongs to, then the code |
| Add a type of step | The contract with examples; the content in `flow.h`; the shape in `flow_reader`; the rules in `flow.cpp`; a body in `screen.h`; `session.cpp`; a view controller and a line in `ScreenFactory` |
| Get the flow from a server | A new `FlowSource` in `Services`, chosen in `AppComposition` |

After a new alternative of a variant, the compiler names every place that has to know it.

## 7. Before asking for a review

- [ ] The rule has its test in the core, and the test failed before the code.
- [ ] No view controller compares, counts, or checks an answer.
- [ ] No colour, font, or number of points in `Screens`.
- [ ] A failure is a value with a name, not a `bool` or an empty text.
- [ ] Every new name says its job without a comment; none ends with Manager, Helper, or Utils.
- [ ] Nothing was added for a need that does not exist yet.
- [ ] The list [for every change](PLAN.md#4-done-for-every-change) is complete.
