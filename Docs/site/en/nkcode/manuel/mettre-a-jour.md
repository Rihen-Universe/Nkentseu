---
titre: Update NKCode and Jenga
resume: The Help > Update submenu: online, from a folder or a zip when the network is cut, go back to the previous version, and update Jenga alone.
ordre: 80
cles: update version online folder zip manifest go back previous jenga restart sha-256 offline
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

Everything happens in the menu **Help > Update**. It has four entries. You can update NKCode without touching Jenga, and Jenga without touching NKCode.

![The Update submenu of the Help menu: Online, Update from a folder or a zip, Go back to the previous version, Update Jenga.](images/maj.webp)

In the picture: **1** Online; **2** from a folder or a zip; **3** go back to the previous version; **4** update Jenga.

## Online

![The path of an online update: read the list, download, check, restart, new version.](images/maj-chemin.webp)

Read the path from left to right. At step **3**, an archive that does not match is refused: nothing is installed.

This is the normal way. The **Online** entry shows the state next to its name.

1. Click **Online**. NKCode reads the list of published versions.
2. If a newer version exists, the entry says so: "Version x.y.z available". NKCode **downloads it in the background**: you keep working. The entry shows the percentage, the size and the time left; a click on it opens the details.
3. NKCode **checks** the archive: its size, then its SHA-256 fingerprint. An archive that does not match what is announced is refused, and nothing is installed.
4. When everything is ready, the entry becomes **Restart to update (x.y.z)**. Click it when you want.
5. If you have modified files, NKCode asks: **Save and restart**, or **Restart without saving**.
6. NKCode restarts in the new version, and tells you so.

By default, NKCode also looks for an update **at startup**. You can turn this off in **Settings**, section **Updates**.

If you are offline, NKCode says so, then tries again at the next startup.

### When NKCode cannot update itself

- If NKCode is in a folder that it cannot modify (for example `Program Files`), it says so. The entry then opens the release page: download the new version and install it yourself.
- A development build does not update automatically.

## From a folder or a zip

Use **Update from a folder or a zip…** when the network is cut, or too slow for the download.

1. On another machine, or later, get the file `NKCode-win64.zip` **and** the file `manifeste.json` from the releases page. Put them in the same folder.
2. Click the entry. A box asks you to choose the **zip** (with its `manifeste.json` beside it) or the **folder** that holds both.
3. Click **Update**.

NKCode applies the same checks as online: the `manifeste.json` must exist, and the size and the fingerprint must match. Otherwise it refuses, and nothing is installed.

## Go back to the previous version

When NKCode has been updated, it keeps the version before. The entry **Go back to the previous version (x.y.z)** then appears, with the number of that version. Click it if the new version bothers you. NKCode restarts in the old one, and tells you so. The new one stays available.

While a check or a download is running, the entry is greyed out. Hover over it: it says why.

## Update Jenga

The entry **Mettre a jour Jenga** updates **Jenga alone**, without reinstalling NKCode. It is a small download. Its state shows next to the name.

Why a separate entry? A Jenga that is too old does not complain: it builds, but it does not know the words that a recent `.jenga` file uses. The error then never says "Jenga". If a build fails for no clear reason, update Jenga.

The Jenga version in use shows in the status bar, at the bottom.

> [!attention] Known problem
> In the menu, the name of this entry is written in French, "Mettre a jour Jenga", without an accent on the "a", even when NKCode is in English.

## Know which version you have

**Help > About NKCode** gives the version and the build date. The **Release Notes**, in the Help menu, list what changed.
