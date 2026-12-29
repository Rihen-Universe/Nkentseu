// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkFontGlyphSource.h
// =============================================================================
// Description :
//   NKFont REPOND au contrat NkIGlyphSource de NKCore.
//
// =============================================================================
//  CE QUE CE FICHIER EST, ET CE QU'IL EVITE
// =============================================================================
//  Un ADAPTATEUR, rien de plus : il branche les contours de NKFont
//  (`NkGetGlyphShape`) sur l'interface que NKCore declare et que NKImage
//  consomme. C'est la piece qui permet a NKImage de peindre du <text> SANS
//  dependre de NKFont -- donc sans imposer les polices embarquees a qui ne veut
//  que decoder un PNG (Bare, le Web).
//
//  QUI L'UTILISE : l'application. Une ligne au demarrage --
//      static NkFontGlyphSource glyphes;
//      NkSVGCodec::SetDefaultGlyphSource(&glyphes);
//  -- et tous les <text> des SVG decodes ensuite sont peints. Sans cette ligne,
//  le codec SAUTE le texte ET LE DIT (SkippedAt : « texte : aucune source de
//  glyphes »). Le choix est explicite des deux cotes.
//
//  ⚠️ `font-size` EST LE CADRATIN (em). NkFontAtlas, lui, echelonne par
//  (ascender - descender) : c'est la convention de son atlas, pas celle de CSS.
//  Ici on suit CSS et SVG -- `NkScaleForEmToPixels`. Un meme `font-size` rend
//  donc plus grand qu'un `sizePixels` d'atlas (rapport mesure : 1,25 pour
//  Inter), et c'est la NORME qui a raison pour un fichier destine a etre lu
//  ailleurs.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

#pragma once

/**
 * @file NkFontGlyphSource.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief NkFontGlyphSource : les contours des polices de NKFont, servis au contrat NkIGlyphSource de NKCore (texte des
 * SVG).
 * @ingroup NKFont
 */

#include "NKCore/Text/NkIGlyphSource.h"
#include "NKFont/Core/NkFontParser.h"
#include "NKFont/Embedded/NkFontEmbedded.h"

namespace nkentseu {

	// =========================================================================
	// NkFontGlyphSource — une source de glyphes servie par les polices EMBARQUEES
	// -------------------------------------------------------------------------
	// Les fontes sont ouvertes A LA DEMANDE et gardees : ouvrir coute une
	// decompression et un parsing de tables, et un document en redemande la meme
	// a chaque glyphe.
	// =========================================================================
	/**
	 * @class NkFontGlyphSource
	 * @brief Source de glyphes pour NKImage : les polices embarquées, plus les coupes que l'application ajoute par
	 * fichier.
	 * @note Les tailles sont en cadratin (font-size de CSS et SVG), pas en sizePixels d'atlas : à taille égale, le
	 * texte est plus grand qu'avec NkFontAtlas (1,25 fois pour Inter). Huit coupes au plus, gardées ouvertes.
	 * @note Un objet par fil : les méthodes ne prennent aucun verrou.
	 * @ingroup NKFont
	 */
	class NkFontGlyphSource : public NkIGlyphSource {
		public:
			/** @brief Source vide : les polices s'ouvrent au premier SelectFace. */
			NkFontGlyphSource() noexcept = default;
			/** @brief Libère les polices décompressées et les fichiers lus. */
			~NkFontGlyphSource() noexcept override;

			/** @brief Copie interdite : la source possède ses polices et ses fichiers lus. */
			NkFontGlyphSource(const NkFontGlyphSource &) = delete;
			/** @brief Copie interdite. */
			NkFontGlyphSource &operator=(const NkFontGlyphSource &) = delete;

			/**
			 * @brief Choisit la police active : la coupe de cette famille la plus proche de la graisse, sinon un repli.
			 * @param family Nom de la famille (« Inter » si vide), comparé sans tenir compte de la casse.
			 * @param weight Graisse voulue (400 si 0 ou négative).
			 * @return true si la famille demandée est servie ; false si un repli a été pris ou si rien ne s'ouvre.
			 */
			bool SelectFace(const char *family, int32 weight) noexcept override;
			/**
			 * @brief Le nom de la famille active.
			 * @return Le nom demandé au SelectFace qui l'a ouverte, ou "" si aucune police n'est active.
			 */
			const char *ActiveFamily() const noexcept override;
			/**
			 * @brief L'avance horizontale d'un caractère dans la police active.
			 * @param codepoint Le caractère (point de code Unicode).
			 * @param fontSize La taille du cadratin en pixels.
			 * @return L'avance en pixels, 0 si aucune police n'est active.
			 */
			float32 Advance(uint32 codepoint, float32 fontSize) const noexcept override;
			/**
			 * @brief Les hauteurs de la police active à une taille donnée.
			 * @param fontSize La taille du cadratin en pixels.
			 * @param ascent Reçoit la hauteur au-dessus de la ligne de base, en pixels.
			 * @param descent Reçoit la profondeur sous la ligne de base, en pixels, positive.
			 * @return false si aucune police n'est active (ascent et descent valent alors 0).
			 */
			bool Metrics(float32 fontSize, float32 &ascent, float32 &descent) const noexcept override;
			/**
			 * @brief Envoie le contour d'un caractère au récepteur, en pixels de l'image (y vers le bas).
			 * @param codepoint Le caractère.
			 * @param fontSize La taille du cadratin en pixels.
			 * @param penX Abscisse du point d'origine du glyphe.
			 * @param baselineY Ordonnée de la ligne de base.
			 * @param sink Le récepteur des déplacements, lignes et courbes.
			 * @return false si aucune police n'est active, si le caractère manque ou n'a pas de contour.
			 */
			bool Outline(uint32 codepoint, float32 fontSize, float32 penX, float32 baselineY,
						 NkIGlyphSink &sink) const noexcept override;

			/**
			 * @brief La graisse REELLEMENT active -- celle de la coupe choisie, pas celle
			 * qui a ete demandee. C'est cette valeur qui dit a l'appelant s'il doit
			 * simuler un gras.
			 * @return La graisse de la coupe active, 400 si aucune n'est active.
			 */
			int32 ActiveWeight() const noexcept override {
				return (mActive >= 0 && mActive < mFaceCount) ? mFaces[mActive].weight : 400;
			}

			/**
			 * @fn AddFontFile
			 * @brief DECLARE UNE COUPE depuis un fichier (.ttf / .otf). Mesure du
			 * 2026-09-05 : les dix polices embarquees dans NKFont sont TOUTES des
			 * « Regular » -- il n'y a aucune graisse dans le binaire, et le codec
			 * SVG ne pouvait donc que simuler. Les vraies coupes existent sur le
			 * disque (`Resources/Fonts/`) ; c'est a l'application de dire lesquelles
			 * elle veut, plutot qu'a une bibliotheque d'aller les chercher a un
			 * chemin devine.
			 * @return false si le fichier est illisible ou n'est pas une fonte.
			 * @param family Nom de famille sous lequel SelectFace trouvera cette coupe.
			 * @param weight Graisse de la coupe (400 si 0 ou négative).
			 * @param path Chemin du fichier sur le disque.
			 * @note false aussi quand les huit places sont prises.
			 */
			bool AddFontFile(const char *family, int32 weight, const char *path) noexcept;

		private:
			static constexpr int32 kMaxFaces = 8;

			struct Face {
					char family[64] = {0};
					int32 weight = 400; /**< @brief la graisse de CETTE coupe */
					nkft_uint8 *ttf = nullptr;
					bool ownsTtf = false; /**< @brief buffer lu d'un fichier (a liberer autrement) */
					nkfont::NkFontFaceInfo info;
					bool ok = false;
			};

			Face mFaces[kMaxFaces];
			int32 mFaceCount = 0;
			int32 mActive = -1;
			int32 mWeight = 400;

			/**
			 * @brief Ouvre (ou retrouve) la fonte du nom donne, dans la graisse la plus
			 * proche de @p weight. -1 si rien n'est ouvrable.
			 */
			int32 Open(const char *family, int32 weight) noexcept;
	};

} // namespace nkentseu
