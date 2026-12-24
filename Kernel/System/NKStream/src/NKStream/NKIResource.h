// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
#pragma once
// =============================================================================
// NKIResource.h — Interface commune des ressources média (CPU)
//
// Contrat de chargement/sauvegarde partagé par toutes les ressources média
// décodables côté CPU : NkImage (PNG/JPG/HDR/...), NkFont (TTF/OTF),
// NkAudioSample (WAV/MP3/OGG/FLAC), etc. Strictement CPU : décode un
// fichier/mémoire/flux vers des données en RAM, et inversement pour Save.
//
// Les ressources GPU (NkTexture de NKCanvas, textures de NKRHI / NKRenderer)
// N'IMPLÉMENTENT PAS cette interface : chaque couche de rendu a son propre
// "device" de création (NkIRenderer2D pour NKCanvas, NkIDevice pour NKRHI,
// son propre renderer pour NKRenderer). Elles CONSOMMENT une NKIResource CPU
// (ex. NkImage), puis uploadent avec leur device propre. Voir l'analyse
// d'architecture du 2026-05-28 : pas d'interface GPU commune cross-couche.
//
// Emplacement : NKStream, car LoadFromStream/SaveToStream manipulent NkStream
// et que NKStream est bas dans la stack (System), accessible par NKImage,
// NKFont, NKCanvas, NKAudio sans nouvelle dépendance lourde. Distinct de
// NKSerialization (qui sérialise des OBJETS structurés via NkISerializable,
// pas des formats média via codecs).
// =============================================================================

#include "NKCore/NkTypes.h"

namespace nkentseu {

	class NkStream; // NKStream/NkStream.h — flux binaire/fichier/mémoire

	// -------------------------------------------------------------------------
	// NKIResource — ressource média chargeable/sauvegardable (CPU)
	// -------------------------------------------------------------------------
	/**
	 * @brief Ressource média décodée en mémoire centrale (image, police, son...) : chargement et sauvegarde.
	 *
	 * Le chargement est obligatoire (trois sources : fichier, mémoire, flux) ; la sauvegarde est optionnelle et
	 * rend false par défaut, quand le codec ne sait pas écrire le format.
	 */
	class NKIResource {
		public:
			virtual ~NKIResource() = default;

			// ── Chargement (obligatoire) ─────────────────────────────────────
			/**
			 * @brief Charge depuis un fichier.
			 * @param path Chemin du fichier (UTF-8).
			 * @return true si la ressource est décodée et valide.
			 */
			virtual bool LoadFromFile(const char *path) = 0;

			/**
			 * @brief Charge depuis un tampon en mémoire (le tampon reste à l'appelant).
			 * @param data Octets du fichier encodé.
			 * @param size Taille, en octets.
			 * @return true si la ressource est décodée et valide.
			 */
			virtual bool LoadFromMemory(const void *data, usize size) = 0;

			/**
			 * @brief Charge depuis un flux, à partir de sa position courante.
			 * @return true si la ressource est décodée et valide.
			 */
			virtual bool LoadFromStream(NkStream &stream) = 0;

			// ── Sauvegarde (optionnelle : retourne false si le codec ne sait
			//    pas écrire ce format). SaveToMemory alloue `out` via
			//    nkentseu::memory::NkAlloc : libérer avec
			//    nkentseu::memory::NkFree (JAMAIS std::free / delete[] —
			//    heap corruption Windows c0000374 sinon).
			/**
			 * @brief Écrit dans un fichier, au format choisi par le codec.
			 * @return false si le codec ne sait pas écrire ce format (défaut).
			 */
			virtual bool SaveToFile(const char *path) const {
				(void)path;
				return false;
			}

			/**
			 * @brief Écrit dans un tampon neuf.
			 * @param out  Reçoit le tampon, alloué par nkentseu::memory::NkAlloc : l'APPELANT le libère par
			 *             nkentseu::memory::NkFree (jamais free ni delete[]).
			 * @param size Reçoit la taille, en octets.
			 * @return false si le codec ne sait pas écrire ce format (défaut).
			 */
			virtual bool SaveToMemory(uint8 *&out, usize &size) const {
				(void)out;
				(void)size;
				return false;
			}

			/**
			 * @brief Écrit dans un flux, à sa position courante.
			 * @return false si le codec ne sait pas écrire ce format (défaut).
			 */
			virtual bool SaveToStream(NkStream &stream) const {
				(void)stream;
				return false;
			}

			// ── État ──────────────────────────────────────────────────────────
			/** @brief Vrai si une ressource est chargée et utilisable. */
			virtual bool IsValid() const = 0;

			/** @brief Libère les données chargées ; IsValid rend ensuite false. */
			virtual void Unload() = 0;
	};

} // namespace nkentseu
