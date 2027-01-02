# Roadmap

## 72b · current priorities

[Build 72b evidence](docs/72b.md) · [Track data](docs/performance-72.csv). Next checks include interactive frame pacing, the championship resource worker and an actual race reward after saving and restarting. The 16:9 output filter preserves PAL timing. Native 1080p and 60 unique frames per second remain open.

The [progress log](PROGRESS.md) records local evidence. Milestones below require repeatable results.

| Priority | Milestone | Acceptance evidence |
| --- | --- | --- |
| 1 | Spanish progression | Finish the riding school, challenges, championships and remaining modes. Verify rewards, unlocks, saving and reloading across restarts. Record scripted input separately from physical XInput. |
| 2 | Compatibility | Resolve reachable BREAK and system service paths. Verify bike and circuit combinations. Repeat progression checks in the other four PAL languages. |
| 3 | Presentation | Compare matched captures for geometry, lighting, textures, transparency, shadows, HUD and animation. Verify audio and video playback. |
| 4 | Performance | Target 1080p and 60 real frames/s while preserving simulation timing. Track simulation progress separately from presentation with [Fliptrace](tools/fliptrace/README.md). |
| 5 | Release review | Build from a clean checkout, verify original disc loading on a separate Windows x64 machine and audit redistribution rights before packaging. |

Historical Spanish saves retained Novice 1–4 medals after reload. See [compatibility evidence](COMPATIBILITY.md) for the latest technical checks. Complete races and the full career remain open.
