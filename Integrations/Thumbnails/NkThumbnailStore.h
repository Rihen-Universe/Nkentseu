/**
 * @file NkThumbnailStore.h
 * @brief Le magasin des vignettes : une application les demande, un fil de travail les fabrique, un dossier les garde.
 * @details L'interface ne lit ni ne dessine jamais un fichier : à chaque image, elle appelle Want pour chaque carte
 *          visible, puis Receive pour recevoir au plus une petite image à envoyer à la carte graphique. Les cartes
 *          demandées en dernier passent d'abord. Une vignette se refait quand son fichier change, ou l'un de ceux
 *          qu'il lit (images, géométrie, matières).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2027 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_THUMBNAILS_NKTHUMBNAILSTORE_H__
#define __NKENTSEU_THUMBNAILS_NKTHUMBNAILSTORE_H__

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/NkAtomic.h"
#include "NKCore/NkTypes.h"
#include "NKMemory/NkUniquePtr.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkThread.h"
#include "Thumbnails/NkThumbnailReader.h"

namespace nkentseu {
	namespace thumbnails {

		/// @brief Ce que le magasin a fait depuis son ouverture.
		struct NkThumbnailCounts {
				uint32 made = 0u;	 ///< vignettes fabriquées
				uint32 reread = 0u;	 ///< vignettes relues du dossier, sans rien fabriquer
				uint32 failed = 0u;	 ///< fichiers sans image
				uint32 waiting = 0u; ///< demandées, pas encore prêtes
		};

		/// @brief Le magasin d'un projet. Want, Receive et Again s'appellent du fil de l'interface.
		class NkThumbnailStore {
			public:
				NkThumbnailStore() = default;
				~NkThumbnailStore();
				NkThumbnailStore(const NkThumbnailStore &) = delete;
				NkThumbnailStore &operator=(const NkThumbnailStore &) = delete;

				/// @brief Ouvre le magasin d'un projet ; celui d'avant se ferme.
				/// @param folder Le dossier du projet, d'où partent les chemins écrits dans ses scènes.
				/// @param cache Le dossier des vignettes gardées ; vide : rien n'est gardé sur le disque.
				void Open(const char *folder, const char *cache);

				/// @brief Arrête le fil de travail et oublie les demandes. Le dossier reste.
				void Close();

				/// @brief Demande la vignette d'une carte visible, à chaque image.
				/// @param path Le fichier.
				/// @param side Le plus grand côté montré, en pixels.
				/// @return Le rang du fichier, le même jusqu'à Close ; -1 si ce type de fichier n'a pas de vignette,
				/// ou si le fil de travail écrit au même moment : l'interface n'attend jamais.
				int32 Want(const char *path, int32 side);

				/// @brief Reçoit la prochaine image prête.
				/// @param rank Reçoit le rang du fichier.
				/// @param image Reçoit les pixels ; vides quand le fichier n'a plus d'image à montrer.
				/// @return Faux si rien n'est prêt.
				bool Receive(int32 &rank, NkThumbnailImage &image);

				/// @brief Redemande une image déjà livrée, quand l'application a rendu sa texture.
				void Again(int32 rank);

				/// @brief Les comptes depuis l'ouverture.
				NkThumbnailCounts Counts();

			private:
				enum class NkState : uint8 {
					NK_State_Waiting, ///< à fabriquer, ou à relire
					NK_State_Working, ///< le fil de travail s'en occupe
					NK_State_Done	  ///< livrée, ou sans image
				};

				struct Entry {
						NkString path;
						NkVector<NkString> sources;
						NkThumbnailImage image; ///< prête, en attente de Receive
						uint64 key = 0u;		///< du chemin
						uint64 stamp = 0u;		///< des dates et tailles du fichier et de ses sources
						int64 checked = 0;		///< la dernière vérification, en millisecondes
						uint32 wanted = 0u;		///< le rang de la dernière demande
						int32 side = 0;
						int32 madeSide = 0; ///< le côté de l'image livrée
						NkState state = NkState::NK_State_Waiting;
						bool hasDelivery = false;
						bool isEmpty = false; ///< le fichier n'a pas d'image
				};

				/// Une vignette entière, telle que le dossier la garde.
				struct Kept {
						NkThumbnailImage image;
						NkVector<NkString> sources;
						NkString reason;
						uint64 stamp = 0u;
				};

				void Work();
				/// Le rang le plus demandé à fabriquer, ou à vérifier ; -1 : rien à faire.
				int32 Pick(bool &isCheck);
				void Make(int32 rank);
				void Check(int32 rank);
				NkString FileOf(uint64 key) const;
				bool ReadKept(uint64 key, const NkString &path, Kept &out) const;
				void WriteKept(uint64 key, const NkString &path, const Kept &kept) const;
				void TrimFolder() const;

				NkString mFolder;
				NkString mCache;
				NkVector<Entry> mEntries;
				NkVector<uint64> mKnown;   ///< les clés de mEntries, au même rang, pour l'interface seule
				threading::NkMutex mMutex; ///< garde mEntries, mCounts et mOrder
				memory::NkUniquePtr<threading::NkThread> mThread;
				NkAtomicBool mStop{false};
				NkThumbnailCounts mCounts;
				uint32 mOrder = 0u;
		};

	} // namespace thumbnails
} // namespace nkentseu

#endif // __NKENTSEU_THUMBNAILS_NKTHUMBNAILSTORE_H__
