# Design

How the Mac app looks and how it is used.
The controls are the system's; the pictures, the icons, and the accent are the ones of RouteReady ([M16](DECISIONS.md#m16--standard-mac-controls-with-the-routeready-identity)).
Numbers here are the starting values; a value that is changed after looking at the running app is changed here too.

## 1. The window

```text
┌──────────────────────────────────────────────────────────────┐
│ ● ● ●                     RouteReady                         │
├──────────────────────────────────────────────────────────────┤
│                      ┌────────────────┐                      │
│                      │    picture     │                      │
│                      └────────────────┘                      │
│                   Choose your transport                      │
│       Select the option you expect to use for most           │
│                        deliveries.                           │
│                                                              │
│                 ( ) [icon] Bicycle                           │
│                 ( ) [icon] Scooter                           │
│                 (•) [icon] Car                               │
│                                                              │
├──────────────────────────────────────────────────────────────┤
│ [ Change transport ]                  [ Back ]  [ Continue ] │
└──────────────────────────────────────────────────────────────┘
```

| Part | Rule |
|---|---|
| Window | 720 × 640 at the first launch, at least 480 × 480; size and place are remembered |
| Title bar | The name of the app; the title of the step is in the content |
| Content | One column in the middle, at most 520 wide, 24 from the edges |
| Content that does not fit | Scrolls; the buttons stay |
| Button bar | 20 from the edges, a thin line above it while the content is scrolled under it |
| Right side of the bar | Back, then the main button |
| Left side of the bar | The second action of the screen: the change button of a step, or Start over |
| Back on the first step | Absent, not disabled |

Only one window exists, so there is no New Window and no tabs.

## 2. The screens

| Screen | Picture | Content | Main button |
|---|---|---|---|
| Loading | None | Spinner and a line of text in the middle | None |
| `info` | Yes | Points: icon and text in a row | The flow's text, or Continue |
| `single_choice` | Yes | Radio buttons with icons | Continue, disabled until one is selected |
| `multi_choice` | Yes | Checkboxes with icons | Continue, disabled until enough are selected |
| `input` | Yes | Label, text field 160 wide, unit after it, and the error under it | Continue, always enabled |
| `summary` | None | The estimate, a line, the answers in rows, and the note | Send plan, Sending…, or Try again |
| Completion | Yes | The estimate, the answers without counts, and the note | The flow's text, or Plan again |
| Update required | None | Title and text | Try again |

- A message of the summary or of a rejected step stands above the content, with the system's warning symbol.
- While a plan is sent, the main button is disabled and a small spinner stands beside it.
- An answer row has the icon and the label at the start and the value at the end, and becomes two lines when it does not fit.
- The estimate is the largest text of the window.

## 3. Pictures and icons

The flow names a theme, and the app has the artwork.

| Name in the flow | Image in `Artwork.xcassets/Illustrations` |
|---|---|
| `welcome` | `welcome` |
| `parcel` | `parcel` |
| `town` | `service-area` |
| `clock` | `availability` |
| `ready` | `ready` |

- A picture is 160 high, keeps its shape, and has a corner radius of 12 when it has a background of its own.
- It is shown only when the title, the text, the content, and the picture fit into the window without scrolling; otherwise it is left out.
  This is worked out from the size of the window and the measured content, and never from what was shown before, so a picture cannot flicker while the window is resized.
- Icons are 20 × 20 template images in the colour `icon`; a row whose icon is absent gets a filled circle of 6 in the same place, so the titles stay in line.
- A picture and an icon are decoration, and VoiceOver does not mention them.

The artwork is a copy of the iOS design system, and a picture that is missing is added there first.

## 4. Style

`Style` is the only place with these values.

| Token | Value today | In the RouteReady look later |
|---|---|---|
| `screenBackground` | `NSColor.windowBackgroundColor` | `background` |
| `textPrimary` | `NSColor.labelColor` | `textPrimary` |
| `textSecondary` | `NSColor.secondaryLabelColor` | `textSecondary` |
| `error` | `NSColor.systemRedColor` for the symbol, `labelColor` for the words | `icon` |
| `accent` | `AccentColor` in `Assets.xcassets`: light `#0B6E69`, dark `#12807A` | `buttonPrimary` |
| `icon` | Light `#0B6E69`, dark `#7FDCCB`, the token `accent` of the iOS catalog | `icon` |
| `title` | `NSFontTextStyleTitle1`, bold | The title of the design system |
| `body` | `NSFontTextStyleBody` | The same change |
| `estimate` | 44 points, bold, rounded | `bigNumber` |
| `betweenParts` | 24 | From `Spacing` |
| `betweenRows` | 10 | From `Spacing` |

**Why the accent is darker in dark than on iOS.**
A system button writes white text on the accent.
White on the iOS value `#7FDCCB` has a contrast of 1.6:1, which cannot be read, and on `#12807A` it has 4.8:1.

A person who chose an accent colour in System Settings sees that colour in the buttons and not ours; this is how every Mac app behaves.

## 5. Menu and keyboard

| Menu | Item | Shortcut | Enabled |
|---|---|---|---|
| RouteReady | About RouteReady; Services; Hide; Hide Others; Show All; Quit | The system's | Always |
| Edit | Undo, Redo, Cut, Copy, Paste, Select All | The system's | In the text field |
| Step | The options of the current step, with a check mark at the selected ones | ⌘1 to ⌘9 for the first nine | On a choice |
| Step | The main button, with its present text | ⌘↩ | As the button |
| Step | Back | ⌘[ | When there is a step behind |
| Step | The second action, with its present text | None | As the button |
| Window | Close, Minimize, Zoom, Full Screen | The system's | Always |
| Help | The search field of the system | | Always |

- **Return** presses the main button, also from inside the text field.
- **Tab** goes through the options and the buttons when keyboard navigation is on in System Settings; **Space** selects.
- **Arrows** move between radio buttons.
- When a screen opens, the focus is on the text field, on the selected option, or on the first option.
- Without keyboard navigation in System Settings, ⌘1 to ⌘9, Return, and ⌘[ are enough to finish the flow (MB1).

The menu Step is made from the same `Screen` value as the window, so the two cannot disagree.

## 6. Changes and movement

- One step replaces another with a cross-fade of 0.15 seconds, or at once when Reduce Motion is on or a UI test runs.
- Nothing else moves.
- Resizing keeps the step, the scroll position, the text, and the focus.

## 7. Accessibility

| What | Rule |
|---|---|
| Contrast | Text 4.5:1 and icons 3:1 on their background, in light and dark; disabled controls are exempt |
| Roles | Radio buttons, checkboxes, and buttons are system controls, so their roles and states come for free |
| Name of a group | A list of options is named by the title of its step |
| Title | Marked as a heading |
| Text field | Named by its label, with the unit in its help |
| New screen | VoiceOver is told that the layout has changed and goes to the title |
| Error or message | Announced when it appears; the focus goes to the text field after a wrong number |
| Sending | "Sending…" is announced |
| Estimate | Read with its caption as one element |
| Increase Contrast, Reduce Transparency | Followed, because the colours are the system's |

### Identifiers for UI tests

The names are the ones of the iOS app, so one description of a test fits both.
Three exist only here, because iOS has a system button for Back and finds the text field in another way: `onboarding.back`, `onboarding.input`, and `onboarding.inputError`.

| Identifier | Element |
|---|---|
| `onboarding.step.<id>` | The title of a step; the ID comes from the flow |
| `onboarding.screen.completion`, `onboarding.screen.updateRequired` | The titles of the two other screens |
| `onboarding.option.<number>` | An option, counted from 0 |
| `onboarding.primaryAction`, `onboarding.secondaryAction` | The main button and the second action |
| `onboarding.back` | Back |
| `onboarding.input`, `onboarding.inputError` | The text field and its error |
| `onboarding.estimate`, `onboarding.message` | The estimate and the message |

## 8. App icon

The icon is the parcel of the iOS app on a Mac shape.
It is made from `app-icon-light-1024.png` and `app-icon-dark-1024.png` of the iOS repository in block 5.
The iOS pictures have square corners, and macOS 14 and 15 do not cut an icon into shape, so the Mac icon needs the rounded shape and its margins.

## 9. The RouteReady look later

It is stage 3 of the [roadmap](ROADMAP.md), and it changes these files and no others:

1. `Style`: the values of the last column in [section 4](#4-style).
2. `Components`: `ChoiceList` becomes selection cards, `StepButtons` gets the wide button, and `NumberField` gets its frame; each one draws hover, focus, pressed, and disabled states itself.
3. `StepLayoutView`: the wide arrangement with the scene at the start, as [ADAPTIVE-LAYOUT.md](https://github.com/dsprogramming/swiftui-uikit-server-driven-onboarding-claude-code/blob/v0.1.0/docs/design/ADAPTIVE-LAYOUT.md) of the iOS app describes it.

The core, the screens, the menu, and the tests of behavior stay as they are.
The colours are already in the copied catalog.

## 10. Checks by eye before a release

- [ ] Every screen in light and in dark.
- [ ] The smallest window, the first size, and the full screen.
- [ ] The long list of options scrolls, and the buttons stay.
- [ ] The label of the main button can be read in both appearances, and with another accent colour in System Settings.
- [ ] The whole flow with the keyboard alone, with keyboard navigation off and on.
- [ ] The whole flow with VoiceOver.
- [ ] Reduce Motion and Increase Contrast.
