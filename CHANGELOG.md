# Changes

## Unreleased

- Arcade: the picture now has 270 x 480 blocks instead of 180 x 320, so faces, limbs and shirts are clearer. Text keeps its size.
- Sound: five different tunes, with a new key and melody for each clip, instead of the same music every time. Choose one with `music`. The constant crowd hiss is gone; the crowd now only reacts to big moments.
- Arcade: black boots and hair no longer turn green or brown beside the grass.
- Arcade: the edge of a stadium shadow is no longer drawn as a white pitch line, and heads in front of sunlit grass no longer get white spots around them.
- Sprites: `looks` sets the skin and hair of players in the move, and `replay` shows part of the play again in slow motion.
- Sprites: headers now have a much higher leap, and the scoring team celebrates after a goal.

## 1.1.0

- Clips no longer need a goal. Tell the story of any moment with `story` panels, counters, `callouts` and `moments` sound effects.
- The assistant now chooses the framing, story and text positions from the footage. `view` can be `wide`, which shows more of the pitch with text in a panel above it, or `fill`.
- The arcade style now draws every clip on one 180 x 320 pixel grid, the same as its text, with more colours, dark outlines, flat shading and clean two-tone grass. Close-ups and wide shots now match.
- Videos are now guessing games unless you ask for names: hints and a question instead of player and team names. `hide` tracks put a "???" plate over names that can be read in the footage.
- Text now stays clear of the top 14% and bottom 35% that Reels covers, except the GOAL! banner in full-screen videos, which sits just into the lower area.
- Black bars built into a video are removed. Landscape and square clips are now `wide` unless the plan says `"view": "fill"`.
- The scoreboard, clock and power meter are now off by default. To keep them when re-rendering a 1.0 plan, add `"scoreboard": true` and `"power": true` to it.
- `events` is optional in the arcade style. The sprites style still needs it.

## 1.0.0

First public release: the football skill, with arcade and sprites styles and a generated soundtrack. Works with Claude, OpenAI, Gemini, Grok, DeepSeek, Mistral, OpenRouter and local models.
