---
titre: Search and replace
resume: Search in one file, in the whole workspace, find a file or a command with Ctrl+K, use the command palette, and replace safely.
ordre: 35
cles: search find replace ctrl f ctrl h ctrl shift f ctrl k palette regular expression case whole word file go to
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

There are four ways to search in NKCode. Pick one by what you look for.

| I look for… | I use | Keys |
|---|---|---|
| a word in the open file | the find bubble | Ctrl+F |
| a word in all files | the Search view | Ctrl+Shift+F |
| a file, a symbol or a command | the top bar | Ctrl+K |
| a NKCode command | the palette | Ctrl+P |

## In the open file

**Ctrl+F** opens the find bubble, at the top right of the editor. Type your text: the matches show up. Two buttons tune the search: **Aa** matches case, **ab** looks for whole words only. **F3** goes to the next match, **Shift+F3** to the previous one. **Esc** closes the bubble.

**Ctrl+H** adds the **Replace** field: you replace one match at a time, or all at once.

**Ctrl+G** goes to a line: type the number, then Enter.

## In the whole workspace

![The Search panel: the pattern at the top with the Aa, ab and .* buttons, the Replace field below it, then the results grouped by file.](images/recherche.webp)

In the picture: **1** the number of results and files; **2** the pattern; **3** the Aa (case), ab (whole word) and .* (regular expression) buttons; **4** the results, grouped by file.

The **Search** button of the left column opens the search across all files of the workspace. **Ctrl+Shift+F** does the same.

1. Type what you look for. Results come as you type. **Enter** searches right away.
2. Tune the search with the buttons of the field: **Aa** matches case, **ab** looks for whole words, **.\*** reads your text as a **regular expression**. The **…** button picks the files to include or to exclude, for example `*.h` or `src/**`.
3. Each line found shows the match highlighted. A click opens the file at that line.

NKCode does not search binary files, nor the `Build` and `.git` folders, nor what your `.gitignore` excludes.

### Replace everywhere

![The Replace field under the pattern, with the regular expression on and each result shown before and after.](images/remplacer.webp)

In the picture: **1** the Aa and .* buttons on; **2** the replacement text; **3** the button that replaces everything; **4** each result with the old text in red and the new one in green.

The chevron on the left of the field opens the **Replace** field (**Ctrl+Shift+H** too). You replace one match, all the results of one file, or everything. Before you confirm, the old text appears struck through next to the new one: read it again. In a regular expression, `$1` stands for the first group in parentheses.

## A file, a symbol or a command

![The search-everywhere bar with the start of a file name and the result offered below.](images/palette.webp)

In the picture: **1** the bar, opened with Ctrl+K; **2** the result, with its folder.

**Ctrl+K** puts the keyboard in the **Search everywhere…** bar, at the top of the window. Type part of the name of a file, a symbol or a command, choose with the arrows, confirm with Enter. **Esc** leaves the bar.

## The command palette

**Ctrl+P** opens the palette: every NKCode command, searchable by name, for example "Build", "Format Document" or "Capture". Commands that have a shortcut show it on the right. **Esc** closes the palette.

## Rename a name in the whole project

To change the name of a function or a variable everywhere, do not search and replace: put the cursor on the name and press **F2**. The **Rename** box replaces the old name with the new one in the whole workspace.
