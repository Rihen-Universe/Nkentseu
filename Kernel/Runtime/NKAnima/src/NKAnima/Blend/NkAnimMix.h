/**
 * @file NkAnimMix.h
 * @brief Le mélange d'animations : poses, masques, mélange et additif, arbres de mélange 1D et 2D, pistes de clips
 *               (NLA), couches d'un contrôleur et pose finale d'une instance.
 *        Une même pose porte les os (3D) et les propriétés nommées (2D), et chaque opération les traite ensemble. Ce fichier
 *        n'écrit dans aucun objet : le consommateur lit la pose.
 * @details POURQUOI CE FICHIER EXISTE (2026-10-01 au soir, demande de Rihen)
 *
 *          « N'oublie pas qu'on peut integrer le MELANGE de plusieurs animations, que
 *          ce soit dans NkAnimaEditor, Noge, Unkeny, NKScena ou PV3DE. »
 *          Le depot avait des MORCEAUX : le fondu lineaire de la machine a etats,
 *          NkBlendTree1D / 2D (os seulement, possedes par l'appelant, jamais pilotes par
 *          la machine), NkBlendLocalTRS. Rien pour les couches, les masques, l'additif,
 *          ni pour les pistes de PROPRIETES (les animations 2D d'Unkeny) ; le NLA de
 *          Noge (NkNLATrack::Evaluate) attendait « une pile de poses ».
 *          Ce fichier est cette pile, pour TOUS : une meme pose porte les os (3D) ET
 *          les proprietes nommees (2D), et chaque operation les traite ensemble.
 *
 *          LE VOCABULAIRE
 *
 *           NkAnimPose       os LOCAUX (T, R, S), morphs, valeurs de proprietes ; chaque
 *                            propriete porte sa COUVERTURE (0..1) : la part de la pose
 *                            qui l'anime. Une propriete qu'un seul des deux clips anime
 *                            se fond vers la valeur VIVANTE de l'objet (le consommateur
 *                            applique `lerp(vivante, valeur, couverture)`).
 *           NkAnimMask       les parties touchees : des articulations (et leurs
 *                            descendants) ou des objets (« Bras » couvre « Bras/Main »).
 *           NkBlendPose      a <- a vers b au poids w, masque facultatif.
 *           NkMakeAdditive / NkApplyAdditive   la difference a une reference, rajoutee.
 *           NkBlendSpaceDef  un ARBRE DE MELANGE 1D (vitesse) ou 2D (vitesse x
 *                            direction) : des clips places a des points, leurs poids
 *                            (voisins lineaires en 1D, « gradient band » d'Unity en 2D,
 *                            exact sur chaque point), phases SYNCHRONISEES.
 *           NkClipStripTrack (NkAnimation.h) les clips poses d'une sequence (NLA).
 *           NkAnimController la machine de BASE, des COUCHES (une machine, un poids, un
 *                            masque, remplace ou additif), les arbres et les masques
 *                            NOMMES ; fichier .nkanimctl (sections 'LAYR', 'BLND',
 *                            'MASK' en plus de celles de la machine, qu'un lecteur
 *                            d'avant saute).
 *           NkAdvanceController  une image d'UNE instance : chaque couche avance depuis
 *                            son NkAnimLayerRuntime (fixe, copiable en octets : Unkeny
 *                            le range dans un composant), puis la pose finale.
 *
 *          CE QU'IL NE FAIT PAS : il n'ecrit dans aucun objet. Le consommateur lit la
 *          pose : Unkeny ecrit les proprietes (NkUnkenyAnimator.cpp), Noge les os,
 *          NkAnimaEditor l'apercu.
 * @ingroup NKAnima
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKANIMA_NKANIMMIX_H__
#define __NKENTSEU_NKANIMA_NKANIMMIX_H__

#include "NKAnima/Clip/NkAnimation.h"

namespace nkentseu {
	namespace anim {

		struct NkAnimMask;

		/**
		 * @brief Retrouver un clip, un masque par leur NOM (le consommateur sait ou ils sont).
		 */
		using NkClipLookup = NkFunction<const NkAnimationClip *(const NkString &)>;

		// ── LA POSE ─────────────────────────────────────────────────────────────
		/**
		 * @brief La transformation locale d'un os : translation, rotation, échelle.
		 * @ingroup NKAnima
		 */
		struct NkBoneTRS {
				NkVec3f t = {0.f, 0.f, 0.f}; ///< Translation locale.
				NkQuatf r; ///< Rotation locale.
				NkVec3f s = {1.f, 1.f, 1.f}; ///< Échelle locale.
		};

		/**
		 * @brief La valeur animée d'une propriété nommée d'un objet, avec sa couverture.
		 * Une propriété qu'un seul des deux clips anime se fond vers la valeur vivante de l'objet : le consommateur
		 * applique lerp(vivante, valeur, couverture).
		 * @ingroup NKAnima
		 */
		struct NkPropValue {
				NkString target;   ///< chemin de l'objet (« » = l'objet anime)
				NkString property; ///< « Composant.champ »
				/// @brief Comment lire value (nombre, vecteur, couleur, palier ou rotation).
				NkAnimationClip::NkPropertyKind kind = NkAnimationClip::NkPropertyKind::NK_PropertyKind_Number;
				NkVec4f value = {0.f, 0.f, 0.f, 0.f}; ///< La valeur, rangée dans quatre flottants selon kind.
				/// @brief La COUVERTURE (0..1) : 1 = la pose fixe la valeur ; moins = elle se
				/// fond d'autant vers la valeur vivante de l'objet.
				float32 weight = 1.f;
		};

		/**
		 * @brief Une pose : os locaux (T, R, S), poids des formes et valeurs de propriétés.
		 * @ingroup NKAnima
		 */
		class NkAnimPose {
			public:
				NkVector<NkBoneTRS> bones; ///< LOCAUX (relatifs au parent)
				NkVector<float32> morphs; ///< Poids des formes (morph targets), un par forme.
				NkVector<NkPropValue> props; ///< Valeurs des propriétés animées.
				/// @brief Le clip dont viennent les os (noms, parents, ordre topologique) :
				/// les masques s'y resolvent, le FK s'y fait. Nul = pas d'os.
				const NkAnimationClip *skeleton = nullptr;
				/// @brief (08/12/2026) La torsion du SQUELETTE (non possedee), posee par
				/// NkAdvanceController depuis NkAnimController::GetTwist ; ToSkinning l'applique APRES la FK,
				/// comme NkAnimationPlayer::Update. Nulle : ToSkinning est inchange (CRITERES_14, K9).
				const NkTwistConstraint *twist = nullptr;

				/**
				 * @brief Vide la pose (os, formes, propriétés).
				 */
				void Clear();

				/**
				 * @brief La pose est-elle vide ?
				 * @return true sans os, sans forme et sans propriété.
				 */
				bool Empty() const {
					return bones.Empty() && morphs.Empty() && props.Empty();
				}

				/**
				 * @brief La propriété (target, property).
				 * @param target Le chemin de l'objet (vide : l'objet animé).
				 * @param property Le nom « Composant.champ ».
				 * @return Son indice dans `props`, ou -1.
				 */
				int32 FindProp(const NkString &target, const NkString &property) const;
				/**
				 * @brief La valeur (target, property), créée avec une couverture 0 si elle manque.
				 * @param target Le chemin de l'objet.
				 * @param property Le nom « Composant.champ ».
				 * @param kind Le type de la valeur, si elle est créée.
				 * @return La valeur, possédée par la pose (valide jusqu'au prochain ajout).
				 */
				NkPropValue &
				Prop(const NkString &target, const NkString &property,
					 NkAnimationClip::NkPropertyKind kind = NkAnimationClip::NkPropertyKind::NK_PropertyKind_Number);
				/**
				 * @brief Les os en matrices locales.
				 * @param out Reçoit une matrice par os.
				 */
				void ToLocalMatrices(NkVector<NkMat4f> &out) const;
				/**
				 * @brief Les os depuis des matrices locales (décomposées en T, R, S).
				 * @param in Une matrice par os.
				 */
				void FromLocalMatrices(const NkVector<NkMat4f> &in);
				/**
				 * @brief Les matrices de peau : FK, puis la torsion du squelette si elle est posée, puis l'inverse de
				 * liaison.
				 * @param out Reçoit une matrice par os.
				 * @return false sans squelette local ou sans os.
				 */
				bool ToSkinning(NkVector<NkMat4f> &out) const;
		};

		/**
		 * @brief La pose d'un clip à un instant : os, formes, propriétés ; puis ses pistes de clips (NLA) si `lookup`
		 * les retrouve.
		 * @param clip Le clip.
		 * @param t Le temps du clip, en secondes, non replié.
		 * @param out Reçoit la pose.
		 * @param lookup Optionnel (nullptr) : retrouve un clip par son nom, pour les pistes de clips.
		 * @param masks Optionnel (nullptr) : les masques nommés des pistes.
		 * @param depth La profondeur de récursion (un clip posé qui a lui-même des clips posés) ; laisser 0.
		 * @ingroup NKAnima
		 */
		void NkSampleClip(const NkAnimationClip &clip, float32 t, NkAnimPose &out, const NkClipLookup *lookup = nullptr,
						  const NkVector<NkAnimMask> *masks = nullptr, uint32 depth = 0);
		/**
		 * @brief Le temps d'un clip pour un état qui joue depuis `elapsed` secondes.
		 * @param clip Le clip.
		 * @param elapsed Le temps de lecture, en secondes.
		 * @return Le temps du clip : replié si le clip boucle, borné à sa durée sinon.
		 * @ingroup NKAnima
		 */
		float32 NkClipTime(const NkAnimationClip &clip, float32 elapsed);

		// ── LES MASQUES ─────────────────────────────────────────────────────────
		/**
		 * @brief Un masque : les parties touchées, des articulations (et leurs descendants) ou des objets (« Bras »
		 * couvre « Bras/Main »).
		 * @ingroup NKAnima
		 */
		struct NkAnimMask {
				/**
				 * @brief Une entrée du masque : un chemin, son poids, et si ses descendants sont compris.
				 */
				struct Entry {
						NkString path; ///< une articulation, ou un objet (« Bras »)
						float32 weight = 1.f; ///< Poids du masque sur ce chemin (0 à 1).
						bool children = true; ///< ses descendants aussi
				};

				NkString name; ///< Nom du masque.
				NkVector<Entry> entries; ///< VIDE = tout, au poids 1

				/**
				 * @brief Le poids d'une propriété de l'objet `target` (« Bras/Main » est sous « Bras ») ; l'entrée la
				 * plus précise l'emporte.
				 * @param target Le chemin de l'objet.
				 * @return Le poids ; 1 pour un masque vide, 0 si aucune entrée ne couvre l'objet.
				 */
				float32 TargetWeight(const NkString &target) const;
				/**
				 * @brief Le poids de chaque articulation d'un squelette.
				 * @param skeleton Le clip qui porte le squelette (noms, parents).
				 * @param out Reçoit un poids par articulation.
				 */
				void BoneWeights(const NkAnimationClip &skeleton, NkVector<float32> &out) const;
		};

		/**
		 * @brief Le masque d'un nom.
		 * @param masks Les masques ; peut être nul.
		 * @param name Le nom cherché.
		 * @return Le masque, possédé par `masks` ; nullptr s'il n'existe pas.
		 * @ingroup NKAnima
		 */
		const NkAnimMask *NkFindMask(const NkVector<NkAnimMask> *masks, const NkString &name);

		// ── LES OPERATIONS ──────────────────────────────────────────────────────
		/**
		 * @brief Mélange `a` vers `b` au poids `w`, en place dans `a`.
		 * @param a La pose de départ ; reçoit le mélange.
		 * @param b La pose visée.
		 * @param w Le poids, de 0 (a) à 1 (b).
		 * @param boneWeights Optionnel (nullptr) : un poids par os, issu d'un masque.
		 * @param mask Optionnel (nullptr) : le masque des propriétés.
		 * @ingroup NKAnima
		 */
		void NkBlendPose(NkAnimPose &a, const NkAnimPose &b, float32 w, const NkVector<float32> *boneWeights = nullptr,
						 const NkAnimMask *mask = nullptr);
		/**
		 * @brief La différence d'une pose à une référence : os t - t0, r0^-1 r, s / s0 ; propriétés v - v0.
		 * @param pose La pose.
		 * @param reference La référence.
		 * @param delta Reçoit la différence.
		 * @ingroup NKAnima
		 */
		void NkMakeAdditive(const NkAnimPose &pose, const NkAnimPose &reference, NkAnimPose &delta);
		/**
		 * @brief Ajoute une différence à une pose, au poids `w` : os t + dt w, r nlerp(I, dr, w), s (1 + (ds - 1) w).
		 * @param base La pose de base ; reçoit le résultat.
		 * @param delta La différence (NkMakeAdditive).
		 * @param w Le poids.
		 * @param boneWeights Optionnel (nullptr) : un poids par os.
		 * @param mask Optionnel (nullptr) : le masque des propriétés.
		 * @note Seules les propriétés que la base anime reçoivent l'additif.
		 * @ingroup NKAnima
		 */
		void NkApplyAdditive(NkAnimPose &base, const NkAnimPose &delta, float32 w,
							 const NkVector<float32> *boneWeights = nullptr, const NkAnimMask *mask = nullptr);

		// ── LES ARBRES DE MELANGE ───────────────────────────────────────────────
		/**
		 * @brief Un échantillon d'un arbre de mélange : un clip placé à un point, avec sa vitesse propre.
		 * @ingroup NKAnima
		 */
		struct NkBlendSample {
				NkString clip; ///< Nom du clip échantillonné.
				float32 x = 0.f, y = 0.f; ///< sa place (y ignore en 1D)
				float32 rate = 1.f;		  ///< sa vitesse propre
		};

		/**
		 * @brief Un arbre de mélange 1D (vitesse) ou 2D (vitesse et direction) : des clips placés à des points, des
		 * phases synchronisées.
		 * @ingroup NKAnima
		 */
		struct NkBlendSpaceDef {
				NkString name; ///< Nom de l'arbre de mélange.
				uint8 dims = 1; ///< 1 ou 2
				NkString paramX, paramY; ///< Noms des paramètres lus sur chaque axe (paramY ignoré en 1D).
				bool syncPhase = true; ///< phases synchronisees (pied gauche = pied gauche)
				NkVector<NkBlendSample> samples; ///< Les clips placés dans l'espace des paramètres.

				/**
				 * @brief Les poids des échantillons au point (x, y), de somme 1 : les deux voisins en 1D, une
				 * interpolation par bandes de gradient en 2D (exacte sur chaque point).
				 * @param x Le premier paramètre.
				 * @param y Le second paramètre (ignoré en 1D).
				 * @param out Reçoit un poids par échantillon.
				 */
				void Weights(float32 x, float32 y, NkVector<float32> &out) const;
				/**
				 * @brief Ajoute un échantillon.
				 * @param clip Le nom du clip.
				 * @param x Sa place sur le premier paramètre.
				 * @param y Sa place sur le second paramètre (ignorée en 1D).
				 * @return L'échantillon, possédé par l'arbre (valide jusqu'au prochain ajout).
				 */
				NkBlendSample &AddSample(const NkString &clip, float32 x, float32 y = 0.f);
		};

		/**
		 * @brief La pose d'un arbre de mélange à une phase.
		 * @param bs L'arbre.
		 * @param x Le premier paramètre.
		 * @param y Le second paramètre.
		 * @param phase La phase, de 0 à 1.
		 * @param lookup Retrouve un clip par son nom.
		 * @param out Reçoit la pose.
		 * @param outDuration Optionnel (nullptr) : reçoit la durée mélangée, pour avancer la phase (phase += dt /
		 * durée).
		 * @return false si aucun clip n'a de poids.
		 * @ingroup NKAnima
		 */
		bool NkSampleBlendSpace(const NkBlendSpaceDef &bs, float32 x, float32 y, float32 phase,
								const NkClipLookup &lookup, NkAnimPose &out, float32 *outDuration = nullptr);

		// ── LES PISTES DE CLIPS (NLA) ───────────────────────────────────────────
		/**
		 * @brief Pose les pistes de clips à un instant sur la pose du dessous, de la première à la dernière : chaque
		 * piste mélange ses clips (fondus et chevauchements), puis remplace (poids, couverture, masque) ou s'ajoute.
		 * @param tracks Les pistes.
		 * @param t L'instant, en secondes.
		 * @param lookup Retrouve un clip par son nom.
		 * @param io La pose du dessous ; reçoit le résultat.
		 * @param masks Optionnel (nullptr) : les masques nommés.
		 * @param depth La profondeur de récursion ; laisser 0.
		 * @ingroup NKAnima
		 */
		void NkEvaluateStrips(const NkVector<NkClipStripTrack> &tracks, float32 t, const NkClipLookup &lookup,
							  NkAnimPose &io, const NkVector<NkAnimMask> *masks = nullptr, uint32 depth = 0);

		// ── LE CONTROLEUR : base, couches, arbres, masques ──────────────────────
		/**
		 * @brief Le mode d'une couche : elle remplace la pose du dessous, ou s'y ajoute.
		 * @ingroup NKAnima
		 */
		enum class NkLayerMode : uint8 { NK_LayerMode_Override = 0, NK_LayerMode_Additive };

		/**
		 * @brief Une couche du contrôleur : une machine, un poids, un masque, un mode.
		 * @ingroup NKAnima
		 */
		struct NkAnimLayer {
				NkString name; ///< Nom de la couche.
				float32 weight = 1.f; ///< Poids de la couche (0 à 1).
				NkLayerMode mode = NkLayerMode::NK_LayerMode_Override; ///< Remplace la pose du dessous ou s'y ajoute.
				NkString mask;		  ///< un masque du controleur, vide = tout
				NkString weightParam; ///< un parametre reel de la base qui MULTIPLIE le poids (vide = aucun)
				/// @brief Sa machine : ses parametres sont lus dans la BASE (memes noms).
				NkAnimStateMachine machine;
		};

		/**
		 * @brief Le nombre maximal de couches d'un contrôleur, la base comprise.
		 */
		static constexpr uint32 NK_ANIM_MAX_LAYERS = 4; ///< base comprise

		/**
		 * @brief Le contrôleur d'animation : la machine de base, des couches, et les arbres de mélange et masques
		 * nommés ; fichier .nkanimctl.
		 * @ingroup NKAnima
		 */
		class NkAnimController {
			public:
				NkString name; ///< Nom du contrôleur.
				NkAnimStateMachine base; ///< La machine de base (la couche du dessous).
				NkVector<NkAnimLayer> layers; ///< au plus NK_ANIM_MAX_LAYERS - 1
				NkVector<NkBlendSpaceDef> blendSpaces; ///< Les arbres de mélange, retrouvés par leur nom.
				NkVector<NkAnimMask> masks; ///< Les masques, retrouvés par leur nom.

				/**
				 * @brief Ajoute une couche.
				 * @param layerName Le nom de la couche.
				 * @param mode Remplace ou additif.
				 * @param weight Le poids.
				 * @param mask Le nom d'un masque du contrôleur ; vide pour tout.
				 * @return La couche, possédée par le contrôleur ; nullptr si NK_ANIM_MAX_LAYERS est atteint.
				 */
				NkAnimLayer *AddLayer(const NkString &layerName, NkLayerMode mode = NkLayerMode::NK_LayerMode_Override,
									  float32 weight = 1.f, const NkString &mask = NkString());
				/**
				 * @brief Ajoute un arbre de mélange, ou rend celui qui porte déjà ce nom (inchangé).
				 * @param spaceName Le nom de l'arbre.
				 * @param dims Les dimensions, ramenées à 1 ou 2.
				 * @param paramX Le paramètre réel de la base qui donne x.
				 * @param paramY Le paramètre réel de la base qui donne y (2D).
				 * @return L'arbre, possédé par le contrôleur (valide jusqu'au prochain ajout).
				 */
				NkBlendSpaceDef &AddBlendSpace(const NkString &spaceName, uint8 dims, const NkString &paramX,
											   const NkString &paramY = NkString());
				/**
				 * @brief Ajoute un masque, ou rend celui qui porte déjà ce nom.
				 * @param maskName Le nom du masque.
				 * @return Le masque, possédé par le contrôleur (valide jusqu'au prochain ajout).
				 */
				NkAnimMask &AddMask(const NkString &maskName);
				/**
				 * @brief L'arbre de mélange d'un nom.
				 * @param spaceName Le nom cherché.
				 * @return L'arbre, ou nullptr.
				 */
				const NkBlendSpaceDef *FindBlendSpace(const NkString &spaceName) const;
				/**
				 * @brief Le masque d'un nom.
				 * @param maskName Le nom cherché.
				 * @return Le masque, ou nullptr.
				 */
				const NkAnimMask *FindMask(const NkString &maskName) const;
				/**
				 * @brief Le contrôleur a-t-il de quoi mélanger au-delà d'un clip à la fois ?
				 * @return true s'il a des couches, des arbres, ou un état de la base qui en référence un.
				 */
				bool HasMixing() const;

				/**
				 * @brief Écrit le contrôleur en octets : la machine de base (ses sections), puis 'LAYR' (une machine
				 * complète par couche), 'BLND' et 'MASK'. Un lecteur de machine seule (NkAnimStateMachine::LoadBinary)
				 * lit la base et saute le reste.
				 * @param out Reçoit les octets.
				 */
				void SaveToBytes(NkVector<nk_uint8> &out) const;
				/**
				 * @brief Lit un contrôleur écrit par SaveToBytes ; un fichier de machine seule donne la base sans
				 * couche.
				 * @param data Les octets.
				 * @param size Leur nombre.
				 * @return false si la machine de base ne se lit pas.
				 */
				bool LoadFromBytes(const nk_uint8 *data, usize size);
				/**
				 * @brief Écrit le contrôleur dans un fichier .nkanimctl.
				 * @param path Le chemin du fichier.
				 * @return false si l'écriture échoue.
				 */
				bool SaveBinary(const NkString &path) const;
				/**
				 * @brief Lit un fichier .nkanimctl.
				 * @param path Le chemin du fichier.
				 * @return false si la lecture échoue.
				 */
				bool LoadBinary(const NkString &path);

				/**
				 * @brief Pose la contrainte de torsion du squelette : NkAdvanceController la met dans la pose de sortie
				 * et NkAnimPose::ToSkinning l'applique après la FK.
				 * @param twistConstraint La contrainte, non possédée et non enregistrée ; nullptr (le défaut) pour ne
				 * rien changer.
				 */
				void SetTwist(const NkTwistConstraint *twistConstraint) {
					mTwist = twistConstraint;
				}

				/**
				 * @brief La contrainte de torsion du squelette.
				 * @return La contrainte, non possédée, ou nullptr.
				 */
				const NkTwistConstraint *GetTwist() const {
					return mTwist;
				}

			private:
				const NkTwistConstraint *mTwist = nullptr;
		};

		/**
		 * @brief L'etat d'execution d'UNE couche pour UNE instance. FIXE et COPIABLE EN
		 * OCTETS (Unkeny le range dans un composant photographie).
		 */
		struct NkAnimLayerRuntime {
				NkAnimStateMachine::NkRuntime rt; ///< État d'exécution de la machine de cette couche.
				float32 phaseCur = 0.f, phaseNext = 0.f; ///< phases des arbres (0..1)
				float32 durCur = 1.f, durNext = 1.f;	 ///< leurs durees melangees
				/// @brief Derniers états courant et suivant vus (-1 : aucun), pour détecter un changement.
				int32 lastCur = -1, lastNext = -1;
		};

		/**
		 * @brief L'état d'exécution d'une instance : une NkAnimLayerRuntime par couche, la base en [0].
		 * @ingroup NKAnima
		 */
		struct NkAnimControllerRuntime {
				NkAnimLayerRuntime layers[NK_ANIM_MAX_LAYERS]; ///< [0] = la base
		};

		/**
		 * @brief La pose d'une machine à son état, fondu en cours compris (avec la courbe de sa transition).
		 * @param sm La machine.
		 * @param lr Son état d'exécution.
		 * @param ctl Optionnel : le contrôleur qui donne les arbres ; nullptr pour aucun.
		 * @param params La machine dont on lit les paramètres (la base).
		 * @param lookup Retrouve un clip par son nom.
		 * @param out Reçoit la pose.
		 * @param reference Optionnel (nullptr) : reçoit la pose des mêmes états au temps 0 (l'additif s'y mesure).
		 * @ingroup NKAnima
		 */
		void NkEvaluateMachine(const NkAnimStateMachine &sm, const NkAnimLayerRuntime &lr, const NkAnimController *ctl,
							   const NkAnimStateMachine &params, const NkClipLookup &lookup, NkAnimPose &out,
							   NkAnimPose *reference = nullptr);

		/**
		 * @brief Une image d'une instance : la base puis chaque couche avancent de `dt`, les phases des arbres
		 * avancent, et la pose finale est calculée. Les paramètres sont ceux de `ctl.base`, que le consommateur pose
		 * avant.
		 * @param ctl Le contrôleur.
		 * @param rt L'état de l'instance ; modifié en place.
		 * @param dt Le pas de temps, en secondes.
		 * @param lookup Retrouve un clip par son nom.
		 * @param out Reçoit la pose finale.
		 * @param advanceBase false : la base a déjà avancé (le consommateur l'a fait pour ses propres besoins) ; seules
		 * ses phases et les couches avancent.
		 * @ingroup NKAnima
		 */
		void NkAdvanceController(NkAnimController &ctl, NkAnimControllerRuntime &rt, float32 dt,
								 const NkClipLookup &lookup, NkAnimPose &out, bool advanceBase = true);

	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKANIMMIX_H__
