/**
 * @file NkGuiIncludes.h
 * @brief Les inclusions : `include`, un document en appelle un autre.
 * @note Détail : Docs/site/fr/nkentseu/manuel/runtime/nkgui-composants.md
 * @ingroup NKGui
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKGUI_NKGUIINCLUDES_H__
#define __NKENTSEU_NKGUI_NKGUIINCLUDES_H__

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/NkTypes.h"
#include "NKFileSystem/NkFile.h"
#include "NKSerialization/NkGui/NkGuiArchive.h"

namespace nkentseu {
	namespace nkgui {

		/**
		 * @struct NkGuiIncludesReport
		 * @brief Ce que la résolution a fait, et ce qu'elle a REFUSÉ de faire.
		 */
		struct NkGuiIncludesReport {
				uint32 resolved = 0;		 ///< documents inclus avec succès
				uint32 missing = 0;			 ///< le fichier n'existe pas ou est vide
				uint32 unreadable = 0;		 ///< le fichier existe et ne s'analyse pas
				uint32 cycles = 0;			 ///< a inclut b qui inclut a
				uint32 unresolved = 0;		 ///< `include` rencontré sans dossier de base
				uint32 broughtSections = 0;	 ///< sections ajoutées au document
				NkVector<NkString> rejected; ///< chaque refus, nommé

				/**
				 * @fn Own
				 * @brief Indique si les inclusions se sont toutes résolues.
				 * @return Vrai sans fichier introuvable, illisible, cycle ni `include` non résolu.
				 */
				bool Own() const noexcept {
					return missing == 0u && unreadable == 0u && cycles == 0u && unresolved == 0u;
				}
		};

		namespace detail {

			/// @brief Compare un mot à une chaîne.
			/// @param a Le mot lu.
			/// @param b La chaîne attendue.
			/// @return Vrai si les deux sont égaux.
			inline bool NkGIWordEqual(NkStringView a, const char *b) noexcept {
				const uint32 n = (uint32)a.Size();
				uint32 i = 0;
				for (; i < n && b[i]; ++i) {
					char x = a.Data()[i], y = b[i];
					if (x >= 'A' && x <= 'Z')
						x = (char)(x - 'A' + 'a');
					if (y >= 'A' && y <= 'Z')
						y = (char)(y - 'A' + 'a');
					if (x != y)
						return false;
				}
				return i == n && b[i] == '\0';
			}

			/// @brief Rend le corps d'un bloc en écriture.
			/// @param block Le bloc.
			/// @return Le noeud du corps, ou nul.
			inline NkArchiveNode *NkGIBodyMut(NkArchive &block) noexcept {
				NkArchiveNode *b = block.FindNode(NkStringView(NkGuiArchive::KeyBody()));
				return (b && b->IsArray()) ? b : nullptr;
			}

			/// @brief Le dossier d'un chemin, séparateur compris. Vide s'il n'y en a pas.
			/// ⚠️ LES DEUX SÉPARATEURS SONT ACCEPTÉS. Un document écrit sous Windows
			///    et lu sous Linux -- ou l'inverse -- porte l'un ou l'autre, et ce
			///    dépôt a déjà payé un aller-retour masqué par une normalisation
			///    silencieuse. Ici on ne normalise pas : on coupe au dernier des deux.
			/// @param path Chemin du fichier.
			inline NkString NkGIFolderOf(const char *path) noexcept {
				NkString s(path ? path : "");
				int32 cut = -1;
				for (int32 i = 0; i < (int32)s.Size(); ++i)
					if (s.CStr()[i] == '/' || s.CStr()[i] == '\\')
						cut = i;
				if (cut < 0)
					return NkString("");
				NkString out;
				for (int32 i = 0; i <= cut; ++i) {
					const char c[2] = {s.CStr()[i], '\0'};
					out += c;
				}
				return out;
			}

			/// @brief Joint un dossier et un chemin relatif. Un chemin déjà absolu
			/// (commençant par `/`, `\` ou `X:`) est rendu tel quel.
			/// @param folder Dossier de départ.
			/// @param relative Chemin relatif ou absolu.
			inline NkString NkGIJoin(const NkString &folder, const NkString &relative) noexcept {
				const char *r = relative.CStr();
				const bool absolute = (r[0] == '/' || r[0] == '\\') || (relative.Size() > 1u && r[1] == ':');
				if (absolute || folder.Size() == 0u)
					return relative;
				NkString out = folder;
				out += relative;
				return out;
			}

		} // namespace detail

		/**
		 * @fn NkGuiResolveIncludes
		 * @brief Remplace chaque `include "..."` par le contenu du document visé.
		 *
		 * @param doc          l'archive, MODIFIÉE EN PLACE.
		 * @param folderBase  le dossier du document qui inclut. Vide = aucune
		 *                     provenance : les `include` sont alors comptés
		 *                     `unresolved`, jamais devinés.
		 * @param report          ce qui a été fait, et ce qui a été refusé.
		 * @return `true` si rien n'a été refusé.
		 */
		inline bool NkGuiResolveIncludes(NkArchive &doc, const char *folderBase, NkGuiIncludesReport &report) noexcept;

	} // namespace nkgui
} // namespace nkentseu

#include "NkGuiIncludes.inl"

#endif // __NKENTSEU_NKGUI_NKGUIINCLUDES_H__
