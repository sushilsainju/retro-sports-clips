# Security

## Report a problem

Use **Report a vulnerability** on this repository's Security tab. Please do not open a public issue, and never include an API key or private footage. Only the latest release gets fixes.

## What runs on your computer

- Python scripts with no third-party packages.
- A small C++ program, compiled from the source in this repository each time you render, then deleted.
- Your own copy of FFmpeg. Keep it updated, because it is the part that reads video files.

Rendering makes no network calls. Only the optional `auto` command does, and only after approval.

## Protections

- Only MP4, MOV, MKV, WebM and AVI content is opened. Playlists renamed as video, which could point to other files or web addresses, are refused.
- File size, resolution, shape, length and FFmpeg processing time are limited.
- Images go only to the provider you name. Each provider has its own key variable, so a key is never sent to a different one. Any other remote address also needs `--allow-host`. Redirects are refused.
- The key is never saved, printed or passed as a command argument.
- Model replies are treated as data and checked before use. Existing videos are never overwritten.

These lower the risk but do not make an untrusted video completely safe. A flaw in FFmpeg could still be exploited, so be careful with clips from strangers.
