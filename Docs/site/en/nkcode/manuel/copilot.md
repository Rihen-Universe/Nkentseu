---
titre: Copilot, as an extension
resume: Install the Copilot extension and GitHub's official server, sign in yourself with a one-time code, accept or dismiss a greyed-out suggestion, disable or remove the extension, and know what goes over the network.
ordre: 75
cles: copilot github extension suggestion ghost text completion tab escape sign in one-time code npm node language server disable remove network proxy telemetry
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech -->

## What the extension does

The **Copilot (GitHub)** extension shows Copilot's suggestions in the editor: a greyed-out text appears after your
cursor when you pause typing. **Tab** accepts it, **Esc** dismisses it.

It goes through **GitHub's official language server** (`@github/copilot-language-server`). NKCode does not ship it:
you install it once on your machine, and NKCode starts it as its own process, without a window. As long as the
extension is not installed, or is disabled, nothing starts.

## Install

1. **Node 22.13 or later.** NKCode looks for it in the `PATH`.
2. **GitHub's server** (about 30 MB). In a console:

   ```
   npm install --omit=optional --prefix "<your NKCode profile>/outils/copilot-language-server" @github/copilot-language-server
   ```

   The `--omit=optional` option skips the optional binaries (about 400 MB) that NKCode does not need. A global
   installation (`npm install -g`) is found too.
3. **The extension.** Open the **Extensions** view, **Installed** tab: "Copilot (GitHub)" ships with NKCode. Install
   it. Under its row, a band shows Copilot's state. If the server is missing, the band says so and offers
   **Install the server…**: the command above, run only with your consent.

If Node or the server live elsewhere, write it in `~/.nkcode/copilot.cfg`:

```
serveur = E:/Tools/copilot-language-server
node    = C:/Programs/node/node.exe
```

You also need **a GitHub account with Copilot**. The free plan "Copilot Free" gives suggestions, within its monthly
quota. Using Copilot is governed by GitHub's terms of service.

## Sign in yourself

1. In the extension's band, the state reads "Copilot: not signed in", with the message of GitHub's server.
2. Click **Sign in**. GitHub's server returns a **one-time code**; the band shows it, with the address
   `https://github.com/login/device`.
3. Click **Continue in the browser**. GitHub's page opens: sign in **on GitHub's website**, enter the code, accept.
   NKCode never asks for a password.
4. Come back to NKCode: within a few seconds the state becomes "Copilot: signed in".

Your credentials are kept by GitHub's server itself (in `%LOCALAPPDATA%\github-copilot` on Windows), not by NKCode.
**Sign out**, in the same band, forgets them.

## Greyed-out suggestions

- Suggestions are requested **only when Copilot is signed in**, and only for the tab you are typing in.
- Pause typing for a moment: the suggestion appears in grey after the cursor.
- **Tab** inserts it. **Esc** removes it. Typing something else, moving the cursor or switching tabs removes it too.

## Disable, remove

- **Disable** (in the band): the server stops and no longer restarts; your settings stay. **Enable** turns it back on.
- **Uninstall** (in the Extensions view): the extension leaves your profile and the server stops. The server installed
  by npm stays where you put it: delete its folder if you no longer want it.

## What goes over the network

- **NKCode itself does not talk to GitHub.** GitHub's server, started by NKCode, does.
- At startup, **even without an account**, GitHub's server opens a connection to GitHub. That connection is its own.
- Once signed in, when a suggestion is requested, the server sends the Copilot service the useful text around your
  cursor (the file you are typing in, and sometimes snippets of other open files), to compute the suggestion.
- NKCode turns Copilot's telemetry off (`telemetry.telemetryLevel = off`).
- NKCode empties the `GH_TOKEN`, `GITHUB_TOKEN`, `GH_COPILOT_TOKEN` and `GITHUB_COPILOT_TOKEN` variables for the
  server: the only way in is signing in through the browser.
- The server follows your system proxy (`HTTPS_PROXY`, `HTTP_PROXY`).
- NKCode's test benches run the server **cut off from the outside**: a closed proxy on `127.0.0.1`, and a record of
  the connections proves that none leaves the machine.

## Not there yet

Chatting with Copilot and choosing a model go, at GitHub, through the "GitHub Copilot CLI" tool. NKCode does not ship
it; you will install it yourself through GitHub's official channel, with your own connection.

See also [Extensions and the AI assistant](@/manuel/extensions-et-ia).
