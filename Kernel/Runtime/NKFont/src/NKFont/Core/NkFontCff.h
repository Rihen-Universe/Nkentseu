// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkFontCff.h
// =============================================================================
// Description :
//   CFF COMPLET : la table « CFF » d'un OpenType (OTTO) et le CFF NU
//   d'un PDF (/FontFile3 : Type1C, CIDFontType0C).
//
// POURQUOI (06/10). Rodolf, en cours : « les pdf ne sont pas correctement lus,
// elles sont vides ». Ses chapitres (XeLaTeX) n'embarquent que du CFF et du
// TrueType sans cmap Unicode ; NkInitFontFace refusait l'un et l'autre, et
// l'ancien decodeur CFF n'executait ni les subroutines, ni le DICT prive, ni
// les polices CID, et lisait 29/30 (callgsubr, vhcurveto) comme des nombres.
// Resultat mesure : les formes de la page, AUCUN caractere.
//
// Ce module suit Adobe TN #5176 (CFF) et TN #5177 (Type 2 charstrings) :
// INDEX, DICT, DICT prive, subroutines locales/globales (biais), polices CID
// (FDArray, FDSelect 0 et 3), charset (0/1/2 et ISOAdobe), encodage (0/1,
// supplements, Standard), et tous les operateurs de trace, de flex, de hint
// et d'arithmetique, plus « seac » par endchar.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

#pragma once

/**
 * @file NkFontCff.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Lecture complète du format CFF : la table « CFF » d'un OpenType et le CFF nu des PDF (Type1C, CIDFontType0C).
 * @ingroup NKFont
 */

#include "NkFontParser.h"

namespace nkentseu {
	namespace nkfont {

		/**
		 * @fn NkCffInit
		 * @brief Lit la table CFF situee a `cffOffset` (longueur `cffLen`) dans
		 * `info->data` et remplit les champs cff* de `info`. Faux si illisible.
		 * @param info La police dont `data` contient la table ; ses champs cff* sont remplis.
		 * @param cffOffset Position de la table CFF dans `info->data`, en octets depuis le début.
		 * @param cffLen Longueur de la table CFF en octets.
		 * @return false si la table est illisible ou n'est pas un CFF de version 1 (CFF2 n'est pas lu).
		 * @ingroup NKFont
		 */
		bool NkCffInit(NkFontFaceInfo *info, nkft_uint32 cffOffset, nkft_uint32 cffLen);

		/**
		 * @fn NkCffGlyphShape
		 * @brief Contour du glyphe `glyph` (indice CharStrings), en unites de police.
		 * @param info La police CFF, préparée par NkCffInit.
		 * @param glyph Indice du glyphe dans les CharStrings.
		 * @param buf Tampon de sortie, vidé puis rempli de sommets (déplacements, lignes, courbes cubiques).
		 * @return true si le glyphe a au moins un sommet ; false pour une police non CFF ou un glyphe vide.
		 * @ingroup NKFont
		 */
		bool NkCffGlyphShape(const NkFontFaceInfo *info, NkGlyphId glyph, NkFontVertexBuffer *buf);

		/**
		 * @fn NkCffGlyphCount
		 * @brief Nombre de glyphes du programme.
		 * @param info La police.
		 * @return Le nombre de glyphes des CharStrings, 0 si la police n'est pas CFF.
		 * @ingroup NKFont
		 */
		nkft_int32 NkCffGlyphCount(const NkFontFaceInfo *info);

		/**
		 * @fn NkCffIsCID
		 * @brief Police CID (ROS) : le charset y associe des CID, pas des noms.
		 * @param info La police.
		 * @return true pour une police CFF de type CID.
		 * @ingroup NKFont
		 */
		bool NkCffIsCID(const NkFontFaceInfo *info);

		/**
		 * @fn NkCffGlyphFromCID
		 * @brief CID -> glyphe (polices CID). 0 si le CID n'existe pas.
		 * @param info La police.
		 * @param cid Le CID cherché.
		 * @return L'indice du glyphe, 0 si absent. Pour une police nommée, le CID est pris comme indice.
		 * @ingroup NKFont
		 */
		NkGlyphId NkCffGlyphFromCID(const NkFontFaceInfo *info, nkft_uint32 cid);

		/**
		 * @fn NkCffGlyphFromName
		 * @brief Nom de glyphe -> glyphe (polices nommees). 0 si inconnu.
		 * @param info La police (nommée, pas CID).
		 * @param name Le nom cherché, sans zéro final obligatoire.
		 * @param len Longueur du nom en octets.
		 * @return L'indice du glyphe, 0 si le nom est inconnu ou si la police est CID.
		 * @ingroup NKFont
		 */
		NkGlyphId NkCffGlyphFromName(const NkFontFaceInfo *info, const char *name, nkft_int32 len);

		/**
		 * @fn NkCffGlyphName
		 * @brief Nom du glyphe `glyph` dans `out` (termine par 0) ; rend sa longueur, 0 si
		 * inconnu (police CID, ou hors charset).
		 * @param info La police (nommée, pas CID).
		 * @param glyph Indice du glyphe.
		 * @param out Tampon de sortie fourni par l'appelant.
		 * @param cap Taille de out en octets, zéro final compris ; un nom trop long est coupé.
		 * @return La longueur écrite, sans le zéro final ; 0 si le nom est inconnu ou si cap est plus petit que 2.
		 * @ingroup NKFont
		 */
		nkft_int32 NkCffGlyphName(const NkFontFaceInfo *info, NkGlyphId glyph, char *out, nkft_int32 cap);

		/**
		 * @fn NkCffGlyphFromCode
		 * @brief Code de l'encodage INTERNE (Standard ou propre a la police) -> glyphe.
		 * 0 si le code n'y figure pas.
		 * @param info La police.
		 * @param code Le code d'un octet de l'encodage interne.
		 * @return L'indice du glyphe, 0 si le code n'y figure pas.
		 * @ingroup NKFont
		 */
		NkGlyphId NkCffGlyphFromCode(const NkFontFaceInfo *info, nkft_uint32 code);

	} // namespace nkfont
} // namespace nkentseu
