---
titre: Open or create a project
resume: The NKCode Home page: create a workspace, open a folder, clone a Git repository, try a Jenga example, find your recent projects.
ordre: 20
cles: workspace folder open create new wizard jenga clone git example recent pin home first project console
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Words to know

- A **workspace** is your project's folder, with its `.jenga` file. This file describes what you build: the projects, the languages, the platforms.
- A **project** is one thing to build inside the workspace: a program, a library, a game. A workspace can hold several.
- **Jenga** reads the `.jenga` file and builds the projects. NKCode talks to it for you.

## The Home page

![The Home page with its five numbered start actions, the shortcuts and the recent projects.](images/accueil.webp)

In the picture: **1** new Jenga workspace; **2** open a folder; **3** clone a Git repository; **4** open an example; **5** join a live session; **6** the shortcuts; **7** the recent projects.

The Home page shows when you start NKCode, and each time no file is open. It offers six actions.

| Action | What it does |
|---|---|
| **New Jenga workspace…** | Opens the wizard: you pick the language, the platforms and the configurations, then NKCode creates the folder. |
| **Guide** | Opens the list of interactive guides. |
| **Open a folder…** | Opens a folder that already holds a `.jenga` file, or any folder. |
| **Clone a Git repository…** | Copies a repository (GitHub, GitLab or other) to your disk, then opens it. |
| **Open a Jenga example** | Copies an example shipped with Jenga to the folder of your choice, then opens it. |
| **Join a live session…** | Connects you to someone else's workspace to code together. |

Below these actions, the **recents** list keeps the workspaces you opened. The field at the top filters them by name or by folder. The star pins a workspace to the top of the list. The three-dot menu, or a right-click, offers to rename it, copy its path or remove it from the list: the folder itself stays on your disk.

## Create your first project

1. Click **New Jenga workspace…**. The wizard opens.
2. Give your project a **name**. Right next to it, the **location** tells where the folder will be created.
3. Keep **Console application** selected: it is a program with its `main()` function.
4. Click **Create workspace**. NKCode writes the folder, its `.jenga` file and this program, then opens it.
5. Click the hammer (**Build**), then the green triangle (**Run**). See [Build and run](@/manuel/construire-et-lancer).

The guide **My first project** (Help > Interactive guides…) shows these steps on screen. It creates nothing: you do the clicking.

## Open a folder

**File > Open Folder…** opens any folder. If it holds a `.jenga` file, NKCode reads its projects with Jenga and puts them in the top bar. If it does not, the folder opens in **simple editing**: the explorer, the editor, the terminal and Git work. Only the build buttons stay off, because there is nothing to build. If a `.jenga` file appears later in the folder (you created it, or Git fetched it), NKCode sees it and turns the buttons on by itself.

When you open a folder that **contains** several workspaces without being one, NKCode finds them in its sub-folders and lets you choose which one to open.

If a window already works on a folder, NKCode asks whether the new folder should **replace** the old one in this window, or open in a **new window**.

In the **File** menu you also find:

- **Open File…** and **Open Workspace (.jenga)…**;
- **Open Recent** and **Clear Recently Opened**;
- **Welcome**, which opens the Welcome tab, or brings it to the front if it is already open (from version 1.9.4; before, this entry was called **Start Screen…**). It is also in the command palette: **Fichier : Accueil**. When the editor is split, a closed Welcome tab opens again in the group you type in, and a Welcome tab already open in the other group takes the keyboard there;
- **New File** and **New Folder**, which create inside the open workspace.

## Clone a repository

Click **Clone a Git repository…**, paste the repository address, choose the destination folder. NKCode copies the repository with Git, then opens it. The Git tool must be installed on your machine: see [Terminal and Git](@/manuel/terminal-et-git).

## The Jenga examples

**Open a Jenga example** lists the examples shipped with Jenga: console, libraries, Android, Web, window… A field filters by name, by platform or by level. Pick one: NKCode copies it to the folder you choose, then opens it. Reading code that works is the best way to learn.

## The tools on the Home page

On the Home page, three entries help you see what Jenga found on your machine:

- **Toolchains**: the compilers that were detected;
- **Platforms**: Windows, Linux, Android, Web;
- **Settings**: the theme, the language, the tool paths, Git, your accounts. See [Settings and shortcuts](@/manuel/reglages-et-raccourcis).
