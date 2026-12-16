# Conventions

[← Back to overview](index.md)

## Structure

One directory per component, English as documentation language, Markdown
without frontend dependencies (readable as plain text, in IDEs and on GitHub).

```text
docs/
├── index.md              overview and only entry page
├── conventions.md        this file
└── <component>/
    ├── overview.md        what runs, architecture, directories
    ├── getting-started.md prerequisites, start, first success
    ├── configuration.md   all variables and typical changes
    ├── operations.md      everyday use: commands, backup, updates
    ├── troubleshooting.md symptom → cause → fix
    └── decisions.md       why, including rejected alternatives
```

Not every component needs all six pages. Create what is needed —
`overview.md` and an `index.md` entry are mandatory.

## Where the pages live

- **Project pages** live directly under `docs/`: `index.md`, `project.md`,
  `development.md`, `requirements.md`, `checks.md`, `conventions.md`. They
  describe the workspace itself.
- **Components** get a directory: `docs/<component>/` with the pages from the
  tree above. `langflow/` is the current example.

## Rules

**Each page starts with** `[← Back to overview](index.md)` — for a subpage
under `<component>/` the path is `../index.md` — and ends with a "Related
pages" section containing relative links. That way every page is navigable
from inside any editor without knowing the structure.

**Relative links, no absolute URLs.** The documentation must work as a file
tree, not only through a web server.

**No links out of `docs/`.** The site generator only serves `docs_dir`; a link
to `../AGENTS.md` breaks the build with `strict: true`. Files outside are named
as code or get a pointer page inside `docs/` (example: `docs/agents.md`).

**Document only what has actually been verified.** If a statement rests on a
test, say so ("verified: …"). Assumptions are marked as such or left out.

**Symptom → cause → fix.** In `troubleshooting.md` always in this order, with
the command that makes the cause visible.

**Decisions with costs.** In `decisions.md` not only the reasoning but also
what the decision buys. And what was rejected.

**No secrets.** Not even as examples. Use placeholders and the command that
produces the value (`openssl rand -base64 24`).

**English.** All documentation, comments and commit messages are written in
English, even when the conversation with the user is in German.

## Adding a new component

1. Create the directory `docs/<component>/`
2. Write `overview.md`
3. Add an entry in `index.md` under "Contents"
4. Add the pages to `nav` in `zensical.toml` — without it they are not in the
   website's navigation. `mise run nav:check` fails when this step is missed
5. Add further pages only as needed

## Adding a page to an existing component

1. Create the file
2. Link it from `index.md`
3. Add it to `nav` in `zensical.toml`
4. Link it from the component's `overview.md` and from neighbouring pages

The entry in `index.md` is the condition for a page being found — a page
without a link is invisible. Steps 2 and 3 are enforced by
`mise run nav:check` (step 3) and the strict docs build (dead links).

## When the code changes

Documentation that contradicts the code is worse than no documentation. On
behavioral changes in the script or in `mise.toml`, update the affected page
in the same step. The values in `configuration.md` and `overview.md` (namely
port, version, bind address) are concrete states, not examples — they have to
be correct.

## Keep AGENTS.md in sync

`AGENTS.md` in the project root is the entry point for AI agents. It
deliberately contains only the environment, hard rules and pitfalls — not the
documentation details already covered here, but references to them. If the
directory structure, commands or rules change, adjust `AGENTS.md` in the same
step.

## Diagrams

ASCII instead of external image files. A diagram that only works in one
specific renderer ages invisibly. Prose and tables cover almost everything
that needs to be shown here.

## Related pages

- [Overview](index.md)
- [Langflow overview](langflow/overview.md)
- [Mission and status](project.md)
