/**
 * @file NkPdfFont.h
 * @brief Les polices d'un document PDF : chargement, codes, largeurs, contours de glyphes et texte Unicode.
 * @ingroup MediaModule
 * @note Aucun interpréteur TrueType ni CFF ici, par mesure : sur 95 PDF réels, les programmes embarqués sont à 58,9 %
 *       du TrueType (/FontFile2) et 3,2 % du CFF (/FontFile3), que NKFont lit déjà depuis la mémoire. Le module trouve
 *       le programme, le donne à NKFont, et traduit un code du flux de contenu en glyphe et largeur d'avance. Le
 *       Type 1 brut (/FontFile, 2,1 %) était substitué à l'origine ; il est dessiné depuis par NkPdfType1.h.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKPDFFONT_H__
#define __NKENTSEU_NKMEDIA_NKPDFFONT_H__

#include "NKMedia/Pdf/NkPdf.h"
#include "NKMedia/Pdf/NkPdfRaster.h"

#include "NKFont/Core/NkFontParser.h"

namespace nkentseu {
	namespace media {
		namespace pdf {

			/**
			 * @class NkPdfFont
			 * @brief Une police telle que le flux de contenu la désigne (/F1, /F2...).
			 * @ingroup MediaModule
			 * @note Le programme de police est gardé tant que la police vit : NKFont pointe dedans. Une police ne se
			 *       copie pas.
			 */
			class NkPdfFont {
				public:
					/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
					NkPdfFont() = default;

					/// @brief Libère les données de la police.
					~NkPdfFont() {
						Unload();
					}

					/// @brief Copie interdite.
					NkPdfFont(const NkPdfFont &) = delete;
					/// @brief Affectation par copie interdite.
					NkPdfFont &operator=(const NkPdfFont &) = delete;

					/**
					 * @fn Load
					 * @brief Charge la police depuis son dictionnaire : nom, encodage, largeurs, /ToUnicode, et le
					 *        programme embarqué s'il y en a un (TrueType, CFF ou Type 1) ; oublie d'abord la
					 * précédente.
					 * @param doc Le document qui possède fontDict.
					 * @param fontDict Le dictionnaire de la police.
					 * @return Faux seulement si fontDict n'est pas un dictionnaire. Une police sans programme lisible
					 *         reste chargée : son texte se lit, ses glyphes ne se dessinent pas (voir HasProgram).
					 */
					bool Load(const NkPdfDoc &doc, const NkPdfVal &fontDict);
					/**
					 * @fn Unload
					 * @brief Oublie la police et libère son programme.
					 */
					void Unload();

					/**
					 * @fn HasProgram
					 * @brief Dit si un programme TrueType ou CFF a été chargé dans NKFont.
					 * @return Vrai si NKFont tient une face ; faux pour une police Type 1 ou sans programme.
					 */
					bool HasProgram() const {
						return mHasFace;
					}

					/**
					 * @fn IsTwoByte
					 * @brief Dit si la police est composite (Type0, CID) : ses codes font deux octets.
					 * @return Vrai pour une police composite ; c'est la première chose à savoir pour découper une
					 * chaîne.
					 */
					bool IsTwoByte() const {
						return mTwoByte;
					}

					/**
					 * @fn NextCode
					 * @brief Lit le code qui commence à la position i d'une chaîne du flux.
					 * @param s Les octets de la chaîne.
					 * @param len Leur nombre.
					 * @param i La position du code.
					 * @param codeOut Si non nul, reçoit le code (gros-boutiste sur deux octets pour une police
					 * composite) ; 0 si i est au-delà de la fin.
					 * @return Le nombre d'octets lus : 0 si i est au-delà de la fin, 2 pour une police composite (1
					 * pour un octet isolé en fin de chaîne, toléré), 1 sinon.
					 */
					int32 NextCode(const uint8 *s, int32 len, int32 i, uint32 *codeOut) const;

					/**
					 * @fn Advance
					 * @brief La largeur d'avance d'un code, en unités de texte (1/1000 d'em, la convention PDF).
					 * @param code Le code.
					 * @return La largeur lue dans /Widths (police simple) ou /W (composite), ou la largeur par défaut.
					 */
					double Advance(uint32 code) const;

					/**
					 * @fn AppendGlyph
					 * @brief Ajoute à un tracé le contour du glyphe d'un code, mis à l'échelle et placé.
					 * @param code Le code.
					 * @param tx Translation horizontale appliquée.
					 * @param ty Translation verticale appliquée.
					 * @param scale La taille finale d'un em.
					 * @param shearX Inclinaison horizontale (x reçoit y fois shearX).
					 * @param vScale Échelle verticale relative.
					 * @param out Le tracé, complété et non effacé : plusieurs glyphes peuvent s'y accumuler.
					 * @return Faux si la police n'a ni programme ni Type 1 lisible, ou si le glyphe est vide ; vrai
					 * sinon.
					 */
					bool AppendGlyph(uint32 code, double tx, double ty, double scale, double shearX, double vScale,
									 NkPdfPath &out) const;

					// Texte UNICODE (UTF-8) correspondant a un code, via la table
					// /ToUnicode du document. Chaine vide si la police n'en fournit pas.
					//
					// C'est la SEULE facon honnete de retrouver du texte lisible : un
					// code de glyphe n'a aucun sens hors de sa police (le meme code 3
					// peut etre un espace ici et un « e » ailleurs). Sans /ToUnicode, on
					// ne peut PAS deviner : et on le dira plutot que d'inventer.
					/**
					 * @fn ToUnicode
					 * @brief Le texte UTF-8 d'un code : par /ToUnicode, sinon par le nom du glyphe (/Differences ou
					 * table en clair du Type 1, traduit par l'AGL), sinon par l'encodage de base déclaré.
					 * @param code Le code.
					 * @return Le texte ; vide si rien ne le dit : un code de glyphe n'a pas de sens hors de sa police,
					 * et on ne devine pas.
					 */
					NkString ToUnicode(uint32 code) const;

					/**
					 * @fn HasToUnicode
					 * @brief Dit si la lecture de /ToUnicode a produit des entrées.
					 * @return Vrai si la table lue n'est pas vide.
					 */
					bool HasToUnicode() const {
						return !mUniCodes.Empty();
					}

					// La police DECLARAIT-elle une table /ToUnicode ?
					//
					// Distinct de HasToUnicode(), qui dit si la lecture a PRODUIT des
					// entrees. Les deux ensemble separent deux pannes que rien ne
					// distingue autrement : « le document ne declare rien » (limite du
					// document, indepassable) et « il declare une table que nous ne
					// savons pas lire » (notre defaut, reparable). Sans cette
					// distinction, un echec de lecture est silencieux et se confond
					// avec l'absence.
					/**
					 * @fn HadToUnicode
					 * @brief Dit si le dictionnaire de la police déclarait une table /ToUnicode.
					 * @return Vrai si la table était déclarée, qu'elle ait été lue ou non ; avec HasToUnicode, sépare «
					 * le document ne déclare rien » de « nous ne savons pas lire sa table ».
					 */
					bool HadToUnicode() const {
						return mHadToUnicode;
					}

					// Codes INDEXES par la table, pour les confronter a ceux que le
					// flux de texte demande reellement. Une table lue sans faute mais
					// interrogee avec la mauvaise cle rend exactement le meme resultat
					// qu'une table absente : du vide. Seule cette comparaison les
					// separe.
					/**
					 * @fn UniEntryCount
					 * @brief Le nombre de codes indexés par la table /ToUnicode lue.
					 * @return Le nombre d'entrées.
					 */
					nk_size UniEntryCount() const {
						return mUniCodes.Size();
					}

					/**
					 * @fn CodeUniAt
					 * @brief Le code de la i-ème entrée de la table /ToUnicode, pour le confronter aux codes du flux.
					 * @param i L'indice d'entrée.
					 * @return Le code ; 0 si i est hors bornes.
					 */
					uint32 CodeUniAt(nk_size i) const {
						return (i < mUniCodes.Size()) ? mUniCodes[i] : 0u;
					}

					/**
					 * @fn BaseFont
					 * @brief Le nom de la police tel que déclaré (/BaseFont), pour le diagnostic.
					 * @return Le nom ; vide s'il n'est pas déclaré.
					 */
					const NkString &BaseFont() const {
						return mBaseFont;
					}

					// DIAGNOSTIC : combien des `n` premiers identifiants de glyphe
					// produisent un contour ? Isole NKFont de ce module : si ce compte
					// est nul alors que la police s'est chargee, le probleme est dans
					// la lecture du programme de police, pas dans l'appelant.
					/**
					 * @fn DiagGlyphsWithShape
					 * @brief Diagnostic : combien des n premiers identifiants de glyphe de la face NKFont ont un
					 * contour.
					 * @param n Le nombre d'identifiants à essayer, à partir de 0.
					 * @return Le compte ; -1 s'il n'y a pas de face du tout (distinct de « face sans contour »).
					 */
					int32 DiagGlyphsWithShape(int32 n) const;

					/**
					 * @fn ProgramSize
					 * @brief La taille du programme de police gardé.
					 * @return Le nombre d'octets ; 0 sans programme.
					 */
					usize ProgramSize() const {
						return mProgram.Size();
					}

				private:
					NkGlyphId GlyphOf(uint32 code) const;

					bool mHasFace = false;
					nkfont::NkFontFaceInfo mFace{};
					NkVector<uint8> mProgram; // le programme de police doit SURVIVRE a
											  // la face : NKFont pointe dedans.
					NkString mBaseFont;
					bool mTwoByte = false;
					bool mIdentityCid = false; // Identity-H : le code EST le CID

					// (06/10) Police SIMPLE a programme CFF (/FontFile3 Type1C) : code ->
					// glyphe, comme pour le Type 1 -- /Differences, encodage de base,
					// puis encodage interne du programme. 0 = aucun glyphe.
					int32 mCffCodeGid[256] = {};
					bool mCffIndexed = false;
					// (06/10) /CIDToGIDMap en FLUX (CIDFontType2) : 2 octets par CID.
					NkVector<uint16> mCidToGid;

					// Encodage de BASE d'une police simple, quand le document le
					// declare (/Encoding /WinAnsiEncoding...). C'est le repli
					// legitime d'une police SANS table /ToUnicode : la spec PDF
					// (ISO 32000, annexe D) publie le sens de chaque code : rien
					// n'est devine. Les PDF sortis de PowerPoint/Word en dependent
					// pour l'essentiel de leur texte.
					enum NkBaseEnc : uint8 {
						NK_BaseEnc_None = 0,
						NK_BaseEnc_Win_Ansi,
						NK_BaseEnc_Mac_Roman,
						NK_BaseEnc_Standard
					};

					NkBaseEnc mBaseEnc = NK_BaseEnc_None;

					// Encodage par NOMS de glyphes d'une police simple : code -> nom,
					// venu de /Encoding /Differences (PDF) ou, a defaut, de la table
					// en CLAIR du programme Type 1 (« dup N /nom put », avant eexec).
					// C'est le chemin de lecture des PDF dvips/LaTeX sans /ToUnicode ;
					// le nom se traduit ensuite par la liste d'Adobe
					// (NkPdfGlyphList). Deux tableaux paralleles, comme /ToUnicode.
					NkVector<uint32> mNameCodes;
					NkVector<NkString> mNames;

					void ParseType1Encoding(const NkVector<uint8> &prog);

					// Largeurs des polices simples : /FirstChar + /Widths.
					int32 mFirstChar = 0;
					NkVector<double> mWidths;
					double mDefaultWidth = 500.0;

					// Largeurs des polices composites : /W, en paires (code, largeur).
					NkVector<uint32> mCidCodes;
					NkVector<double> mCidWidths;

					// Table /ToUnicode : code -> texte UTF-8. Deux tableaux paralleles
					// plutot qu'une table de hachage : quelques centaines d'entrees au
					// plus, et la recherche n'a lieu qu'a la selection, pas au rendu.
					bool mHadToUnicode = false; // le dictionnaire declarait la table
					NkVector<uint32> mUniCodes;
					NkVector<NkString> mUniText;

					void ParseToUnicode(const NkPdfDoc &doc, const NkPdfVal &fontDict);

					// Echelle du programme : unites de police -> em.
					double mUnitsPerEmInv = 1.0 / 1000.0;
			};

			// Cache des polices d'une page : le dictionnaire /Font des ressources.
			// Une police est chargee UNE fois meme si elle sert des milliers de fois.
			/**
			 * @class NkPdfFontCache
			 * @brief Le cache des polices d'une page (dictionnaire /Font des ressources) : chaque police est chargée
			 * une seule fois, même si elle sert des milliers de fois.
			 * @ingroup MediaModule
			 */
			class NkPdfFontCache {
				public:
					/// @brief Détruit les polices du cache.
					~NkPdfFontCache() {
						Clear();
					}

					/**
					 * @fn Clear
					 * @brief Libère toutes les polices du cache.
					 */
					void Clear();

					/**
					 * @fn Get
					 * @brief La police d'un nom dans le /Font de ressources, chargée au premier appel.
					 * @param doc Le document.
					 * @param resources Le dictionnaire de ressources (de la page ou d'un formulaire XObject).
					 * @param name Le nom de la police, sans barre oblique ; pas forcément terminé par un zéro.
					 * @param nameLen La longueur du nom.
					 * @return La police, possédée par le cache ; nul si name est vide, si la police n'existe pas ou ne
					 * se charge pas (l'échec est mémorisé, pas retenté).
					 * @note La clé est l'objet dictionnaire et non le nom seul : un formulaire XObject peut donner au
					 * même « /F4 » une autre police.
					 */
					NkPdfFont *Get(const NkPdfDoc &doc, const NkPdfVal &resources, const char *name, int32 nameLen);

				private:
					struct Slot {
							NkString name;
							// Identite de l'OBJET dictionnaire de la police (kind + index
							// de sa premiere entree dans l'arene). Le nom seul ne suffit
							// pas : un formulaire XObject a ses propres ressources, et le
							// meme « /F4 » peut y designer une autre police.
							int32 dictA = 0;
							uint8 dictKind = 0;
							NkPdfFont *font = nullptr;
					};

					NkVector<Slot> mSlots;
			};

		} // namespace pdf
	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKPDFFONT_H__
