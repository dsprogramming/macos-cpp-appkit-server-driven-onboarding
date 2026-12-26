# Product

What RouteReady for macOS does, independent of how it is built.
The reference is the iOS app at tag [`v0.1.0`](https://github.com/dsprogramming/swiftui-uikit-server-driven-onboarding-claude-code/tree/v0.1.0); the Mac app has the same behavior and adds what a Mac needs.
How the behavior is proved is in [TESTING.md](TESTING.md), and how it looks is in [DESIGN.md](DESIGN.md).

## 1. The product in short

RouteReady is a short setup for independent couriers.
A courier answers a few questions about transport, equipment, area, and weekly hours, and gets an estimate of how many stops a week is realistic.

The app does not contain the questions.
It gets one document, the flow, with the questions, the texts, the order, the conditions, and the estimate, and it knows only five types of steps.
A new question therefore needs no new app.
The contract is described in [server-driven-app-contracts](https://github.com/dsprogramming/server-driven-app-contracts/tree/v1.0.0/docs), and this page does not repeat its fields.

## 2. The built-in flow

The flow that ships with the app has these steps.
They are content, so none of their names appears in the code.

| Step | Type | What it asks | Can continue when |
|---|---|---|---|
| Plan your delivery week | `info` | Nothing; three statements about the setup | Always |
| Choose your transport | `single_choice` | Bicycle, scooter, or car | One is selected |
| Check your equipment | `multi_choice` | Four items for a bicycle, three for a scooter, three for a car; one step for each transport, shown by its condition | Every item is confirmed |
| Choose a service area | `single_choice` | City center, residential, or mixed | One is selected |
| Set your weekly availability | `input` | Hours a week from 5 to 60, at most 2 digits after the point | Always; pressing Continue is what shows a mistake |
| Your delivery plan | `summary` | Nothing; the answers and the estimate | Always, except while the plan is sent |
| You're ready to deliver | Completion, not a step | Nothing | Plan another week starts again |

The estimate is `2.4 × hours × transport × area`, rounded down once at the end.
Twenty hours with a bicycle in the city center give `2.4 × 20 × 0.85 × 1.2 = 48.96`, which is shown as 48 stops.

## 3. The screens and their states

| Screen | States |
|---|---|
| Loading | One state: a spinner and a line of text |
| Step | Normal; with a message above the content after a rejected answer or a changed flow |
| Input | Empty; filled; with an error under the field, which goes away at the next change of the text |
| Summary | Ready; sending; not sent, with Try again |
| Completion | One state |
| Update required | One state, with Try again, which loads the flow once more |

### What happens after Send plan

```mermaid
stateDiagram-v2
    [*] --> Ready
    Ready --> Sending: Send plan
    Sending --> Completion: accepted
    Sending --> NotSent: failed
    NotSent --> Sending: Try again, with the same ID
    Sending --> Step: Back or Start over cancels the sending
    Sending --> RejectedStep: rejected, opens that step with a message
    Sending --> Loading: the flow is out of date
    Loading --> FirstOpenQuestion: the answers that still fit are kept
    Completion --> FirstStep: plan another week, with no answers
```

There is no server yet, so the app builds the document of the plan, sends it nowhere, and accepts it.
The completion screen says so, and [ARCHITECTURE.md](ARCHITECTURE.md#8-when-there-is-a-server) says what changes when a server exists.

## 4. Behaviors

The IDs are the ones of the iOS app, so the same row means the same thing on every platform.
A behavior that changes keeps its ID, and a retired ID is not used again.

| ID | Behavior |
|---|---|
| B1 | A loading screen shows at once, and the loaded flow then starts at its first step |
| B2 | The flow decides the questions, the texts, and the order, and the app adds no rule about a particular one |
| B3 | An optional step the app cannot show is left out, and a required one asks for an update with Try again |
| B4 | A flow of another version, or one that cannot be loaded or read, is replaced by the built-in one as a whole |
| B5 | An unknown picture or icon never stops a step: the picture is left out, and a row gets a general icon |
| B6 | A choice of one offers Continue only once something is selected |
| B7 | A choice of several offers Continue once as many options are selected as the flow asks for, which can be none |
| B8 | What was confirmed for one transport is there again after changing to another and back; the change button returns to the choice in the first condition, whatever is between |
| B9 | A typed number accepts a point or a comma, and must follow the limits and the precision of its step |
| B10 | The estimate multiplies exact decimals and is rounded down once |
| B11 | Back goes to the previous step on the path and keeps every answer; Start over is such a move to the first step |
| B12 | A repeated action, or one from a screen the person has left, changes nothing |
| B13 | An accepted plan replaces everything with the completion screen, which states the estimate and offers no way back |
| B14 | Planning another week starts at the first step with no answers, once for each press |
| B15 | Content that does not fit scrolls, and the buttons stay in place and within reach |
| B16 | The summary has a row for every answered step on the path, in the words of the flow, and the unit is singular for exactly one |
| B17 | The window always shows the current step, and a change of the step replaces the screen once |
| B18 | Only a debug build lets the launch environment replace the flow, and the replacement goes through the same rules |
| B19 | Every screen passes the system accessibility audit, and VoiceOver can finish the flow |
| B20 | Every colour pair keeps the contrast [DESIGN.md](DESIGN.md#7-accessibility) asks for, in light and dark |
| B21 | A window that changes size keeps the step, the answers, the text being typed, and the keyboard focus |
| B22 | A step whose condition is not met is skipped, Back returns to the step before it, and a changed answer works out the path again |
| B23 | A flow is read as the contract says: every example gives its expected steps, skipped steps, or error |
| B24 | A plan becomes exactly the document of the contract |
| B25 | The summary stays while the plan is sent and offers no second press; Back and Start over cancel the sending, and a late answer changes nothing |
| B26 | A plan that did not arrive leaves the summary with every answer, a message, and Try again; a retry repeats the ID, and a changed answer or the next week makes a new one |
| B27 | A rejected answer opens its step with a message, which goes away when the answer changes |
| B28 | After an answer that the flow is out of date, the app loads the current one, keeps the answers that still fit, and opens the first question without one, or the summary |
| B29 | Only a debug build lets the launch environment decide the answers to a plan |

### Only on the Mac

| ID | Behavior |
|---|---|
| MB1 | The whole flow can be finished with the keyboard alone, whatever the system setting for keyboard navigation is |
| MB2 | Every action of the current screen is in the menu bar, and an action that is not possible now is disabled there |
| MB3 | A screen is updated in place: selecting an option or showing an error moves neither the keyboard focus nor VoiceOver |
| MB4 | The window remembers its size and place between launches; the answers are not remembered |
| MB5 | Closing the window quits the app |

## 5. Texts that belong to the app

Everything else on the screen comes from the flow and is shown as it is.
The texts are English and live in one string catalog, `RouteReady/Resources/Localizable.xcstrings`.

| Where | Text |
|---|---|
| Loading | Preparing your setup… |
| Main button of a step | Continue, unless the flow names a button for an `info` step |
| Main button of the summary | Send plan; Sending…; Try again |
| Second button of the summary | Start over |
| Back button | Back |
| Completion, when the flow names no button | Plan again |
| Completion note | This is a demo: the plan was not sent anywhere or stored. A new plan starts with empty answers. |
| Plan not sent | The plan was not sent. Your answers are still here, so you can try again. |
| Rejected answer | This answer was not accepted. Change it, then send the plan again. |
| Changed flow | The questions have changed. Check your answers before you send the plan. |
| Update title | Update RouteReady |
| Update text | The setup has a new step that this version of the app cannot show. Install the latest version, then try again. |
| Empty number | Enter a number. |
| Not a number | Use digits only, such as 20 or 12.5. |
| Outside the limits | Choose a number from 5 to 60. The two numbers come from the flow |
| Too many digits, whole numbers only | Use a whole number. |
| Too many digits, one allowed | Use at most 1 digit after the point. |
| Too many digits, more allowed | Use at most 2 digits after the point. The number comes from the flow |
| Answer to a choice of several | 4 of 4 |

The menu texts are in [DESIGN.md](DESIGN.md#5-menu-and-keyboard).

## 6. Assumptions

| # | Assumption |
|---|---|
| P1 | Weekly availability means time spent accepting and completing deliveries, not all the time logged in |
| P2 | A stop is one completed pickup or drop-off, and it is used only for planning |
| P3 | The built-in flow asks to confirm every equipment item |
| P4 | The service area is where most of the week is spent |
| P5 | The estimate informs; it promises neither orders nor earnings |

## 7. Outside the first release

There is no account, network, saved progress, map, location, analytics, or second language.
Each of these has a condition under which it starts, in [PLAN.md](PLAN.md#5-deferred).
