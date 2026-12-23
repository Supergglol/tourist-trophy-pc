# Contributing to the research

Start with [Fliptrace](tools/fliptrace/README.md). PowerShell 7 is sufficient. The game and analysis environment are unnecessary. Keep game-specific runtime work local. Contributions to the standalone tool are welcome.

## First experiments

- Add a test for a baseline with a different first step count. Expect a checkpoint error at flip 0.
- Generate checkpoints at uneven intervals and verify the endpoint rate by hand.
- Reproduce the sample on another operating system and record the exact shell version.

## Preparing a change

Run `pwsh -NoProfile -File tools/fliptrace/Test-Flip.ps1` from the root. Include the research question, smallest synthetic input, command, expected and actual output, and a regression test. Explain any change in accepted log syntax. Keep each patch focused. Submit only original work you can license under the terms of the affected component.

Search for duplicates and attach the reproduction to one issue. For independent replication, link the external project with its maintainer's consent. Never attach game files, raw traces, screenshots, generated code, private paths or database exports.

For local runtime changes, preserve original routines and simulation timing. Compare the same checkpoints and document divergences. Label input as scripted or physical and distinguish display rate from simulation throughput.
