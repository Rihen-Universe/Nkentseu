/**
 * @file NkLiveLight.h
 * @brief La lumière indirecte qui suit les lampes et le soleil : les sondes et la grille de voxels se
 *        remplissent de nouveau quand l'éclairage change.
 * @details Le défaut (Rodolf, 21/12 : « noge coter lumiere eteint n'est pas sombre ») : les sondes et la grille de voxels
 *          étaient remplies au chargement, et plus jamais. Une lampe éteinte ensuite, un soleil bougé : la pièce gardait sa
 *          lumière d'avant.
 *
 *          Ici, à chaque image (NkRrLiveLight::ParImage), les lumières et le ciel sont comparés à ceux de la dernière cuisson :
 *            rien n'a changé   : rien n'est refait (une comparaison) ;
 *            un changement     : un fil de basse priorité refait la grille et ses sondes, avec ses propres fils (la moitié des
 *            cœurs) ;
 *                                les images continuent avec la lumière d'avant ;
 *            la cuisson finie  : le résultat monte par tranches (quelques centaines de Ko par image), puis les sondes changent
 *            d'un
 *                                coup (deux textures) ; si la lumière a encore bougé, une nouvelle cuisson part.
 *          Avec une LUMIÈRE PRÉCALCULÉE : elle ne vaut que pour les lumières de sa cuisson. Un changement lui fait céder la
 *          place aux sondes de la grille ; elle revient, sans calcul, dès que les lumières reprennent leur état d'origine.
 *
 *          NK_LUMIERE_VIVE=0 : la cuisson figée au chargement (l'avant, la contre-épreuve).
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKLIVELIGHT_H__
#define __NKENTSEU_NKRENDERER_NKLIVELIGHT_H__

#include "NKCore/NkAtomic.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKThreading/NkThread.h"
#include "NKThreading/NkThreadPool.h"
#include "NKRenderer/Tools/Environment/NkEnvironmentSystem.h"
#include "NKRenderer/Tools/Realistic/NkAppliedLight.h"
#include "NKRenderer/Tools/Realistic/NkRealisticScene.h"
#include "NKRenderer/Tools/VoxelAO/NkVoxelProbes.h"

namespace nkentseu {
	namespace renderer {

		/// @brief Tout ce que lit une cuisson, copié sur le fil de l'image ; la suite ne touche plus au rendu.
		struct NkRrProbesRequest {
				NkVector<NkLightDesc> grid; ///< les lumières de la scène et les luminaires : l'injection des cônes
				NkVector<NkLightDesc> sondes; ///< les mêmes, à l'intensité de la grille
				NkSdGrid place; ///< Grille des sondes.
				NkVxSettings settings; ///< Réglages des voxels.
				NkVxSky ciel; ///< Ciel pour les voxels.
				bool cielImage = false; ///< le ciel de l'image, par direction ; sinon la constante
				NkSkyParams image; ///< Paramètres du ciel.
				math::NkVec3f tint = {1.f, 1.f, 1.f}; ///< la teinte x la force de l'IBL x l'intensité de la grille
		};

		/// @brief Faux : pas de grille, ou NK_SONDES_GRILLE=0. Sur le fil de l'image.
		bool NkRrRequestProbes(NkRenderer *r, const NkRrGrid &g, const float32 *bmn, const float32 *bmx,
								const NkVector<NkLightDesc> &lumieres, NkRrProbesRequest &d);
		/// @brief Sur n'importe quel fil : la table du ciel, puis les sondes.
		bool NkRrProbesBake(const NkVoxelAOSystem &v, NkRrProbesRequest &d, NkSdVolume &volume, NkVxSummary &b);

		/// @brief La lumière vivante : recalcule en arrière-plan quand la scène change, sans bloquer le rendu.
		class NkRrLiveLight {
			public:
				/// @brief Les etapes d'un ParImage, sur le fil de l'image : chacune a son pire cout (l'instrument de la
				/// saccade).
				enum class Cost : uint8 {
					NK_Cost_Compare = 0, ///< Coût de la comparaison.
					NK_Cost_Join = 1, ///< Coût de la jonction.
					NK_Cost_Grid = 2, ///< Coût de la grille.
					NK_Cost_Open = 3, ///< Coût de l'ouverture.
					NK_Cost_Probes = 4, ///< Coût des sondes.
					NK_Cost_Link = 5, ///< Coût de la liaison.
					NK_Cost_Launch = 6, ///< Coût du lancement.
					NK_Cost_Count = 7 ///< Nombre de coûts.
				};
				/// @brief Les moments de la derniere cuisson, dans l'ordre : l'heure ou chacun COMMENCE. L'instrument
				///        de
				/// l'a-coup : le banc date chaque image lente contre eux (EtapeA).
				enum class Moment : uint8 {
					NK_Moment_Vu = 0,		 ///< le changement vu, l'attente entre deux cuissons
					NK_Moment_Lancer = 1,	 ///< la demande, sur le fil de l'image
					NK_Moment_Injection = 2, ///< la grille des cones, en fond
					NK_Moment_Ciel = 3, ///< Instant du ciel.
					NK_Moment_Faces = 4, ///< Instant des faces.
					NK_Moment_Rebonds = 5, ///< Instant des rebonds.
					NK_Moment_Sondes = 6, ///< Instant des sondes.
					NK_Moment_Finie = 7, ///< le calcul attend l'image suivante
					NK_Moment_Montee = 8, ///< Instant de la montée.
					NK_Moment_Montree = 9, ///< Instant de l'affichage.
					NK_Moment_Count = 10 ///< Nombre d'instants.
				};

				/// @brief Le relevé des durées.
				struct Summary {
						uint32 cuissons = 0;	   ///< lancées depuis Armer
						uint32 placedCount = 0;		   ///< montées jusqu'au bout
						uint32 readbacks = 0;	   ///< retours à la lumière précalculée
						float32 delaySeconds = 0.f;	   ///< du changement vu à l'image juste, la dernière fois
						float32 bakeSeconds = 0.f; ///< dont le calcul en fond
						float32 worstMs = 0.f;	 ///< le plus long ParImage depuis Armer (le coût sur le fil de l'image)
						uint32 imagesMontee = 0; ///< les images de la dernière montée
						float32 worstStep[(usize)Cost::NK_Cost_Count] = { ///< Pire durée de chaque étape.
							0.f}; ///< le pire de chaque étape, en ms (Cout)
						float64 moments[(usize)Moment::NK_Moment_Count] = { ///< Instant de chaque moment.
							0.0}; ///< l'heure de chaque Moment, en ms (NkChrono)
				};

				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkRrLiveLight() = default;
				/// @brief Attend la fin du travail et libère.
				~NkRrLiveLight();
				/// @brief Pas de copie.
				NkRrLiveLight(const NkRrLiveLight &) = delete;
				/// @brief Pas d'affectation.
				NkRrLiveLight &operator=(const NkRrLiveLight &) = delete;

				/// @brief Après le chargement : la grille est remplie (NkRrGridFill) avec `lumieres`. `precalcul` : la
				///        lumière
				/// précalculée montée au rendu (nul : aucune) ; elle reste à l'application et doit vivre jusqu'à
				/// Desarmer. `origine` : les lumières de SA CUISSON, luminaires à part ; si elles ne sont pas toutes
				/// dans `lumieres` (Vaut), l'application a lié les sondes de la grille (NkRrGridProbes) et le suivi
				/// part de là.
				bool Arm(NkRenderer *r, const NkRrGrid &g, const float32 *bmn, const float32 *bmx,
						   const NkVector<NkLightDesc> &lumieres, NkRrPrecomputeApplied *precalcul = nullptr,
						   const NkVector<NkLightDesc> &origin = NkVector<NkLightDesc>());
				/// @brief Une lumière précalculée vaut tant que TOUTES les lumières de sa cuisson sont là, inchangées.
				///        Une
				/// lampe que le jeu ajoute ne la retire pas : son rebond manque, la lumière cuite reste juste pour les
				/// siennes.
				static bool Equals(const NkVector<NkLightDesc> &origin, const NkVector<NkLightDesc> &lumieres);
				/// @brief Le luminaire `k` de la grille (NkRrGrid::luminaires) : 1 allumé comme à la cuisson, 0 éteint.
				void PlaceLuminaire(usize k, float32 factor);
				/// @brief Attend la cuisson en cours et oublie la scène. À appeler AVANT de toucher à la grille ou de
				/// décharger la scène.
				void Desarmer();
				/// @brief À chaque image, sur le fil de l'image, avant le rendu : `lumieres`, celles de l'image.
				void ParImage(const NkVector<NkLightDesc> &lumieres);
				/// @brief (22/12/2026) APRÈS ParImage (la cuisson ne doit pas les voir deux fois) : chaque luminaire
				///        ALLUMÉ de
				/// la grille armée rejoint `lumieres` en vraie lumière qui porte son ombre (NkLightFromFixture) ; un
				/// éteint, rien. 32 lumières au plus (le tampon du rendu). Rend le nombre ajouté.
				/// NK_LUMINAIRES_DIRECTS=0 : aucun (l'avant, au bit : la contre-épreuve).
				uint32 AddDirectLuminaires(NkVector<NkLightDesc> &lumieres) const;

				/// @brief LES DEUX REGLES D'UNE CUISSON, lisibles par un banc : les fils qu'elle prend sur `coeurs` (la
				/// moitie, et toujours deux de libres, ceux de l'image), et le moment ou elle part (`sinceS` : depuis
				/// la derniere lancee).
				static uint32 BakeThreads(uint32 coeurs);
				/// @brief Dit s'il faut lancer un nouveau calcul.
				/// @param juste Vrai si la scène vient de changer.
				/// @param rest Vrai si la scène est au repos.
				/// @param sinceS Secondes depuis le dernier changement.
				/// @return Vrai s'il faut lancer.
				static bool ShouldLaunch(bool juste, bool rest, float64 sinceS);

				/// @brief Dit si le calcul est armé.
				/// @return Vrai si oui.
				bool Armee() const noexcept {
					return mArmee;
				}

				/// @brief Vrai : la lumière montrée est celle des lumières de la dernière image.
				bool UpToDate() const noexcept {
					return mUpToDate;
				}

				/// @brief Le relevé des durées.
				/// @return Le relevé.
				const Summary &GetSummary() const noexcept {
					return mSummary;
				}

				/// @brief L'INSTRUMENT DE L'A-COUP, le meme dans tous les bancs, une fois la lumiere juste : `durees`
				///        (ms) et
				/// `fins` (l'heure, ms, NkChrono) des images depuis le changement ; chaque image a plus de 5 ms de
				/// `repos` est datee contre le Moment en cours.
				void ReportByRounds(const char *name, const NkVector<float32> &durees, const NkVector<float64> &ends,
								float32 rest) const;

			private:
				enum class Stage : uint8 { NK_Stage_Idle = 0, NK_Stage_Bake = 1, NK_Stage_Rise = 2 };

				/// L'état d'une lumière : ce qui change une cuisson.
				struct State {
						NkVector<NkLightDesc> lumieres;
						NkVector<NkLightDesc> luminaires;
						NkSkyParams ciel;
						math::NkVec3f tint = {0.f, 0.f, 0.f};
						float32 force = 0.f;
						bool known = false;
				};

				bool SameBackground(const State &e) const; ///< les luminaires et le ciel
				bool SameOnes(const State &e, const NkVector<NkLightDesc> &lumieres) const;
				void Collect(State &e, const NkVector<NkLightDesc> &lumieres) const;
				/// La lumiere montree est celle de `lumieres` : les sondes (ou la lumiere precalculee, `origine`) et la
				/// grille des cones.
				bool Juste(bool origin, const NkVector<NkLightDesc> &lumieres) const;
				void Launch(const NkVector<NkLightDesc> &lumieres, bool gridOnly);
				void Bake(); ///< sur le fil de fond
				bool Mount();
				usize MomentA(float64 ms) const;  ///< le Moment de la derniere cuisson a cette heure
				void Count(Cost c, float64 &t); ///< l'étape finie : son temps depuis `t`, qui repart

				void Marquer(Moment m, float64 s) noexcept {
					mSummary.moments[(usize)m] = s * 1e3;
				}

				void Wait();
				static void WaitFromGrid(void *moi);

				NkRenderer *mRender = nullptr;
				NkRrGrid mGrid;				   ///< ses luminaires portent leur facteur (PlaceLuminaire)
				NkVector<NkLightDesc> mLuminaires; ///< ceux de la cuisson, intacts
				float32 mMn[3] = {0.f, 0.f, 0.f}, mMx[3] = {0.f, 0.f, 0.f};
				NkRrPrecomputeApplied *mApplied = nullptr;
				bool mOriginalSky = false; ///< le ciel de l'origine est relevé (la première image à ses lumières)
				bool mArmee = false, mPrecalcul = false, mPrecalculMontre = false, mUpToDate = true, mJuste = false;
				bool mLate = false; ///< NK_LUMIERE_VIVE=tard : les textures a la premiere cuisson
				Stage mStep = Stage::NK_Stage_Idle;
				State mMounted; ///< la lumière montrée par les sondes de la grille
				State mOrigin; ///< celle de la lumière précalculée
				State mRefused; ///< une cuisson refusee : pas redemandee tant que rien ne change
				bool mGridOnly =
					false; ///< la cuisson en cours : la grille des cones seule (la lumiere precalculee est montree)
				uint32 mAnnounced = 0;
				State mInProgress; ///< celle de la cuisson en cours

				NkRrProbesRequest mRequest;
				NkSdVolume mVolume;
				NkVxSummary mSummaryVx;
				bool mGridOk = false, mSondesOk = false;
				threading::NkThreadPool *mGroup = nullptr;
				threading::NkThread mThread;
				NkAtomic<int32> mFinished;

				NkRrGpuProbes mGpu[2]; ///< l'une montrée, l'autre remplie
				int32 mMontre = 0;
				uint32 mGridSlice = 0, mProbeSlice = 0;
				float64 mVuA = 0.0;		 ///< l'heure du changement
				float64 mLaunchedAt = -1e9; ///< celle de la dernière cuisson : une au plus toutes les demi-secondes
				Summary mSummary;
		};
	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKLIVELIGHT_H__
