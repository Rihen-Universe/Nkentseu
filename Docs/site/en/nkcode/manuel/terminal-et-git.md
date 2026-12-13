---
titre: The terminal and Git
resume: The real built-in terminal, the Git panel to stage, commit, pull and push, the history, the branches, and the Git menu.
ordre: 50
cles: terminal powershell shell git commit push pull branch history conflict stash repository init clone differences git menu
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## The terminal

![The Terminal panel: the shell tab, the button that opens a new terminal and the output of Jenga.](images/terminal.webp)

In the picture: **1** the shell tab; **2** the **+** button, for another terminal; **3** the output of the `jenga` command.

The terminal is a real terminal: **PowerShell** on Windows, your shell on Linux and macOS. It opens in the folder of your workspace. Type your commands as anywhere else: `git`, `jenga`, your programs.

- The terminal button, in the small strip at the bottom left, opens or closes the panel. When you fold it away, another click brings it back as it was.
- The **+** of the tab opens another terminal. The cross of the terminal closes it. You can have several.
- **Ctrl+wheel** enlarges or shrinks the text of the terminal only, without touching the editor.
- The command **Terminal: short prompt (hide my paths) / full**, in the palette (Ctrl+P), shortens the prompt. It is useful for a screenshot or a video.

Jenga commands work in this terminal, even if you did not install Jenga separately: NKCode brings its own.

The program started by **Run** does not write in the terminal, but in the **Output** panel. See [Build and run](@/manuel/construire-et-lancer).

## The Git panel

![The Git panel: the branch, the fetch, pull and push buttons, the commit message, the staged files and the history.](images/git-panneau.webp)

In the picture: **1** the branch, with what you are ahead and behind; **2** fetch, pull, push; **3** the message and the commit button; **4** the staged and unstaged files; **5** the history.

![The Git panel, showing the detail of a commit: the author, the message, the list of changed files and the differences line by line.](images/git.webp)

In the picture: **1** the **Back** button to the list; **2** the author, the date and the identifier; **3** the commit message; **4** the changed files; **5** the difference of the chosen file, removed line in red and added line in green.

The **Git** button of the left column opens the version control of the workspace. What you see comes from real `git` commands: the panel invents nothing. If Git is not installed, or if the folder is not a repository, the panel tells you with Git's own message, and offers **Create a repository here (git init)**.

### The branch and the remote

At the top, you see your **branch** and how far it is from the remote repository. The buttons **Fetch**, **Pull** and **Push** send and receive changes. For a branch that has no remote yet, the button is called **Publish**. A long command can be cancelled. An action that loses work asks for your confirmation first.

### Commit your changes

1. **Tick** the files to stage.
2. Write the commit **message** in the field.
3. Click **Commit**.

A click on a file shows its differences, line by line: removed lines in red, added lines in green.

### History and branches

Further down, sections that you can fold as you like show:

- the **history** as a graph; a click on a commit shows its author, its message and its files;
- the local and remote **branches**;
- the **stashes**, to put your changes aside;
- the **conflicts** to resolve, when a merge or a pull meets your changes;
- the **GitHub pull requests**, after you connect your account.

### Your name for commits

Git signs each commit with a name and an address. In **Settings > Git**, you write them once. See [Settings and shortcuts](@/manuel/reglages-et-raccourcis).

## The Git menu

The **Git** menu of the menu bar runs Git commands **in the terminal** and shows the result: **Status**, **Init**, **Push**, **Pull**, **Fetch**, **Sync (pull + push)**, **Stage All**, **Branches**, **Stash**, **Apply Stash**, **History**, **Diff** and **Blame** (for the active file). The **Commit** entry opens the Git panel.

> [!attention] Known problem
> The entries of the Git menu have English names, even when NKCode is in French, and the **Pull Request** entry is greyed out with the note "coming soon". Manage GitHub pull requests in the Git panel.

## For commands the panel does not offer

Use the terminal. The panel and the terminal work on the same repository: what you do in one shows in the other.
