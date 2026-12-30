#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKRENDERERRESOURCEPATH_H__
#define __NKENTSEU_NKRENDERER_NKRENDERERRESOURCEPATH_H__
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkRendererResourcePath.h
 * @brief Trouve le dossier Resources/NKRenderer quel que soit le dossier de lancement : le chemin relatif d'abord,
 *        puis le premier dossier qui le contient en remontant depuis l'exécutable.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 */
// =============================================================================
// NkRendererResourcePath.h — OU TROUVER `Resources/NKRenderer`, quel que soit
// le dossier depuis lequel l'application a ete lancee.
//
// ⚠️ LA PANNE QUI L'A FAIT NAITRE (2026-10-01). NKCraft lance depuis son
//    propre dossier (`Build/Bin/Debug-Windows/NKCraft`) affichait :
//      « [NkShaderLibrary] 'Skybox' INTROUVABLE -- FICHIER ABSENT ...
//        cherche (1) Resources/NKRenderer/Shaders/... [relatif au repertoire
//        courant] »
//    pour ShadowInstanced, Skin, Instanced, Skybox, InfiniteGrid, ShadowAlpha.
//    Ces six shaders n'ont pas de source embarquee : sans le fichier, rien ne
//    les remplace. La bibliotheque cherchait (1) dans le REPERTOIRE COURANT et
//    (2) dans le DOSSIER DE L'EXECUTABLE ; or Jenga ne copie pas `Resources/` a
//    cote du binaire au `build` (`dependfiles` n'est servi qu'au `package`). Le
//    seul dossier ou les fichiers existent, c'est la racine du depot -- quatre
//    niveaux AU-DESSUS de l'executable. Lance d'ailleurs que de la racine,
//    aucune des deux racines ne repondait.
//
// LE REMEDE : une TROISIEME racine, trouvee en REMONTANT depuis l'executable
// jusqu'au premier dossier qui contient `Resources/NKRenderer` -- la meme
// demarche que `NkTrouverDepot` d'UnkenyEditor pour le depot. Elle est
// cherchee UNE fois (statique locale) puis gardee en chemin ABSOLU : un
// selecteur de fichiers qui change le repertoire courant en cours de route ne
// la deplace pas.
//
// ⚠️ ADDITIF, JAMAIS SUBSTITUTIF : le chemin RELATIF est toujours essaye EN
//    PREMIER. Une application lancee depuis la racine du depot, un jeu livre
//    avec `Resources/` a cote de lui, ou Android (repli AAssetManager de
//    `NkFile`, qui ne connait que les chemins relatifs) voient exactement les
//    memes fichiers qu'avant.
// =============================================================================

#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkString.h"

namespace nkentseu {
	namespace renderer {

		/**
		 * @brief Le dossier ABSOLU (barre finale comprise) qui contient `Resources/NKRenderer`.
		 *
		 * Trouve en remontant depuis le dossier de l'executable (lui compris, douze niveaux au plus).
		 * Cherche une seule fois par processus.
		 * @return Le dossier, ou une chaîne vide si aucun.
		 */
		const NkString &NkRendererResourceRoot() noexcept;

		/**
		 * @brief Resout un chemin RELATIF de ressource (« Resources/NKRenderer/... ») par
		 *        `NkPath::LocateResource` (2026-10-01).
		 *
		 * Le repertoire courant d'abord (comportement historique), puis le dossier de l'executable et ses
		 * parents, puis les parents du dossier courant.
		 * @param relatif Le chemin relatif cherché.
		 * @return Le premier qui existe (fichier OU dossier). Si aucun n'existe, le chemin d'origine
		 *         INCHANGE : le message d'erreur de l'appelant reste celui qu'il etait, et il dit ce qu'on
		 *         cherchait.
		 */
		NkString NkRendererResolvePath(const NkString &relatif) noexcept;

		/**
		 * @brief Une ligne pour les diagnostics : ou la recherche a regarde.
		 * @return Par exemple « racine trouvee en remontant depuis l'executable : C:/.../Nkentseu/ » ou
		 *         « aucune racine en remontant depuis C:/.../Bin/Debug-Windows/NKCraft ».
		 */
		NkString NkRendererResourceSearchReport() noexcept;

		/// (24/12/2026) Le dossier ABSOLU des caches du rendu (nuanceurs « shaders », éclairage
		/// « ibl »), sans barre finale. Partout : <dossier de l'exécutable>/cache, comme avant. Sous Android :
		/// <HOME>/cache, HOME étant le dossier privé de l'application (posé par NKWindow/EntryPoints/NkAndroid.h) ;
		/// le dossier de l'exécutable y est /system/bin/arm64, NON inscriptible : tout était recalculé à chaque
		/// lancement. Contre-épreuve sur l'appareil : `adb shell setprop debug.nkrenderer.mutation cacheexe`.
		/// UN seul calcul pour les deux caches (NkShaderLibrary, NkEnvironmentSystem).
		NkString NkRendererCacheDir() noexcept;

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKRENDERERRESOURCEPATH_H__
