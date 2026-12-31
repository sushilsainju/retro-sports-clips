# Retro Sports Clips

Turn a football (soccer) clip into a vertical 8-bit arcade replay, on your own computer. It is a skill for AI coding assistants such as Claude Code, Codex and Gemini CLI, and it can also run on its own with an API key from the provider you choose. Only football works today. Other sports may follow.

![Three frames from a computer-generated demo in the sprites style](docs/demo.png)

*Made-up match, drawn entirely by this tool in the `sprites` style.*

## What you get

- A 1080 x 1920 MP4 that tells the story of one moment: a goal, skill, save, tackle, foul, card, miss or celebration.
- Story panels with counters, and callouts such as "WHAT A TACKLE!". A scoreboard, clock and power meter are there when you want them.
- Framing chosen for each clip: full screen, or a wide view with the story in a panel above. Text stays in the area that Instagram and Facebook Reels leave clear. Black bars are removed.
- A guessing game by default: hints on screen, no names, and a "???" plate over readable shirt names. Ask for names if you want them.
- A new 8-bit soundtrack generated in code and timed to the action, with sound effects for each moment. The clip's own audio is left out by default.
- Two styles: `arcade` turns your footage into pixel art with one consistent look, and `sprites` redraws an attacking move without using the footage.

## Install

You need an AI coding assistant that can view images, Python 3.10 or newer, FFmpeg (with libx264) and a C++17 compiler.

- macOS: `xcode-select --install`, then `brew install ffmpeg`
- Ubuntu or Debian: `sudo apt install ffmpeg g++ python3`
- Windows: not tested. Try the Ubuntu steps inside WSL.

**Claude Code**

```text
/plugin marketplace add sushilsainju/retro-sports-clips
/plugin install retro-sports-clips@retro-sports-clips
```

**Codex, Gemini CLI, Cursor, GitHub Copilot and other assistants that read `SKILL.md`**

```sh
git clone https://github.com/sushilsainju/retro-sports-clips
mkdir -p ~/.agents/skills
cp -R retro-sports-clips/plugins/retro-sports-clips/skills/football ~/.agents/skills/
```

Most of them look in `~/.agents/skills`. If yours does not, copy the folder to the place its documentation gives. Only Claude Code has been tried so far.

## Use

Open your assistant in any folder and ask:

> Use the football skill to turn goal.mp4 into an arcade replay. RED vs BLU, 1-1, 63rd minute, number 9 scores.

It does not need a goal or a score:

> Use the football skill on tackle.mp4. Tell the story of the defender's long chase back. No scoreboard.

Use one play per clip, ideally 5 to 30 seconds. Videos are saved in your own project folder. Ask for changes such as "move the goal half a second later" and it renders a new file.

## Privacy, keys and cost

- **No API key is needed.** Your assistant looks at still images from your clip under your normal plan or billing with its provider. The full video stays on your computer.
- **Each video uses a fair amount of your plan.** In one test, a 19-second clip took Claude Code about 2 minutes and the equivalent of $1.13 at API prices, because it studies many frames and checks its own work.
- The assistant may search the web for facts about a well-known match. Check names and numbers before you publish.
- **Optional unattended mode** works with Claude, OpenAI, Gemini, Grok, DeepSeek, Mistral, OpenRouter, a local model, or any service with an OpenAI-style address. The model must accept images. Your provider bills you and its own data rules apply. In one test with Claude, an 18-second clip used about 10,000 input and 4,000 output tokens. It asks before sending anything. See [providers and keys](plugins/retro-sports-clips/skills/football/references/automation.md).
- Never put a key in a file, a chat or an issue. If one leaks, revoke it with your provider straight away.

On a Mac you can keep a key in Keychain, so it never appears in your shell history. This example is for OpenAI:

```sh
security add-generic-password -a "$USER" -s retro-clips-openai -w    # asks for the key
export RETRO_CLIPS_OPENAI_KEY="$(security find-generic-password -s retro-clips-openai -w)"
```

## Rights to footage

The MIT licence covers this code only. It gives you no rights to match footage, club names, logos, player names or broadcasts. Use clips you filmed or have permission to use. Pixelating footage or replacing its audio does not remove someone else's copyright. This is not legal advice.

This project is not affiliated with any AI provider, or with any club, league, broadcaster or player.

## More

[Security](SECURITY.md) · [Contributing](CONTRIBUTING.md) · [Changes](CHANGELOG.md) · [MIT licence](LICENSE)
