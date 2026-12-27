# Documentation

| Question | Document |
|---|---|
| Where does the work stand, and what is next? | [PLAN.md](PLAN.md) |
| How do I start on a new computer? | [DEVELOPMENT.md](DEVELOPMENT.md) |
| What does the app do? | [PRODUCT.md](PRODUCT.md) |
| How is it put together? | [ARCHITECTURE.md](ARCHITECTURE.md) |
| Where does a file go, and how is code written? | [CODE.md](CODE.md) |
| Which types and rules does the core have? | [CORE.md](CORE.md) |
| How does it look, and how is it used? | [DESIGN.md](DESIGN.md) |
| How is it tested? | [TESTING.md](TESTING.md) |
| How does it reach a person's Mac? | [DELIVERY.md](DELIVERY.md) |
| Why is it done this way? | [DECISIONS.md](DECISIONS.md) |
| What comes later? | [ROADMAP.md](ROADMAP.md) |

What a flow and a plan look like is not described here: it belongs to the [contract](https://github.com/dsprogramming/server-driven-app-contracts/tree/v0.1.0/docs).

## Rules for these documents

- One fact has one place, and the others link to it.
- A document describes the design; [PLAN.md](PLAN.md) says which part of it exists.
- A change of behavior and the change of its document are one commit.
- One sentence stands on one line, so a change of it is one line in a diff.

## Words

| Word | Meaning |
|---|---|
| Flow | The document with the steps, sent by a server or built into the app |
| Step | One question or one piece of information; one screen |
| Path | The steps this person goes through, after the conditions |
| Answer | What was confirmed with Continue |
| Draft | What is selected or typed and not confirmed yet |
| Plan | All answers on the path with an ID, sent once |
| Estimate | The number of stops a week on the summary |
| Core | The portable C++ library with the rules |
| Session | The object of the core that remembers one run through a flow |
| Screen | The value that says what the window shows |
| Effect | Work the core asks the app to do |
| Contract | The repository `server-driven-app-contracts` |
| Checked copy | Files of a released tag of another repository, compared by `hb vendor` |
