/**
 * @file NkTextureOven.h
 * @brief Le four : une image décodée devient la charge utile d'un actif `.nktex` (pixels au format du GPU,
 *        mipmaps précalculées, compression BC1 si elle convient) ; et le nommage du cache des actifs cuits.
 * @ingroup NKImage
 *
 *          En-tête seul, PONT entre NKImage (décoder, réduire) et NKSerialization (écrire un actif) : rien n'est compilé
 *          dans NKImage.lib, c'est celui qui inclut ce fichier qui met les deux modules sur son chemin d'inclusion.
 * @note Pourquoi un en-tête seul, ce que le four change, la compression AUTO :
 *       Docs/reference/fr/NKImage/NkTextureOven.md
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef NKENTSEU_IMAGE_CORE_NKTEXTUREOVEN_H
#define NKENTSEU_IMAGE_CORE_NKTEXTUREOVEN_H

#include "NKImage/Core/NkBlockCompress.h"
#include "NKImage/Core/NkImage.h"
#include "NKSerialization/Asset/NkTextureAssetFormat.h"
#include "NKFileSystem/NkFile.h" // 25/12/2026 : Fingerprint lit la source par NkFile (avant : std::fopen)
#include "NKMemory/NkUtils.h"	 // 25/12/2026 : NkMemCopy (avant : memcpy de <cstring>)
#include "NKCore/NkTraits.h"	 // 25/12/2026 : traits::NkMove (avant : std::move de <utility>)

// 25/12/2026 : la bibliothèque standard ne sert plus dans ce fichier ; anciens en-têtes gardés pour mémoire.
// #include <cstdio>
// #include <cstring>
// #include <utility>

namespace nkentseu {

	// =========================================================================
	// Reglages de cuisson
	// =========================================================================
	// 🔴 CES DEFAUTS SONT CEUX DE `NkLoadOptions` (NKRenderer), ET CE N'EST PAS
	// UNE COINCIDENCE. L'empreinte du cache porte ces quatre champs : si le four
	// pre-cuit avec `filterMode = LINEAR` pendant que le moteur cherche sous
	// `ANISO`, la pre-cuisson n'est jamais trouvee : **et rien ne le signale**,
	// parce que chacun cherche un fichier que l'autre n'ecrit pas. Le symptome
	// serait « la pre-cuisson ne sert a rien », jamais une erreur.
	//
	// Un banc garde cet accord (`NKRenderer_TextureAsset_Tests`, temoin
	// « accord four/moteur ») : il compare champ par champ ce que
	// `NkTextureLibrary::ReglagesDepuisOptions(NkLoadOptions{})` produit avec
	// `NkTexOvenSettings{}`. Toucher a l'un sans l'autre le fait rougir.
	/**
	 * @struct NkTexOvenSettings
	 * @brief Réglages de cuisson d'une texture : espace de couleur, mipmaps, adressage, filtrage et compression.
	 *
	 * Les valeurs par défaut DOIVENT rester celles de `NkLoadOptions` (NKRenderer) : elles entrent dans l'empreinte du
	 * cache, et un écart ferait chercher au moteur un fichier que le four n'écrit jamais.
	 */
	struct NkTexOvenSettings {
			// Vrai pour une carte de COULEUR (albedo, emission) : l'echantillonnage
			// devra deliner. Faux pour une donnee (normale, rugosite, metallique,
			// occlusion) : la deliner l'abimerait.
			bool sRGB = true;						  ///< NkLoadOptions::srgb
			bool generateMips = true;				  ///< NkLoadOptions::genMipmaps
			nk_uint32 addressMode = NK_TexAddressMode_Repeat; ///< NkLoadOptions::useClampEdge == false
			nk_uint32 filterMode = NK_TexFilterMode_Aniso; ///< NkLoadOptions::useAnisotropic == true

			// ── COMPRESSION PAR BLOCS ────────────────────────────────────────
			// `NK_TexFormatCode_Unknown` (le defaut) = pas de compression, pixels bruts.
			// Sinon, le code du format vise : seul `NK_TexFormatCode_BC1_RGB_Unorm` /
			// `_SRGB` est livre aujourd'hui.
			//
			// ── COMPRESSION : `AUTO` PAR DEFAUT (2026-09-05) ─────────────────
			// 🔴 Le defaut etait « aucune », et Rodolf a teste : il n'a rien vu.
			// Normal : c'est exactement la condition ou j'avais moi-meme mesure un
			// gain NUL (1 682 ms contre 1 691). **Le defaut doit etre le mode qui
			// gagne.**
			//
			// `AUTO` ne compresse pas aveuglement : il REGARDE l'image et decide.
			// Ce que la mesure du jour a tranche (`NkTexBake --perte` sur les onze
			// cartes du depot) :
			//   - alpha UTILE          -> BRUT (BC1 n'a pas d'alpha ; il la mangerait
			//                            en silence : `awesomeface.png` est dans ce cas)
			//   - carte de NORMALES    -> BRUT (ecart max 155 et 79 niveaux mesures ;
			//                            BC5 est fait pour elles, il n'est pas livre)
			//   - tout le reste        -> BC1 (ecart 8 a 93, PSNR 26,8 a 46,7 dB)
			//
			// `NK_TexFormatCode_Unknown` reste disponible et veut dire « brut, je l'ai
			// choisi » : c'est ce que pose `NK_TEX_FORMAT=raw`.
			/// @brief Compression demandée ; Auto applique le choix décrit ci-dessus
			nk_uint32 compression = NK_TexFormatCode_Auto;
	};

	// =========================================================================
	// NkTextureOven
	// =========================================================================
	/**
	 * @class NkTextureOven
	 * @brief Le four : transforme une image décodée en charge utile d'un actif `.nktex` (pixels au format accepté par
	 * le GPU, mipmaps précalculées, compression par blocs si elle convient).
	 *
	 * Classe d'en-tête seul, sans état sauf LastDecision() ; rien n'est compilé dans NKImage.lib.
	 *
	 * @note Pourquoi un en-tête seul, ce que le four change et la compression AUTO :
	 * Docs/reference/fr/NKImage/NkTextureOven.md
	 */
	class NkTextureOven {
		public:
			/**
			 * @fn LastDecision
			 * @brief Ce que le dernier Bake() a décidé, en clair, pour que le moteur puisse l'imprimer.
			 *
			 * Une décision automatique qu'on ne voit pas est une décision qu'on ne peut pas contredire : et c'est
			 * exactement ce qui a fait que Rodolf n'a rien vu le 2026-09-05.
			 * @return Une chaîne statique partagée, réécrite à chaque cuisson.
			 * @note Non synchronisée : deux cuissons dans deux fils s'écrasent mutuellement le texte.
			 */
			static NkString &LastDecision() noexcept {
				static NkString s;
				return s;
			}

			/**
			 * @fn CodeFormat
			 * @brief Donne le code de format GPU (`NKTEXFMT_*`) qui correspond à un format de pixel.
			 * @param f Format de pixel de l'image.
			 * @param srgb true pour une carte de couleur (RGBA8 en sRGB), false pour une donnée.
			 * @return Le code de format ; NK_TexFormatCode_Unknown si l'image doit d'abord être convertie (RGB24 : le GPU n'a
			 *         pas de format à 3 octets) ou si le format est inconnu.
			 */
			[[nodiscard]] static nk_uint32 CodeFormat(NkImagePixelFormat f, bool srgb) noexcept {
				switch (f) {
					case NkImagePixelFormat::NK_ImagePixelFormat_Gray_8:
						return NK_TexFormatCode_R8_Unorm;
					case NkImagePixelFormat::NK_ImagePixelFormat_Gray_A16:
						return NK_TexFormatCode_RG8_Unorm;
					case NkImagePixelFormat::NK_ImagePixelFormat_RGBA32:
						return srgb ? nk_uint32(NK_TexFormatCode_RGBA8_SRGB) : nk_uint32(NK_TexFormatCode_RGBA8_Unorm);
					case NkImagePixelFormat::NK_ImagePixelFormat_RGBA128_F:
						return NK_TexFormatCode_RGBA32_Float;
					case NkImagePixelFormat::NK_ImagePixelFormat_RGB96_F:
						return NK_TexFormatCode_RGB32_Float;
					default:
						// NK_ImagePixelFormat_RGB24 tombe ici EXPRES : il faut le convertir en
						// RGBA32 avant, le GPU n'a pas de format a 3 octets.
						return NK_TexFormatCode_Unknown;
				}
			}

			/**
			 * @fn UploadableFormat
			 * @brief Donne le format vers lequel convertir une image que le GPU refuserait.
			 * @param f Format de pixel de l'image.
			 * @return NK_ImagePixelFormat_RGBA32 pour RGB24 (pas de RGB8 côté GPU) ; sinon le format d'entrée, qui
			 *         ne demande aucune conversion.
			 */
			[[nodiscard]] static NkImagePixelFormat UploadableFormat(NkImagePixelFormat f) noexcept {
				switch (f) {
					case NkImagePixelFormat::NK_ImagePixelFormat_RGB24:
						return NkImagePixelFormat::NK_ImagePixelFormat_RGBA32; // pas de RGB8 cote GPU
					case NkImagePixelFormat::NK_ImagePixelFormat_RGB96_F:
						return NkImagePixelFormat::NK_ImagePixelFormat_RGB96_F; // NK_GPUFormat_RGB32_Float existe
					default:
						return f;
				}
			}

			/**
			 * @fn PackRows
			 * @brief Recopie les lignes d'une image SERRÉES, sans le bourrage de fin de ligne.
			 *
			 * `NkImage` aligne son pas de ligne sur 4 octets ; le fichier porte un pas explicite et sans trou.
			 * @param img Image source, supposée valide.
			 * @param out Reçoit Width() × taille d'un pixel × Height() octets ; son contenu précédent est effacé.
			 */
			static void PackRows(const NkImage &img, NkVector<nk_uint8> &out) noexcept {
				const nk_size step = nk_size(img.Width()) * nk_size(BytesPerPixelOf(img.Format()));
				out.Clear();
				out.Resize(step * nk_size(img.Height()));
				for (int32 y = 0; y < img.Height(); ++y)
					// memcpy(out.Data() + nk_size(y) * step, img.RowPtr(y), step); // avant le 25/12/2026
					memory::NkMemCopy(out.Data() + nk_size(y) * step, img.RowPtr(y), step);
			}

			/**
			 * @fn LooksLikeNormalMap
			 * @brief Reconnaît une carte de normales tangentielles par son CONTENU, pas par son nom de fichier.
			 *
			 * Une normale tangentielle encode (x, y, z) avec z > 0 : B proche de 255 partout et R, G autour de 128.
			 * Il faut au moins 70 % des pixels échantillonnés avec B >= 200 ET au moins 70 % avec R et G dans [78,
			 * 178]. L'image est échantillonnée sur une grille régulière (environ 4096 pixels pour une grande image).
			 * @param img Image à examiner.
			 * @return true pour une image RGB24 ou RGBA32 qui a cette forme ; false sinon, ou si l'image est invalide.
			 * @note Pourquoi le contenu, et les mesures BC1 qui imposent de laisser les normales brutes :
			 *       Docs/reference/fr/NKImage/NkTextureOven.md
			 */
			[[nodiscard]] static bool LooksLikeNormalMap(const NkImage &img) noexcept {
				if (!img.IsValid())
					return false;
				const int32 ch = ChannelsOf(img.Format());
				if (ch < 3)
					return false; // une carte a 1 ou 2 canaux n'est pas une normale
				if (img.Format() != NkImagePixelFormat::NK_ImagePixelFormat_RGB24 &&
					img.Format() != NkImagePixelFormat::NK_ImagePixelFormat_RGBA32)
					return false;

				const int32 step = (img.Width() * img.Height() > 4096) ? int32(img.Width() / 64 + 1) : 1;
				nk_uint64 n = 0, highBlue = 0, radialCenter = 0;
				for (int32 y = 0; y < img.Height(); y += step) {
					const uint8 *r = img.RowPtr(y);
					for (int32 x = 0; x < img.Width(); x += step) {
						const uint8 *p = r + usize(x) * usize(ch);
						if (p[2] >= 200u)
							++highBlue;
						if (p[0] >= 78u && p[0] <= 178u && p[1] >= 78u && p[1] <= 178u)
							++radialCenter;
						++n;
					}
				}
				if (n == 0)
					return false;
				// Les deux conditions ENSEMBLE : un ciel bleu a du bleu haut mais pas
				// de R,G centres ; une photo grise a des R,G centres mais pas de bleu
				// haut. Il faut les deux pour etre une normale.
				return (highBlue * 100u / n) >= 70u && (radialCenter * 100u / n) >= 70u;
			}

			/**
			 * @fn ChooseCompression
			 * @brief Décide de la compression d'une image en mode AUTO, et dit pourquoi.
			 *
			 * Brut si l'alpha est utile, si c'est une carte de normales ou si l'image n'est pas en 8 bits par canal ;
			 * BC1 sinon. Un choix silencieux est un choix qu'on ne peut pas contredire.
			 * @param img Image à examiner.
			 * @param srgb true pour une carte de couleur (BC1 sRGB), false pour une donnée (BC1 UNORM).
			 * @param reason Si non nul, reçoit une phrase statique qui explique la décision.
			 * @return NK_TexFormatCode_BC1_RGB_SRGB ou NK_TexFormatCode_BC1_RGB_Unorm, ou NK_TexFormatCode_Unknown pour laisser brut.
			 */
			[[nodiscard]] static nk_uint32 ChooseCompression(const NkImage &img, bool srgb,
															 const char **reason) noexcept {
				const char *r = nullptr;
				nk_uint32 code = NK_TexFormatCode_Unknown;

				if (HasUsefulAlpha(img)) {
					r = "alpha utile : BC1 n'en a pas, il la mangerait en silence";
				} else if (LooksLikeNormalMap(img)) {
					r = "carte de normales : BC1 y laisse jusqu'a 155 niveaux d'ecart (mesure) — BC5 est fait pour "
						"elles, il n'est pas livre";
				} else if (img.Format() != NkImagePixelFormat::NK_ImagePixelFormat_RGB24 &&
						   img.Format() != NkImagePixelFormat::NK_ImagePixelFormat_RGBA32 &&
						   img.Format() != NkImagePixelFormat::NK_ImagePixelFormat_Gray_8 &&
						   img.Format() != NkImagePixelFormat::NK_ImagePixelFormat_Gray_A16) {
					r = "format non 8 bits par canal (HDR) : BC1 ne s'y applique pas";
				} else {
					code = srgb ? nk_uint32(NK_TexFormatCode_BC1_RGB_SRGB) : nk_uint32(NK_TexFormatCode_BC1_RGB_Unorm);
					r = "BC1";
				}
				if (reason)
					*reason = r;
				return code;
			}

			/**
			 * @fn HasUsefulAlpha
			 * @brief Dit si l'alpha d'une image porte une information (au moins un pixel qui n'est pas opaque).
			 *
			 * Un alpha entièrement opaque n'en porte pas : le jeter ne perd rien.
			 * @param img Image à examiner, lue en entier.
			 * @return true dès qu'un pixel a un alpha différent de 255 ; false pour une image sans alpha (1 ou 3
			 *         canaux), entièrement opaque ou invalide.
			 */
			[[nodiscard]] static bool HasUsefulAlpha(const NkImage &img) noexcept {
				if (!img.IsValid())
					return false;
				const int32 ch = ChannelsOf(img.Format());
				if (ch != 4 && ch != 2)
					return false;
				const int32 iA = ch - 1;
				for (int32 y = 0; y < img.Height(); ++y) {
					const uint8 *r = img.RowPtr(y);
					for (int32 x = 0; x < img.Width(); ++x)
						if (r[usize(x) * usize(ch) + usize(iA)] != 255u)
							return true;
				}
				return false;
			}

			/**
			 * @fn CompressionRejectReason
			 * @brief Dit pourquoi une compression demandée ne peut pas s'appliquer à une image.
			 *
			 * Un refus muet ferait croire à une compression appliquée.
			 * @param code Code de compression demandé (`NKTEXFMT_*`), NK_TexFormatCode_Unknown pour aucune.
			 * @param fmt Format de pixel de l'image.
			 * @return nullptr si la compression est possible (ou si aucune n'est demandée) ; sinon une phrase statique
			 * : seul BC1 est livré, et seulement pour des images RGB24 ou RGBA32.
			 */
			[[nodiscard]] static const char *CompressionRejectReason(nk_uint32 code, NkImagePixelFormat fmt) noexcept {
				if (code == NK_TexFormatCode_Unknown)
					return nullptr; // pas de compression demandee
				if (code != nk_uint32(NK_TexFormatCode_BC1_RGB_Unorm) && code != nk_uint32(NK_TexFormatCode_BC1_RGB_SRGB))
					return "seul BC1 est livre : BC7, ETC2 et ASTC sont nommes, pas faits";
				if (fmt != NkImagePixelFormat::NK_ImagePixelFormat_RGBA32 &&
					fmt != NkImagePixelFormat::NK_ImagePixelFormat_RGB24)
					return "BC1 ne prend que des images 8 bits par canal (ni HDR, ni gris)";
				return nullptr;
			}

			// ── LE FOUR ──────────────────────────────────────────────────────
			/**
			 * @fn Bake
			 * @brief Cuit une image décodée en charge utile `.nktex` : conversion vers un format téléversable, chaîne
			 * de mipmaps, compression par blocs éventuelle, puis encodage.
			 *
			 * L'appelant écrit ensuite `out` dans un actif par `NkAssetIO::Write`. En mode AUTO, la décision est
			 * lisible dans LastDecision().
			 * @param source Image décodée, non modifiée.
			 * @param settings Réglages de cuisson.
			 * @param out Reçoit la charge utile ; vidé au début de l'appel.
			 * @param err Si non nul, reçoit la raison d'un échec.
			 * @return true si la charge utile a été produite ; false si l'image est invalide, ne peut pas être
			 *         convertie, si la compression demandée est refusée ou si l'encodage échoue.
			 * @note Utilise LastDecision(), partagée : une cuisson par fil à la fois.
			 */
			[[nodiscard]] static nk_bool Bake(const NkImage &source, const NkTexOvenSettings &settings,
											  NkVector<nk_uint8> &out, NkString *err = nullptr) noexcept {
				out.Clear();
				if (!source.IsValid())
					return Reject(err, "image source invalide");

				// 1. Amener l'image dans un format que le GPU accepte.
				const NkImagePixelFormat target = UploadableFormat(source.Format());
				NkImage work = (target == source.Format()) ? source.Copy() : source.Convert(target);
				if (!work.IsValid())
					return Reject(err, "conversion vers un format televersable impossible");

				const nk_uint32 code = CodeFormat(work.Format(), settings.sRGB);
				if (code == NK_TexFormatCode_Unknown)
					return Reject(err, "format de pixel non cuisinable");
				const nk_uint32 bpp = nk_uint32(BytesPerPixelOf(work.Format()));

				// 2. La chaine de niveaux. Les octets sont ranges d'abord, en
				//    entier, parce que les descripteurs pointeront dedans : le
				//    tampon ne doit plus bouger ensuite.
				const nk_uint32 nMax = settings.generateMips ? NkTexturePayload::CountFullMips(nk_uint32(work.Width()),
																							   nk_uint32(work.Height()))
															 : 1u;
				NkVector<NkVector<nk_uint8>> bytes;
				bytes.Resize(nk_size(nMax));
				NkVector<nk_uint32> widths, heights;

				{
					// NkImage current = std::move(work); // avant le 25/12/2026
					NkImage current = traits::NkMove(work);
					for (nk_uint32 i = 0; i < nMax; ++i) {
						PackRows(current, bytes[i]);
						widths.PushBack(nk_uint32(current.Width()));
						heights.PushBack(nk_uint32(current.Height()));
						if (i + 1u == nMax)
							break;
						NkImage next = current.ReduceHalf();
						if (!next.IsValid())
							break;
						// current = std::move(next); // avant le 25/12/2026
						current = traits::NkMove(next);
					}
				}

				// 2bis. COMPRESSION PAR BLOCS, si elle est demandee.
				// Chaque niveau est compresse separement : un mip n'est pas un
				// morceau du precedent, c'est une image a lui.
				nk_uint32 codeFinal = code;
				nk_uint32 bppFinal = bpp;
				bool compressed = false;
				// `AUTO` se resout ICI, sur l'image reelle. La decision est rendue
				// par `LastDecision` : le moteur l'imprime, l'outil aussi.
				nk_uint32 requested = settings.compression;
				if (requested == NK_TexFormatCode_Auto) {
					const char *reason = nullptr;
					requested = ChooseCompression(source, settings.sRGB, &reason);
					LastDecision() = reason ? reason : "";
				} else {
					LastDecision() = (requested == NK_TexFormatCode_Unknown) ? "brut demande" : "compression demandee";
				}
				if (requested != NK_TexFormatCode_Unknown) {
					const char *reject = CompressionRejectReason(requested, target);
					if (reject)
						return Reject(err, reject);
					// L'encodeur BC1 veut du RGBA8 serre ; `target` garantit deja
					// RGBA32 (le RGB24 a ete converti en 1.).
					for (nk_size i = 0; i < widths.Size(); ++i) {
						NkVector<nk_uint8> blocks;
						NkBlockCompress::EncodeBC1(bytes[i].Data(), widths[i], heights[i], blocks);
						// bytes[i] = std::move(blocks); // avant le 25/12/2026
						bytes[i] = traits::NkMove(blocks);
					}
					codeFinal = requested;
					bppFinal = 0u; // un format par blocs n'a pas d'octet-par-pixel
					compressed = true;
				}

				// 3. Assembler et encoder.
				const nk_size nLevels = widths.Size();
				NkTexBakeSettings bake;
				bake.formatCode = codeFinal;
				bake.width = widths[0];
				bake.height = heights[0];
				bake.depth = 1u;
				bake.arrayLayers = 1u;
				bake.flags = (settings.sRGB && NkTexFormatIsSrgb(codeFinal) ? nk_uint32(NK_TexFlag_SRGB) : 0u) |
							 (nLevels > 1u ? nk_uint32(NK_TexFlag_Precomputed_Mips) : 0u);
				bake.addressMode = settings.addressMode;
				bake.filterMode = settings.filterMode;
				bake.rowAlignment = 1u;
				for (nk_size i = 0; i < nLevels; ++i) {
					NkTexSourceLevel n;
					n.width = widths[i];
					n.height = heights[i];
					n.depth = 1u;
					// Pas de ligne : une rangee de BLOCS quand c'est compresse.
					// Zero serait accepte par l'encodeur (il recalculerait
					// largeur x octets-par-pixel = 0) et produirait un actif vide.
					n.rowPitch = compressed ? nk_uint32(((widths[i] + 3u) / 4u) * NkBlockCompress::kBytesPerBlockBC1)
											: (widths[i] * bppFinal);
					n.data = bytes[i].Data();
					n.size = nk_uint32(bytes[i].Size());
					bake.levels.PushBack(n);
				}
				return NkTexturePayload::Encode(bake, out, err);
			}

			/**
			 * @fn BakeFromPixels
			 * @brief Cuit des pixels DÉJÀ décodés : le chemin de la cuisson paresseuse du moteur.
			 *
			 * Sans lui, un premier chargement décoderait deux fois : une pour téléverser, une pour cuire.
			 * @param pixels Pixels à cuire, ni copiés ni possédés (NkImage::Wrap en fait une vue) ; lus pendant
			 * l'appel.
			 * @param width Largeur en pixels (> 0).
			 * @param height Hauteur en pixels (> 0).
			 * @param format Format de pixel des données.
			 * @param rowStride Pas entre deux lignes en octets ; 0 = lignes serrées.
			 * @param settings Réglages de cuisson.
			 * @param out Reçoit la charge utile `.nktex`.
			 * @param err Si non nul, reçoit la raison d'un échec.
			 * @return true si la charge utile a été produite (voir Bake()).
			 */
			[[nodiscard]] static nk_bool BakeFromPixels(const nk_uint8 *pixels, nk_uint32 width, nk_uint32 height,
														NkImagePixelFormat format, nk_uint32 rowStride,
														const NkTexOvenSettings &settings, NkVector<nk_uint8> &out,
														NkString *err = nullptr) noexcept {
				if (!pixels || width == 0u || height == 0u)
					return Reject(err, "pixels absents ou dimensions nulles");
				NkImage view = NkImage::Wrap(const_cast<nk_uint8 *>(pixels), int32(width), int32(height), format,
											 int32(rowStride));
				if (!view.IsValid())
					return Reject(err, "vue sur les pixels invalide");
				return Bake(view, settings, out, err);
			}

			/**
			 * @fn BakeFile
			 * @brief Charge un fichier image puis le cuit (commodité de l'outil de cuisson).
			 * @param imagePath Chemin UTF-8 du fichier image.
			 * @param settings Réglages de cuisson.
			 * @param out Reçoit la charge utile `.nktex`.
			 * @param err Si non nul, reçoit la raison d'un échec (« image source illisible » si le chargement échoue).
			 * @return true si le fichier a été lu et cuit (voir Bake()).
			 */
			[[nodiscard]] static nk_bool BakeFile(const char *imagePath, const NkTexOvenSettings &settings,
												  NkVector<nk_uint8> &out, NkString *err = nullptr) noexcept {
				NkImage img;
				if (!imagePath || !img.Load(imagePath, 0))
					return Reject(err, "image source illisible");
				return Bake(img, settings, out, err);
			}

		private:
			static nk_bool Reject(NkString *err, const char *reason) noexcept {
				if (err)
					*err = NkString(reason);
				return false;
			}
	};

	// =========================================================================
	// NkTexCacheNaming : OU vit un actif cuit, et sous quel nom
	//
	// 🔴 Ce nommage est partage par le FOUR (outil de ligne de commande, qui
	// pre-cuit une distribution) et par le MOTEUR (qui cuit paresseusement au
	// premier chargement). **Deux copies de ce calcul divergeraient au premier
	// champ ajoute**, et le symptome serait « la pre-cuisson ne sert jamais »
	// sans erreur nulle part, parce que chacun chercherait un fichier que
	// l'autre n'ecrit pas. Une seule definition, donc, et elle est ici.
	//
	// L'empreinte porte le CONTENU de la source, pas sa date : le depot a paye
	// « un cache qui compare les dates ne voit pas un fichier restaure »
	// (2026-08-22). Elle porte aussi les OPTIONS de cuisson et la VERSION du
	// payload : changer l'une ou l'autre rend les actifs precedents introuvables
	// au lieu de les servir a tort.
	// =========================================================================
	/**
	 * @class NkTexCacheNaming
	 * @brief Où vit un actif cuit et sous quel nom : la seule définition, partagée par l'outil de cuisson et le moteur.
	 *
	 * L'empreinte porte le CONTENU de la source, les réglages de cuisson et la version de la charge utile, jamais la
	 * date du fichier.
	 */
	class NkTexCacheNaming {
		public:
			/**
			 * @fn RootDir
			 * @brief Donne le dossier du cache des actifs cuits.
			 * @return "Build/Cache/Assets", chemin relatif au dossier courant (la racine du dépôt pour nos
			 * applications).
			 */
			static const char *RootDir() noexcept {
				return "Build/Cache/Assets";
			}

			/**
			 * @fn Fingerprint
			 * @brief Calcule l'empreinte (FNV-1a sur 64 bits) d'une source et de ses réglages de cuisson.
			 *
			 * Hache le contenu du fichier par blocs de 64 Ko, sa longueur, les réglages (sRGB, mipmaps, adressage,
			 * filtrage, compression) et la version de la charge utile.
			 * @param sourcePath Chemin du fichier image source.
			 * @param settings Réglages de cuisson.
			 * @return L'empreinte, jamais 0 ; 0 si la source est absente, vide ou illisible : l'appelant se passe
			 *         alors du cache, il n'invente pas une empreinte.
			 */
			[[nodiscard]] static nk_uint64 Fingerprint(const char *sourcePath,
													   const NkTexOvenSettings &settings) noexcept {
				if (!sourcePath)
					return 0u;
				// std::FILE *f = std::fopen(sourcePath, "rb"); // avant le 25/12/2026
				// if (!f)
				// 	return 0u;
				NkFile f(sourcePath, NkFileMode::NK_FileMode_Read_Binary);
				if (!f.IsOpen())
					return 0u;
				const nk_int64 expected = f.GetSize();

				constexpr nk_uint64 kBase = 14695981039346656037ULL;
				constexpr nk_uint64 kPrime = 1099511628211ULL;
				auto mix = [](nk_uint64 h, const void *d, nk_size n) noexcept {
					const nk_uint8 *p = static_cast<const nk_uint8 *>(d);
					for (nk_size i = 0; i < n; ++i)
						h = (h ^ p[i]) * kPrime;
					return h;
				};

				nk_uint64 h = kBase;
				nk_uint64 total = 0u;
				// Par blocs : une texture 8K en RGBA depasse la centaine de Mo,
				// on ne la met pas entiere en memoire juste pour la hacher.
				nk_uint8 buffer[64u * 1024u];
				for (;;) {
					// const nk_size lu = std::fread(buffer, 1, sizeof(buffer), f); // avant le 25/12/2026
					const nk_size lu = f.Read(buffer, sizeof(buffer));
					if (lu == 0u)
						break;
					h = mix(h, buffer, lu);
					total += lu;
				}
				// const bool damaged = (std::ferror(f) != 0); // avant le 25/12/2026
				// std::fclose(f);
				// NkFile ne distingue pas une erreur de la fin : une lecture plus courte que la taille du
				// fichier est une lecture abîmée.
				const bool damaged = expected >= 0 && total != nk_uint64(expected);
				f.Close();
				if (damaged || total == 0u)
					return 0u;

				// La longueur, pour qu'aucune collision de suffixe ne rapproche
				// deux contenus de tailles differentes.
				h = mix(h, &total, sizeof(total));

				const nk_uint8 opts[4] = {nk_uint8(settings.sRGB ? 1u : 0u), nk_uint8(settings.generateMips ? 1u : 0u),
										  nk_uint8(settings.addressMode & 0xFFu),
										  nk_uint8(settings.filterMode & 0xFFu)};
				h = mix(h, opts, sizeof(opts));
				// La compression aussi : un actif BC1 et un actif brut de la meme
				// source sont deux fichiers, pas un seul qui changerait de sens.
				const nk_uint32 comp = settings.compression;
				h = mix(h, &comp, sizeof(comp));

				const nk_uint32 v = kNkTexPayloadVersion;
				h = mix(h, &v, sizeof(v));

				return h ? h : 1u; // 0 est reserve a « pas d'empreinte »
			}

			/**
			 * @fn Path
			 * @brief Donne le chemin de l'actif cuit qui correspond à une empreinte.
			 * @param fingerprint Empreinte rendue par Fingerprint().
			 * @return "<RootDir()>/<empreinte en 16 chiffres hexadécimaux majuscules>.nktex".
			 */
			[[nodiscard]] static NkString Path(nk_uint64 fingerprint) noexcept {
				return NkString::Fmtf("%s/%016llX.nktex", RootDir(), (unsigned long long)fingerprint);
			}
	};

} // namespace nkentseu

#endif // NKENTSEU_IMAGE_CORE_NKTEXTUREOVEN_H
