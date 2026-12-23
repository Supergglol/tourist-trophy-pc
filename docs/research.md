# Can interpolation hide a simulation slowdown?

A renderer can present multiple images between simulation frames. Counting presentations alone can therefore overstate progress. Fliptrace measures the change in the flip counter divided by elapsed wall time. This assumes one flip per simulation frame.

## PAL menu observation

On 23 December 2026 the following command reanalyzed a saved Windows run. It did not launch the game.

```powershell
./tools/fliptrace/Measure-Flip.ps1 build/menu-live-times.log 1000 1300
```

| Flip | Clock (ms) | Cumulative steps |
| ---: | ---: | ---: |
| 1000 | 40401562 | 198262344 |
| 1300 | 40414921 | 244127929 |

Seven checkpoints span 300 flips in 13.359 seconds, or 22.46 flips/s. The last four presentation samples ranged from 53.56 to 55.55/s. Their sampling window differs. This single run cannot establish sustained 25 FPS, device responsiveness or equivalence to original hardware. Startup was scripted with handoff to XInput at 1000. No physical input was verified in this run.

## Reproduction protocol

1. Run the [synthetic control](../tools/fliptrace/README.md) first. Change only the presentation value and verify the rate stays constant.
2. For local builds, record revision, CPU, compiler flags, resolution and input schedule. Save separate logs for each run. Keep simulation timing fixed.
3. Alternate baseline and candidate for at least five pairs. Check matching step totals before comparing rates. Investigate every rejected pair and report rejection counts alongside the median and range.
4. Compare matched output separately. A step count cannot detect an incorrect texture or color table.

## Technical evidence and limits

The menu renderer reads 512 lines and caches two triangles with page and palette checks. The video decoder uses zigzag quantization table loading and length-based variable code lookup. Earlier graphics and decoder setup checks passed. Moving edges and blocks still break up. Compare decoded blocks before scaling at frames 1149 and 1174 to isolate prediction from display composition.

An earlier vector-unit replay emitted 80 packets with empty video memory. That checks packet production only. Texture correctness and DMA timing remain open. The separate race branch previously stopped on PSMT8H after scripted Start. Neither experiment demonstrates driving.

The local Ghidra export and SQLite index support address-based investigation across 25,432 functions and 235,320 references. Other projects could reuse the approach by replacing executable mappings, bootstrap verification and address seeds. The current scripts assume PAL inputs and have no general redistribution grant.
