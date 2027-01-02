/**
 * @file NkThumbnailReader.h
 * @brief Un fichier de contenu devient sa vignette : l'image elle-même, la matière sur une boule, le modèle entier.
 * @details Une application l'appelle depuis un fil de travail (NkThumbnailStore le fait pour elle). Les fichiers se
 *          lisent par les lecteurs du moteur ; l'image se dessine au processeur (NkThumbnailStudio).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2027 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_THUMBNAILS_NKTHUMBNAILREADER_H__
#define __NKENTSEU_THUMBNAILS_NKTHUMBNAILREADER_H__

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/NkAtomic.h"
#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace thumbnails {

		/// @brief Ce qu'un fichier montre sur sa vignette.
		enum class NkThumbnailKind : uint8 {
			NK_ThumbnailKind_None,	   ///< rien : l'application garde son icône
			NK_ThumbnailKind_Image,	   ///< l'image elle-même
			NK_ThumbnailKind_Material, ///< une boule
			NK_ThumbnailKind_Model,	   ///< le modèle entier, avec ses matières
			NK_ThumbnailKind_Scene	   ///< les maillages posés d'une scène ou d'un préfabriqué
		};

		/// @brief Une vignette : au plus le côté demandé, à sa proportion, alpha droit.
		struct NkThumbnailImage {
				int32 width = 0;
				int32 height = 0;
				NkVector<uint8> rgba;
		};

		/// @brief Ce que la fabrication a donné, et de quoi elle dépend.
		struct NkThumbnailResult {
				NkThumbnailImage image;
				/// @brief Les autres fichiers lus (images, géométrie, matières) : l'un change, la vignette se refait.
				NkVector<NkString> sources;
				/// @brief Pourquoi il n'y a pas d'image ; vide quand le fichier est sain mais n'a rien à montrer.
				NkString reason;
		};

		/// @brief Ce que montre `path`, par son extension seule.
		NkThumbnailKind NkThumbnailKindOf(const char *path);

		/// @brief Fabrique la vignette d'un fichier.
		/// @param path Le fichier.
		/// @param folder Le dossier du projet : les chemins écrits dans une scène partent de là.
		/// @param size Le plus grand côté, en pixels.
		/// @param stop Passe à vrai pour abandonner ; nul : jamais.
		/// @param out Reçoit l'image et ses dépendances.
		/// @return Faux s'il n'y a pas d'image : `out.reason` dit pourquoi.
		bool NkThumbnailMake(const char *path, const char *folder, int32 size, const NkAtomicBool *stop,
							 NkThumbnailResult &out);

	} // namespace thumbnails
} // namespace nkentseu

#endif // __NKENTSEU_THUMBNAILS_NKTHUMBNAILREADER_H__
