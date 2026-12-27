# Fliptrace

Measure how fast a simulation advances while a display interpolates frames. Compare cumulative work at matching checkpoints before drawing conclusions about an optimization.

From this directory with PowerShell 7, run

```powershell
./Test-Flip.ps1
./Measure-Flip.ps1 sample.txt 0 10
```

Expect eleven passing checks and 20 flips/s over 500 ms. The synthetic 60 presentations/s line has no effect. Only these scripts and sample.txt are required.

## Adapt another engine

Emit one line per checkpoint like `350 ms flip 5 steps 180`. Use elapsed integer milliseconds, a cumulative simulation frame number and a cumulative work counter such as instructions retired. Use the same initial state, input sequence and sampling schedule across runs. Pick endpoints present in both files.

```powershell
./Measure-Flip.ps1 candidate.txt 0 10 -Baseline reference.txt | ConvertTo-Json
```

The rate uses endpoint differences. Baseline mode requires the same in-window flip IDs and identical step totals at each one. The reported rate belongs to the candidate. Run the reference separately for its rate. Equal work counts cannot establish equal state or pixels.

Use one run per file. Lines without the word flip are ignored. Malformed flip records fail parsing. Within the selected interval, timestamps and flips must strictly increase and steps may never decrease. Without a baseline, missing interior samples are allowed. Memory grows with the number of retained checkpoints.

## Contribute

A useful first experiment is to export a synthetic trace from a second engine. Report the engine, PowerShell version, command, expected rate and observed result. Include only examples you can share.

[MIT license](LICENSE)
