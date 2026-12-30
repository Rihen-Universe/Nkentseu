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

### Language servers (from version 1.9.4)

For C and C++, NKCode uses clangd. For Python, Lua and `.jenga` files, it uses the language server of the language, if it is installed on your machine: `pyright` for Python and Jenga (`npm install -g pyright`), `lua-language-server` for Lua. NKCode installs nothing by itself.

- The server starts the first time you open a file of the language. It underlines errors, offers completion (**Ctrl+Space**, and after a dot), shows the hover card, and serves **Go to Definition** (**F12**), **Go to References** (**Shift+F12**) and rename (**F2**).
- `.jenga` files are served as Python, with the types from your project's `.jenga-typings` folder.
- A server with no tab of its language for five minutes stops. If it uses too much memory (1 GB, 512 MB for Lua), NKCode restarts it and says so.
- A missing server is reported **only once** in the status bar and in the Output, with what to install. Editing goes on without it: highlighting, word completion and NKCode's own script checks remain.

### Several cursors

**Ctrl+Shift+D** adds a cursor on the next occurrence of the word, **Ctrl+Shift+L** on all occurrences. One keystroke changes them all. The submenu **Edit > Multi-Cursor** also adds a cursor above or below.

### Two tab groups side by side (from version 1.9.4)

**View > Split Editor** splits the editor into two tab groups. The second one opens with a copy of the tab you were looking at, at the same place. The same gesture: **Ctrl+\\**, or the **Split** button on the right of each tab bar (next to ▾ and +). Two groups at most: once the editor is split, the button is greyed out and its tooltip says so. Without a split view, drag a tab to the right edge of the editor: the right half lights up, and the tab dropped there opens a group on the right.

- Each group has its own tab bar and as many tabs as you like. The Welcome tab, images, PDFs, previews and the built-in viewers open in either one.
- The group you type in has a coloured line above its tab bar, and its front tab a solid pill; the front tab of the other group only has a recessed pill. A click in the other group gives it the keyboard.
- In a narrow group, the Welcome tab folds into a single column, with no horizontal scrolling.
- A file you open (explorer, search, go to definition) goes into the group you type in.
- To move a tab to the other group, drag it onto that group, or right click it and choose **Move to Other Group**. Without a split view, the same entry is called **Move into New Group**: it opens the split view with that tab on the right.
- The same file in both groups is one single text: what you type on one side shows on the other. Each group keeps its own cursor and scroll position. Its cross closes it only in its own group.
- Closing the last tab of a group closes the group. **View > Close Split View** goes back to one group, which keeps all the tabs.
- The bar between the two groups can be dragged with the mouse to widen one or the other.
- The layout (the tabs of each group, the one you type in) comes back the next time the folder is opened.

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
