# Security policy

## Report a vulnerability

Please report it privately: open the repository's
[Security tab](https://github.com/stdarg/OpenGoldBox/security/advisories/new)
and choose **Report a vulnerability**. Do not open a public issue or pull request
for it. Say what an attacker can do, how to reproduce it, and the version or
commit you tested.

Fixes go to `main` and the next release; older releases are not patched.

## What counts

- A save, game folder, Unlimited Adventures design or asset pack that runs code,
  writes outside the game's own folders or corrupts memory.
- A way past the asset pack catalog's signature or a pack's checksum.
- A build script, workflow or tool here that runs code it should not trust.

A malformed file that the game refuses, or that only stops the game, is an ordinary
bug: open an issue.

## Downloads

Get the game only from this repository's
[Releases](https://github.com/stdarg/OpenGoldBox/releases). The packages are not
signed by a verified developer, so macOS and Windows warn before the first start.
