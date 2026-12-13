---
titre: Extensions and the AI assistant
resume: Install themes, code snippets and languages, then get help from the AI assistant: choose the assistant and the mode, ask a question, accept or refuse a proposal.
ordre: 70
cles: extensions catalog nkext theme snippet language install uninstall ai assistant nkai ollama claude codex agent model conversation proposal key account
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Extensions

![The Extensions view of NKCode: the search, the Installed and Catalog tabs, and the list of installed extensions.](images/extensions.webp)

In the picture: **1** the button of the Extensions view; **2** the search; **3** the two tabs, **Installées** (installed) and **Catalogue** (catalog); **4** an extension, with its name, version and what it adds; **5** the **Désinstaller** (uninstall) button. In this version of NKCode, these labels are still in French.

An extension adds something to NKCode: a theme, code snippets, run configurations, a language. The **Extensions** button of the left column opens their view.

### What is installed

The **Installed** tab lists three kinds of extensions: those **built into** NKCode, those of **your profile**, and those **shipped with NKCode**, which you install without a connection. For each one, you can use it, open it or uninstall it.

### The online catalog

The **Catalog** tab lists the published extensions, by category: themes, code snippets, run configurations, languages. Without a connection, it tells you so, and the rest of NKCode keeps working.

### From a file

**Install from a file…** takes a **`.nkext`** package: a colleague sent it to you, or you wrote it yourself.

### Where to find the result

The themes of the extensions then appear in **Settings > Theme**, next to the NKCode themes. See [Settings and shortcuts](@/manuel/reglages-et-raccourcis).

## The AI assistant

![The AI assistant panel with the model list open.](images/assistant.webp)

In the picture: **1** the AI family; **2** the history and the new conversation; **3** the list of models of the family; **4** the box where you write; **5** the chosen model; **6** the mode (for example Agent); **7** the send button.

The assistant is a panel that opens on the right of the window. Open it with **Ctrl+Shift+A**, with the button of the small strip, or with the menu **AI > Toggle AI Assistant**.

### Choose the assistant

The list at the top is called **AI family**. It changes the assistant, each with its own settings. Depending on your machine, you find:

- **NkAI**, our assistant, which runs **on your machine**;
- **Ollama**, which also runs models **on your machine**, if you installed it;
- **Claude Code**, the **Anthropic API** and **Codex**, which are **remote** services.

A remote assistant needs an account or a key. You set them in **Settings > Accounts**. Keys go into your system vault, never in clear text in a file. A remote service can cost money: check the terms of your subscription.

> [!attention] Known problem
> In the list of families, the name "API Anthropic (clé)" can show a badly encoded character in place of the "é".

### Ask a question

1. Write your request in the field at the bottom: "Ask the AI…".
2. Press **Enter**, or click the arrow, to send it.

### The model and the mode

- The **model** pill chooses the model of the assistant that answers.
- The **mode** decides what the AI can do. In **Agent** mode, it can act in the workspace. In the other mode, it only answers.

### Conversations

The **+** starts a new conversation. The **clock** reopens the old ones.

### Code proposals

When the AI proposes code, the proposal opens in a **tab**. You **accept** it or you **refuse** it.

### The AI menu

The **AI** menu gives shortcuts for common requests. Select some code, then choose: **Explain Selection**, **Fix Selection**, **Optimize Selection**, **Generate Tests**, **Generate Documentation** or **Code Review**. **Generate Commit Message** writes a message for your current changes.

The command **AI: suggestions while typing (turn on / off)**, in the palette, turns on or off the suggestions that arrive while you write.

### Stay critical

An AI makes mistakes. Read each proposal, build, run the tests, and only then commit with Git.
