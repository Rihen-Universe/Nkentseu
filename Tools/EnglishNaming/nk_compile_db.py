# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
"""
Lecture de la base de compilation (compile_commands.json) écrite par Jenga.

Rôle : fournir, pour chaque fichier source, les arguments que clang doit recevoir
pour analyser ce fichier comme le fait la vraie construction (chemins d'inclusion,
macros, norme C++, cible).

La base est écrite par Jenga dans `Build/compile_commands.json` de l'arbre qui a
construit. Elle peut venir d'un autre arbre que celui qu'on renomme (cas de l'arbre
à part `documentation-anglais`, qui ne construit pas tel quel) : les chemins sont
alors réécrits de la racine d'origine vers la racine visée.
"""

import json
import os


def is_private(path):
    """
    @brief Dit si un chemin est dans le dossier privé (Labo/Prive), qu'aucun outil ne doit parcourir ni lire.
    @param path Chemin, absolu ou relatif.
    @return Vrai s'il faut l'écarter.
    """
    return "/labo/prive/" in "/" + str(path).replace("\\", "/").lower() + "/"


# Arguments de la commande qui concernent la production d'un objet, pas l'analyse.
# Chacun de ceux-ci est suivi d'une valeur qu'il faut retirer aussi.
_ARGS_WITH_VALUE_TO_DROP = {"-o", "-MF", "-MT", "-MQ"}

# Arguments seuls à retirer.
_ARGS_TO_DROP = {"-c", "-MMD", "-MD", "-MP"}


def normalize_path(path):
    """
    @brief Rend un chemin comparable : barres obliques, minuscules, sans `..`.
    @param path Chemin Windows ou POSIX.
    @return Chemin normalisé (chaîne), utilisable comme clé de dictionnaire.
    """
    return os.path.normcase(os.path.normpath(path)).replace("\\", "/")


class CompileDatabase:
    """
    @brief Base de compilation chargée en mémoire, indexée par fichier source.

    Les chemins de la base sont réécrits de `source_root` vers `target_root` au
    chargement : toutes les requêtes se font ensuite avec des chemins de l'arbre visé.
    """

    def __init__(self, db_path, source_root, target_root):
        """
        @brief Charge la base et réécrit ses chemins.
        @param db_path     Chemin de compile_commands.json.
        @param source_root Racine de l'arbre qui a écrit la base (ex. D:/.../Nkentseu).
        @param target_root Racine de l'arbre à analyser (ex. D:/.../Nkentseu_doc).
        """
        self.source_root = os.path.normpath(source_root)
        self.target_root = os.path.normpath(target_root)
        self.entries_by_file = {}

        with open(db_path, "r", encoding="utf-8") as handle:
            raw_entries = json.load(handle)

        for entry in raw_entries:
            file_path = self._remap(entry["file"])
            arguments = self._clean_arguments(entry.get("arguments") or entry["command"].split())
            directory = self._remap(entry["directory"])

            self.entries_by_file[normalize_path(file_path)] = {
                "file": file_path,
                "directory": directory,
                "arguments": arguments,
            }

    def apply_file_renames(self, rows):
        """
        @brief Suit les fichiers renommés par la table des noms de fichiers (nk_rename_files.py).

        La base a été écrite avant le renommage : une unité y figure encore sous son ancien nom. Elle
        est réinscrite sous son nouveau chemin ; l'ancien reste dans `reference_file`, pour qui
        compile la version de référence (nk_same_objects.py).

        @param rows Lignes de la table (old_path, new_path relatifs à la racine visée).
        @return Nombre d'unités réinscrites.
        """
        moved = 0
        for row in rows:
            old_key = normalize_path(os.path.join(self.target_root, row.old_path))
            entry = self.entries_by_file.pop(old_key, None)
            if entry is None:
                continue
            new_path = os.path.normpath(os.path.join(self.target_root, row.new_path))
            entry["reference_file"] = entry["file"]
            entry["file"] = new_path
            self.entries_by_file[normalize_path(new_path)] = entry
            moved += 1
        return moved

    def _remap(self, path):
        """
        @brief Réécrit un chemin de la racine d'origine vers la racine visée.
        @param path Chemin lu dans la base.
        @return Le même chemin, sous `target_root` s'il était sous `source_root`.
        """
        normalized = os.path.normpath(path)
        source_key = normalize_path(self.source_root) + "/"
        if normalize_path(normalized).startswith(source_key):
            relative = normalized[len(self.source_root) + 1:]
            return os.path.join(self.target_root, relative)
        return normalized

    def _clean_arguments(self, arguments):
        """
        @brief Garde les arguments utiles à l'analyse (inclusions, macros, norme).
        @param arguments Liste complète : compilateur, options, fichier source.
        @return Liste sans le compilateur, sans le fichier source et sans les options
                de production d'objet. Les chemins `-I` sont réécrits.
        """
        cleaned = []
        skip_next = False

        # Le premier argument est le compilateur, le dernier le fichier source.
        for argument in arguments[1:-1]:
            if skip_next:
                skip_next = False
                continue

            if argument in _ARGS_WITH_VALUE_TO_DROP:
                skip_next = True
                continue

            if argument in _ARGS_TO_DROP:
                continue

            if argument.startswith("-I") and len(argument) > 2:
                argument = "-I" + self._remap(argument[2:])

            cleaned.append(argument)

        return cleaned

    def files_under(self, directory):
        """
        @brief Liste les fichiers de la base situés sous un dossier.
        @param directory Dossier (chemin de l'arbre visé).
        @return Liste triée de chemins de fichiers sources.
        """
        prefix = normalize_path(directory) + "/"
        found = [entry["file"] for key, entry in self.entries_by_file.items()
                 if key.startswith(prefix) and not is_private(key)]
        return sorted(found)

    def arguments_for(self, file_path):
        """
        @brief Arguments d'analyse d'un fichier de la base.
        @param file_path Chemin du fichier source.
        @return Liste d'arguments, ou None si le fichier n'est pas dans la base.
        """
        entry = self.entries_by_file.get(normalize_path(file_path))
        if entry is None:
            return None
        return list(entry["arguments"])

    def arguments_near(self, file_path):
        """
        @brief Arguments d'analyse pour un fichier absent de la base (un en-tête).

        On prend ceux du fichier de la base le plus proche dans l'arborescence : un
        en-tête se compile avec les réglages de son module.

        @param file_path Chemin de l'en-tête.
        @return Liste d'arguments, ou None si aucun fichier de la base n'est proche.
        """
        direct = self.arguments_for(file_path)
        if direct is not None:
            return direct

        directory = os.path.dirname(os.path.normpath(file_path))
        while True:
            candidates = self.files_under(directory)
            if candidates:
                return self.arguments_for(candidates[0])

            parent = os.path.dirname(directory)
            if parent == directory:
                return None
            directory = parent
