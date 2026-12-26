# Roadmap

What comes after what, for this app and for the product around it.
The near work with its steps is in [PLAN.md](PLAN.md).

## 1. This app

| Stage | Result | Version |
|---|---|---|
| 1. The same app as on iOS | The whole flow, the estimate, Send plan with every reply, menu, keyboard, VoiceOver; signed and notarized | `0.1.0` |
| 2. A server | The flow comes from the backend, and a plan is stored there once, even after a retry | `0.2.0` |
| 3. The RouteReady look | The design system of iOS on the Mac; [what changes](DESIGN.md#9-the-routeready-look-later) | A minor version, before or after stage 2 |
| 4. Saved progress | A closed app goes on where it was | With the other platforms |
| 5. New types of steps | Pictures from the server, a city and a street, a point on a map, a camera | When the contract has them |

Stage 1 is blocks 1 to 5 of the plan.
Stages 2 and 3 do not depend on each other.

## 2. The whole product

The order was chosen by the owner in December 2026: one platform after another gets version 2 of the flow, and the others stay on their stable releases until then.

| # | Step | Repository | State on 2026-12-26 |
|---|---|---|---|
| 1 | The contract | [server-driven-app-contracts](https://github.com/dsprogramming/server-driven-app-contracts) | Released as `v1.0.0` |
| 2 | iOS | [swiftui-uikit-server-driven-onboarding-claude-code](https://github.com/dsprogramming/swiftui-uikit-server-driven-onboarding-claude-code) | Tagged `v0.1.0`; see its releases page |
| 3 | **macOS** | This one | Block 1 is next |
| 4 | Backend | Not made yet | Gives the flow, judges a plan, and stores it once |
| 5 | Android and the web | [Android](https://github.com/dsprogramming/kotlin-compose-server-driven-onboarding-maestro), [web](https://github.com/dsprogramming/typescript-server-driven-onboarding-playwright) | On version 1 of the flow |
| 6 | Appium for iOS and Android | [appium-mobile-multiplatform-e2e](https://github.com/dsprogramming/appium-mobile-multiplatform-e2e) | Tests the old stable releases |
| 7 | Windows and Linux on this core | Not made yet | An idea |

The scripts and the rules of work come from the [Mobile Team Handbook](https://github.com/dsprogramming/mobile-team-handbook), release `v0.9.0`.

## 3. When another client uses the core

Two ways are open, and the choice is made when a second client starts:

- the clients live in this repository beside `RouteReady`, and the core stays where it is;
- `Core` moves to a repository of its own, and every client takes a released copy, as it is done with the contract.

What has to be true today for both: the core compiles without this app, on another system, and with another compiler.
CI proves that from block 1.
