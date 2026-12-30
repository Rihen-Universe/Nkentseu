/**
 * @file NkTexture.h
 * @brief La texture du rendu 2D, indépendante du backend.
 * @details GPU texture resource (backend-agnostic handle)
 *          Similar to sf::Texture : wraps a GPU texture object.
 *          Create from NkImage or from file (loads → NkImage → uploads to GPU), from memory
 *          (LoadFromMemory), from RGBA pixels (LoadFromRGBA), empty (Create, Reserver).
 *
 *          Usage:
 *            NkTexture tex;
 *            tex.LoadFromFile(renderer, "assets/tileset.png");
 *            tex.SetFilter(NkTextureFilter::NK_TextureFilter_Linear);
 *            tex.SetWrap(NkTextureWrap::NK_TextureWrap_Repeat);
 *            NkSprite sprite(tex);
 * @ingroup CanvasModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKTEXTURE_H__
#define __NKENTSEU_NKCANVAS_NKTEXTURE_H__
#include "NKImage/NKImage.h"
#include "NKCanvas/Renderer/Core/NkRenderer2DTypes.h"
#include "NKCanvas/Renderer/Resources/NkMipmaps.h"

namespace nkentseu {
	namespace renderer {

		class NkIRenderer2D;

		// Texture filtering modes
		/**
		 * @enum NkTextureFilter
		 * @brief Filtrage d'une texture : NK_TextureFilter_Nearest prend le texel le plus proche (pixel art net,
		 *        niveaux de détail ignorés), NK_TextureFilter_Linear interpole (trilinéaire si la texture a des
		 *        niveaux).
		 * @ingroup CanvasModule
		 */
		enum class NkTextureFilter : uint8 {
			NK_TextureFilter_Nearest, ///< pixel-art, sharp
			NK_TextureFilter_Linear,  ///< smooth interpolation
		};

		// Texture wrapping modes
		/**
		 * @enum NkTextureWrap
		 * @brief Répétition d'une texture hors de [0, 1] : NK_TextureWrap_Clamp borne au bord, NK_TextureWrap_Repeat
		 *        répète, NK_TextureWrap_Mirror_Repeat répète en miroir.
		 * @ingroup CanvasModule
		 */
		enum class NkTextureWrap : uint8 {
			NK_TextureWrap_Clamp, ///< Les coordonnées hors de la texture reprennent le texel du bord.
			NK_TextureWrap_Repeat, ///< La texture se répète.
			NK_TextureWrap_Mirror_Repeat, ///< La texture se répète en miroir.
		};

		// =========================================================================
		/**
		 * @class NkTexture
		 * @brief Une texture 2D RGBA8 (comme sf::Texture) : une copie des pixels en mémoire centrale, et une texture du
		 *        dorsal installé par le moteur de rendu (NkTextureSetBackend), désignée par GetGPUId. Non copiable,
		 *        déplaçable ; le destructeur appelle Destroy. Sans dorsal installé, les chargements échouent.
		 * @ingroup CanvasModule
		 */
		class NkTexture {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkTexture() = default;

				/// @brief Détruit la texture et libère ses ressources.
				~NkTexture() {
					Destroy();
				}

				/// @brief Non-copyable (GPU resource ownership)
				NkTexture(const NkTexture &) = delete;
				/// @brief Affectation interdite.
				NkTexture &operator=(const NkTexture &) = delete;

				/// @brief Movable
				NkTexture(NkTexture &&other) noexcept;
				/**
				 * @fn operator=
				 * @brief Prend la texture d'une autre : détruit d'abord celle-ci (Destroy), puis reprend taille,
				 *        pixels, identifiant du dorsal, réglages et niveaux de l'autre, qui n'est plus valide ensuite.
				 * @param other La texture à vider dans celle-ci.
				 * @return Cette texture.
				 */
				NkTexture &operator=(NkTexture &&other) noexcept;

				// ── Create / load ─────────────────────────────────────────────────────
				/**
				 * @fn Create
				 * @brief Crée une texture unie de width x height, remplie de fillColor, en passant par une NkImage puis
				 *        LoadFromImage.
				 * @param renderer Le moteur de rendu ; seulement retenu par la texture.
				 * @param width Largeur en pixels (0 fait échouer).
				 * @param height Hauteur en pixels (0 fait échouer).
				 * @param fillColor La couleur de remplissage (transparent par défaut).
				 * @return Vrai si la texture du dorsal est créée ; faux pour une taille nulle, sans dorsal installé ou
				 *         si le dorsal refuse.
				 */
				bool Create(NkIRenderer2D &renderer, uint32 width, uint32 height,
							const NkColor2D &fillColor = NkColor2D::Transparent);

				/**
				 * @fn LoadFromFile
				 * @brief Charge une image depuis un fichier (NkImage::Load) puis la passe à LoadFromImage.
				 * @param renderer Le moteur de rendu ; seulement retenu par la texture.
				 * @param path Le chemin du fichier image.
				 * @return Vrai si le fichier est lu et la texture créée ; faux sinon.
				 */
				bool LoadFromFile(NkIRenderer2D &renderer, const char *path);
				/**
				 * @fn LoadFromImage
				 * @brief Crée la texture à partir d'une image, ou d'une partie de l'image si area n'est pas vide.
				 *        L'image est d'abord ramenée en RGBA8 compact (une image HDR passe par
				 *        NkImage::ConvertToTexture, les canaux manquants sont complétés, alpha 255) ; l'ancienne
				 *        texture est détruite, les pixels sont copiés en mémoire centrale, puis envoyés au dorsal (avec
				 *        niveaux si SetMipmaps(true)). Attention : le filtrage et la répétition réglés avant ne sont
				 *        pas renvoyés au dorsal, la texture neuve est linéaire et bornée au bord.
				 * @param renderer Le moteur de rendu ; seulement retenu par la texture.
				 * @param image L'image source.
				 * @param area La partie à prendre, en pixels ; largeur ou hauteur nulle (par défaut) pour l'image
				 *             entière.
				 * @return Vrai si la texture du dorsal est créée ; faux si l'image n'est pas valide, sans dorsal
				 *         installé ou si le dorsal refuse (la copie en mémoire centrale et la taille sont alors
				 *         gardées).
				 */
				bool LoadFromImage(NkIRenderer2D &renderer, const NkImage &image, const NkRect2i &area = NkRect2i{});
				/**
				 * @fn LoadFromMemory
				 * @brief Décode une image encodée en mémoire (PNG, JPEG, etc., selon NkImage::LoadFromMemory) puis la
				 *        passe à LoadFromImage.
				 * @param renderer Le moteur de rendu ; seulement retenu par la texture.
				 * @param data Le début du fichier encodé.
				 * @param sizeBytes Sa taille en octets.
				 * @return Vrai si l'image est décodée et la texture créée ; faux sinon.
				 */
				bool LoadFromMemory(NkIRenderer2D &renderer, const void *data, usize sizeBytes);

				// Update sub-region (fast path : no full re-upload)
				/**
				 * @fn Update
				 * @brief Remplace une zone de la texture par des pixels RGBA8 ; la copie en mémoire centrale suit. Une
				 *        zone qui sort de la texture est refusée. Sur une texture à niveaux, seule la texture entière
				 *        peut être remplacée : ses niveaux sont refaits et la texture du dorsal est recréée (GetGPUId
				 *        change).
				 * @param pixels Les pixels RGBA8 compacts de la zone (width * height * 4 octets).
				 * @param width Largeur de la zone.
				 * @param height Hauteur de la zone.
				 * @param destX Bord gauche de la zone dans la texture.
				 * @param destY Bord haut de la zone dans la texture.
				 * @return Vrai si la zone est envoyée ; faux si la texture n'est pas valide, si pixels est nul, si le
				 *         dorsal ne sait pas mettre à jour, si la zone sort de la texture, ou pour une zone partielle
				 *         d'une texture à niveaux.
				 */
				bool Update(const uint8 *pixels, uint32 width, uint32 height, uint32 destX, uint32 destY);
				/**
				 * @fn Update
				 * @brief Remplace une zone de la texture par une image, comme l'autre Update. Attention : les pixels de
				 *        l'image sont lus tels quels, sans conversion ; l'image doit déjà être en RGBA8 compact.
				 * @param image L'image à copier.
				 * @param destX Bord gauche de la zone dans la texture (0 par défaut).
				 * @param destY Bord haut de la zone dans la texture (0 par défaut).
				 * @return Le résultat de l'autre Update ; faux aussi si l'image n'est pas valide.
				 */
				bool Update(const NkImage &image, uint32 destX = 0, uint32 destY = 0);

				// Download back to CPU (slow)
				/**
				 * @fn CopyToImage
				 * @brief Devrait relire la texture vers une image ; pas écrite : écrit un avertissement et rend une
				 *        image vide.
				 * @return Toujours une NkImage vide aujourd'hui (GetCPUPixels donne la copie en mémoire centrale).
				 */
				NkImage CopyToImage() const;

				// ── Params ────────────────────────────────────────────────────────────
				/**
				 * @fn SetFilter
				 * @brief Change le filtrage. Il est envoyé au dorsal tout de suite si la texture existe ; réglé avant
				 *        un chargement, il est gardé (GetFilter) mais pas appliqué à la texture créée ensuite.
				 * @param filter Le filtrage voulu.
				 */
				void SetFilter(NkTextureFilter filter);
				/**
				 * @fn SetWrap
				 * @brief Change la répétition. Elle est envoyée au dorsal tout de suite si la texture existe ; réglée
				 *        avant un chargement, elle est gardée (GetWrap) mais pas appliquée à la texture créée ensuite.
				 * @param wrap La répétition voulue.
				 */
				void SetWrap(NkTextureWrap wrap);
				/**
				 * @fn GenerateMipmap
				 * @brief Calcule les niveaux reduits d'une texture DEJA chargee (a partir de ses pixels CPU)
				 *        et
				 * allume le reglage. Le GPUId CHANGE (la texture du dorsal est recreee) : relire GetGPUId().
				 */
				void GenerateMipmap();

				/**
				 * @fn SetMipmaps
				 * @brief Reglage par texture, ETEINT par defaut : lu au prochain Create / LoadFrom* /
				 *        LoadFromRGBA.
				 * Eteint, rien ne change (aucun niveau, meme rendu octet pour octet). Allume : niveaux calcules UNE
				 * fois (NkBuildMipChain), echantillonnage trilineaire avec NK_TextureFilter_Linear ;
				 *        NK_TextureFilter_Nearest les ignore.
				 * Une mise a jour PARTIELLE (Update d'une region) d'une texture a niveaux est REFUSEE (false + journal)
				 *        ;
				 * une mise a jour de la texture ENTIERE refait tous les niveaux. Jamais de niveau perime.
				 * @param active Vrai pour calculer les niveaux au prochain chargement.
				 */
				void SetMipmaps(bool active) {
					mWantMips = active;
				}

				/**
				 * @fn GetMipmaps
				 * @brief Dit si les niveaux de détail sont demandés.
				 * @return Vrai si SetMipmaps(true) ou GenerateMipmap a allumé le réglage.
				 */
				bool GetMipmaps() const {
					return mWantMips;
				}

				/**
				 * @fn GetMipLevelCount
				 * @brief Niveaux de la texture creee (1 = le niveau 0 seul).
				 * @return Le nombre de niveaux de la texture du dorsal (1 sans niveaux réduits, ou si le dorsal n'en
				 *         sait pas créer).
				 */
				uint32 GetMipLevelCount() const {
					return mMipLevels;
				}

				/**
				 * @fn GetMipPixels
				 * @brief Pixels RGBA du niveau demande pour le dorsal logiciel (nullptr si absent ou liberes).
				 * @param level Le niveau voulu (0 = l'image entière).
				 * @return Les pixels RGBA8 de ce niveau, ou nullptr sans copie en mémoire centrale, ou pour un niveau
				 *         réduit quand le dorsal n'échantillonne pas en mémoire centrale (seul le dorsal logiciel garde
				 *         ces niveaux).
				 */
				const uint8 *GetMipPixels(uint32 level) const {
					if (mCPUPixels.Empty() || (level > 0 && mMips.pixels.Empty()))
						return nullptr;
					return mMips.Level(mCPUPixels.Data(), level);
				}

				/**
				 * @fn LoadFromRGBA
				 * @brief Charge des pixels RGBA8 jointifs (w*h*4 octets) : meme chose que LoadFromImage, sans
				 *        NkImage.
				 * @param renderer Le moteur de rendu ; seulement retenu par la texture.
				 * @param rgba Les pixels RGBA8 compacts (width * height * 4 octets).
				 * @param width Largeur en pixels.
				 * @param height Hauteur en pixels.
				 * @return Vrai si la texture du dorsal est créée ; faux si rgba est nul, pour une taille nulle, sans
				 *         dorsal installé ou si le dorsal refuse.
				 */
				bool LoadFromRGBA(NkIRenderer2D &renderer, const uint8 *rgba, uint32 width, uint32 height);

				/**
				 * @fn Reserve
				 * @brief Une texture VIDE (transparente) de w x h, sans image intermediaire : pour la remplir
				 *        ensuite par
				 * bandes (Update d'une region), une bande par image, au lieu d'un seul envoi de toute la texture.
				 * @param renderer Le moteur de rendu ; seulement retenu par la texture.
				 * @param width Largeur en pixels.
				 * @param height Hauteur en pixels.
				 * @return Vrai si la texture du dorsal est créée (pixels à zéro, noir transparent) ; faux pour une
				 *         taille nulle, sans dorsal installé ou si le dorsal refuse.
				 */
				bool Reserve(NkIRenderer2D &renderer, uint32 width, uint32 height);

				/**
				 * @fn GetFilter
				 * @brief Donne le filtrage réglé.
				 * @return Le dernier filtrage passé à SetFilter (NK_TextureFilter_Linear par défaut), même s'il n'a pas
				 *         pu être appliqué.
				 */
				NkTextureFilter GetFilter() const {
					return mFilter;
				}

				/**
				 * @fn GetWrap
				 * @brief Donne la répétition réglée.
				 * @return La dernière répétition passée à SetWrap (NK_TextureWrap_Clamp par défaut), même si elle n'a
				 *         pas pu être appliquée.
				 */
				NkTextureWrap GetWrap() const {
					return mWrap;
				}

				// ── Info ──────────────────────────────────────────────────────────────
				/**
				 * @fn GetWidth
				 * @brief Donne la largeur de la texture.
				 * @return La largeur en pixels (0 après Destroy).
				 */
				uint32 GetWidth() const {
					return mWidth;
				}

				/**
				 * @fn GetHeight
				 * @brief Donne la hauteur de la texture.
				 * @return La hauteur en pixels (0 après Destroy).
				 */
				uint32 GetHeight() const {
					return mHeight;
				}

				/**
				 * @fn IsValid
				 * @brief Dit si la texture désigne une ressource du dorsal.
				 * @return Vrai si GetHandle n'est pas nul ou si GetGPUId ne vaut pas 0.
				 */
				bool IsValid() const {
					return mHandle != nullptr || mGPUId != 0;
				}

				/**
				 * @fn GetSize
				 * @brief Donne la taille de la texture en flottants.
				 * @return (largeur, hauteur) en pixels.
				 */
				NkVec2f GetSize() const {
					return {(float)mWidth, (float)mHeight};
				}

				// Normalized UV rect for sub-texture
				/**
				 * @fn GetTexCoords
				 * @brief Convertit un rectangle en pixels en coordonnées de texture normalisées.
				 * @param rect Le rectangle en pixels ; largeur et hauteur nulles pour la texture entière.
				 * @return (gauche / largeur, haut / hauteur, largeur / largeur de la texture, hauteur / hauteur de la
				 *         texture) ; (0, 0, 1, 1) pour un rectangle vide ou une texture sans taille.
				 */
				NkRect2f GetTexCoords(const NkRect2i &rect) const;

				// ── Native handle ─────────────────────────────────────────────────────
				// Internal : used by backend renderers to bind the texture.
				// Cast to the appropriate backend type.
				/**
				 * @fn GetHandle
				 * @brief Donne le pointeur natif posé par un dorsal (SetHandle), à convertir vers le type du dorsal.
				 * @return Le pointeur natif, ou nullptr (aucun dorsal actuel ne le pose par NkTexture).
				 */
				void *GetHandle() const {
					return mHandle;
				}

				/**
				 * @fn GetGPUId
				 * @brief Donne l'identifiant de la texture dans le dorsal installé (le nom de texture pour OpenGL).
				 * @return L'identifiant, ou 0 sans texture du dorsal.
				 */
				uint32 GetGPUId() const {
					return mGPUId;
				} // identifiant du dorsal installe (nom de texture OpenGL en OpenGL)

				/**
				 * @fn SetHandle
				 * @brief Pose le pointeur natif. La texture ne le libère pas : Destroy le remet seulement à nullptr.
				 * @param h Le pointeur natif.
				 */
				void SetHandle(void *h) {
					mHandle = h;
				}

				/**
				 * @fn SetGPUId
				 * @brief Pose l'identifiant du dorsal. Attention : Destroy le rendra au dorsal (Destroy du dorsal),
				 *        comme une texture créée par NkTexture.
				 * @param id L'identifiant du dorsal.
				 */
				void SetGPUId(uint32 id) {
					mGPUId = id;
				}

				// ── White 1x1 texture ─────────────────────────────────────────────────
				// Pensee pour la geometrie sans texture ; rend toujours nullptr (chaque moteur a la sienne).
				/**
				 * @fn GetWhiteTexture
				 * @brief Devait donner la texture blanche 1x1 du moteur ; pas écrite : les moteurs emploient leur
				 *        propre texture blanche.
				 * @param renderer Le moteur de rendu (ignoré).
				 * @return Toujours nullptr.
				 */
				static NkTexture *GetWhiteTexture(NkIRenderer2D &renderer);

				/**
				 * @fn LiveOnGPU
				 * @brief (28/11/2026) Les textures VIVANTES du dorsal courant : creees par une
				 *        NkTexture
				 * (LoadFromImage) et pas encore detruites ; remis a zero quand un dorsal s'enregistre ou se retire
				 * (NkTextureSetBackend : son registre part avec lui). Les bancs de longue duree le relevent au debut et
				 * a la fin : un nombre qui grossit est une fuite.
				 * @return Le nombre de textures créées par NkTexture (LoadFromImage, LoadFromRGBA, Reserver) et pas
				 *         encore détruites, depuis la dernière installation d'un dorsal (NkTextureSetBackend le remet à
				 *         0).
				 */
				static int32 LiveOnGPU();

				/**
				 * @fn Destroy
				 * @brief Détruit la texture : libère la copie en mémoire centrale et les niveaux, rend l'identifiant au
				 *        dorsal, remet taille et pointeur natif à zéro. Le réglage SetMipmaps, le filtrage et la
				 *        répétition sont gardés.
				 */
				void Destroy();

				/**
				 * @fn GetCPUPixels
				 * @brief Donne la copie des pixels en mémoire centrale.
				 * @return Les pixels RGBA8 compacts du niveau 0, ou nullptr s'il n'y en a pas.
				 */
				const uint8 *GetCPUPixels() const {
					return mCPUPixels.Empty() ? nullptr : mCPUPixels.Data();
				}

				/**
				 * @fn HasCPUPixels
				 * @brief Dit si la texture garde une copie de ses pixels en mémoire centrale.
				 * @return Vrai si GetCPUPixels n'est pas nul.
				 */
				bool HasCPUPixels() const {
					return !mCPUPixels.Empty();
				}

			private:
				uint32 mWidth = 0;
				uint32 mHeight = 0;
				void *mHandle = nullptr; // backend-specific (VkImage, ID3D11Texture2D*, etc.)
				uint32 mGPUId = 0;		 // OpenGL name
				NkTextureFilter mFilter = NkTextureFilter::NK_TextureFilter_Linear;
				NkTextureWrap mWrap = NkTextureWrap::NK_TextureWrap_Clamp;

				// Owning renderer : needed for lazy updates
				NkIRenderer2D *mRenderer = nullptr;
				NkVector<uint8> mCPUPixels;
				bool mWantMips = false; // reglage, eteint par defaut
				uint32 mMipLevels = 1;	// niveaux effectivement crees sur le dorsal
				NkMipChain mMips;		// niveaux 1..n-1 (gardes seulement si le dorsal echantillonne le CPU)

				/**
				 * Cree la texture du dorsal (avec niveaux si mWantMips et supporte) a partir de `rgba` (w*h*4).
				 */
				uint32 CreateOnBackend(const uint8 *rgba);

				// White texture singleton per renderer context
				static NkTexture *mWhiteTexture;
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKTEXTURE_H__
