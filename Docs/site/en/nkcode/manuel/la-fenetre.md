---
titre: The NKCode window
resume: A tour of the window: the menus, the search bar, the build buttons, the explorer, the editor, the AI assistant, the terminal and the status bar.
ordre: 15
cles: window interface menus toolbar explorer editor terminal assistant strip panel target pill ctrl k palette
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## The tour in one picture

![The NKCode window with a workspace open: menus and search at the top, explorer on the left, editor in the middle, AI assistant on the right, terminal at the bottom.](images/fenetre.webp)

In the picture: **1** the menus and the search; **2** the target pill and the build buttons; **3** the six views on the left; **4** the file tree; **5** the editor; **6** the AI assistant; **7** the strip of panels; **8** the bottom panel; **9** the status bar.

## At the top

- **The menus**: File, Edit, View, Go, Run, Debug, Git, AI, Tools, Window and Help. If you do not see them, click the three-line icon at the top left. In the appearance settings you can keep them always visible. A greyed-out entry tells you why it is greyed out when you hover over it.
- **The "Search everywhere…" bar** (Ctrl+K). Type a file name, a symbol or a command, without leaving the keyboard.
- **The target pill**. It tells what **Run** will build and start: which project, which platform, which configuration.
- **The build buttons**, from left to right: Run (the green triangle, Ctrl+R), Debug (F5), Build (the hammer, Ctrl+B), Rebuild all, Clean and Tests.

## On the left: the explorer and its views

Six buttons change the left view: the **files**, the **search**, **Git**, the **Jenga projects**, the **extensions** and the **live session**. The file tree shows the folder you opened.

## In the middle: the editor

Each open file has its tab. The **Home** page is a tab like the others: it comes back when no file is open. A file that is not text opens in its viewer: image, PDF, Markdown, CSV table, JSON. See [Write code](@/manuel/editer).

## On the right: the AI assistant

The assistant panel opens with Ctrl+Shift+A. See [Extensions and AI assistant](@/manuel/extensions-et-ia).

## At the bottom: the panels

A small strip of buttons, at the far left of the bottom, opens one panel at a time:

- the **terminal**;
- the **output**, where Jenga writes what it compiles and where your program writes what it prints;
- the **problems**, the list of errors and warnings of the last build;
- the **profiling**, which shows what your program measures while it runs.

The terminal button folds the terminal away when you want more room for code, and brings it back as it was.

## The status bar

At the very bottom you read the NKCode version, the Jenga version in use, the chosen configuration, the line and column of the cursor, the indentation, the file encoding and the line ending. Two buttons live there as well: **Capture** takes a picture of the NKCode window, and **Direct** opens live broadcasting and working together.

## The command palette

Ctrl+P opens the palette: every NKCode command, searchable by name. Esc closes it, like almost everything that opens on top of the window.

## Several windows

Ctrl+Shift+N opens another NKCode window, for another workspace. The **Window** menu also offers to save and restore the layout of the panels, or to reset it.
