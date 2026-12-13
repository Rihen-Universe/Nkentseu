---
titre: Common problems and their solutions
resume: The build buttons that are off, a build that fails, no compiler, Git missing, an update that will not install, a silent AI assistant, and how to report a problem.
ordre: 95
cles: problem error fault solution buttons off build fails compiler git network offline update ai key menu greyed report capture
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

Look for your case in the list, then follow the steps.

## The Build and Run buttons are off

![The four questions to ask when the Build and Run buttons are off.](images/problemes-flux.webp)

Answer the steps in order. The detailed actions are in the list that follows.

NKCode builds **Jenga workspaces**. Without a `.jenga` file in the open folder, there is nothing to build: the folder opens in simple editing, and the buttons stay off.

- Open the folder that holds the `.jenga` file: **File > Open Workspace (.jenga)…**.
- Or create a workspace: **Home > New Jenga workspace…**.
- If you just added a `.jenga` file to the open folder, wait a moment: NKCode detects it and turns the buttons on by itself.

See [Open or create a project](@/manuel/ouvrir-un-projet).

## The list of projects is empty

Jenga reads your `.jenga` file to find the projects. If Jenga cannot read it, the list stays empty. Open the file and look for the error in the **Output** panel. If the file is fine, update Jenga: **Help > Update > Mettre a jour Jenga**.

## The build fails

1. Open the **Problems** panel and read the **first** error.
2. Try **Rebuild all**.
3. Check the target pill: the right project, the right platform, the right configuration.
4. Update Jenga if the error says nothing clear.

See [Build, run and debug](@/manuel/construire-et-lancer).

## No compiler is found

Open **Home > Toolchains**: you see the compilers that Jenga detected. If there is none, install a compiler, or install NKCode again with the **complete** installer, which brings one. See [Install NKCode](@/manuel/installer).

## Windows or the antivirus blocks NKCode

NKCode is not yet signed: Windows shows "unknown publisher" and some antivirus programs give a false alarm. The steps are in [Install NKCode](@/manuel/installer).

## Git does not answer, or the Git panel is empty

- The panel says "git is missing": install Git on your machine, then reopen NKCode.
- The panel says the folder is not a repository: click **Create a repository here (git init)**, or open the right folder.
- A push or a pull fails: read the Git message that the panel shows. It comes from Git itself.

See [The terminal and Git](@/manuel/terminal-et-git).

## I have no network

Writing, building and running work without a network. Only the extension **catalog**, the **online** update, cloning a repository and the remote AI assistants need one. To update without a network, use **Update from a folder or a zip…**. See [Update](@/manuel/mettre-a-jour).

## The update will not install

- NKCode is in a protected folder: it opens the release page. Download the version and install it yourself.
- The archive is refused: its size or its fingerprint does not match. Download it again.
- Nothing works: use **Go back to the previous version**, if the entry exists.

## The AI assistant does not answer

1. Look at the **AI family** chosen, at the top of the panel.
2. For a remote assistant, check your key or your account in **Settings > Accounts**.
3. For **Ollama**, check that Ollama is installed and running. For **Codex**, the list tells you what to configure.
4. Try **NkAI**, which runs on your machine.

See [Extensions and the AI assistant](@/manuel/extensions-et-ia).

## A menu entry is greyed out

Hover over it: NKCode tells why, for example "No breakpoint set" or "Nothing is running".

## I do not see the menus

Click the three-line icon at the top left. To keep them visible, tick **Always-visible menus** in **Settings > Theme**.

## The text is too small or too big

**Ctrl+wheel** changes the size of the area under the mouse: the editor, the terminal or the explorer, each its own. **Ctrl+0** resets the zoom. The general text size is in **Settings > General**.

## Strange errors when I open a folder that contains my workspace

If you open a folder that **contains** your workspace without being one, NKCode follows the settings of the nearest workspace. If you still see false include errors, open the workspace folder directly. See [The Explorer, the pinned scroll and the container folder](@/manuel/explorateur-epingle-conteneur).

## Known problems

These faults are known. They do not stop you from working.

- The Jenga update entry is written "Mettre a jour Jenga", without an accent.
- The entries of the **Git** menu have English names, and **Pull Request** is greyed out there.
- In the list of AI families, "API Anthropic (clé)" can show a badly encoded character.

## Report a problem

**Help > Report Issue** opens the page where you write your report. Help us understand it:

1. Say what you wanted to do, and what happened.
2. Give the NKCode version: **Help > About NKCode**.
3. Attach a picture: the **Capture** button, in the status bar, takes a picture of the NKCode window.
4. If you can, copy the error message from the **Output** or **Problems** panel.
