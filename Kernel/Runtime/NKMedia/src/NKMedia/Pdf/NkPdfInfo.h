/**
 * @file NkPdfInfo.h
 * @brief Ce qu'un document PDF dit de lui-même : titre, auteur, dates, langue.
 * @ingroup MediaModule
 * @note Une couche d'accesseurs, pas une extension du lecteur : tout passe par le modèle d'objets (Trailer, Catalog,
 *       DictGet, Text), sans état ni allocation persistante. Périmètre décidé par mesure (258 PDF, 13/08/2026) :
 *       /Info non vide 100 %, /Lang 15 %, /Metadata (XMP) 16 % ; le XMP est écarté, il n'apporte rien que /Info
 *       n'ait déjà, et un analyseur XML pour une source moins couverte serait du travail à perte.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKPDFINFO_H__
#define __NKENTSEU_NKMEDIA_NKPDFINFO_H__

#include "NKMedia/Pdf/NkPdf.h"

namespace nkentseu {
	namespace media {
		namespace pdf {

			/**
			 * @struct NkPdfDate
			 * @brief Une date PDF décomposée ; valide dit si l'année au moins a été lue.
			 * @ingroup MediaModule
			 * @note Les champs absents gardent leur valeur par défaut plutôt que d'invalider le tout : « D:2019 » seul
			 *       est une information, pas une erreur. hasTimeZone distingue « UTC+0 déclaré » de « rien de déclaré »
			 * ; timeZoneMinutes est négatif à l'ouest. brut garde la date telle qu'écrite.
			 */
			struct NkPdfDate {
					bool valid = false; ///< Vrai si la date a été lue.
					int32 year = 0, month = 1, day = 1; ///< Année, mois et jour.
					int32 hour = 0, minute = 0, second = 0; ///< Heure, minute et seconde.
					/// @brief Decalage par rapport a UTC, en minutes (negatif a l'ouest).
					/// `hasTimeZone` distingue « UTC+0 declare » de « rien de declare ».
					bool hasTimeZone = false;
					int32 timeZoneMinutes = 0; ///< Décalage du fuseau, en minutes.
					NkString raw; ///< tel qu'ecrit dans le document
			};

			/**
			 * @struct NkPdfDocInfo
			 * @brief Ce que /Info et le catalogue déclarent, chaînes déjà converties en UTF-8.
			 * @ingroup MediaModule
			 * @note langue vient du /Lang du catalogue (« fr », « en-US ») et sert à classer un fonds multilingue sans
			 *       deviner.
			 */
			struct NkPdfDocInfo {
					bool aInfo = false; ///< le trailer portait un /Info exploitable

					/// @brief Titre du document.
					NkString title;	   // /Title
					/// @brief Auteur.
					NkString author;   // /Author
					/// @brief Sujet.
					NkString subject;  // /Subject
					/// @brief Mots-clés.
					NkString keywords; // /Keywords
					/// @brief Application d'origine.
					NkString creator;  // /Creator   (l'application d'origine)
					/// @brief Convertisseur PDF.
					NkString producer; // /Producer  (le convertisseur PDF)

					/// @brief Date de création.
					NkPdfDate creation;		// /CreationDate
					/// @brief Date de modification.
					NkPdfDate modification; // /ModDate

					/// @brief /Lang du CATALOGUE (pas de /Info) : « fr », « en-US »...
					/// Utile pour classer un fonds multilingue sans deviner.
					NkString language;
			};

			// ── Conversion des chaines PDF vers UTF-8 ──
			//
			// Une chaine de document peut etre :
			//   - en UTF-16BE, signalee par un indicateur d'ordre FE FF en tete ;
			//   - sinon en PDFDocEncoding, qui n'est PAS du Latin-1 : les plages
			//     0x18-0x1F et 0x80-0x9F portent des signes typographiques la ou
			//     Latin-1 place des caracteres de controle. Confondre les deux rend
			//     un titre en charabia sans qu'aucune erreur ne soit signalee.
			//
			// Rendue publique parce que /Info n'est pas seule concernee : les
			// signets, les destinations nommees et les champs de formulaire portent
			// des chaines de la meme nature.
			/**
			 * @fn NkPdfStringToUtf8
			 * @brief Convertit une chaîne de document PDF en UTF-8.
			 * @param doc Le document qui possède v.
			 * @param v La chaîne : UTF-16BE si elle commence par FE FF, UTF-16LE (hors spécification) si elle commence
			 *        par FF FE, PDFDocEncoding sinon.
			 * @return Le texte UTF-8 ; vide si v n'est pas une chaîne ou est vide.
			 * @note PDFDocEncoding n'est pas du Latin-1 : 0x18 à 0x1F et 0x80 à 0x9F y portent des signes
			 *       typographiques. Publique parce que signets, destinations nommées et champs de formulaire portent
			 * des chaînes de même nature.
			 */
			NkString NkPdfStringToUtf8(const NkPdfDoc &doc, const NkPdfVal &v);

			/**
			 * @fn NkPdfParseDate
			 * @brief Analyse une date « D:YYYYMMDDHHmmSSOHH'mm' » (§ 7.9.4), le préfixe « D: » étant facultatif.
			 * @param s La date telle qu'écrite.
			 * @return La date ; valide est faux si les 4 chiffres de l'année manquent. Tout ce qui suit l'année est
			 *         facultatif : la lecture s'arrête au premier champ absent sans rejeter la date.
			 */
			NkPdfDate NkPdfParseDate(const NkString &s);

			/**
			 * @fn NkPdfReadInfo
			 * @brief Lit les métadonnées du trailer (/Info) et la langue du catalogue (/Lang, nom ou chaîne).
			 * @param doc Le document.
			 * @param out Remis à zéro, puis rempli.
			 * @return Faux seulement si le document n'est pas chargé (aucune page et aucun trailer) ; un document sans
			 *         /Info reste un succès, avec aInfo à faux.
			 */
			bool NkPdfReadInfo(const NkPdfDoc &doc, NkPdfDocInfo &out);

		} // namespace pdf
	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKPDFINFO_H__
