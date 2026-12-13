# Technical architecture

## Engine decision

Start with stock Unreal Engine 5.8.2 on Apple Silicon. Evaluate 5.9 in a separate copy before committing production assets to a new version. Compare clean build, native edit and rebuild, camera tuning, packaging, editor automation, visual parity and frame times on the same scene. Record unavailable comparisons explicitly. Keep a recoverable baseline before an upgrade.

The first evidence is an offline Mac application launched without the editor. Windows is a later target. Check each new runtime dependency for both architectures, packaging, maintenance and redistribution. Prefer engine facilities. Keep the initial native module small.

## Ownership

| Concern | Owner and boundary |
| --- | --- |
| Rules and persistence | C++ owns interaction eligibility, state transitions, damage, ownership, rewards, quest consequences and saves. Use stable content identifiers and version saved state. |
| Game feel | Blueprints and editable curves own camera offsets, timing, animation cues, rewards, encounters and puzzle staging. Tune them without a native rebuild. |
| Input and movement | Enhanced Input, Character Movement and navigation. Share actions across devices and separate movement, menus and companion control. |
| Companion and enemies | StateTree for decisions and transitions. Expose small actions and queries from C++. Preserve a safe fallback if a route fails. |
| Progression | Evaluate Gameplay Ability System for attributes, costs, cooldowns and effects when combat needs them. Avoid duplicate rules across native code and visual graphs. |
| Authored content | Version bulk dialogue, achievements and tuning as text where useful. Validate CSV or JSON before import to Data Tables. Use Data Assets for editor-owned references. Give each value one authoritative source. |
| Presentation | UMG for menus and feedback, Sequencer for directing, Niagara for effects, MetaSounds for reactive audio. |
| Production | Blender and Python for modeling, conversion and editor automation. Consider Rust for isolated computation or tools only after a measurable benefit. |

## One event through the system

The rescue interaction tests distance and current encounter state. A successful attempt records what happened and advances the checkpoint once. The presentation can then play a reaction, change the camera and stage the collapse. A skipped sequence must restore control and leave the same durable result. Reloading cannot pay the same reward twice.

Use the same principle for unusual victories, companion memories and viewer responses. Evaluate authored conditions against recorded facts. Choose a prepared line and local audio based on context and recency. Never let the announcer decide an outcome or overwrite game state.

**Offline boundary.** Ship the required content with the game. No runtime model, microphone conversation, remote voice request, API key or subscription is required. Future dialogue experiments may consume game events. Keep the authored path complete and defer any live integration.

## Rendering and production

- Use Blender and an optimized character workflow such as MetaHuman. Start with existing motion libraries, then customize contact with Control Rig and Animation Blueprints. Evaluate Motion Matching where it improves locomotion.
- Compare strand fur in close shots with cheaper cards at distance. Test Lumen and Nanite on target hardware before making a feature mandatory. Preserve readable lighting on lower settings.
- Cache large Chaos destruction sequences. Run nearby debris, particles and reactions in real time. Break only designated surfaces with meaningful consequences.
- Author key spaces and story encounters first. Constrain later PCG layout variations to validated paths, entrances, exits and quest dependencies.
- Version essential content and source alongside code when permitted. Follow [asset handling and recovery](assets.md) before importing bulky material.

## Proof and measurement

Start with portable tests of rules where possible. Use Unreal Automation and playable routes to exercise launch, movement, camera, interactions, navigation, saving, resuming and quest completion. Capture representative views after visual changes. Keep expensive packaging and playthrough checks focused on relevant changes.

Measure average frame rate, slow frames, CPU and GPU time, memory and texture use, load times, shader work and package size. Record resolution and upscaling. Targets for evaluation are 60 fps at 1080p–1440p and 30 fps at 1440p through upscaled 4K. A blockout cannot prove final scene performance. Repeat on the apartment and collapse.
