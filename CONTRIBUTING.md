# Contributing

1. Run `python3 -m unittest discover -s tests`.
2. Run `claude plugin validate . --strict`.
3. Install the secret scan once with `pre-commit install`.

**Never commit match footage, stills from it, club logos or API keys.** Tests must generate their own clips. Use made-up teams and players in examples. Contributions are accepted under the MIT licence.

A new sport should be its own skill next to `football`. Share code only once two sports need it.
