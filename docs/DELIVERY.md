# Delivery

CI, signing, notarization, and releases.
**The core jobs exist now in `.github/workflows/ci.yml`:** the app job comes in block 4, and the release in block 5.
The rest is written now so that the code is built towards it.

## 1. The pipeline

```mermaid
flowchart LR
    pr[Pull request] --> linux[core-linux]
    pr --> mac[app-macos]
    main[Push to main] --> linux
    main --> mac
    main --> intel[core-intel]
    tag[Tag v*] --> linux
    tag --> mac
    tag --> intel
    linux --> release
    mac --> release
    intel --> release
    release[release, waits for a person] --> page[GitHub release with the DMG]
```

| Job | Machine | What it runs |
|---|---|---|
| `core-linux` | `ubuntu-24.04`, GCC 14 | `Scripts/test.sh`, `Scripts/test.sh --sanitize`, `Scripts/check-structure.sh` |
| `app-macos` | `xcode-27`, Apple silicon | `Scripts/verify.sh`, `hb vendor --check`, `Scripts/uitest.sh` |
| `core-intel` | `macos-26-intel` | `Scripts/test.sh` |
| `release` | `xcode-27` | `Scripts/release.sh`, only for a tag |

- The names of the first two jobs are what a rule for `main` requires.
- A release needs all three jobs and the approval of a person in the environment `release`.
- `permissions` is `contents: read`, and only the release job has `contents: write`.
- A new push to a pull request cancels the run of the previous one.
- A job is stopped after 30 minutes, and the result bundle of the UI tests is kept for 14 days.

### Facts about the machines

Checked on 2026-12-26 in [actions/runner-images](https://github.com/actions/runner-images).

- `xcode-27` has macOS 27 on Apple silicon, Xcode 27.0 to 27.3 with 27.1 as the default, and CMake.
- The project was made with Xcode 27.2, so the job names it: `DEVELOPER_DIR=/Applications/Xcode_27.2.app/Contents/Developer`.
  An older version disappears from the machine after a while; then the number changes here and in the workflow.
- `macos-26-intel` has Xcode 26.6, which cannot open this project, so only the core is built there, with CMake.
- `ubuntu-24.04` has GCC 13 as `g++` and GCC 14 as `g++-14`; the job names the second one.

## 2. Supply chain

| What | How it is fixed |
|---|---|
| GitHub actions | By the full commit, with the version in a comment; Dependabot suggests updates once a week |
| Contract, artwork, UI flows, nlohmann/json | Checked copies in the repository, with their commits in `vendor.lock.json` |
| GoogleTest | Release `v1.18.0` by its commit `063de7e9578f82b369302001269680b4b1553359`, only for tests |
| Handbook scripts | Copied, with their hashes in `Scripts/handbook/handbook.lock.json` |

`actions/checkout` `v7.0.1` is `3d3c42e5aac5ba805825da76410c181273ba90b1`, and `actions/upload-artifact` `v7` is `cf430e030ddbb5b0abf93d22962f4752f3646cd9`.

## 3. Signing and notarization

`Scripts/release.sh` does this in order, and stops at the first failure:

1. Check that the tag, `MARKETING_VERSION`, and a section of `CHANGELOG.md` have the same version.
2. `xcodebuild archive` in Release for both processors, with the hardened runtime and a secure timestamp.
3. `xcodebuild -exportArchive` with the method `developer-id`.
4. Check the app: `codesign --verify --deep --strict`, both processors in `lipo -archs`, and no debug variable in the binary.
5. Zip the app, send it with `xcrun notarytool submit --wait`, and attach the ticket with `xcrun stapler staple`.
6. Make `RouteReady-x.y.z.dmg` with `hdiutil`, with the app and a link to Applications.
7. Sign, notarize, and staple the disk image too.
8. Check it as a Mac would: `spctl --assess --type open --context context:primary-signature`.
9. Write the SHA-256 of the image into a file beside it.

The app is stapled before it goes into the image, so it opens without a network even after it was dragged out.

`Scripts/release.sh --unsigned` makes the image without steps that need a key, so everything else can be tried on any Mac.

The hardened runtime is on already, in Debug too, so a problem with it shows early.
One build setting has to change in block 5: Release is signed manually with `Developer ID Application`.

## 4. Secrets

They are kept in the GitHub environment `release`, which runs only for tags `v*` and after the approval of the owner.
The owner of the repository makes them and puts them there.
An agent never sees, asks for, or prints a value.

| Name | What it is | Where it comes from |
|---|---|---|
| `DEVELOPER_ID_P12` | The Developer ID Application certificate with its key, as base64 | Exported from Keychain Access |
| `DEVELOPER_ID_P12_PASSWORD` | The password of that file | Chosen at the export |
| `NOTARY_KEY` | An App Store Connect API key for notarization | App Store Connect, Users and Access, Integrations |
| `NOTARY_KEY_ID` | The ID of that key | The same page |
| `NOTARY_ISSUER_ID` | The issuer | The same page |
| `APPLE_TEAM_ID` | The team; a variable and not a secret | The membership page of the developer account |

- The job puts the certificate into a keychain of its own, with a random password, and deletes both at the end, also after a failure.
- A pull request never gets a secret, because only the release job uses the environment.
- When a key is exposed, it is revoked at Apple first and replaced afterwards.

## 5. Versions

The version is `x.y.z` in `MARKETING_VERSION`, in the tag `vx.y.z`, and in `CHANGELOG.md`.
The first release is `0.1.0`, because it has the behavior of iOS `0.1.0`.

| Part | Goes up when |
|---|---|
| z | Something is corrected |
| y | A person can do something new, or a newer contract is read |
| x | The app is finished enough to promise stability |

`CURRENT_PROJECT_VERSION` goes up by one with every release.

## 6. Making a release

1. `Scripts/verify.sh` and `Scripts/uitest.sh` pass on the commit.
2. The [checks by eye](DESIGN.md#10-checks-by-eye-before-a-release) are done.
3. `CHANGELOG.md` has a section with the version and the date, and `MARKETING_VERSION` is the same.
4. The pull request with these changes is merged, and CI on `main` is green.
5. The owner makes the tag on that commit and sends it to GitHub.
6. The owner approves the job `release`.
7. The disk image is downloaded from the release page and opened on a Mac that has never run the app: it has to open without a warning.
8. The table in [PLAN.md](PLAN.md#1-now) and the README are updated.

A published release is not changed: a mistake is corrected by the next version.

## 7. When CI fails

| What | First step |
|---|---|
| Any job | `Scripts/handbook/hb ci --report` shows the failed step and its log |
| Only `core-linux` | GCC sees a header that Clang includes by accident, or a warning Clang does not have; the log names the line |
| `hb vendor --check` | A copied file was changed by hand; take it back with `hb vendor --update` |
| UI tests | Download the result bundle and open it in Xcode |
| Notarization | `xcrun notarytool log <id>` names the file and the reason; the usual one is a binary without the hardened runtime |
| A job waits for a machine | Wait, or cancel and start it again; Intel machines are few |
