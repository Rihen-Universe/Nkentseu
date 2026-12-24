#pragma once
// =============================================================================
// NkTexture.h — GPU texture resource (backend-agnostic handle)
// Similar to sf::Texture — wraps a GPU texture object.
// Create from NkImage or from file (loads → NkImage → uploads to GPU).
//
// Usage:
//   NkTexture tex;
//   tex.LoadFromFile(renderer, "assets/tileset.png");
//   tex.SetSmooth(true);
//   tex.SetRepeated(true);
//   NkSprite sprite(tex);
// =============================================================================
#include "NKImage/NKImage.h"
#include "NKCanvas/Renderer/Core/NkRenderer2DTypes.h"
#include "NKCanvas/Renderer/Resources/NkMipmaps.h"

namespace nkentseu {
	namespace renderer {

		class NkIRenderer2D;

		// Texture filtering modes
		/**
		 * @brief À ÉCRIRE
		 */
		enum class NkTextureFilter : uint8 {
			NK_NEAREST, // pixel-art, sharp
			NK_LINEAR,	// smooth interpolation
		};

		// Texture wrapping modes
		/**
		 * @brief À ÉCRIRE
		 */
		enum class NkTextureWrap : uint8 {
			NK_CLAMP,
			NK_REPEAT,
			NK_MIRROR_REPEAT,
		};

		// =========================================================================
		/**
		 * @brief À ÉCRIRE
		 */
		class NkTexture {
			public:
				NkTexture() = default;

				~NkTexture() {
					Destroy();
				}

				// Non-copyable (GPU resource ownership)
				NkTexture(const NkTexture &) = delete;
				NkTexture &operator=(const NkTexture &) = delete;

				// Movable
				NkTexture(NkTexture &&other) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param other À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				NkTexture &operator=(NkTexture &&other) noexcept;

				// ── Create / load ─────────────────────────────────────────────────────
				/**
				 * @brief À ÉCRIRE
				 * @param renderer À ÉCRIRE
				 * @param width À ÉCRIRE
				 * @param height À ÉCRIRE
				 * @param fillColor À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				bool Create(NkIRenderer2D &renderer, uint32 width, uint32 height,
							const NkColor2D &fillColor = NkColor2D::Transparent);

				/**
				 * @brief À ÉCRIRE
				 * @param renderer À ÉCRIRE
				 * @param path À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				bool LoadFromFile(NkIRenderer2D &renderer, const char *path);
				/**
				 * @brief À ÉCRIRE
				 * @param renderer À ÉCRIRE
				 * @param image À ÉCRIRE
				 * @param area À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				bool LoadFromImage(NkIRenderer2D &renderer, const NkImage &image, const NkRect2i &area = NkRect2i{});
				/**
				 * @brief À ÉCRIRE
				 * @param renderer À ÉCRIRE
				 * @param data À ÉCRIRE
				 * @param sizeBytes À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				bool LoadFromMemory(NkIRenderer2D &renderer, const void *data, usize sizeBytes);

				// Update sub-region (fast path — no full re-upload)
				/**
				 * @brief À ÉCRIRE
				 * @param pixels À ÉCRIRE
				 * @param width À ÉCRIRE
				 * @param height À ÉCRIRE
				 * @param destX À ÉCRIRE
				 * @param destY À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				bool Update(const uint8 *pixels, uint32 width, uint32 height, uint32 destX, uint32 destY);
				/**
				 * @brief À ÉCRIRE
				 * @param image À ÉCRIRE
				 * @param destX À ÉCRIRE
				 * @param destY À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				bool Update(const NkImage &image, uint32 destX = 0, uint32 destY = 0);

				// Download back to CPU (slow)
				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				NkImage CopyToImage() const;

				// ── Params ────────────────────────────────────────────────────────────
				/**
				 * @brief À ÉCRIRE
				 * @param filter À ÉCRIRE
				 */
				void SetFilter(NkTextureFilter filter);
				/**
				 * @brief À ÉCRIRE
				 * @param wrap À ÉCRIRE
				 */
				void SetWrap(NkTextureWrap wrap);
				/**
				 * @brief (mips-1) Calcule les niveaux reduits d'une texture DEJA chargee (a partir de ses pixels CPU) et
				 * allume le reglage. Le GPUId CHANGE (la texture du dorsal est recreee) : relire GetGPUId().
				 */
				void GenerateMipmap();

				/**
				 * @brief (mips-1) Reglage par texture, ETEINT par defaut : lu au prochain Create / LoadFrom* / LoadFromRGBA.
				 * Eteint, rien ne change (aucun niveau, meme rendu octet pour octet). Allume : niveaux calcules UNE
				 * fois (NkBuildMipChain), echantillonnage trilineaire avec NK_LINEAR ; NK_NEAREST les ignore.
				 * Une mise a jour PARTIELLE (Update d'une region) d'une texture a niveaux est REFUSEE (false + journal) ;
				 * une mise a jour de la texture ENTIERE refait tous les niveaux. Jamais de niveau perime.
				 * @param actif À ÉCRIRE
				 */
				void SetMipmaps(bool actif) {
					mWantMips = actif;
				}

				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				bool GetMipmaps() const {
					return mWantMips;
				}

				/**
				 * @brief Niveaux de la texture creee (1 = le niveau 0 seul).
				 * @return À ÉCRIRE
				 */
				uint32 GetMipLevelCount() const {
					return mMipLevels;
				}

				/**
				 * @brief Pixels RGBA du niveau demande pour le dorsal logiciel (nullptr si absent ou liberes).
				 * @param niveau À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				const uint8 *GetMipPixels(uint32 niveau) const {
					if (mCPUPixels.Empty() || (niveau > 0 && mMips.pixels.Empty()))
						return nullptr;
					return mMips.Level(mCPUPixels.Data(), niveau);
				}

				/**
				 * @brief (mips-1) Charge des pixels RGBA8 jointifs (w*h*4 octets) : meme chose que LoadFromImage, sans NkImage.
				 * @param renderer À ÉCRIRE
				 * @param rgba À ÉCRIRE
				 * @param width À ÉCRIRE
				 * @param height À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				bool LoadFromRGBA(NkIRenderer2D &renderer, const uint8 *rgba, uint32 width, uint32 height);

				/**
				 * @brief (gels-12) Une texture VIDE (transparente) de w x h, sans image intermediaire : pour la remplir ensuite par
				 * bandes (Update d'une region), une bande par image, au lieu d'un seul envoi de toute la texture.
				 * @param renderer À ÉCRIRE
				 * @param width À ÉCRIRE
				 * @param height À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				bool Reserver(NkIRenderer2D &renderer, uint32 width, uint32 height);

				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				NkTextureFilter GetFilter() const {
					return mFilter;
				}

				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				NkTextureWrap GetWrap() const {
					return mWrap;
				}

				// ── Info ──────────────────────────────────────────────────────────────
				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				uint32 GetWidth() const {
					return mWidth;
				}

				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				uint32 GetHeight() const {
					return mHeight;
				}

				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				bool IsValid() const {
					return mHandle != nullptr || mGPUId != 0;
				}

				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				NkVec2f GetSize() const {
					return {(float)mWidth, (float)mHeight};
				}

				// Normalized UV rect for sub-texture
				/**
				 * @brief À ÉCRIRE
				 * @param rect À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				NkRect2f GetTexCoords(const NkRect2i &rect) const;

				// ── Native handle ─────────────────────────────────────────────────────
				// Internal — used by backend renderers to bind the texture.
				// Cast to the appropriate backend type.
				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				void *GetHandle() const {
					return mHandle;
				}

				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				uint32 GetGPUId() const {
					return mGPUId;
				} // OpenGL texture ID

				/**
				 * @brief À ÉCRIRE
				 * @param h À ÉCRIRE
				 */
				void SetHandle(void *h) {
					mHandle = h;
				}

				/**
				 * @brief À ÉCRIRE
				 * @param id À ÉCRIRE
				 */
				void SetGPUId(uint32 id) {
					mGPUId = id;
				}

				// ── White 1x1 texture ─────────────────────────────────────────────────
				// Used internally to draw untextured geometry through the same shader path.
				/**
				 * @brief À ÉCRIRE
				 * @param renderer À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				static NkTexture *GetWhiteTexture(NkIRenderer2D &renderer);

				/**
				 * @brief (28/11/2026, nkora-plantage-07) Les textures VIVANTES du dorsal courant : creees par une NkTexture
				 * (LoadFromImage) et pas encore detruites ; remis a zero quand un dorsal s'enregistre ou se retire
				 * (NkTextureSetBackend : son registre part avec lui). Les bancs de longue duree le relevent au debut et
				 * a la fin : un nombre qui grossit est une fuite.
				 * @return À ÉCRIRE
				 */
				static int32 VivantesGPU();

				/**
				 * @brief À ÉCRIRE
				 */
				void Destroy();

				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				const uint8 *GetCPUPixels() const {
					return mCPUPixels.Empty() ? nullptr : mCPUPixels.Data();
				}

				/**
				 * @brief À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				bool HasCPUPixels() const {
					return !mCPUPixels.Empty();
				}

			private:
				uint32 mWidth = 0;
				uint32 mHeight = 0;
				void *mHandle = nullptr; // backend-specific (VkImage, ID3D11Texture2D*, etc.)
				uint32 mGPUId = 0;		 // OpenGL name
				NkTextureFilter mFilter = NkTextureFilter::NK_LINEAR;
				NkTextureWrap mWrap = NkTextureWrap::NK_CLAMP;

				// Owning renderer — needed for lazy updates
				NkIRenderer2D *mRenderer = nullptr;
				NkVector<uint8> mCPUPixels;
				bool mWantMips = false;	  // (mips-1) reglage, eteint par defaut
				uint32 mMipLevels = 1;	  // niveaux effectivement crees sur le dorsal
				NkMipChain mMips;		  // niveaux 1..n-1 (gardes seulement si le dorsal echantillonne le CPU)

				/// Cree la texture du dorsal (avec niveaux si mWantMips et supporte) a partir de `rgba` (w*h*4).
				uint32 CreerSurDorsal(const uint8 *rgba);

				// White texture singleton per renderer context
				static NkTexture *sWhiteTexture;
		};

	} // namespace renderer
} // namespace nkentseu