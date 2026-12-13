---
titre: Write code: the explorer and the editor
resume: Browse your files, write in the editor, the basic gestures, and the built-in viewers for images, PDF, Markdown, tables and JSON.
ordre: 30
cles: editor explorer file tab completion comment undo rename F2 gutter breakpoint multi-cursor viewer image pdf markdown csv json save
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## The explorer

The **Files** button, at the top of the left column, shows the tree of your workspace.

- A click on a file opens it in a tab. A click on a folder expands it.
- The **filter field** keeps the files whose name contains what you type. The cross clears the filter.
- The buttons in the header create a **new file** or a **new folder** in the chosen folder: you type the name right in the tree, Enter confirms. Another button **collapses all**. The three-dot menu adds a folder to the workspace, shows the file in your system file manager, or refreshes the tree.
- A **right-click** on an item offers to rename it, delete it, copy its path, and opens its **Properties** card (size, dates, path).

## Tabs and saving

Each open file has its tab. A dot on the tab means the file has unsaved changes.

- **Ctrl+S** saves. **Ctrl+Shift+S** saves under another name.
- The menu **File > Auto Save** chooses between **Off** and **After Delay** (about ten seconds).
- **File > Revert File** takes the version on disk again. Ctrl+Z can go back after that.

## The editor

![The editor with a C++ file open: the tree, the tab, the file path, the line numbers, the minimap and the current line.](images/editeur.webp)

In the picture: **1** the file tree; **2** the file tab (the dot says it is not saved); **3** the file path; **4** the line numbers (the gutter); **5** the minimap; **6** the current line.

The cursor lands where you click. The colors follow the language of the file. The faint vertical lines are the indentation guides, one per level.

| Gesture | Keys |
|---|---|
| Start or end of the file | Ctrl+Home, Ctrl+End |
| Undo, redo | Ctrl+Z, Ctrl+Y (or Ctrl+Shift+Z) |
| Duplicate the line or the selection | Ctrl+D |
| Delete the line | Ctrl+Shift+K |
| Move the line | Alt+↑, Alt+↓ |
| Duplicate the line upward or downward | Shift+Alt+↑, Shift+Alt+↓ |
| Insert a line below, above | Ctrl+Enter, Ctrl+Shift+Enter |
| Select the line | Ctrl+L |
| Comment the line | Ctrl+/ |
| Comment a block | Ctrl+Shift+/ |
| Indent, outdent | Ctrl+], Ctrl+[ |
| Go to a line | Ctrl+G, then the number, then Enter |
| Rename a name in the whole workspace | F2, with the cursor on the name |
| Wrap long lines at the width of the editor | Alt+Z |
| Enlarge or shrink the text of the area under the mouse | Ctrl+wheel, or Ctrl++ and Ctrl+- |
| Fold all, unfold all | Ctrl+K then Ctrl+0, Ctrl+K then Ctrl+J |

The **Edit** menu holds all these gestures, plus **Cut**, **Copy**, **Paste**, **Paste as Plain Text**, **Format Document** and **Snippets**.

### Completion

**Ctrl+Space** suggests words from the file and the project. The arrows choose, Tab or Enter accept, Esc closes. The list also opens by itself while you type.

### Several cursors

**Ctrl+Shift+D** adds a cursor on the next occurrence of the word, **Ctrl+Shift+L** on all occurrences. One keystroke changes them all. The submenu **Edit > Multi-Cursor** also adds a cursor above or below.

### The gutter

On the left of the text, the gutter shows the line numbers, the arrows to **fold** a block, and the **breakpoint** column. A click in this column, or **F9**, sets a breakpoint on the line. See [Build and run](@/manuel/construire-et-lancer) to debug.

### Problems in the code

![A warning in the editor: the mark in the gutter, the underlined word, the inline message and the counter at the top right.](images/editeur-problemes.webp)

In the picture: **1** the mark in the gutter; **2** the underlined word; **3** the message, written on the line; **4** the warning counter.

The errors and warnings of the last build are listed in the problems panel. **F8** jumps to the next problem, **Shift+F8** to the previous one. The **Go** menu also offers **Go to Definition** and **Go to References** for the name under the cursor.

## The built-in viewers

A file that is not text opens in its viewer, without leaving NKCode.

| File | What you can do |
|---|---|
| Image (PNG, JPG, BMP, GIF, TGA…) | Zoom with the wheel, fit to the window, see the real size and the dimensions. |
| PDF | Turn pages, zoom, search in the text. |
| Markdown (`.md`) | Read the formatted document: titles, lists, code, tables, formulas, diagrams. A button in the bar switches to the source. |
| CSV, TSV | Read aligned columns, sort, search. |
| JSON | Fold and unfold the tree of values, next to the text. |
| Audio, video | Listen to or watch the file. |
| Whiteboard (`.nktableau`) | Draw and note ideas. |

A `.jenga` file can be read in **four ways**: the **code**, the **graph** of the projects, the layered **architecture**, and the **configuration**. In the configuration, each field rewrites the file directly.
