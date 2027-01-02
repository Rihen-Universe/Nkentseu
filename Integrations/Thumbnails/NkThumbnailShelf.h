/**
 * @file NkThumbnailShelf.h
 * @brief Les textures des vignettes d'un navigateur : chaque fichier visible a la sienne, la plus ancienne se rend.
 * @details L'étagère demande les vignettes au magasin (NkThumbnailStore) et envoie au plus une petite image par trame à
 *          la carte graphique, par la fonction que donne l'application. Tout se passe sur le fil de l'interface.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2027 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_THUMBNAILS_NKTHUMBNAILSHELF_H__
#define __NKENTSEU_THUMBNAILS_NKTHUMBNAILSHELF_H__

#include "NKContainers/Sequential/NkVector.h"
#include "NKCore/NkTypes.h"
#include "Thumbnails/NkThumbnailStore.h"

namespace nkentseu {
	namespace thumbnails {

		/// @brief Envoie une image (RVBA, 8 bits) à la carte graphique sous le numéro `texture`.
		using NkThumbnailUpload = bool (*)(void *user, uint32 texture, const uint8 *rgba, int32 width, int32 height);

		/// @brief Le fond des matières, des modèles et des scènes : un gris moyen, où le noir et le blanc se détachent
		/// tous deux.
		/// @param isDark Le thème de l'application est sombre.
		/// @return La couleur, 0xRRVVBBAA.
		constexpr uint32 NkThumbnailBackdrop(bool isDark) {
			return isDark ? 0x59616DFFu : 0xBCC4CEFFu;
		}

		/// @brief Une vignette prête à peindre.
		struct NkThumbnailShown {
				uint32 texture = 0u;
				int32 width = 0;
				int32 height = 0;
		};

		/// @brief Les textures des vignettes d'un navigateur.
		class NkThumbnailShelf {
			public:
				/// @brief Donne l'envoi des images et les numéros de texture réservés.
				/// @param upload L'envoi ; nul : rien ne se montre.
				/// @param user Rendu tel quel à `upload`.
				/// @param firstTexture Le premier numéro.
				/// @param count Combien de numéros se suivent.
				void Bind(NkThumbnailUpload upload, void *user, uint32 firstTexture, uint32 count);

				/// @brief Ouvre le magasin d'un projet (voir NkThumbnailStore::Open) et oublie les fichiers d'avant.
				void Open(const char *folder, const char *cache);

				/// @brief Arrête la fabrication et oublie les fichiers.
				void Close();

				/// @brief À chaque trame : envoie au plus une image prête.
				void Receive();

				/// @brief La vignette d'un fichier visible, demandée si elle manque.
				/// @param path Le fichier.
				/// @param side Le plus grand côté montré, en pixels.
				/// @param out Reçoit la texture et sa taille.
				/// @return Faux tant qu'il n'y a rien à montrer : l'application garde son icône.
				bool Show(const char *path, int32 side, NkThumbnailShown &out);

				/// @brief Les comptes du magasin.
				NkThumbnailCounts Counts() {
					return mStore.Counts();
				}

				/// @brief L'envoi le plus cher depuis le dernier appel, en millisecondes.
				float64 TakeWorstUpload();

			private:
				/// La vignette d'un fichier, au rang que lui donne le magasin.
				struct Shown {
						int32 slot = -1; ///< sa texture ; -1 : aucune
						int32 width = 0;
						int32 height = 0;
						bool isAsked = false; ///< redemandée après avoir perdu sa texture
				};

				/// Une texture et le fichier qui la tient.
				struct Slot {
						int32 rank = -1;
						uint32 order = 0u; ///< la dernière fois où elle s'est montrée
				};

				int32 FreeSlot();

				NkThumbnailStore mStore;
				NkVector<Shown> mShown;
				NkVector<Slot> mSlots;
				NkThumbnailUpload mUpload = nullptr;
				void *mUser = nullptr;
				uint32 mFirst = 0u;
				uint32 mCount = 0u;
				uint32 mOrder = 0u;
				float64 mWorst = 0.0;
		};

	} // namespace thumbnails
} // namespace nkentseu

#endif // __NKENTSEU_THUMBNAILS_NKTHUMBNAILSHELF_H__
