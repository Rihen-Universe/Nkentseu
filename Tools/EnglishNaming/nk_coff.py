# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
"""
Lecture d'un objet COFF (sortie de clang sous Windows) pour comparer deux objets
dont seuls les NOMS diffèrent.

Un renommage change les noms des symboles (et donc les objets octet pour octet) mais
ne doit changer ni le code machine, ni les données, ni la cible de chaque appel. On
compare donc, section par section et dans l'ordre :
    - les caractéristiques de la section et ses octets bruts ;
    - ses relocalisations : position, type, et IDENTITÉ de la cible. Une cible définie
      dans l'objet est identifiée par (section, valeur, classe) ; une cible externe par
      son nom, traduit par la table de renommage (un appel qui viserait une autre
      fonction après renommage est donc vu).
et la liste des symboles externes définis, noms traduits.

Les noms des sections et des symboles eux-mêmes sont ignorés, sauf par la traduction.
La section `.drectve` (directives de l'éditeur de liens, qui citent des noms) est
comparée après traduction des noms qu'elle contient.

Formats lus : COFF ordinaire et « bigobj ».
"""

import re
import struct

_BIGOBJ_CLASS_ID = bytes.fromhex("c7a1bad1eebaa94baf20faf66aa4dcb8")
_SCN_CNT_CODE = 0x00000020


class CoffObject:
    """
    @brief Un objet COFF lu en mémoire : sections, relocalisations, symboles.
    """

    def __init__(self, data):
        self.data = data
        self.sections = []
        self.symbols = []
        self._read()

    def _read(self):
        data = self.data
        signature = struct.unpack_from("<HH", data, 0)
        if signature == (0, 0xFFFF) and data[12:28] == _BIGOBJ_CLASS_ID:
            (section_count, symbol_offset, symbol_count) = struct.unpack_from("<III", data, 44)
            header_size = 56
            symbol_size = 20
            section_number_format = "<i"
        else:
            (_machine, section_count, _stamp, symbol_offset, symbol_count,
             optional_size, _flags) = struct.unpack_from("<HHIIIHH", data, 0)
            header_size = 20 + optional_size
            symbol_size = 18
            section_number_format = "<h"

        string_table = symbol_offset + symbol_count * symbol_size

        # Les symboles (les auxiliaires sont gardés bruts, rattachés à leur symbole).
        index = 0
        while index < symbol_count:
            base = symbol_offset + index * symbol_size
            raw_name = data[base:base + 8]
            value = struct.unpack_from("<I", data, base + 8)[0]
            number_size = struct.calcsize(section_number_format)
            section_number = struct.unpack_from(section_number_format, data, base + 12)[0]
            symbol_type, storage_class, aux_count = struct.unpack_from(
                "<HBB", data, base + 12 + number_size)
            aux = data[base + symbol_size:base + symbol_size * (1 + aux_count)]
            symbol = {
                "name": self._name(raw_name, string_table),
                "value": value,
                "section": section_number,
                "type": symbol_type,
                "class": storage_class,
                "aux": aux,
            }
            self.symbols.append(symbol)
            # Une entrée par emplacement, pour que l'indice d'une relocalisation tombe juste.
            for _ in range(aux_count):
                self.symbols.append(None)
            index += 1 + aux_count

        for number in range(section_count):
            base = header_size + number * 40
            (raw_name, _vsize, _vaddr, raw_size, raw_offset, reloc_offset, _lines_offset,
             reloc_count, _lines_count, characteristics) = struct.unpack_from(
                "<8sIIIIIIHHI", data, base)
            relocations = []
            for r in range(reloc_count):
                address, symbol_index, reloc_type = struct.unpack_from(
                    "<IIH", data, reloc_offset + r * 10)
                relocations.append((address, symbol_index, reloc_type))
            raw = data[raw_offset:raw_offset + raw_size] if raw_offset else b""
            self.sections.append({
                "name": self._name(raw_name, string_table),
                "characteristics": characteristics,
                "raw": raw,
                "size": raw_size,
                "relocations": relocations,
            })

    def _name(self, raw_name, string_table):
        """
        @brief Nom d'une section ou d'un symbole (court, ou dans la table des chaînes).
        """
        if raw_name[:4] == b"\0\0\0\0":
            offset = struct.unpack_from("<I", raw_name, 4)[0]
            end = self.data.index(b"\0", string_table + offset)
            return self.data[string_table + offset:end].decode("latin-1")
        if raw_name[:1] == b"/" and raw_name[1:].rstrip(b"\0").isdigit():
            offset = int(raw_name[1:].rstrip(b"\0"))
            end = self.data.index(b"\0", string_table + offset)
            return self.data[string_table + offset:end].decode("latin-1")
        return raw_name.rstrip(b"\0").decode("latin-1")


def make_translator(renames):
    """
    @brief Fabrique la fonction qui traduit un nom de symbole avec la table.
    @param renames Dictionnaire ancien nom court -> nouveau nom court.
    @return Fonction nom -> nom traduit.

    Dans un nom décoré à la manière Itanium, un identifiant s'écrit `<longueur><nom>` :
    `14NkPrintfSortie` devient `14NkPrintfOutput`. Un nom non décoré (extern "C") se
    traduit entier.
    """
    digits = re.compile(r"\d+")

    def translate(name):
        if name in renames:
            return renames[name]
        # Les pointeurs d'indirection de MinGW (`.refptr._ZN...`) portent le nom décoré
        # après leur préfixe : on traduit le nom, on garde le préfixe.
        for prefix in (".refptr.", "__imp_"):
            if name.startswith(prefix) and len(name) > len(prefix):
                return prefix + translate(name[len(prefix):])
        if not name.startswith("_Z") and not name.startswith("__Z"):
            return name
        out = []
        position = 0
        # (26/12/2026) Les fins des identifiants NON traduits : la lecture repart à l'intérieur de l'identifiant (un
        # faux « <longueur> », comme le 5 de `Li5E`, ne doit pas masquer le nom qui suit), mais une suite de chiffres
        # ne déborde jamais sur la fin de cet identifiant : dans `6NkVec38Uniforme`, le 3 de NkVec3 et le 8 de la
        # longueur suivante ne font pas « 38 ».
        boundaries = set()
        while position < len(name):
            match = digits.match(name, position)
            if match is not None:
                inner = [b for b in boundaries if position < b < match.end()]
                if inner:
                    match = digits.match(name, position, min(inner))
            # (26/12/2026) Garde retirée : « le caractère précédent est un chiffre ». Une suite de chiffres est
            # toujours lue en entier ; un chiffre ne suit donc un chiffre qu'après un identifiant qui finit par un
            # chiffre (NkAleaPcg32, NkCasV2, NkIA3), et la garde empêchait alors de lire la longueur du nom suivant :
            # `11NkAleaPcg328Uniforme` donnait `13NkRandomPcg328Uniforme`. Banc : banc_nk_coff.py.
            # if match is None or (position > 0 and name[position - 1].isdigit()):
            if match is None:
                out.append(name[position])
                position += 1
                continue
            length = int(match.group(0))
            start = match.end()
            identifier = name[start:start + length]
            if len(identifier) == length and identifier in renames:
                new = renames[identifier]
                out.append(str(len(new)) + new)
                position = start + length
            else:
                out.append(match.group(0))
                if len(identifier) == length:
                    boundaries.add(start + length)
                position = start
        return "".join(out)

    return translate


def _target_identity(obj, symbol_index, translate):
    """
    @brief Identité d'une cible de relocalisation, indépendante des noms.
    """
    symbol = obj.symbols[symbol_index] if symbol_index < len(obj.symbols) else None
    if symbol is None:
        return ("aux?", symbol_index)
    if symbol["section"] > 0:
        return ("défini", symbol["section"], symbol["value"], symbol["class"])
    return ("externe", translate(symbol["name"]))


def _drectve_text(raw, translate):
    """
    @brief Directives de l'éditeur de liens, noms traduits (`-export:Nom,data`).
    """
    words = raw.decode("latin-1").split()
    result = []
    for word in words:
        prefix, separator, rest = word.partition(":")
        if separator:
            name, comma, suffix = rest.partition(",")
            result.append(prefix + ":" + translate(name.strip('"')) + comma + suffix)
        else:
            result.append(word)
    return " ".join(result)


def compare(reference_data, work_data, translate):
    """
    @brief Compare deux objets en ignorant les noms (traduits par la table).
    @param reference_data Octets de l'objet de référence (avant renommage).
    @param work_data      Octets de l'objet de travail (après renommage).
    @param translate      Fonction de make_translator.
    @return Liste de différences lisibles ; vide si les objets sont équivalents.
    """
    reference = CoffObject(reference_data)
    work = CoffObject(work_data)
    problems = []

    if len(reference.sections) != len(work.sections):
        return [f"nombre de sections {len(reference.sections)} -> {len(work.sections)}"]

    for number, (a, b) in enumerate(zip(reference.sections, work.sections), start=1):
        label = f"section {number} ({b['name'][:40]})"
        if a["characteristics"] != b["characteristics"]:
            problems.append(label + " : caractéristiques différentes")
            continue
        if b["name"] == ".drectve":
            if _drectve_text(a["raw"], translate) != _drectve_text(b["raw"], lambda n: n):
                problems.append(label + " : directives différentes")
            continue
        if a["raw"] != b["raw"]:
            kind = "code" if b["characteristics"] & _SCN_CNT_CODE else "données"
            problems.append(label + f" : octets différents ({kind})")
            continue
        if len(a["relocations"]) != len(b["relocations"]):
            problems.append(label + " : nombre de relocalisations différent")
            continue
        for (addr_a, sym_a, type_a), (addr_b, sym_b, type_b) in zip(a["relocations"], b["relocations"]):
            if addr_a != addr_b or type_a != type_b:
                problems.append(label + f" : relocalisation différente en {addr_b:#x}")
                break
            identity_a = _target_identity(reference, sym_a, translate)
            identity_b = _target_identity(work, sym_b, lambda n: n)
            if identity_a != identity_b:
                problems.append(label + f" : cible différente en {addr_b:#x} : {identity_a} -> {identity_b}")
                break

    def exported(obj, names):
        return sorted(names(s["name"]) for s in obj.symbols
                      if s is not None and s["class"] == 2 and s["section"] > 0)

    if exported(reference, translate) != exported(work, lambda n: n):
        problems.append("symboles externes définis différents")
    return problems
