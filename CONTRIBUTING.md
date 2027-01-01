# Contributing

Keep the compact runtime scope and accepted ABI. Describe the consumer
that needs a compatibility change and verify its ownership boundaries.
Use original code or files explicitly covered by MIT. Inspect each
file's notices, dependencies and generated inputs. Record incorporated
files and their immutable revision in provenance.json. Keep copyright
and complete permission notices with source and binary distributions.

Use Daniel Fenn as the primary author for the initial publication history.
Codex-created commits require exactly one trailer below.

    Co-Authored-By: Codex <noreply@openai.com>

Keep each commit at or below 2,000 added and deleted lines combined.
Use positive functional checks locally. Run security suites only on
GitHub after authorization. Keep build outputs and private inputs out
of Git. Never add the private stop-word list.

The host-side Git audit tools are MIT-licensed copies from Longreach Qt.
Installing the hooks requires Python 3.10 or newer. Use that interpreter
for python3 -B scripts/audit/git_hooks.py install .
The kit build and standard checks support Python 3.6 or newer.
Preserve any existing workstation hooks and use their supported chaining
mechanism. The tools look for a private .stopwords file in an ancestor
directory or through OPENKARYON_STOPWORDS. If no list is available they
report that the check was not performed. Verify the list before publishing.
