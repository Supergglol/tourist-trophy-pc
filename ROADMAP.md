# Research roadmap

These are acceptance criteria. Dates depend on the evidence collected.

| Stage | Question | Completion evidence |
| --- | --- | --- |
| Local baseline ✓ | Can frame throughput be measured independently of interpolation? | Eight synthetic checks and a reproduced menu interval on Windows |
| Current | Where do the moving background artifacts originate? | Compare matched frames 1149 and 1174 with an isolated reference. Record the first difference in decoded blocks or composition and add a synthetic regression case |
| Independent replication | Can another maintainer use Fliptrace? | Document a second producer, an independent run and a mismatch that the tool detected. Verify both CI platforms |
| Gameplay | Does physical input change bike state after Start? | Resolve the outstanding indexed texture path, then record steering and throttle response separately from scripted input |
| v1.0 release review | Which files can be shared? | Review provenance, history and packaging. Test a clean export of explicitly licensed files without local assets before expanding the public runtime |

Future maintenance target after release: review incoming reports weekly and publish a monthly summary of reproduced issues, fixes and open questions. Record actual dates and links when work happens.
