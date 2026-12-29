/**
 * @file NkWaterDisturbance.h
 * @brief État des rides de l'eau : sources, carènes et sillages qui perturbent la surface.
 * @details L'ÉTAT QUI MANQUAIT À L'EAU (2026-09-14).
 *
 *          Rodolf, deux fois : « quand c'est calme on ne ressent pas l'impact du cube en
 *          mouvement sur l'eau ». Ouvert `NkWaterSurface.h` : `NkWaterEval` est une
 *          FONCTION PURE de (x, z, t). Un corps ne peut pas influencer une formule — il
 *          n'y a rien à perturber. Ce fichier est ce « rien » : le SEUL état de la
 *          surface d'eau, ajouté à côté de l'évaluateur analytique, jamais dedans.
 *
 *          ── CE QUE CE FICHIER EST, ET CE QU'IL N'EST PAS ────────────────────────────
 *          🔴 CE N'EST PAS UNE SIMULATION DE FLUIDE. L'eau reste ANALYTIQUE : la houle de
 *          Gerstner n'est ni remplacée ni recalculée. On AJOUTE un terme de hauteur, et
 *          c'est tout. Le solveur de grille eulérien existe déjà (NkFluidGrid, pour le
 *          feu et la fumée) et coûte ~170 ms par image : ce n'est pas lui qu'on veut ici,
 *          et le dire évite qu'un lecteur pressé branche le mauvais.
 *          🔴 CE N'EST PAS NON PLUS UN MODÈLE DE SILLAGE DE KELVIN. Un vrai sillage de
 *          navire est un cône à 19°28' qui vient de la dispersion des ondes de gravité
 *          (Kelvin 1887) ; ici les rides sont ISOTROPES. C'est nommé, pas caché.
 *
 *          ── LA FORME, ET POURQUOI ELLE EST À SUPPORT COMPACT ────────────────────────
 *          Une source dépose sur la surface la cloche
 *
 *                 h(r) = a (1 - s)^2      avec  s = r^2 / R^2,  et  h = 0 dès que s >= 1
 *
 *          Le support COMPACT (nul EXACTEMENT au-delà de R, pas « négligeable ») n'est
 *          pas un choix d'esthétique, c'est la condition du contrôle négatif capital :
 *          **sans aucun corps, la surface doit valoir la valeur analytique AU BIT.** Une
 *          gaussienne, qui ne s'annule jamais, ferait FUIR la perturbation sur toute la
 *          mer — d'un ULP, donc invisible à l'œil et fatal à la mesure.
 *
 *          ── L'AMPLITUDE N'EST PAS UN RÉGLAGE : ELLE SORT DU VOLUME DÉPLACÉ ──────────
 *          L'intégrale de la cloche sur le plan se calcule à la main (u = r/R) :
 *
 *                 INT h dA = a INT_0^R (1-r^2/R^2)^2 2 pi r dr = a pi R^2 / 3
 *
 *          On veut que le creux contienne EXACTEMENT le volume déplacé V. Donc
 *
 *                 a = -3 V / (pi R^2)                              (le signe : ça CREUSE)
 *
 *          C'est ce qui rend l'attendu de chaque témoin DÉRIVABLE des paramètres du banc
 *          au lieu d'être recopié : le creux à 1 m d'un corps se calcule sur une feuille.
 *
 *          ── DEUX NATURES DE SOURCE, ET C'EST LA DIFFÉRENCE QUE RODOLF VOIT ──────────
 *            * LA CARÈNE (`SetHull`) — le corps est LÀ, maintenant. Elle ne vieillit pas,
 *              ne s'amortit pas, et son propriétaire la déplace ou la retire. C'est elle
 *              qui fait qu'un corps POSÉ creuse l'eau autour de lui.
 *            * LA RIDE (`Shed`) — le trou que le corps a VACANCÉ en avançant. Elle a un
 *              âge, elle s'étale (rayon R(age) = R + spread*age) et elle s'amortit
 *              (exp(-damping*age)). C'est elle qui fait la TRACE DERRIÈRE le corps —
 *              et, comme rien n'est lâché DEVANT, l'amont et l'aval cessent d'être égaux.
 *              L'étalement DILUE sans créer : à amortissement nul, l'intégrale de la ride
 *              reste -V quel que soit son âge, puisque a decroît en 1/R(age)^2.
 *
 *          ── L'AMORTISSEMENT N'EST PAS FACULTATIF ────────────────────────────────────
 *          Sans lui la mer se remplit de rides éternelles et le coût monte sans fin.
 *          `Prune` retire les rides dont le facteur exp(-damping*age) est passé sous un
 *          plancher DIT. Une ride à amortissement NUL n'est jamais retirée — c'est
 *          délibéré, c'est le contrôle négatif de (p3), et la fonction le dit plutôt que
 *          de « protéger » l'appelant en douce.
 *
 *          ── CE QUI N'EST PAS FAIT, ET QUI EST NOMMÉ ─────────────────────────────────
 *            * Aucune propagation : une ride s'étale et s'éteint sur place, elle ne
 *              porte pas d'onde qui voyage avec une célérité d'Airy. Le faire demanderait
 *              un ÉTAT DE CHAMP (une grille), c'est-à-dire exactement ce qu'on refuse ici.
 *            * Aucune réflexion sur les berges, aucune interaction entre rides.
 *            * Aucune écume, aucune goutte : les gouttes sont dans `NkSplashLaw.h`, qui
 *              consomme un `NkContactEvent` — un fichier voisin, pas un concurrent.
 * @ingroup NKMath
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKMATH_NKWATERDISTURBANCE_H__
#define __NKENTSEU_NKMATH_NKWATERDISTURBANCE_H__
#include "NKMath/NkFunctions.h"
#include "NKMath/NkVec.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace math {

		/**
		 * @brief Une source de perturbation. Deux natures, distinguées par `persistent`.
		 */
		struct NkWaterSource {
				NkVec2f center = {0.f, 0.f}; ///< Centre (x, z) en mètres.
				// Volume DÉPLACÉ, en m^3. > 0 creuse (c'est le cas d'un corps) ;
				// < 0 bombe (une source qui pousse l'eau vers le haut).
				float32 volume = 0.f;  ///< Volume déplacé (m^3) : positif creuse, négatif bombe.
				float32 radius = 1.f;  ///< Rayon R (m) ; au-delà, la contribution est NULLE.
				float32 birth = 0.f;   ///< Instant du lâcher (s), ignoré si persistent.
				float32 damping = 0.f; ///< Amortissement (1/s) ; 0 = ne s'éteint jamais.
				float32 spread = 0.f;  ///< Étalement du rayon (m/s) ; 0 = la ride reste sur place.
				// Identifiant du propriétaire, pour `SetHull`/`RemoveHull`. 0 = aucun.
				uint32 owner = 0u; ///< Identifiant du propriétaire (0 = aucun).
				// true = CARÈNE (le corps est là) ; false = RIDE (elle vieillit).
				bool persistent = false; ///< Vrai : carène présente ; faux : ride qui vieillit.
		};

		/**
		 * @brief Ce qu'un point de la surface reçoit d'une perturbation : la hauteur AJOUTÉE
		 * et les deux pentes qu'elle introduit. Les pentes sont analytiques, dérivées
		 * terme à terme de la même cloche — jamais des différences finies, pour la
		 * raison déjà écrite dans `NkWaterSurface.h` : une seconde version divergerait.
		 */
		struct NkWaterDisturbanceSample {
				float32 height = 0.f; ///< Hauteur à AJOUTER à celle de Gerstner (m).
				float32 dydx = 0.f;	  ///< Pente d(height)/dx.
				float32 dydz = 0.f;	  ///< Pente d(height)/dz.
		};

		/**
		 * @brief L'amplitude au CENTRE d'une source, à l'instant `time`. Exposée plutôt
		 * qu'enfouie dans la boucle : un témoin doit pouvoir refaire le calcul sans
		 * recopier la formule — une sonde qui recopie finit par mesurer autre chose.
		 *   a = -3 V / (pi R(age)^2) * exp(-damping * age)
		 * @param s Source de rides concernée
		 * @param time Temps courant de la simulation, en secondes
		 * @return La valeur calculée : l'amplitude au CENTRE d'une source, à l'instant `time`
		 */
		NK_FORCE_INLINE float32 NkWaterSourceAmplitude(const NkWaterSource &s, float32 time) noexcept {
			float32 radius = s.radius;
			float32 decay = 1.f;
			if (!s.persistent) {
				const float32 age = time - s.birth;
				if (age < 0.f)
					return 0.f; // pas encore née : rien, et surtout pas « un peu »
				if (s.spread != 0.f)
					radius = s.radius + s.spread * age;
				if (s.damping != 0.f)
					decay = NkExp(-s.damping * age);
			}
			if (radius <= 1e-6f)
				return 0.f;
			return -3.f * s.volume * decay / (3.1415926535f * radius * radius);
		}

		/**
		 * @brief Le rayon EFFECTIF d'une source à l'instant `time` (il grandit pour une ride
		 * qui s'étale). Au-delà, la source ne contribue RIEN.
		 * @param s Source de rides concernée
		 * @param time Temps courant de la simulation, en secondes
		 * @return La valeur calculée : le rayon EFFECTIF d'une source à l'instant `time` (il grandit pour une ride qui
		 * s'étale)
		 */
		NK_FORCE_INLINE float32 NkWaterSourceRadius(const NkWaterSource &s, float32 time) noexcept {
			if (s.persistent || s.spread == 0.f)
				return s.radius;
			const float32 age = time - s.birth;
			return age > 0.f ? s.radius + s.spread * age : s.radius;
		}

		/**
		 * @brief LA CONTRIBUTION D'UNE SEULE SOURCE. Rendue séparément pour que les témoins
		 * éprouvent la cloche AVANT d'éprouver la somme : un banc qui ne sait pas
		 * mesurer une source ne saura pas expliquer un total faux.
		 * @param s Source de rides concernée
		 * @param x Coordonnée X du point interrogé, en mètres
		 * @param z Coordonnée Z du point interrogé, en mètres
		 * @param time Temps courant de la simulation, en secondes
		 * @return La valeur rendue : LA CONTRIBUTION D'UNE SEULE SOURCE
		 */
		NK_FORCE_INLINE NkWaterDisturbanceSample NkWaterSourceSample(const NkWaterSource &s, float32 x, float32 z,
																	 float32 time) noexcept {
			NkWaterDisturbanceSample o;
			const float32 radius = NkWaterSourceRadius(s, time);
			if (radius <= 1e-6f)
				return o;
			const float32 dx = x - s.center.x, dz = z - s.center.y;
			const float32 invR2 = 1.f / (radius * radius);
			const float32 ss = (dx * dx + dz * dz) * invR2;
			if (ss >= 1.f)
				return o; // SUPPORT COMPACT : zéro EXACT, et c'est le coeur du négatif capital
			const float32 a = NkWaterSourceAmplitude(s, time);
			if (a == 0.f)
				return o;
			const float32 oneMinus = 1.f - ss;
			o.height = a * oneMinus * oneMinus;
			// d/dx (1-s)^2 = -2(1-s) * ds/dx, et ds/dx = 2 dx / R^2
			const float32 k = -4.f * a * oneMinus * invR2;
			o.dydx = k * dx;
			o.dydz = k * dz;
			return o;
		}

		// =====================================================================
		// L'ÉTAT. Possédé par l'HÔTE (une scène, un banc), passé par POINTEUR à
		// l'évaluateur. Pas un membre de `NkWaterParams` : ces paramètres-là sont
		// recopiés PAR VALEUR dans deux composants ECS et dans
		// `NkWaterMeshParams` — un état qui se duplique à chaque image est un état
		// qu'on perd. Un seul propriétaire, tout le monde le lit.
		// =====================================================================
		/**
		 * @brief Champ de rides : un seul propriétaire, lu par tout le monde ; chaque ride est une source qui se
		 * propage puis s'éteint. Aucune allocation en régime.
		 */
		class NkWaterDisturbance {
			public:
				/** @brief Construit un champ de rides vide. */
				NkWaterDisturbance() = default;

				/**
				 * @brief Aucune allocation en régime : on réserve une fois.
				 * @param n Nombre de sources à réserver
				 */
				void Reserve(uint32 n) {
					mSources.Reserve(n);
					mCapacity = n;
				}

				/**
				 * @brief Vide le champ et remet à zéro les compteurs de rides refusées, délestées et élaguées.
				 */
				void Clear() noexcept {
					mSources.Clear();
					mDropped = 0u;
					mShed = 0u;
					mPruned = 0u;
				}

				/**
				 * @brief Nombre de sources de rides actuellement actives.
				 * @return L'entier obtenu : nombre de sources de rides actuellement actives
				 */
				uint32 Count() const noexcept {
					return (uint32)mSources.Size();
				}

				/**
				 * @brief Rides REFUSÉES faute de place. La file DIT ce qu'elle perd : un
				 * `Shed` qui rendrait vrai sans rien déposer serait un mensonge.
				 * @return L'entier obtenu : rides REFUSÉES faute de place
				 */
				uint32 Dropped() const noexcept {
					return mDropped;
				}

				/**
				 * @brief Total des rides lâchées (déposées avec succès) depuis le dernier vidage.
				 * @return L'entier obtenu : total des rides lâchées (déposées avec succès) depuis le dernier vidage
				 */
				uint32 ShedTotal() const noexcept {
					return mShed;
				}

				/**
				 * @brief Total des rides éteintes retirées par `Prune` depuis le dernier vidage.
				 * @return L'entier obtenu : total des rides éteintes retirées par `Prune` depuis le dernier vidage
				 */
				uint32 PrunedTotal() const noexcept {
					return mPruned;
				}

				/**
				 * @brief Pointeur vers les sources de rides (lecture) ; valide jusqu'à la prochaine modification.
				 * @return La valeur rendue : pointeur vers les sources de rides (lecture)
				 */
				const NkWaterSource *Data() const noexcept {
					return mSources.Data();
				}

				/**
				 * @brief Déclare la carène du corps `owner` : il creuse `volume` m^3 sur un rayon `radius`.
				 * Le corps `owner` est LÀ : il creuse `volume` m^3 sur un rayon `radius`.
				 * Rappelée à chaque pas avec la position courante ; elle ne vieillit pas.
				 * `owner` doit être NON NUL : zéro est la valeur « aucun propriétaire »,
				 * @param owner Identifiant du corps propriétaire de la ride
				 * @param center Centre de la sphère, en mètres
				 * @param radius Rayon, en mètres
				 * @param volume Volume déplacé, en mètres cubes
				 * @return Faux si `owner` vaut 0 ou si la file est pleine (`Dropped()` monte), vrai sinon
				 * @note Détail : Docs/reference/fr/NKMath/NkWaterDisturbance.md (section « SetHull »)
				 */
				bool SetHull(uint32 owner, const NkVec2f &center, float32 radius, float32 volume) {
					if (owner == 0u)
						return false;
					for (nk_size i = 0; i < mSources.Size(); ++i) {
						NkWaterSource &s = mSources[i];
						if (s.persistent && s.owner == owner) {
							s.center = center;
							s.radius = radius;
							s.volume = volume;
							return true;
						}
					}
					if (mCapacity != 0u && (uint32)mSources.Size() >= mCapacity) {
						++mDropped;
						return false;
					}
					NkWaterSource s;
					s.center = center;
					s.radius = radius;
					s.volume = volume;
					s.owner = owner;
					s.persistent = true;
					mSources.PushBack(s);
					return true;
				}

				/**
				 * @brief Le corps est parti (détruit, sorti de l'eau). Rend vrai s'il y était.
				 * @param owner Identifiant du corps propriétaire de la ride
				 * @return Vrai si le corps `owner` y était (et a été retiré), faux sinon
				 */
				bool RemoveHull(uint32 owner) noexcept {
					for (nk_size i = 0; i < mSources.Size(); ++i) {
						if (mSources[i].persistent && mSources[i].owner == owner) {
							RemoveAt(i);
							return true;
						}
					}
					return false;
				}

				/**
				 * @brief Dépose la ride laissée par un corps qui vient de quitter un endroit ; rend faux quand la file
				 * est pleine. Le trou que le corps vient de quitter. Rend FAUX quand la file est pleine, et `Dropped()`
				 * monte. `owner` : le corps qui l'a lachee. Il sert a l'EXCLURE de sa propre
				 * @param center Centre de la sphère, en mètres
				 * @param radius Rayon, en mètres
				 * @param volume Volume déplacé, en mètres cubes
				 * @param time Temps courant de la simulation, en secondes
				 * @param damping Amortissement
				 * @param spread Étalement de la ride (défaut : 0.f)
				 * @param owner Identifiant du corps propriétaire de la ride (défaut : 0u)
				 * @return Faux quand la file est pleine (et `Dropped()` monte), vrai sinon
				 * @note Détail : Docs/reference/fr/NKMath/NkWaterDisturbance.md (section « Shed »)
				 */
				bool Shed(const NkVec2f &center, float32 radius, float32 volume, float32 time, float32 damping,
						  float32 spread = 0.f, uint32 owner = 0u) {
					if (mCapacity != 0u && (uint32)mSources.Size() >= mCapacity) {
						++mDropped;
						return false;
					}
					NkWaterSource s;
					s.center = center;
					s.radius = radius;
					s.volume = volume;
					s.birth = time;
					s.damping = damping;
					s.spread = spread;
					s.owner = owner;
					s.persistent = false;
					mSources.PushBack(s);
					++mShed;
					return true;
				}

				/**
				 * @brief Retire les rides éteintes. `floorRatio` est le facteur exp(-d*age)
				 * sous lequel une ride ne compte plus. Une ride à amortissement NUL
				 * n'est JAMAIS retirée : c'est voulu, c'est le négatif de (p3), et ça
				 * se voit dans le compteur au lieu d'être corrigé en douce.
				 * @param time Temps courant de la simulation, en secondes
				 * @param floorRatio Seuil d'amplitude sous lequel une ride est retirée (défaut : 1e-3f)
				 * @return L'entier obtenu : retire les rides éteintes
				 */
				uint32 Prune(float32 time, float32 floorRatio = 1e-3f) noexcept {
					uint32 n = 0u;
					nk_size i = 0;
					while (i < mSources.Size()) {
						const NkWaterSource &s = mSources[i];
						if (!s.persistent && s.damping > 0.f) {
							const float32 age = time - s.birth;
							if (age > 0.f && NkExp(-s.damping * age) < floorRatio) {
								RemoveAt(i);
								++n;
								++mPruned;
								continue;
							}
						}
						++i;
					}
					return n;
				}

				/**
				 * @brief Somme des contributions de toutes les sources en un point : zéro source donne un échantillon
				 * exactement nul (les trois champs à +0.0f), ce dont l'évaluateur se sert pour ne rien toucher.
				 * @param x Coordonnée X du point interrogé, en mètres
				 * @param z Coordonnée Z du point interrogé, en mètres
				 * @param time Temps courant de la simulation, en secondes
				 * @param excludeOwner Propriétaire dont les rides sont ignorées (défaut : 0u)
				 * @return La valeur rendue : somme des contributions de toutes les sources en un point
				 * @note Détail : Docs/reference/fr/NKMath/NkWaterDisturbance.md (section « Sample »)
				 */
				NkWaterDisturbanceSample Sample(float32 x, float32 z, float32 time,
												uint32 excludeOwner = 0u) const noexcept {
					NkWaterDisturbanceSample o;
					for (nk_size i = 0; i < mSources.Size(); ++i) {
						if (excludeOwner != 0u && mSources[i].owner == excludeOwner)
							continue;
						const NkWaterDisturbanceSample s = NkWaterSourceSample(mSources[i], x, z, time);
						if (s.height != 0.f)
							o.height += s.height;
						if (s.dydx != 0.f)
							o.dydx += s.dydx;
						if (s.dydz != 0.f)
							o.dydz += s.dydz;
					}
					return o;
				}

				/**
				 * @brief La hauteur seule, pour un appelant qui n'a que faire des pentes.
				 * @param x Coordonnée X du point interrogé, en mètres
				 * @param z Coordonnée Z du point interrogé, en mètres
				 * @param time Temps courant de la simulation, en secondes
				 * @param excludeOwner Propriétaire dont les rides sont ignorées (défaut : 0u)
				 * @return La valeur calculée : la hauteur seule, pour un appelant qui n'a que faire des pentes
				 */
				float32 Height(float32 x, float32 z, float32 time, uint32 excludeOwner = 0u) const noexcept {
					return Sample(x, z, time, excludeOwner).height;
				}

			private:
				void RemoveAt(nk_size i) noexcept {
					// Ordre NON conservé : la somme est commutative, et un décalage de
					// tout le tableau coûterait à chaque ride éteinte.
					const nk_size last = mSources.Size() - 1;
					if (i != last)
						mSources[i] = mSources[last];
					mSources.PopBack();
				}

				NkVector<NkWaterSource> mSources;
				uint32 mCapacity = 0u; // 0 = pas de plafond (la file grandit)
				uint32 mDropped = 0u;
				uint32 mShed = 0u;
				uint32 mPruned = 0u;
		};

		// =====================================================================
		// LE LÂCHEUR : il transforme un corps qui BOUGE en rides derrière lui.
		//
		// Pourquoi une classe et pas un appel direct à `Shed` : lâcher une ride à
		// chaque pas de temps remplirait la file en une seconde et rendrait la
		// densité de rides dépendante du PAS DE TEMPS — donc une eau qui change
		// d'aspect quand on change de fréquence de simulation. On lâche tous les
		// `stepDistance` MÈTRES PARCOURUS, ce qui ne dépend que de la trajectoire.
		// =====================================================================
		/**
		 * @brief 🔴 LA NORMALISATION PAR LE RECOUVREMENT, ET C'EST UNE MESURE QUI L'A IMPOSÉE.
		 * Première version : chaque ride emportait le volume déplacé V ENTIER. Le banc
		 * a mesuré, derrière un corps de 0,5 m à 3 m/s, un creux de **-0,134 m** là où
		 * @note Détail : Docs/reference/fr/NKMath/NkWaterDisturbance.md (section « NkWaterWakeParams »)
		 */
		struct NkWaterWakeParams {
				// Fraction du trou vacancé qu'une ride emporte, APRÈS normalisation par
				// le recouvrement. 1 = tout. C'est un RÉGLAGE d'apparence, pas une loi,
				// et c'est le SEUL de cette structure : dit comme tel.
				float32 gain = 1.f;			 ///< Fraction du trou quitté qu'emporte une ride (1 = tout).
				float32 damping = 0.8f;		 ///< Amortissement (1/s).
				float32 spread = 0.6f;		 ///< Étalement (m/s).
				float32 stepDistance = 0.5f; ///< Distance parcourue entre deux lâchers (m).
		};

		/**
		 * @brief Suit UN corps. `owner` doit être non nul.
		 */
		class NkWaterWake {
			public:
				/**
				 * @brief Réinitialise le suivi : le corps est à `position` (x, z), la distance parcourue repart de
				 * zéro.
				 * @param position Position dans le monde, en mètres
				 */
				void Reset(const NkVec2f &position) noexcept {
					mLast = position;
					mStarted = true;
					mTravel = 0.f;
				}

				/**
				 * @brief À appeler une fois par pas, avec la position (x,z) du corps, son rayon
				 * de flottaison et son volume immergé. Rend le nombre de rides lâchées.
				 * @param field Champ de rides mis à jour
				 * @param owner Identifiant du corps propriétaire de la ride
				 * @param position Position dans le monde, en mètres
				 * @param radius Rayon, en mètres
				 * @param volume Volume déplacé, en mètres cubes
				 * @param time Temps courant de la simulation, en secondes
				 * @param p Paramètres du sillage
				 * @return L'entier obtenu : à appeler une fois par pas, avec la position
				 */
				uint32 Update(NkWaterDisturbance &field, uint32 owner, const NkVec2f &position, float32 radius,
							  float32 volume, float32 time, const NkWaterWakeParams &p) {
					field.SetHull(owner, position, radius, volume);
					if (!mStarted) {
						Reset(position);
						return 0u;
					}
					const float32 dx = position.x - mLast.x, dz = position.y - mLast.y;
					const float32 d = NkSqrt(dx * dx + dz * dz);
					mTravel += d;
					mLast = position;
					if (p.stepDistance <= 1e-6f || mTravel < p.stepDistance)
						return 0u;
					uint32 n = 0u;
					// LA NORMALISATION PAR LE RECOUVREMENT (cf. le bloc au-dessus de
					// `NkWaterWakeParams`) : sans elle, six rides superposées creusent
					// six fois le volume déplacé et le sillage devient plus profond que
					// la carène — mesuré, pas redouté. Bornée à 1 : on ne CRÉE jamais
					// plus de volume qu'un lâcher sans recouvrement.
					const float32 overlap = radius > 1e-6f ? NkMin(1.f, p.stepDistance / (2.f * radius)) : 1.f;
					const float32 vRide = volume * p.gain * overlap;
					// Une boucle, et non un seul lâcher : un corps très rapide doit
					// laisser autant de rides qu'il a parcouru de pas, sinon sa trace
					// s'éclaircit quand il accélère — l'inverse de ce qu'on voit.
					while (mTravel >= p.stepDistance) {
						mTravel -= p.stepDistance;
						if (field.Shed(position, radius, vRide, time, p.damping, p.spread, owner))
							++n;
						else
							break; // file pleine : elle l'a déjà compté, on n'insiste pas
					}
					return n;
				}

			private:
				NkVec2f mLast = {0.f, 0.f};
				bool mStarted = false;
				float32 mTravel = 0.f;
		};

	} // namespace math
} // namespace nkentseu

#endif // __NKENTSEU_NKMATH_NKWATERDISTURBANCE_H__
