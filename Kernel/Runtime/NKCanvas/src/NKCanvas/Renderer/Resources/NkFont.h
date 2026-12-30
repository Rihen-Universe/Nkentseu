/**
 * @file NkFont.h
 * @brief Les polices de caractères du rendu 2D et leurs pages d'atlas de glyphes.
 * @details TrueType / OpenType font rasterization via FreeType 2
 *          Similar to sf::Font : loads a font, rasterizes glyphs, packs into a texture atlas.
 *
 *          Usage:
 *            NkFont font;
 *            font.LoadFromFile(renderer, "assets/Roboto-Regular.ttf");
 *            NkText label(font, "Hello World!", 24);
 *            label.SetPosition({100, 200});
 *            renderer.Draw(label);
 * @ingroup CanvasModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKFONT_H__
#define __NKENTSEU_NKCANVAS_NKFONT_H__
#include "NkTexture.h"
#include "NKContainers/Sequential/NkVector.h"
#include <cstddef>

namespace nkentseu {

	// Forward declarations du module externe NKFont (NKFont/NkFont.h).
	// renderer::NkFont ci-dessous est un WRAPPER GPU autour de ces types CPU.
	struct NkFontAtlas;
	struct NkFont;
	/**
	 * @brief L'identifiant d'une police embarquée du module NKFont, déclaré ici sans ses valeurs (elles sont dans
	 *        NKFont/Embedded).
	 */
	enum class NkEmbeddedFontId : unsigned int; // NKFont/Embedded (nkft_uint32)

	namespace renderer {

		class NkIRenderer2D;

		// ── Per-glyph metrics ────────────────────────────────────────────────────
		/**
		 * @struct NkGlyph
		 * @brief Les mesures d'un glyphe à une taille : son rectangle dans l'atlas (pixels), son rectangle local par
		 *        rapport au curseur (décalage et taille), son avance horizontale, et valid (faux si le glyphe n'a pas
		 *        été trouvé).
		 * @ingroup CanvasModule
		 */
		struct NkGlyph {
				NkRect2i textureRect;  ///< Sub-rect in the atlas texture (pixels)
				NkRect2f bounds;	   ///< Local bounding box (bearing + size, in units)
				float32 advance = 0.f; ///< Horizontal advance width
				bool valid = false; ///< Vrai si le glyphe existe.
		};

		// ── Font rendering style flags ───────────────────────────────────────────
		/**
		 * @enum NkTextStyle
		 * @brief Les styles de texte, combinables avec l'opérateur | et testés par HasStyle : normal, gras, italique,
		 *        souligné, barré.
		 * @ingroup CanvasModule
		 */
		enum class NkTextStyle : uint32 {
			NK_TextStyle_Regular = 0, ///< Style normal.
			NK_TextStyle_Bold = 1 << 0, ///< Gras.
			NK_TextStyle_Italic = 1 << 1, ///< Italique.
			NK_TextStyle_Underlined = 1 << 2, ///< Souligné.
			NK_TextStyle_Strike_Through = 1 << 3, ///< Barré.
		};

		/**
		 * @fn operator|
		 * @brief Combine deux ensembles de styles (OU bit à bit).
		 * @param a Le premier ensemble.
		 * @param b Le second ensemble.
		 * @return L'union des deux ensembles.
		 */
		inline NkTextStyle operator|(NkTextStyle a, NkTextStyle b) {
			return static_cast<NkTextStyle>(uint32(a) | uint32(b));
		}

		/**
		 * @fn HasStyle
		 * @brief Dit si un ensemble de styles contient au moins un des styles d'un autre.
		 * @param s L'ensemble à tester.
		 * @param f Le ou les styles cherchés.
		 * @return Vrai si s et f ont au moins un bit commun.
		 */
		inline bool HasStyle(NkTextStyle s, NkTextStyle f) {
			return (uint32(s) & uint32(f)) != 0;
		}

		// =========================================================================
		// NkFont : police rasterisée, wrapper GPU du module externe NKFont.
		//
		// Depuis le refactoring 2026-05-28, NKCanvas ne réimplémente plus la
		// rasterisation (ex-FreeType supprimé). renderer::NkFont délègue au module
		// NKFont (nkentseu::NkFontAtlas + nkentseu::NkFont) : une "page" (atlas
		// rasterisé + texture GPU) par taille de caractère demandée. Le module
		// rasterise tous les glyphes d'une fonte à une taille fixe lors de Build().
		//
		// API conservée pour NkText (SFML-like). GetGlyph(cp, charSize, bold).
		// =========================================================================
		/**
		 * @class NkFont
		 * @brief La police rastérisée de NKCanvas (comme sf::Font) : elle garde les données de la police (fichier,
		 *        mémoire ou police embarquée de NKFont) et crée à la demande une page par taille de caractère, un atlas
		 *        rastérisé par le module NKFont et sa texture GPU. Le gras demandé est ignoré et le crénage vaut 0.
		 * @ingroup CanvasModule
		 */
		class NkFont {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkFont() = default;

				/// @brief Détruit l'objet et libère ses ressources.
				~NkFont() {
					Destroy();
				}

				/// @brief Copie interdite.
				NkFont(const NkFont &) = delete;
				/// @brief Affectation interdite.
				NkFont &operator=(const NkFont &) = delete;

				/// @brief Déplace la police.
				NkFont(NkFont &&other) noexcept;
				/**
				 * @fn operator=
				 * @brief Prend les données et les pages d'une autre police, qui reste vide.
				 * @param other La police dont on prend le contenu.
				 * @return Cette police.
				 */
				NkFont &operator=(NkFont &&other) noexcept;

				// ── Load (le renderer sert à créer les textures atlas GPU) ──────────
				/**
				 * @fn LoadFromFile
				 * @brief Charge une police depuis un fichier (TTF, OTF) : le fichier est lu en mémoire, puis comme
				 *        LoadFromMemory.
				 * @param renderer Le moteur 2D qui créera les textures des atlas ; il doit vivre aussi longtemps que la
				 *                 police.
				 * @param path Le chemin du fichier.
				 * @return Vrai si le fichier est lu et non vide ; faux pour un chemin nul ou un fichier vide ou absent.
				 *         La police n'est vraiment analysée qu'à la création de la première page.
				 */
				bool LoadFromFile(NkIRenderer2D &renderer, const char *path);
				/**
				 * @fn LoadFromMemory
				 * @brief Charge une police depuis la mémoire : les octets sont copiés, les pages viennent plus tard, à
				 *        la première taille demandée.
				 * @param renderer Le moteur 2D qui créera les textures des atlas ; il doit vivre aussi longtemps que la
				 *                 police.
				 * @param data Les octets de la police (TTF, OTF).
				 * @param sizeBytes Le nombre d'octets.
				 * @return Vrai si les octets sont copiés ; faux pour des données nulles ou une taille nulle. Les octets
				 *         ne sont pas vérifiés ici.
				 */
				bool LoadFromMemory(NkIRenderer2D &renderer, const void *data, usize sizeBytes);
				// Police EMBARQUÉE du module NKFont (aucun fichier sur disque)
				// passe par NkFontEmbedded::AddToAtlas, qui applique la config
				// optimale (profil détecté, oversampling, hinting) : le rendu le
				// plus net, à préférer pour l'UI (demande Rihen, NkRef 2026-08-11).
				/**
				 * @fn LoadEmbedded
				 * @brief Charge une police embarquée du module NKFont, sans fichier, avec les réglages optimaux de
				 *        NkFontEmbedded::AddToAtlas ; à préférer pour l'interface.
				 * @param renderer Le moteur 2D qui créera les textures des atlas.
				 * @param id L'identifiant de la police embarquée.
				 * @return Vrai si la police est disponible dans cette construction.
				 */
				bool LoadEmbedded(NkIRenderer2D &renderer, NkEmbeddedFontId id);

				// ── Glyph access ────────────────────────────────────────────────────
				// bold ignoré (le module ne fait pas de faux-gras ; charger une
				// fonte bold dédiée si nécessaire).
				/**
				 * @fn GetGlyph
				 * @brief Les mesures d'un glyphe à une taille ; la page de cette taille est créée au premier appel.
				 * @param codepoint Le point de code Unicode.
				 * @param characterSize La taille de caractère, en pixels.
				 * @param bold Ignoré (pas de faux gras ; charger une police grasse si besoin).
				 * @return Une référence vers un glyphe interne, réécrit à chaque appel : la copier avant l'appel
				 *         suivant. valid est faux si la page ou le glyphe manque.
				 */
				const NkGlyph &GetGlyph(uint32 codepoint, uint32 characterSize, bool bold = false) const;

				// Le module NKFont n'expose pas le kerning par paire -> 0.
				/**
				 * @fn GetKerning
				 * @brief Le crénage entre deux caractères ; le module NKFont ne le donne pas.
				 * @param first Le premier point de code.
				 * @param second Le second point de code.
				 * @param characterSize La taille de caractère.
				 * @return Toujours 0.
				 */
				float32 GetKerning(uint32 first, uint32 second, uint32 characterSize) const;

				/**
				 * @fn GetLineHeight
				 * @brief La hauteur de ligne à une taille.
				 * @param characterSize La taille de caractère, en pixels.
				 * @return L'avance de ligne de la police à cette taille ; à défaut, characterSize x 1,2.
				 */
				float32 GetLineHeight(uint32 characterSize) const;

				/**
				 * @fn GetAtlasTexture
				 * @brief La texture de l'atlas d'une taille ; la page est créée au premier appel.
				 * @param characterSize La taille de caractère, en pixels.
				 * @return La texture, gardée par la police ; nullptr si la page n'a pu être créée.
				 */
				const NkTexture *GetAtlasTexture(uint32 characterSize) const;

				/**
				 * @fn IsValid
				 * @brief Dit si une police est chargée.
				 * @return Vrai si des données de police sont gardées ou si une police embarquée est choisie.
				 */
				bool IsValid() const {
					return mUseEmbedded || !mFontData.Empty();
				}

				/**
				 * @fn Destroy
				 * @brief Libère les pages (atlas et textures) et les données de la police, et oublie le moteur. Appelé
				 *        aussi par le destructeur et avant chaque chargement. Défaut : le mode « police embarquée »
				 *        n'est pas remis à faux, IsValid reste donc vrai après Destroy d'une police embarquée.
				 */
				void Destroy();

			private:
				// Une page = atlas module (rasterisé à une taille) + texture GPU.
				struct Page {
						uint32 characterSize = 0;
						::nkentseu::NkFontAtlas *atlas = nullptr; // heap (placement new)
						::nkentseu::NkFont *moduleFont = nullptr; // possédé par atlas
						NkTexture texture;
				};

				Page *GetOrCreatePage(uint32 characterSize) const;

				NkVector<uint8> mFontData;		 // données fonte conservées vivantes
				bool mUseEmbedded = false;		 // police embarquée NKFont au lieu d'un fichier
				NkEmbeddedFontId mEmbeddedId{};	 // valide si mUseEmbedded
				mutable NkVector<Page *> mPages; // une page par taille de caractère
				NkIRenderer2D *mRenderer = nullptr;
				mutable NkGlyph mScratchGlyph; // pour retourner une const ref
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKFONT_H__
