---
titre: Settings, themes and keyboard shortcuts
resume: Where to set the language, the theme, the paths, Jenga, Git and your accounts, how to change the look, and the list of keyboard shortcuts you need to know.
ordre: 90
cles: settings preferences language theme accent font paths jenga git accounts shortcuts keyboard toolchain appearance menus visible minimap zoom
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Open the settings

![The File menu, with the Preferences entry at the bottom.](images/reglages-menu.webp)

In the picture: **1** the **Preferences** entry, which opens the settings.

There are two doors:

- the **Settings** button of the Home page;
- the menu **File > Preferences**.

The settings are grouped in eight sections. **Esc** closes them.

| Section | What you set there |
|---|---|
| **General** | The language, the fonts, the text size, the home page at startup. |
| **Paths** | Where your tools and your workspaces live. |
| **Jenga** | The Jenga in use and its build options. |
| **Theme** | The look: theme, accent color, menus, bottom panel, icons. |
| **Toolchain** | What Jenga found on your machine: compilers and platforms. |
| **Git** | Your name and your address for commits, and the settings of the Git panel. |
| **Accounts** | The accounts of the AIs and of services. Keys go into your system vault, never in clear text. |
| **Shortcuts** | The keyboard shortcuts of NKCode and the mouse gestures. |

## Change the theme

![The Theme section of the settings, with the theme list open.](images/reglages-theme.webp)

In the picture: **1** the sections; **2** the theme list; **3** the **Apply** button.

In **Theme**, you find the built-in themes, light and dark, then those of the extensions you installed. The choice applies at once.

- The **accent color** colors the solid buttons and the selections. Type it in hexadecimal, for example `#3B82F6`.
- **Always-visible menus** keeps the menu bar displayed.
- **Bottom panel across the full width** stretches the terminal and the output under the side columns; otherwise they stay under the editor.
- The set of **icons** follows the theme. More themes install from the **Extensions** view. See [Extensions and the AI assistant](@/manuel/extensions-et-ia).

The **View** menu also offers **Theme…**, **Fonts…** and **Languages…**, as well as:

| Entry | Effect |
|---|---|
| **Minimap** | Shows or hides the overview of the file, at the right of the editor. |
| **Multi-Row Tabs** | Puts the tabs on several lines. |
| **Breadcrumbs** | Shows the path of the file above the text. |
| **Word Wrap** (Alt+Z) | Wraps long lines at the width of the editor. |
| **Zoom In**, **Zoom Out**, **Reset Zoom** | Ctrl++, Ctrl+-, Ctrl+0. |
| **Reset Layout** | Puts the panels back in their original place. |

## Keyboard shortcuts

![The most useful shortcuts, as the Home page shows them.](images/raccourcis.webp)

In the picture: **1** the shortcuts panel of the Home page; **2** each command and its key combination.

The full list is in **Help > Keyboard Shortcuts Reference**, and in **Settings > Shortcuts**. Here are the ones to know first.

| Keys | Effect |
|---|---|
| **Ctrl+P** | The command palette. |
| **Ctrl+K** | "Search everywhere": a file, a symbol, a command. |
| **Ctrl+S**, **Ctrl+Shift+S** | Save, save as. |
| **Ctrl+N** | New file. |
| **Ctrl+Z**, **Ctrl+Y** | Undo, redo. |
| **Ctrl+F**, **Ctrl+H** | Find, replace in the file. |
| **Ctrl+Shift+F**, **Ctrl+Shift+H** | Find, replace in the whole workspace. |
| **Ctrl+G** | Go to a line. |
| **F2** | Rename the name under the cursor, in the whole workspace. |
| **Ctrl+/** | Comment or uncomment the line. |
| **Ctrl+B** | Build. |
| **Ctrl+R** | Run. |
| **F5** | Debug. |
| **F9** | Set or remove a breakpoint. |
| **F8**, **Shift+F8** | Next, previous problem. |
| **Ctrl+Shift+A** | Open or close the AI assistant. |
| **Ctrl+Shift+N** | New window. |
| **F1** | The documentation. |
| **Ctrl+Q** | Quit. |
| **Esc** | Close what is open on top: palette, bubble, box. |

### On the Home page

When the Home page is displayed, other keys are added.

| Keys | Effect |
|---|---|
| **Ctrl+N** | New workspace (opens the wizard). |
| **Ctrl+O** | Open a workspace. |
| **Ctrl+Shift+O** | Open a folder. |
| **Ctrl+G** | Clone from Git. |
| **Ctrl+,** | The settings. |
| **Ctrl+1** to **Ctrl+6** | Go to Home, to Open, to New workspace, to Clone, to Toolchains, to Settings. |
| **↑**, **↓**, **Enter** | Browse the recents, open the chosen recent. |
| **Ctrl+F** | Filter the recents. |
| **Ctrl+P** | Pin or unpin the chosen recent. |
| **Ctrl+Shift+C** | Copy the path of the chosen recent. |

> [!note] The same key, two meanings
> On the Home page, **Ctrl+N**, **Ctrl+G** and **Ctrl+P** do not mean what they mean in the editor. As soon as a file is open, the editor shortcuts count.

## The interactive guides

To learn the gestures by practising them, open **Help > Interactive guides…** and start the guide **Keyboard shortcuts**. It makes you type each shortcut in a practice file, outside your project: nothing else is touched.
