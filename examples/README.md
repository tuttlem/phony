# Phony examples

Focused, minimal public-API examples belong here. The interactive integration
testbed is `lab`, not this directory.

`phase1.cpp` is the small complete application example: `game_config`, `game`,
`run_application`, and a title/loading/game flow. Press Enter to move through
the states; Escape exits from the game state.

`layers.cpp` is a headless, focused example of a `state_stack`: it shows a game
layer being covered by a pause overlay that blocks simulation but not rendering.

The modern API uses `layer` and `state_stack` in place of legacy `game_state`
and `state_manager`. The legacy types remain only as compatibility APIs while
older applications migrate.
