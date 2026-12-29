// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NKIResource.h
// =============================================================================
// Description :
//   Contrat de chargement et de sauvegarde des ressources média décodées en mémoire centrale.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#pragma once

#ifndef __NKENTSEU_NKSTREAM_NKIRESOURCE_H__
#define __NKENTSEU_NKSTREAM_NKIRESOURCE_H__

/**
 * @file NKIResource.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le contrat des ressources média décodées en mémoire centrale : charger depuis un fichier, un tampon ou un
 *        flux, et sauvegarder si le codec sait écrire le format.
 * @ingroup NKStream
 */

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
	 * @class NKIResource
	 * @brief Ressource média décodée en mémoire centrale (image, police, son...) : chargement et sauvegarde.
	 *
	 * Le chargement est obligatoire (trois sources : fichier, mémoire, flux) ; la sauvegarde est optionnelle et
	 * rend false par défaut, quand le codec ne sait pas écrire le format.
	 *
	 * @ingroup NKStream
	 */
	class NKIResource {
		public:
			/** @brief Destructeur virtuel : une ressource se détruit par un pointeur sur NKIResource. */
			virtual ~NKIResource() = default;

			// ── Chargement (obligatoire) ─────────────────────────────────────
			/**
			 * @fn LoadFromFile
			 * @brief Charge depuis un fichier.
			 * @param path Chemin du fichier (UTF-8).
			 * @return true si la ressource est décodée et valide.
			 */
			virtual bool LoadFromFile(const char *path) = 0;

			/**
			 * @fn LoadFromMemory
			 * @brief Charge depuis un tampon en mémoire (le tampon reste à l'appelant).
			 * @param data Octets du fichier encodé.
			 * @param size Taille, en octets.
			 * @return true si la ressource est décodée et valide.
			 */
			virtual bool LoadFromMemory(const void *data, usize size) = 0;

			/**
			 * @fn LoadFromStream
			 * @brief Charge depuis un flux, à partir de sa position courante.
			 * @param stream Flux source, déjà ouvert ; il reste à l'appelant, et sa position avance de ce qui est lu.
			 * @return true si la ressource est décodée et valide.
			 */
			virtual bool LoadFromStream(NkStream &stream) = 0;

			// ── Sauvegarde (optionnelle : retourne false si le codec ne sait
			//    pas écrire ce format). SaveToMemory alloue `out` via
			//    nkentseu::memory::NkAlloc : libérer avec
			//    nkentseu::memory::NkFree (JAMAIS std::free / delete[] —
			//    heap corruption Windows c0000374 sinon).
			/**
			 * @fn SaveToFile
			 * @brief Écrit dans un fichier, au format choisi par le codec.
			 * @param path Chemin du fichier (UTF-8).
			 * @return false si le codec ne sait pas écrire ce format (défaut).
			 */
			virtual bool SaveToFile(const char *path) const {
				(void)path;
				return false;
			}

			/**
			 * @fn SaveToMemory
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
			 * @fn SaveToStream
			 * @brief Écrit dans un flux, à sa position courante.
			 * @param stream Flux destination, déjà ouvert en écriture ; il reste à l'appelant.
			 * @return false si le codec ne sait pas écrire ce format (défaut).
			 */
			virtual bool SaveToStream(NkStream &stream) const {
				(void)stream;
				return false;
			}

			// ── État ──────────────────────────────────────────────────────────
			/**
			 * @fn IsValid
			 * @brief Dit si une ressource est chargée et utilisable.
			 * @return true si une ressource est chargée.
			 */
			virtual bool IsValid() const = 0;

			/**
			 * @fn Unload
			 * @brief Libère les données chargées ; IsValid rend ensuite false.
			 */
			virtual void Unload() = 0;
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKSTREAM_NKIRESOURCE_H__
