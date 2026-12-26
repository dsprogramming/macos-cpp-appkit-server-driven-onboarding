# Development

From an empty Mac to a running app, and how a change gets into `main`.

## 1. A new computer

| What | Why | How |
|---|---|---|
| macOS 26.6 or later | Xcode 27.2 needs it | |
| Xcode 27.2 or later | The project file has the format of Xcode 27 | The App Store or Apple's developer site; open it once to finish the installation |
| CMake 3.28 or later | The core and its tests, from block 1 | `brew install cmake` |
| GoogleTest | Core tests without a network; without it CMake downloads the pinned release | `brew install googletest` |
| GitHub CLI | Pull requests, and the state of CI | `brew install gh`, then `gh auth login` |

Python 3 for the Handbook scripts comes with the command line tools of Xcode.
Nothing else is needed: the contract and the JSON library are in the repository; the artwork comes in block 4.

Get the code:

```bash
git clone https://github.com/dsprogramming/macos-cpp-appkit-server-driven-onboarding.git
```

Check that everything is there, inside the folder:

```bash
Scripts/handbook/hb vendor
```

```bash
Scripts/build.sh
```

```bash
open build/Build/Products/Debug/RouteReady.app
```

An empty window opens: that is the state after block 0.
Then read [PLAN.md](PLAN.md), sections 1 and 2.

**What is not in the repository**, and is not needed to continue: the signing certificate and the notary key, which only the release on GitHub uses, and personal settings of Xcode.

## 2. Every day

| Task | Command | Exists |
|---|---|---|
| Build the app | `Scripts/build.sh` | Yes |
| Test the core | `Scripts/test.sh` | Yes |
| Check the structure | `Scripts/check-structure.sh` | Yes |
| Check everything before a commit | `Scripts/verify.sh` | Yes |
| UI tests | `Scripts/uitest.sh` | From block 5 |
| Where to start a branch | `Scripts/handbook/hb chain` | Yes |
| What CI is doing | `Scripts/handbook/hb ci` | Yes |
| Whether a copy was changed by hand | `Scripts/handbook/hb vendor` | Yes |

In Xcode, open `RouteReady.xcodeproj` and run the scheme `RouteReady`, which is shared through the repository.
A new file in a folder of a target belongs to the target by itself.

## 3. A change

1. `Scripts/handbook/hb chain` says where the branch starts.
2. The branch is named after its result, such as `core-decimal`.
3. Write the test, the code, and the document together.
4. `Scripts/verify.sh`.
5. Commit: the subject says what is new in a few words, and the body says why, one sentence on each line.
6. Open the pull request, and merge it with a merge commit after CI is green.
7. When a block is finished, section 1 and section 2 of the plan change in the same pull request.

## 4. Changing something shared

| What | Where it is changed first | Then here |
|---|---|---|
| A rule of the flow or of the answers | `server-driven-app-contracts`, with an example, and a release | The tag in `handbook.toml`, `hb vendor --update` |
| A picture or an icon | The design system of the iOS repository, and a release | The same |
| nlohmann/json | Its next release; read its notes | The same |
| A Handbook script | The Mobile Team Handbook, and a release | `Scripts/handbook/hb update` |

## 5. Working with an agent

- [AGENTS.md](../AGENTS.md) has the rules; Claude Code reads it through `CLAUDE.md`.
- The agent prepares commands for commits and pushes, and the person runs them.
- `xcodebuild` does not work inside the sandbox of Claude Code; the agent builds through the Xcode tools there, or asks the person to run `Scripts/build.sh`.
  The core and its tests need no Xcode project, so `Scripts/test.sh` is meant to work inside the sandbox.
- A good first request on a new computer: "Read AGENTS.md and docs/PLAN.md, and start the next step."

## 6. When something does not work

| What | Reason and remedy |
|---|---|
| Xcode says that the project is from a newer version | Xcode is older than 27 |
| `xcodebuild` says that it needs Xcode and not the command line tools | `sudo xcode-select -s /Applications/Xcode.app` |
| `hb vendor --check` cannot reach the source | It needs a network; `hb vendor` without the option does not |
| CMake does not find GoogleTest and there is no network | `brew install googletest` while there is one |
