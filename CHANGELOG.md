# Changes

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
