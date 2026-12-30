# Unattended rendering with your own API key

The normal workflow needs no API key. Use this only when the user asks for it, or when the assistant they are using cannot view images.

`auto` sends up to eight still images of each new clip, plus the timeline instructions, to a model the user chooses. The video file and its audio stay on the computer. Hosted services charge for each request.

    python3 "$S/scripts/reel.py" auto Inbox --out Reels --provider openai --model MODEL

The model must accept images. Ask the user which model to use, or check the provider's current model list. Do not guess a name.

| Provider | Option | Key variable |
|---|---|---|
| Anthropic Claude | `--provider claude` | RETRO_CLIPS_CLAUDE_KEY |
| OpenAI | `--provider openai` | RETRO_CLIPS_OPENAI_KEY |
| Google Gemini | `--provider gemini` | RETRO_CLIPS_GEMINI_KEY |
| xAI Grok | `--provider grok` | RETRO_CLIPS_GROK_KEY |
| DeepSeek | `--provider deepseek` | RETRO_CLIPS_DEEPSEEK_KEY |
| Mistral | `--provider mistral` | RETRO_CLIPS_MISTRAL_KEY |
| OpenRouter (many models) | `--provider openrouter` | RETRO_CLIPS_OPENROUTER_KEY |
| Anything else | `--endpoint URL` | RETRO_CLIPS_CUSTOM_KEY, optional |

- `--endpoint` takes the full address of any service that accepts OpenAI-style Chat Completions with images. A local model, such as one in Ollama at `http://localhost:11434/v1/chat/completions`, needs no key and keeps the images on the computer. A remote address also needs `--allow-host HOST`, because it will receive the images and the key. Plain HTTP is accepted only for this computer.
- Keys are read only from the variables above, and each goes only to its own provider. Never put a key in a file, a prompt, a command argument or a log, and never ask the user to paste it into the chat.
- The command says what will be sent and asks before the first request. For a scheduler, add `--yes` once the user has agreed to the uploads and the charges.
- Finished clips are skipped and saved plans are reused, so running it again does not pay twice. The model's reply is kept as reply.json. If a plan is rejected, correct it and use `render`.
- Accuracy differs between models, and a single pass gives approximate timing and overlay positions. Review each video before publishing it.
