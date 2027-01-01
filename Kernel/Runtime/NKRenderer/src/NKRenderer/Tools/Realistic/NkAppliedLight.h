/**
 * @file NkAppliedLight.h
 * @brief L'application de la lumière précalculée sur les surfaces, pour toutes les applications (placer,
 *        relire ou cuire la carte de lumière).
 * @details (21/12/2026) L'APPLICATION DE LA LUMIERE PRECALCULEE, POUR TOUTES LES APPLICATIONS. Rodolf, 21/12 :
 *          « le rendu temps reel quon cree aujourdhui et lutilise dans nkcraft est exactement le meme qui sera utiliser dans
 *          noge ».
 *
 *          Avant, NKCraft seul (Render/NkRealisticRender.cpp) placait la carte de lumiere sur les surfaces, la relisait ou la
 *          cuisait et choisissait le mode des sondes. Ce code est ICI, deplace ; NKCraft et Noge l'appellent :
 *            1. NkRrPlaceProbeGrid  la grille des sondes sur la boite du batiment (la marge) ;
 *            2. NkRrPlaceLightMap  les surfaces coupees, exclues ou rangees dans l'atlas, uv2 ecrit dans leurs sommets ;
 *            3. NkRrBakeLightMap, NkRrBakeReflectionProbes  le fichier a cle s'il existe, sinon la cuisson ;
 *            4. NkRrModeDesSondes       le mode que lit le nuanceur (pbr.frag, NkSondes.glsli) ;
 *            5. NkRrApplyPrecompute, NkRrRemovePrecompute  la texture 3D et sa liaison (NkRrMountProbes,
 *            NkRender3D::SetSondes).
 *
 *          LE FICHIER DE LA LUMIERE ENTIERE (.nklp). Le .nkcl ne porte que la carte : NKCraft recuit les sondes d'irradiance au
 *          traceur a chaque lancement, ce qu'un jeu ne peut pas faire. Le .nklp porte TOUT le volume (grille, sondes, carte,
 *          reflets, mode) et l'empreinte des surfaces : NKCraft l'ecrit apres sa cuisson, Noge le relit SANS traceur
 *          (NkRrLoadBakedLight). Des surfaces d'une autre scene : le fichier est refuse, et l'application le dit
 *          (jamais une lumiere posee de travers).
 *
 *          LA CONTRE-EPREUVE : NK_LUMIERE_APPLIQUEE_MUTATION=marge|coupe|mode|empreinte casse une etape ;
 *          NkRrAppliedLightBench (Nogee --banc-lumiere-appliquee) doit etre ROUGE. (24/12/2026) et =reflets : le fichier sans
 *          sondes de reflet que le bloc demande redevient accepte (NkRrReadByReflections).
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKAPPLIEDLIGHT_H__
#define __NKENTSEU_NKRENDERER_NKAPPLIEDLIGHT_H__

#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKRenderer/Core/NkRendererTypes.h"
#include "NKRenderer/Tools/PathTracer/NkLightMap.h"
#include "NKRenderer/Tools/PathTracer/NkReflectionProbes.h"
#include "NKRenderer/Tools/Realistic/NkPrecomputedLight.h"
#include "NKRenderer/Tools/Realistic/NkRealisticRenderEngine.h"

namespace nkentseu {
	namespace threading {
		class NkThreadPool;
	}

	namespace renderer {
		class NkRenderer;

		/// @brief le plus grand nombre de sondes d'une scene (au-dela, le pas de la grille s'elargit)
		constexpr int32 kNkLaBudgetSondes = 24000;

		/// @brief LES CHOIX DU NUANCEUR DES SONDES ; tous vrais : le rendu. Un faux : la contre-epreuve du meme nom.
		struct NkRrProbeChoice {
				bool visibilite = true; ///< la visibilite des sondes (sans elle, la lumiere traverse les murs)
				bool fade = true;		///< le fondu vers le ciel, dehors
				bool reflets = true;	///< la reflexion par les sondes
				bool aoFade =
					true;		 ///< (18/11/2026) la garde de la grille voxel dans le fondu ; faux : le fondu d'avant
				bool loi = true; ///< (15/12/2026) la loi des sondes du 15/12 ; faux : celle d'avant, au bit
		};

		/// @brief Le mode lu par pbr.frag et NkSondes.glsli (partie entiere : 2 a 5 ; fraction : 0,125 la loi du 15/12,
		///        0,25
		/// le fondu d'avant). ATTENTION : NkSondes.glsli lit de 2,5 a 3,5 « sans visibilite » ; une fraction ne vaut
		/// jamais 0,5.
		float32 NkRrModeDesSondes(const NkRrProbeChoice &c = NkRrProbeChoice{});

		/// @brief La grille des sondes sur la boite [bmn, bmx] (le batiment, ou la scene) plus la marge : la facade et
		///        le sol
		/// voisin ont leurs sondes. La carte et les sondes doivent placer la MEME grille : une seule ecriture.
		bool NkRrPlaceProbeGrid(const float32 *bmn, const float32 *bmx, float32 pas, int32 budget, NkSdGrid &g);

		/// @brief UNE SURFACE DE LA SCENE (un maillage du monde a une matiere). `sommets` et `indices` sont ceux que
		/// l'application donnera a la carte graphique APRES le placement : les grandes faces y sont coupees, uv2 y est
		/// ecrit. Les sommets ne doivent pas etre partages entre triangles (NkRrSplitVertices).
		struct NkRrSurface {
				NkVector<NkVertex3D> *vertices = nullptr; ///< Les sommets.
				NkVector<uint32> *indices = nullptr; ///< Les indices.
				float32 mn[3] = {0.f, 0.f, 0.f}, mx[3] = {0.f, 0.f, 0.f}; ///< sa boite (la distance aux yeux)
				bool excluded =
					false; ///< verre, emissif, feuillage, terrain : garde les sondes. Le placement peut le poser.
		};

		/// @brief Un sommet par coin de triangle, dans l'ordre des indices (la carte de lumiere l'exige).
		void NkRrSplitVertices(NkVector<NkVertex3D> &vertices, NkVector<uint32> &indices);

		/// @brief Le compte rendu de la pose de la lumière sur les surfaces.
		struct NkRrPlacementSummary {
				bool place = false; ///< Vrai si la lumière a été posée.
				usize ajoutes = 0; ///< triangles ajoutes par la coupe des grandes faces
				int32 exclus = 0; ///< Nombre de surfaces écartées.
				/// @brief (01/01/2027) Dont celles qui sortent de la grille des sondes (le paysage) : elles gardent les sondes.
				int32 horsGrille = 0;
				float64 ms = 0.0; ///< Durée, en millisecondes.
		};

		/// @brief Range les surfaces dans l'atlas (uv2). `r.yeux` : les vues, si `r.parMetre` fait suivre le texel a la
		/// distance.
		bool NkRrPlaceLightMap(NkRrSurface *s, usize n, const NkSdGrid &g, const NkClSettings &r, NkClAtlas &a,
							   NkRrPlacementSummary &b);

		/// @brief Le fichier d'une cuisson, sous sa cle : dossier/carte.nkcl -> dossier/carte.<16
		///        chiffres>.nkcl<suffixe>.
		/// Faux (et `sortie` vide) si le nom manque, si la cle est nulle ou si le chemin ne tient pas.
		bool NkRrKeyPath(const char *name, uint64 key, const char *suffixe, char *output, usize size);

		/// @brief D'où vient la lumière d'une scène.
		enum class NkRrOrigin : uint8 {
			NK_RrOrigin_Nothing = 0,	///< rien a faire (pas d'atlas)
			NK_RrOrigin_Reread = 1,		///< relue du fichier qui porte la cle
			NK_RrOrigin_Reread_Old = 2, ///< relue du nom donne, sans cle dans le nom (l'usage d'avant le 09/12)
			NK_RrOrigin_Baked = 3, ///< Lumière cuite à cette occasion.
			NK_RrOrigin_Refused = 4 ///< Cuisson refusée.
		};

		/// @brief Le compte rendu d'une cuisson.
		struct NkRrBakeSummary {
				NkRrOrigin origin = NkRrOrigin::NK_RrOrigin_Nothing; ///< D'où vient la lumière.
				bool kept = false;  ///< ecrite dans `fichier`
				char file[576] = {0}; ///< le fichier relu, ou celui ou elle est gardee (vide : aucun)
				NkClStats map;		  ///< NkRrBakeLightMap
				NkSrStats reflets;	  ///< NkRrBakeReflectionProbes
		};

		/// @brief La carte ajoutee au volume des sondes : le fichier `nom` sous la cle, puis `nom` tel quel, sinon la
		///        cuisson
		/// (sur la carte graphique si `graphicsCard`), gardee sous la cle. `refaire` : jamais relue.
		bool NkRrBakeLightMap(const NkClAtlas &a, const NkClSettings &r, const NkSdSettings &rg, bool graphicsCard,
							  const char *name, uint64 key, bool redo, NkSdVolume &v, threading::NkThreadPool *group,
							  NkRrBakeSummary &b);
		/// @brief Idem pour les sondes de reflet, APRES la carte (`nom` + « .reflets », la meme cle).
		bool NkRrBakeReflectionProbes(const NkSrSettings &r, const NkSdSettings &rg, bool graphicsCard,
									  const char *name, uint64 key, bool redo, NkSdVolume &v,
									  threading::NkThreadPool *group, NkRrBakeSummary &b);

		/// @brief LA LUMIERE PRECALCULEE D'UNE SCENE, prete a s'appliquer
		struct NkRrPrecomputeApplied {
				NkSdVolume volume;	///< sondes, puis carte, puis reflets ; `volume.grille` est la grille
				float32 mode = 0.f; ///< NkRrModeDesSondes ; 0 : celui par defaut a l'application
				NkRrGpuProbes gpu;	///< la texture 3D (NkRrApplyPrecompute)
				bool appliquee = false; ///< Vrai si la lumière précalculée est appliquée.
		};

		/// Monte la texture et la lie au rendu 3D. A rappeler quand le volume change (jamais a chaque image).
		bool NkRrApplyPrecompute(NkRenderer *r, NkRrPrecomputeApplied &p);
		/// Le temps reel pur : plus aucune sonde liee. La texture reste a `p` (reutilisee a la prochaine application).
		void NkRrRemovePrecompute(NkRenderer *r, NkRrPrecomputeApplied *p = nullptr);

		/// @brief CE QUI IDENTIFIE LES SURFACES D'UN ATLAS : la disposition des rectangles (au bit) et le milieu de ses
		///        points
		/// (au millimetre : deux applications ne passent pas par les memes multiplications).
		struct NkRrFingerprint {
				uint64 disposition = 0; ///< 0 : pas de carte (les sondes seules)
				float32 middle[3] = {0.f, 0.f, 0.f}; ///< Centre de la scène.
		};

		/// @brief L'empreinte d'un atlas, pour reconnaître sa scène.
		/// @param a L'atlas.
		/// @return L'empreinte.
		NkRrFingerprint NkRrAtlasFingerprint(const NkClAtlas &a);

		/// @brief Le résultat d'une relecture de lumière.
		enum class NkRrRead : uint8 {
			NK_RrRead_Done = 0, ///< Lecture réussie.
			NK_RrRead_Missing = 1,	   ///< pas de fichier
			NK_RrRead_Foreign = 2,	   ///< pas un .nklp, ou une autre version
			NK_RrRead_Truncated = 3,   ///< la taille ne tombe pas juste
			NK_RrRead_Other_Scene = 4, ///< l'empreinte ou la grille n'est pas celle des surfaces placees
			NK_RrRead_No_Reflections = ///< Lumière sans reflets.
				5 ///< (24/12/2026) le bloc demande des sondes de reflet, le fichier n'en porte aucune
		};
		/// @brief Le nom lisible d'un résultat de lecture.
		/// @param l Le résultat.
		/// @return Le nom, texte statique.
		const char *NkRrReadName(NkRrRead l);
		/// @brief Le .nklp d'un .nkcl (ou de la scene) : la meme base, une autre extension.
		void NkRrFullLightPath(const char *mapPath, char *dst, usize cap);
		/// @brief Écrit la lumière précalculée sur disque.
		/// @param path Chemin.
		/// @param a L'atlas.
		/// @param v Le volume.
		/// @param mode Mode.
		/// @return Faux en cas d'échec.
		bool NkRrWriteLight(const char *path, const NkClAtlas &a, const NkSdVolume &v, float32 mode);
		/// @brief Relit la lumiere entiere pour les surfaces de `a` (vide : les sondes seules) et la grille `g`.
		NkRrRead NkRrReadBackLight(const char *path, const NkClAtlas &a, const NkSdGrid &g, NkRrPrecomputeApplied &p);
		/// @brief (24/12/2026) LES SONDES DE REFLET QUE LE BLOC DEMANDE. Un fichier lu (`l` = Lue) qui ne porte AUCUNE
		/// sonde de reflet (`inFile` = 0) alors que la qualite du bloc en demande (`demandees` > 0) est INCOMPLET :
		/// SansReflets, il est refuse comme celui d'une autre scene, et l'application le dit. Sans cela, un metal ne
		/// reflete plus la piece : la boule d'or de la piece A4 etait mate dans Noge (piece_a4_s20.nklp, cuit le 21/12
		/// sans sondes de reflet, bloc « qualite haute » = 16), brillante dans NKCraft et au traceur. Tout autre cas :
		/// `l` tel quel (un nombre different mais non nul reste accepte). Contre-epreuve :
		/// NK_LUMIERE_APPLIQUEE_MUTATION=reflets (le fichier incomplet est accepte, comme avant).
		NkRrRead NkRrReadByReflections(NkRrRead l, int32 requested, int32 inFile);

		/// @brief LE CHARGEMENT D'UNE SCENE, pour un jeu (Noge, Unkeny) : le bloc `lumiere_precalculee` lu, la grille
		///        et la
		/// carte placees sur `s` (AVANT la creation des maillages : uv2), le .nklp relu. Rien n'est cuit. Rendu : ce
		/// qui s'est passe.
		struct NkRrLoadSummary {
				bool block = false, active = false, place = false; ///< Si le bloc, l'application et la pose ont réussi.
				NkRrRead reading = NkRrRead::NK_RrRead_Missing; ///< Résultat de la lecture.
				char file[576] = {0}; ///< Chemin du fichier.
				NkRrPlacementSummary placement; ///< Compte rendu de la pose.
		};

		/// @brief `scenePath` : le .nkscene. `bmn`, `bmx` : la boite du batiment. Vrai : `p` est pret pour
		/// NkRrApplyPrecompute ; faux : le temps reel pur (bloc absent ou eteint, fichier absent ou d'une autre
		/// scene : `b` le dit).
		bool NkRrLoadBakedLight(const char *scenePath, NkRrSurface *s, usize n, const float32 *bmn,
										   const float32 *bmx, NkRrPrecomputeApplied &p, NkRrLoadSummary &b);

		/// @brief LE BANC (sans fenetre, sans carte graphique, sans traceur) : rend le nombre d'echecs.
		int32 NkRrAppliedLightBench();

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKAPPLIEDLIGHT_H__
