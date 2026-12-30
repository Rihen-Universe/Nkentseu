/**
 * @file NkAnimation.h
 * @brief Le modèle d'animation sans rendu : clés et pistes, clips, lecteur, arbres de mélange 1D et 2D, machine à
 *               états hiérarchique.
 *        Ce fichier ne connaît ni carte graphique, ni périphérique, ni format de fichier tiers : il calcule des poses, le
 *        consommateur les applique.
 * @details Clip/ : les clips : cles, pistes, echantillonnage, melange, machine d'etats.
 *
 *          NKAnima/NkAnimation.h : modele d'animation, substrat autonome
 *
 *          Clips, echantillonnage, lecture, melange 1D/2D et machine a etats hierarchique.
 *          (HIERARCHIQUE pour de vrai depuis le 2026-09-29 : jusque-la ces lignes disaient
 *          « HFSM » d'une machine PLATE -- un niveau, trois conditions, aucune sous-machine.)
 *          AUCUN GPU, AUCUN peripherique, AUCUN format : ce fichier ne connait que
 *          Foundation. C'est ce qui permet a NkAnima, PV3DE, Noge et NKScena d'animer
 *          sans tirer le renderer -- et a une application 2D d'animer tout court, ce que
 *          la regle d'exclusivite NKCanvas/NKRenderer interdisait jusqu'ici.
 *
 *          Extrait de NKAnima/NkAnimation.h le 2026-08-14, en
 *          application du bloc de decision « SUBSTRATS ANIMATION ET COMPORTEMENT »
 *          (CLAUDE.md du repertoire parent). Le corps est deplace TEL QUEL.
 *
 *          CE QUI EST RESTE AU RENDERER, et pourquoi : la classe `NkAnimationSystem`
 *          (facade qui televerse les matrices, soumet les meshes skinnes et pilote le
 *          compute de morph) vit toujours dans NKRenderer/Tools/Animation/. Elle CONSOMME
 *          ce fichier. La frontiere est la : ce qui calcule une pose est ici, ce qui la
 *          dessine est la-bas.
 *
 *          Categories couvertes : squelette/bones, morph targets, UV/texture, couleur,
 *          transform objet, camera, lumiere, post-process, proprietes nommees. Les trois
 *          dernieres ne sont que des COURBES nommees ; les appliquer est le travail du
 *          consommateur, pas d'ici.
 *
 *            NkAnimationClip : donnees de keyframes (read-only pendant la lecture)
 *            NkAnimationPlayer : joue un clip, maintient le temps courant
 *            NkAnimationState : snapshot evalue a un instant t
 *            NkBlendTree1D/2D : melange de clips, bone-local, AVANT la FK
 *            NkAnimStateMachine : HFSM : sous-machines et etat d'entree, transitions vers et
 *                                depuis un composite, any-state a chaque niveau, declencheurs
 *                                consommes, conditions combinees, priorites, crossfade entre
 *                                feuilles de niveaux differents, parametres partages,
 *                                sauvegarde .nkanimctl (« controleur d'animation »)
 * @ingroup NKAnima
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKANIMATION_NKANIMATION_H__
#define __NKENTSEU_NKANIMATION_NKANIMATION_H__

#include "NKCore/NkTypes.h"
#include "NKMath/NKMath.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/Functional/NkFunction.h"
#include "NKContainers/Associative/NkHashMap.h"
#include "NKContainers/String/NkString.h"

namespace nkentseu {
	namespace anim {

		// Meme choix que NkRendererTypes.h l.33 pour le namespace renderer : les
		// types math sont importes, de sorte que NkMat4f/NkVec3f/NkVec4f restent
		// ecrits sans qualification dans tout ce fichier. Le corps deplace n'a
		// ainsi PAS ete retouche -- 49 references de type auraient du l'etre.
		using namespace math;

		// =========================================================================
		// Mode d'interpolation
		// =========================================================================
		/**
		 * @brief La courbe suivie entre une clé et la suivante.
		 * Step garde la valeur jusqu'à la clé suivante ; Linear interpole en ligne droite ; Cubic se trace en ligne
		 * droite sur une piste ordinaire et en courbe d'Hermite sur une piste de propriété (NkPropertyTrack::Evaluate)
		 * ; les autres modes déforment la part d'interpolation (accélération, décélération, les deux, rebond,
		 * élastique, léger dépassement).
		 * @ingroup NKAnima
		 */
		enum class NkInterpMode : uint8 {
			NK_InterpMode_Step,		   ///< Valeur constante jusqu'au prochain keyframe
			NK_InterpMode_Linear,	   ///< Lerp
			NK_InterpMode_Cubic,	   ///< Spline Catmull-Rom
			NK_InterpMode_Ease_In,	   ///< Acceleration au départ
			NK_InterpMode_Ease_Out,	   ///< Décélération à l'arrivée
			NK_InterpMode_Ease_In_Out, ///< Les deux
			NK_InterpMode_Bounce,	   ///< Rebond
			NK_InterpMode_Elastic,	   ///< Élastique
			NK_InterpMode_Back,		   ///< Léger dépassement
		};

		// =========================================================================
		// (2026-10-01 soir) La TANGENTE d'une cle NK_InterpMode_Cubic d'une piste de propriete
		// (Curve Editor d'UE5). MEME ORDRE QUE editorkit::NkTimelineTangent.
		//   AUTO  : Catmull-Rom sur les temps, BORNEE (plate aux extremites et sur
		//           un sommet ou un creux : la courbe ne deborde pas de ses cles,
		//           l'« Auto Clamped » de Blender) ;
		//   USER  : posee a la main, entree = sortie ;
		//   BREAK : posee a la main, entree et sortie independantes ;
		//   FLAT  : pente nulle.
		// =========================================================================
		/**
		 * @brief Le mode de tangente d'une clé cubique d'une piste de propriété.
		 * Auto : pentes de Catmull-Rom sur les temps, bornées (plates aux extrémités, sur un sommet ou un creux : la
		 * courbe ne déborde pas de ses clés). User : posée à la main, entrée égale à sortie. Break : entrée et sortie
		 * indépendantes. Flat : pente nulle.
		 * @ingroup NKAnima
		 */
		enum class NkTangentMode : uint8 {
			/// @brief Pentes calculées (Catmull-Rom sur les temps), bornées pour ne pas déborder des clés.
			NK_TangentMode_Auto = 0,
			NK_TangentMode_User, ///< Pente posée à la main, entrée égale à sortie.
			NK_TangentMode_Break, ///< Entrée et sortie indépendantes.
			NK_TangentMode_Flat ///< Pente nulle.
		};

		// =========================================================================
		// (2026-10-01 soir) La COURBE d'un fondu de transition (et d'un fondu de
		// clip) : le poids du nouvel etat en fonction de la part du fondu ecoulee.
		// =========================================================================
		/**
		 * @brief La courbe d'un fondu (de transition ou de clip) : le poids du nouvel état en fonction de la part
		 * écoulée du fondu. NK_FadeCurve_Count compte les courbes ; ce n'est pas une courbe.
		 * @ingroup NKAnima
		 */
		enum class NkFadeCurve : uint8 {
			NK_FadeCurve_Linear = 0, ///< Poids proportionnel à la part écoulée.
			NK_FadeCurve_Smooth, ///< Départ et arrivée en douceur.
			NK_FadeCurve_Ease_In, ///< Départ lent.
			NK_FadeCurve_Ease_Out, ///< Arrivée lente.
			NK_FadeCurve_Count ///< Nombre de courbes ; ce n'est pas une courbe.
		};
		/**
		 * @brief Le poids à la part `u` (0..1) du fondu.
		 * @param u La part écoulée du fondu, bornée à [0, 1].
		 * @param curve La courbe du fondu.
		 * @return Le poids, dans [0, 1] : u (linéaire), u*u*(3-2u) (douce), u*u (entrée), 1-(1-u)*(1-u) (sortie).
		 * @ingroup NKAnima
		 */
		float32 NkFadeWeight(float32 u, NkFadeCurve curve);
		/**
		 * @brief Le nom français d'une courbe de fondu, pour une interface.
		 * @param curve La courbe.
		 * @return Une chaîne statique : « Douce », « Entree », « Sortie », sinon « Lineaire ». Elle ne se libère pas.
		 * @ingroup NKAnima
		 */
		const char *NkFadeCurveName(NkFadeCurve curve);

		// =========================================================================
		// Mode de lecture
		// =========================================================================
		/**
		 * @brief Le traitement de la fin du clip par le lecteur : une fois puis arrêt, en boucle, en aller-retour, ou
		 * figé sur la dernière image.
		 * @ingroup NKAnima
		 */
		enum class NkPlayMode : uint8 {
			NK_PlayMode_Once,	   ///< Une seule fois, puis stop
			NK_PlayMode_Loop,	   ///< Boucle infinie
			NK_PlayMode_Ping_Pong, ///< Aller-retour
			NK_PlayMode_Clamp,	   ///< Figé à la dernière frame
		};

		// =========================================================================
		// Keyframe générique
		// =========================================================================
		/**
		 * @brief Une clé d'animation : un temps en secondes, une valeur et la courbe vers la clé suivante.
		 * @ingroup NKAnima
		 */
		template <typename T> struct NkKeyframe {
				float32 time; ///< Temps de la clé, en secondes.
				T value; ///< Valeur à ce temps.
				/// @brief Interpolation entre cette clé et la suivante.
				NkInterpMode interp = NkInterpMode::NK_InterpMode_Linear;
		};

		// =========================================================================
		// NkAnimationTrack<T> : courbe d'animation d'une valeur typée
		// =========================================================================
		/**
		 * @brief Une piste : des clés triées par temps, et leur évaluation à un instant.
		 * Le type T se copie et se construit par défaut ; Lerp a une surcharge par type pris en charge, dans le .cpp.
		 * @note Non synchronisée : une piste se modifie depuis un seul fil ; des lectures concurrentes sans écriture
		 * sont sûres.
		 * @ingroup NKAnima
		 */
		template <typename T> class NkAnimationTrack {
			public:
				NkString name; ///< Nom de la piste.
				bool enabled = true; ///< Faux : la piste est ignorée à l'évaluation.

				/**
				 * @brief Ajoute une clé à sa place dans l'ordre des temps.
				 * Une clé déjà présente au même temps est gardée ; la nouvelle se place devant elle.
				 * @param t Le temps de la clé, en secondes.
				 * @param v La valeur, copiée.
				 * @param interp La courbe vers la clé suivante.
				 */
				void AddKey(float32 t, const T &v, NkInterpMode interp = NkInterpMode::NK_InterpMode_Linear) {
					NkKeyframe<T> kf;
					kf.time = t;
					kf.value = v;
					kf.interp = interp;
					uint32 i = 0;
					while (i < (uint32)mKeys.Size() && mKeys[i].time < t)
						i++;
					mKeys.Insert(mKeys.Begin() + i, kf);
				}

				/**
				 * @brief La valeur de la piste au temps `t`.
				 * @param t Le temps, en secondes.
				 * @return T{} si la piste est vide ; la première ou la dernière valeur hors de l'étendue des clés ;
				 * sinon l'interpolation entre les deux clés qui encadrent `t`, selon la courbe de la première.
				 */
				T Evaluate(float32 t) const {
					if (mKeys.Empty())
						return T{};
					uint32 n = (uint32)mKeys.Size();
					if (t <= mKeys[0].time)
						return mKeys[0].value;
					if (t >= mKeys[n - 1].time)
						return mKeys[n - 1].value;
					uint32 hi = 1;
					while (hi < n && mKeys[hi].time <= t)
						hi++;
					uint32 lo = hi - 1;
					float32 dt = mKeys[hi].time - mKeys[lo].time;
					float32 a = (dt > 1e-6f) ? (t - mKeys[lo].time) / dt : 0.f;
					return Lerp(mKeys[lo].value, mKeys[hi].value, EaseAlpha(a, mKeys[lo].interp));
				}

				/**
				 * @brief Indique si la piste n'a aucune clé.
				 * @return true si elle est vide.
				 */
				bool Empty() const {
					return mKeys.Empty();
				}

				/**
				 * @brief La durée de la piste : le temps de sa dernière clé.
				 * @return Le temps de la dernière clé, en secondes ; 0 si la piste est vide.
				 */
				float32 GetDuration() const {
					return mKeys.Empty() ? 0.f : mKeys[mKeys.Size() - 1].time;
				}

				/**
				 * @brief Le nombre de clés.
				 * @return Le nombre de clés de la piste.
				 */
				uint32 KeyCount() const {
					return (uint32)mKeys.Size();
				}

				/**
				 * @brief La clé d'indice `i`, en lecture (sérialisation, éditeurs).
				 * @param i L'indice, inférieur à KeyCount() : il n'est pas vérifié.
				 * @return Une référence valable jusqu'à la prochaine modification de la piste.
				 */
				const NkKeyframe<T> &GetKey(uint32 i) const {
					return mKeys[i];
				} // serialisation

				// ── Édition (timeline) ────────────────────────────────────────────────
				/**
				 * @brief L'indice de la clé au temps `t`, à la tolérance près.
				 * @param t Le temps cherché, en secondes.
				 * @param tol La tolérance, en secondes.
				 * @return L'indice de la première clé trouvée, ou -1.
				 */
				int32 FindKeyAtTime(float32 t, float32 tol = 1e-4f) const {
					for (uint32 i = 0; i < (uint32)mKeys.Size(); ++i) {
						float32 d = mKeys[i].time - t;
						if (d < 0.f)
							d = -d;
						if (d <= tol)
							return (int32)i;
					}
					return -1;
				}

				/**
				 * @brief Retire la clé d'indice `i`.
				 * @param i L'indice de la clé.
				 * @return false si `i` est hors bornes.
				 */
				bool RemoveKeyAt(uint32 i) {
					if (i >= (uint32)mKeys.Size())
						return false;
					mKeys.Erase(mKeys.Begin() + i);
					return true;
				}

				/**
				 * @brief Change la courbe de la clé d'indice `i`.
				 * @param i L'indice de la clé.
				 * @param m La nouvelle courbe.
				 * @return false si `i` est hors bornes.
				 */
				bool SetKeyInterp(uint32 i, NkInterpMode m) {
					if (i >= (uint32)mKeys.Size())
						return false;
					mKeys[i].interp = m;
					return true;
				}

				/**
				 * @brief Déplace la clé `i` au temps `newTime` et rétablit l'ordre des temps.
				 * @param i L'indice de la clé.
				 * @param newTime Le nouveau temps, en secondes.
				 * @return Le nouvel indice de la clé, ou -1 si `i` est hors bornes.
				 */
				int32 MoveKey(uint32 i, float32 newTime) {
					if (i >= (uint32)mKeys.Size())
						return -1;
					NkKeyframe<T> kf = mKeys[i];
					kf.time = newTime;
					mKeys.Erase(mKeys.Begin() + i);
					uint32 j = 0;
					while (j < (uint32)mKeys.Size() && mKeys[j].time < newTime)
						++j;
					mKeys.Insert(mKeys.Begin() + j, kf);
					return (int32)j;
				}

				/**
				 * @brief La part d'interpolation `a` (0..1) passée par la courbe `m` : ce que suit toute piste ;
				 * NkAnimMix l'applique aussi aux pistes d'os depuis le squelette 2D.
				 * @param a La part d'interpolation entre deux clés, de 0 à 1.
				 * @param m La courbe.
				 * @return La part déformée : 0 pour Step, `a` pour Linear et Cubic.
				 */
				static float32 Ease(float32 a, NkInterpMode m) {
					return EaseAlpha(a, m);
				}

			private:
				NkVector<NkKeyframe<T>> mKeys;

				static float32 EaseAlpha(float32 a, NkInterpMode m) {
					switch (m) {
						case NkInterpMode::NK_InterpMode_Step:
							return 0.f;
						case NkInterpMode::NK_InterpMode_Ease_In:
							return a * a;
						case NkInterpMode::NK_InterpMode_Ease_Out:
							return 1.f - (1.f - a) * (1.f - a);
						case NkInterpMode::NK_InterpMode_Ease_In_Out:
							return a < 0.5f ? 2.f * a * a : 1.f - (-2.f * a + 2.f) * (-2.f * a + 2.f) * 0.5f;
						case NkInterpMode::NK_InterpMode_Bounce: {
							float32 n = 1.f - a;
							float32 d = 2.75f, b = 7.5625f;
							if (n < 1.f / d)
								return 1.f - b * n * n;
							if (n < 2.f / d) {
								n -= 1.5f / d;
								return 1.f - (b * n * n + 0.75f);
							}
							if (n < 2.5f / d) {
								n -= 2.25f / d;
								return 1.f - (b * n * n + 0.9375f);
							}
							n -= 2.625f / d;
							return 1.f - (b * n * n + 0.984375f);
						}
						case NkInterpMode::NK_InterpMode_Elastic: {
							float32 c4 = (2.f * 3.14159f) / 3.f;
							if (a <= 0.f)
								return 0.f;
							if (a >= 1.f)
								return 1.f;
							return (float32)powf(2.f, -10.f * a) * sinf((a * 10.f - 0.75f) * c4) + 1.f;
						}
						case NkInterpMode::NK_InterpMode_Back: {
							float32 c1 = 1.70158f, c3 = c1 + 1.f;
							return 1.f + c3 * (a - 1.f) * (a - 1.f) * (a - 1.f) + c1 * (a - 1.f) * (a - 1.f);
						}
						default:
							return a;
					}
				}

				// Lerp générique : overloads dans .cpp
				T Lerp(const T &a, const T &b, float32 t) const;
		};

		// =========================================================================
		// (2026-10-01 soir) UN CLIP POSE SUR UNE PISTE DE CLIPS (NLA). Donnees
		// seules : le clip joue est designe par son NOM (resolu par le
		// consommateur). MEME CALCUL que editorkit::NkTimelineModel::ClipWeightAt
		// et ClipLocalTime (la frise dessine ce que le jeu joue).
		// =========================================================================
		/**
		 * @brief Un clip posé sur une piste de clips : sa place sur la séquence, son rognage, sa vitesse, ses fondus et
		 * son influence. Données seules : le clip joué est désigné par son nom, que le consommateur résout. Le calcul
		 * est celui de la frise de l'éditeur (NkTimelineModel), pour que la frise dessine ce que le jeu joue.
		 * @ingroup NKAnima
		 */
		struct NkClipStrip {
				NkString clip;			///< le nom du clip joue
				float32 start = 0.f;	///< debut sur la sequence (s)
				float32 length = 1.f;	///< duree sur la sequence (s)
				float32 offset = 0.f;	///< temps du clip au debut (rognage a gauche)
				float32 rate = 1.f;		///< vitesse
				float32 blendIn = 0.f;	///< fondu d'entree (s)
				float32 blendOut = 0.f; ///< fondu de sortie (s)
				float32 weight = 1.f;	///< influence
				bool loop = true;		///< au-dela de sa duree : boucle (sinon tient)
				bool muted = false; ///< Vrai : le clip est ignoré.

				/**
				 * @brief La fin du clip sur la séquence.
				 * @return start + length, en secondes.
				 */
				float32 End() const {
					return start + length;
				}

				/**
				 * @brief Le poids du clip au temps `t` de la séquence : 0 hors du clip ou s'il est muet, des rampes
				 * linéaires pendant les fondus.
				 * @param t Le temps sur la séquence, en secondes.
				 * @return Le poids, entre 0 et `weight`.
				 */
				float32 WeightAt(float32 t) const;
				/**
				 * @brief Le temps dans le clip au temps `t` de la séquence, sa durée propre étant `sourceLength`.
				 * @param t Le temps sur la séquence, en secondes.
				 * @param sourceLength La durée propre du clip joué, en secondes.
				 * @return offset + (t - start) * rate, ramené dans [0, sourceLength] : par modulo si `loop`, sinon
				 * borné ; 0 si `sourceLength` est nulle.
				 */
				float32 LocalTime(float32 t, float32 sourceLength) const;
		};

		/**
		 * @brief Une piste de clips : ses clips, et comment elle se pose sur celles du
		 * dessous (la premiere piste est en bas).
		 * @ingroup NKAnima
		 */
		struct NkClipStripTrack {
				NkString name; ///< Nom de la piste.
				NkVector<NkClipStrip> strips; ///< Les clips posés sur la piste.
				float32 weight = 1.f; ///< Influence de la piste (0 à 1).
				bool additive = false; ///< s'ajoute a la pose du dessous (sinon la remplace)
				bool muted = false; ///< Vrai : la piste est ignorée.
				NkString mask; ///< le nom d'un masque (NkAnimMask), vide = tout
		};

		// =========================================================================
		// NkAnimationClip : ensemble de tracks décrivant une animation complète
		// =========================================================================
		/**
		 * @brief Un clip : les pistes d'une animation complète (os, formes, UV et sprites, matériau, transformation,
		 *        caméra, lumière, post-traitement, propriétés nommées, pistes de clips).
		 * Le clip porte des courbes ; NkAnimationPlayer, les arbres de mélange et la machine à états les
		 * échantillonnent, le consommateur applique le résultat.
		 * @note En lecture seule pendant la lecture. Non synchronisé : il se modifie depuis un seul fil, quand aucun
		 *       lecteur ne l'échantillonne. Les fabriques Make* rendent un clip que l'appelant libère.
		 * @note Explications (mode local, pistes de propriétés et de clips, fichier .nkanim) :
		 *       Docs/reference/fr/NKAnima/NkAnimationClip.md ; exemple compilé :
		 * Docs/exemples/Runtime/NKAnima/marche.cpp
		 * @ingroup NKAnima
		 */
		class NkAnimationClip {
			public:
				NkString name; ///< Nom du clip.
				float32 duration = 0.f; ///< Durée, en secondes.
				float32 fps = 30.f; ///< Cadence d'origine, en images par seconde.
				bool loop = true; ///< Vrai : le clip boucle.

				// ── Skeletal ─────────────────────────────────────────────────────────
				NkVector<NkAnimationTrack<NkMat4f>> boneTracks; ///< un par bone
				uint32 boneCount = 0; ///< Nombre d'os animés.

				/// @brief Mode LOCAL (M1) : si true, boneTracks = matrices bone-LOCAL (relatives
				/// au parent JOINT), PAS des matrices de skinning. Le player fait alors FK
				/// (global = parent×local) + skinning (global×inverseBind) au sample. Avantages :
				/// interp slerp CORRECTE (transforms rigides locaux, pas de scale composite),
				/// édition de pose naturelle (timeline), retargetable. Squelette requis :
				bool skeletalLocal = false;
				NkVector<int32> jointParent;		///< parent de chaque joint (-1 = racine)
				NkVector<NkMat4f> jointInverseBind; ///< inverseBind par joint
				NkVector<uint32> jointTopo;			///< ordre topo (parent avant enfant)
				/// @brief Noms des joints (node glTF "name" : VIDE si le fichier n'en a pas).
				/// Ajout 2026-08-17, additif : alimente la distribution de masse
				/// anthropométrique (NkPoseMass::SetAnthropometric) et la détection
				/// des appuis par nom (foot/ankle) côté éditeur. Un clip sans noms
				/// reste valide : les consommateurs retombent sur la masse uniforme.
				NkVector<NkString> jointNames;
				/**
				 * @brief Convertit en place des matrices locales d'os (relatives au parent) en matrices de peau : FK
				 *        hiérarchique, puis inverseBind.
				 * Utilisé par le lecteur en mode local (skeletalLocal) ; lit jointParent, jointTopo et
				 * jointInverseBind.
				 * @param boneLocalToSkin En entrée, une matrice locale par articulation ; en sortie, les matrices de
				 * peau.
				 */
				void ApplyFKSkinning(NkVector<NkMat4f> &boneLocalToSkin) const;

				// ── Morph targets ─────────────────────────────────────────────────────
				NkVector<NkAnimationTrack<float32>> morphTracks; ///< Une piste de poids par forme.
				NkVector<NkString> morphNames; ///< Noms des formes, dans l'ordre de morphTracks.

				// ── UV / Sprite ───────────────────────────────────────────────────────
				NkAnimationTrack<NkVec2f> uvOffset; ///< Décalage des coordonnées de texture.
				NkAnimationTrack<NkVec2f> uvScale; ///< Échelle des coordonnées de texture.
				NkAnimationTrack<float32> uvRotation; ///< Rotation des coordonnées de texture.
				NkAnimationTrack<int32> spriteFrame; ///< Numéro de l'image dans la planche de sprites.
				uint32 spriteAtlasCols = 1; ///< Colonnes de la planche de sprites.
				uint32 spriteAtlasRows = 1; ///< Lignes de la planche de sprites.

				// ── Matériau ──────────────────────────────────────────────────────────
				NkAnimationTrack<NkVec4f> albedoColor; ///< Couleur de base (rgba).
				NkAnimationTrack<NkVec3f> emissiveColor; ///< Couleur émise.
				NkAnimationTrack<float32> emissiveStrength; ///< Force de l'émission.
				NkAnimationTrack<float32> metallic; ///< Métal.
				NkAnimationTrack<float32> roughness; ///< Rugosité.
				NkAnimationTrack<float32> opacity; ///< Opacité.
				/// @brief Pistes de nombres du matériau, par nom de paramètre.
				NkHashMap<NkString, NkAnimationTrack<float32>> customFloats;
				/// @brief Pistes de vecteurs du matériau, par nom de paramètre.
				NkHashMap<NkString, NkAnimationTrack<NkVec4f>> customVec4s;

				// ── Transform objet ───────────────────────────────────────────────────
				NkAnimationTrack<NkVec3f> position; ///< Position de l'objet.
				NkAnimationTrack<NkVec4f> rotation; ///< quaternion (x,y,z,w)
				NkAnimationTrack<NkVec3f> scale; ///< Échelle de l'objet.

				// ── Caméra ────────────────────────────────────────────────────────────
				NkAnimationTrack<NkVec3f> cameraPosition; ///< Position de la caméra.
				NkAnimationTrack<NkVec3f> cameraTarget; ///< Point visé par la caméra.
				NkAnimationTrack<float32> cameraFOV; ///< Champ de vision de la caméra.
				NkAnimationTrack<float32> cameraDOFFocus; ///< Distance de mise au point de la caméra.
				NkAnimationTrack<float32> cameraDOFAperture; ///< Ouverture de la caméra (profondeur de champ).

				// ── Lumière ───────────────────────────────────────────────────────────
				NkAnimationTrack<float32> lightIntensity; ///< Intensité de la lumière.
				NkAnimationTrack<NkVec3f> lightColor; ///< Couleur de la lumière.
				NkAnimationTrack<NkVec3f> lightPosition; ///< Position de la lumière.
				NkAnimationTrack<float32> lightRange; ///< Portée de la lumière.

				// ── Post-process ──────────────────────────────────────────────────────
				NkAnimationTrack<float32> ppExposure; ///< Exposition.
				NkAnimationTrack<float32> ppSaturation; ///< Saturation.
				NkAnimationTrack<float32> ppContrast; ///< Contraste.
				NkAnimationTrack<float32> ppBloomStrength; ///< Force du halo lumineux.
				NkAnimationTrack<float32> ppDOFFocus; ///< Distance de mise au point du post-traitement.
				NkAnimationTrack<float32> ppVignetteIntensity; ///< Intensité du vignettage.

				// ── Pistes de PROPRIETES (2026-10-01, pages Animation d'Unkeny, R21/R35) ──
				// Une piste = UNE propriete NOMMEE d'un objet : « Transform.position »
				// de « » (l'objet anime lui-meme) ou de « Bras/Main » (un descendant,
				// designe par le chemin de ses noms). La valeur tient dans un NkVec4f :
				// nombre (x), vecteur (xy, xyz, xyzw), couleur (rgba, 0..1). Le GENRE dit
				// comment la lire ; « par paliers » (booleen, entier, enumeration,
				// reference d'asset) pose ses cles en NK_InterpMode_Step : la valeur ne glisse pas
				// d'une image a l'autre, elle saute.
				// ⚠️ AJOUTER UNE PROPRIETE NE TOUCHE PAS CE FICHIER : c'est une piste de
				//    plus, nommee. NKAnima ne sait pas ce qu'est un composant et ne
				//    l'applique pas : le consommateur (Unkeny) lit Evaluate et ecrit sa
				//    propriete. Les pistes fixes plus haut (position, albedoColor...)
				//    restent celles du rendu 3D ; celles-ci servent les editeurs.
				// (24/11/2026, nkcraft-import-complet) NK_PropertyKind_Quat : une ROTATION (quaternion x y z w) ;
				// segment lineaire = slerp (la norme glTF), cubique = Hermite puis normalisation, palier = la cle.
				// Ajoute en DERNIER : les genres d'avant gardent leur numero dans les fichiers.
				/**
				 * @brief Le genre d'une piste de propriété : comment lire son NkVec4f.
				 * Nombre (x), vecteur à 2, 3 ou 4 composantes, couleur (rgba, 0..1), paliers (booléen, entier,
				 * énumération, référence : clés en Step) et rotation (quaternion x y z w). Les numéros sont écrits dans
				 * les fichiers : un genre neuf s'ajoute à la fin.
				 */
				enum class NkPropertyKind : uint8 {
					NK_PropertyKind_Number = 0, ///< Un nombre (x).
					NK_PropertyKind_Vec2, ///< Un vecteur à 2 composantes.
					NK_PropertyKind_Vec3, ///< Un vecteur à 3 composantes.
					NK_PropertyKind_Vec4, ///< Un vecteur à 4 composantes.
					NK_PropertyKind_Color, ///< Une couleur (rgba, 0 à 1).
					NK_PropertyKind_Step, ///< Des paliers : booléen, entier, énumération ou référence (clés en Step).
					NK_PropertyKind_Quat ///< Une rotation (quaternion x y z w).
				};

				/**
				 * @brief (2026-10-01 soir) La tangente d'une cle (pentes par seconde, par canal).
				 */
				struct NkPropertyTangent {
						NkTangentMode mode = NkTangentMode::NK_TangentMode_Auto; ///< Mode de la tangente.
						NkVec4f in = {0.f, 0.f, 0.f, 0.f}; ///< Pente d'entrée, par canal.
						NkVec4f out = {0.f, 0.f, 0.f, 0.f}; ///< Pente de sortie, par canal.
				};

				/**
				 * @brief Une piste de propriété : la courbe d'une propriété nommée d'un objet, et les tangentes de ses
				 * clés. `target` est le chemin de l'objet (vide : l'objet animé), `property` le nom « Composant.champ
				 * ». NKAnima n'applique pas la propriété : le consommateur lit Evaluate et l'écrit.
				 */
				struct NkPropertyTrack {
						NkString target;   ///< chemin de l'objet ("" = l'objet anime)
						NkString property; ///< « Composant.champ »
						/// @brief Comment lire les quatre flottants de la courbe.
						NkPropertyKind kind = NkPropertyKind::NK_PropertyKind_Number;
						NkAnimationTrack<NkVec4f> curve; ///< La courbe des valeurs.
						/// @brief (01/10 soir) Les tangentes, une par cle de `curve` (meme ordre).
						/// VIDE = toutes automatiques -- le cas de tout clip d'avant.
						NkVector<NkPropertyTangent> tangents;
						/**
						 * @brief La valeur à `t` : `curve.Evaluate`, sauf sur un segment Cubic qui devient une vraie
						 * courbe (Hermite sur les pentes des deux clés), l'interpolation « Courbe » des frises.
						 * @param t Le temps, en secondes.
						 * @return La valeur, à lire selon `kind` ; en genre Quat, un segment linéaire suit le slerp et
						 * un segment cubique est normalisé.
						 * @note Une piste de propriété se lit par cette fonction, pas par `curve.Evaluate`, qui trace
						 * Cubic en droite comme toutes les autres pistes.
						 */
						NkVec4f Evaluate(float32 t) const;
						/**
						 * @brief Les pentes effectives (entrée, sortie) de la clé `k`, canal `c`, en unités par
						 * seconde.
						 * @param k L'indice de la clé.
						 * @param c Le canal, de 0 à 3 (x, y, z, w).
						 * @param in Reçoit la pente d'entrée ; 0 si `k` ou `c` est hors bornes.
						 * @param out Reçoit la pente de sortie ; 0 si `k` ou `c` est hors bornes.
						 */
						void KeySlopes(uint32 k, uint32 c, float32 &in, float32 &out) const;
				};

				NkVector<NkPropertyTrack> propertyTracks; ///< Pistes de propriétés nommées (voir NkPropertyTrack).
				/**
				 * @brief La transformation locale d'un nœud au temps `t`, par ses pistes « translation », « rotation »
				 * (genre Quat) et « echelle », dont la cible est son nom. Seules les composantes animées sont écrites ;
				 * les autres gardent ce que l'appelant y a mis (le repos). Une piste désactivée ou vide est ignorée.
				 * C'est l'unique évaluation de ces pistes : NKCraft (les actions importées) et NkAnimationPlayer
				 * l'appellent tous deux.
				 * @param target Le nom du nœud, cible des pistes.
				 * @param t Le temps, en secondes.
				 * @param T La translation, écrite si une piste « translation » est animée.
				 * @param R La rotation en quaternion (x y z w), écrite si une piste « rotation » est animée.
				 * @param S L'échelle, écrite si une piste « echelle » est animée.
				 * @return true si au moins une piste a servi.
				 */
				bool EvaluateNodeTRS(const NkString &target, float32 t, NkVec3f &T, NkVec4f &R, NkVec3f &S) const;
				/**
				 * @brief La piste de propriété (target, property).
				 * @param target Le chemin de l'objet ("" : l'objet animé).
				 * @param property Le nom « Composant.champ ».
				 * @return Un pointeur vers la piste, possédée par le clip et valable jusqu'au prochain ajout de piste ;
				 * nullptr si elle manque.
				 */
				NkPropertyTrack *FindPropertyTrack(const NkString &target, const NkString &property);
				/**
				 * @brief La piste de propriété (target, property), créée vide si elle manque.
				 * @param target Le chemin de l'objet ("" : l'objet animé).
				 * @param property Le nom « Composant.champ ».
				 * @param kind Le genre, posé seulement à la création.
				 * @return Une référence vers la piste, possédée par le clip et valable jusqu'au prochain ajout de
				 * piste.
				 */
				NkPropertyTrack &AddPropertyTrack(const NkString &target, const NkString &property,
												  NkPropertyKind kind);

				// ── (2026-10-01 soir) Pistes de CLIPS non lineaires (NLA) ─────────────
				/// @brief Le clip devient une SEQUENCE : d'autres clips y sont poses (NLA de
				/// Blender, sections d'animation d'UE5), se chevauchent et se fondent.
				/// Ecrites en section 'CLPS' ; evaluees par NkEvaluateStrips
				/// (Blend/NkAnimMix.h), qui les melange a la pose des pistes du clip.
				NkVector<NkClipStripTrack> clipTracks;

				// ── Helpers ───────────────────────────────────────────────────────────
				/**
				 * @brief Recalcule `duration` : la plus grande durée parmi les pistes non vides (os, formes, pistes
				 * fixes, propriétés) et la fin des clips posés.
				 */
				void RecalcDuration();

				/**
				 * @brief Ajoute une clé à la piste de l'os `boneIdx` ; les pistes manquantes sont créées et `duration`
				 * s'étend jusqu'à `time`.
				 * @param boneIdx L'indice de l'os.
				 * @param time Le temps de la clé, en secondes.
				 * @param mat La matrice de l'os à ce temps : locale si `skeletalLocal`, de peau sinon.
				 * @param interp La courbe vers la clé suivante.
				 */
				void AddBoneKey(uint32 boneIdx, float32 time, const NkMat4f &mat,
								NkInterpMode interp = NkInterpMode::NK_InterpMode_Linear);
				/**
				 * @brief Fixe `boneCount` et crée les pistes d'os manquantes ; les pistes en trop restent.
				 * @param count Le nombre d'os.
				 */
				void ResizeBones(uint32 count);

				// ── Sérialisation BINAIRE .nkanim (M1) ────────────────────────────────
				// Format compact versionné (header NKAN + tracks d'os). Pas de JSON :
				// l'anim = beaucoup de keyframes (floats) -> binaire = compact + chargement
				// rapide sans parsing. Sert l'app NkAnima ET le moteur de jeu (rejouer un clip).
				// (2026-10-01) Un clip qui porte des pistes de PROPRIETES s'ecrit en v4
				// (corps v2 + section 'PROP') ; sans elles, toujours en v2, octet pour
				// octet comme avant.
				/**
				 * @brief Écrit le clip au format binaire .nkanim : v2, ou v4 à sections s'il porte des pistes de
				 * propriétés ou de clips.
				 * @param path Le chemin du fichier.
				 * @return false si le fichier n'a pas pu être écrit.
				 */
				bool SaveBinary(const NkString &path) const;
				/**
				 * @brief Lit un clip .nkanim et remplace le contenu de ce clip.
				 * @param path Le chemin du fichier.
				 * @return false si le fichier est absent ou vide, d'une autre nature (un contrôleur .nkanimctl ou un
				 * .nkanim v3 de machine à états) ou d'une version inconnue ; le motif passe par le journal.
				 */
				bool LoadBinary(const NkString &path);

				// ── Import glTF : PLUS ICI ─────────────────────────────────────────────
				// `BakeFromGLTF` etait une methode de cette classe ; c'etait le SEUL
				// lien entre le modele d'animation et le chargeur glTF, et il suffisait
				// a retenir toute l'animation dans le renderer. Depuis le 2026-08-14
				// c'est une FONCTION LIBRE, du cote qui connait le format :
				//     renderer::BakeClipFromGLTF(data, animIdx, fps, clip)
				//     -> NKRenderer/Mesh/NkGLTFAnimBake.h
				// Ne pas la reintroduire ici : ce fichier ne doit connaitre aucun format.

				/**
				 * @brief Pose une clé de sprite par image (0, 1, 2...) en paliers, puis recalcule la durée.
				 * @param frameCount Le nombre d'images de l'atlas à jouer.
				 * @param spriteFPS La cadence, en images par seconde ; non nulle.
				 */
				void BuildSpriteFlipBook(uint32 frameCount, float32 spriteFPS = 12.f);

				// Clips prédéfinis
				/**
				 * @brief Fabrique un clip de rotation : un tour complet en 60 / rpm secondes.
				 * @param name Le nom du clip.
				 * @param rpm La vitesse, en tours par minute (0,001 au moins).
				 * @param axis L'axe de rotation ; seule sa composante y est lue.
				 * @return Un clip neuf, alloué par memory::NkGetDefaultAllocator() : l'appelant le libère par Delete du
				 * même allocateur.
				 */
				static NkAnimationClip *MakeSpinClip(const NkString &name, float32 rpm, NkVec3f axis = {0, 1, 0});
				/**
				 * @brief Fabrique un clip de pulsation de lumière : l'intensité va de `minI` à `maxI` et revient, en
				 * boucle.
				 * @param name Le nom du clip.
				 * @param minI L'intensité basse, au début et à la fin de la période.
				 * @param maxI L'intensité haute, à mi-période.
				 * @param freq La fréquence, en pulsations par seconde (0,001 au moins).
				 * @return Un clip neuf, alloué par memory::NkGetDefaultAllocator() : l'appelant le libère par Delete du
				 * même allocateur.
				 */
				static NkAnimationClip *MakeLightPulse(const NkString &name, float32 minI, float32 maxI,
													   float32 freq = 1.f);
				/**
				 * @brief Fabrique un clip qui fond la couleur d'albédo de `from` vers `to`.
				 * @param name Le nom du clip.
				 * @param from La couleur de départ (rgba, 0..1).
				 * @param to La couleur d'arrivée (rgba, 0..1).
				 * @param dur La durée, en secondes.
				 * @param interp La courbe du fondu.
				 * @return Un clip neuf, alloué par memory::NkGetDefaultAllocator() : l'appelant le libère par Delete du
				 * même allocateur.
				 */
				static NkAnimationClip *MakeColorFade(const NkString &name, NkVec4f from, NkVec4f to, float32 dur,
													  NkInterpMode interp = NkInterpMode::NK_InterpMode_Ease_In_Out);
				/**
				 * @brief Fabrique un clip de tremblement de caméra : des décalages pseudo-aléatoires de cameraPosition
				 * en x et y, atténués jusqu'à zéro.
				 * @param name Le nom du clip.
				 * @param intensity L'amplitude maximale du décalage, dans l'unité de la scène.
				 * @param dur La durée, en secondes.
				 * @param freq Le nombre de clés par seconde ; dur * freq vaut au moins 1.
				 * @return Un clip neuf, alloué par memory::NkGetDefaultAllocator() : l'appelant le libère par Delete du
				 * même allocateur.
				 */
				static NkAnimationClip *MakeCameraShake(const NkString &name, float32 intensity, float32 dur,
														float32 freq = 15.f);
				/**
				 * @brief Fabrique un clip de démonstration nommé « ProceduralWalk » : chaque os oscille autour de Y
				 * (sinusoïde de 0,3 rad, déphasée d'un os à l'autre), 17 clés par os. Les matrices sont des matrices de
				 * peau (le clip n'est pas en mode local) ; chaque os est relevé de 0,15 fois son indice.
				 * @param boneCount Le nombre d'os.
				 * @param dur La durée d'un cycle, en secondes.
				 * @return Un clip neuf, alloué par memory::NkGetDefaultAllocator() : l'appelant le libère par Delete du
				 * même allocateur.
				 */
				static NkAnimationClip *MakeProceduralWalk(uint32 boneCount, float32 dur = 1.f);
		};

		// =========================================================================
		// NkAnimationState : état évalué, prêt à être appliqué au renderer
		// =========================================================================
		/**
		 * @brief L'état évalué d'un clip à un instant : matrices d'os, poids des formes, UV et sprite, matériau,
		 *        transformation, caméra, lumière, post-traitement.
		 * Une valeur copiable, prête à être appliquée par le rendu.
		 * @ingroup NKAnima
		 */
		struct NkAnimationState {
				/// @brief Skeletal
				NkVector<NkMat4f> boneMatrices;
				/// @brief Morph
				NkVector<float32> morphWeights;
				/// @brief UV
				NkVec2f uvOffset = {0, 0};
				NkVec2f uvScale = {1, 1}; ///< Échelle des coordonnées de texture.
				float32 uvRotation = 0.f; ///< Rotation des coordonnées de texture.
				int32 spriteFrame = 0; ///< Image courante de la planche de sprites.
				NkVec4f spriteUV = {0, 0, 1, 1}; ///< x0,y0,x1,y1 dans l'atlas
				/// @brief Matériau
				NkVec4f albedo = {1, 1, 1, 1};
				NkVec3f emissive = {0, 0, 0}; ///< Couleur émise.
				float32 emissiveStrength = 0.f; ///< Force de l'émission.
				float32 metallic = 0.f; ///< Métal.
				float32 roughness = 0.5f; ///< Rugosité.
				float32 opacity = 1.f; ///< Opacité.
				/// @brief Transform
				NkVec3f position = {0, 0, 0};
				NkVec4f rotation = {0, 0, 0, 1}; ///< Rotation de l'objet (quaternion x y z w).
				NkVec3f scale = {1, 1, 1}; ///< Échelle de l'objet.
				NkMat4f transform; ///< Matrice de l'objet.
				/// @brief Caméra
				NkVec3f camPos = {0, 0, 5};
				NkVec3f camTarget = {0, 0, 0}; ///< Point visé par la caméra.
				float32 camFOV = 65.f; ///< Champ de vision de la caméra.
				float32 camDOFFocus = 10.f; ///< Distance de mise au point de la caméra.
				float32 camDOFApt = 0.1f; ///< Ouverture de la caméra.
				/// @brief Lumière
				float32 lightIntensity = 1.f;
				NkVec3f lightColor = {1, 1, 1}; ///< Couleur de la lumière.
				NkVec3f lightPos = {0, 5, 0}; ///< Position de la lumière.
				float32 lightRange = 10.f; ///< Portée de la lumière.
				/// @brief Post-process
				float32 ppExposure = 1.f;
				float32 ppSaturation = 1.f; ///< Saturation.
				float32 ppContrast = 1.f; ///< Contraste.
				float32 ppBloom = 0.04f; ///< Force du halo lumineux.
				float32 ppDOFFocus = 10.f; ///< Distance de mise au point du post-traitement.
				float32 ppVignette = 0.f; ///< Intensité du vignettage.
		};

		// (08/12/2026) Les os de torsion appartiennent au SQUELETTE
		// (NKAnima/Rig/NkTwistConstraint.h) : declaree ici sans inclure Rig, le lecteur ne garde qu'un pointeur.
		class NkTwistConstraint;

		// =========================================================================
		// NkAnimationPlayer : joue un NkAnimationClip
		// =========================================================================
		/**
		 * @brief Le lecteur d'un clip : il tient le temps courant, échantillonne le clip à chaque Update et peut fondre
		 *        vers un autre clip.
		 * @note Le lecteur ne possède ni le clip ni la contrainte de torsion : ils vivent plus longtemps que lui. Non
		 *       synchronisé : un lecteur par fil.
		 * @ingroup NKAnima
		 */
		class NkAnimationPlayer {
			public:
				NkString name; ///< Nom du lecteur.

				/**
				 * @brief La contrainte de torsion du squelette (nullptr : aucune), appliquée dans Update après
				 * l'échantillonnage et le mélange, à tout clip : un clip ne porte pas les os de torsion, ils suivent
				 * leur source et leur part écrites dans le squelette. Elle ne s'applique que si le clip a autant
				 * d'inverseBind que l'état a de matrices d'os.
				 * @param twist La contrainte, non possédée ; nullptr pour aucune.
				 */
				void SetTwist(const NkTwistConstraint *twist) {
					mTwist = twist;
				}

				/**
				 * @brief La contrainte de torsion posée par SetTwist.
				 * @return La contrainte, ou nullptr.
				 */
				const NkTwistConstraint *GetTwist() const {
					return mTwist;
				}

				/**
				 * @brief Change le clip joué et remet le temps à 0.
				 * @param clip Le clip, non possédé ; nullptr pour aucun (Update ne fait alors rien).
				 * @param autoResize Si vrai, l'état prend la taille du clip : matrices d'os à l'identité, poids des
				 * formes à 0.
				 */
				void SetClip(const NkAnimationClip *clip, bool autoResize = true);

				/**
				 * @brief Le même clip, déplacé en mémoire : le pointeur suit, le temps reste.
				 * @param clip La nouvelle adresse du clip, non possédé.
				 */
				void RebindClip(const NkAnimationClip *clip) {
					mClip = clip;
				}

				/**
				 * @brief Le clip joué.
				 * @return Le clip, ou nullptr.
				 */
				const NkAnimationClip *GetClip() const {
					return mClip;
				}

				/**
				 * @brief Lance la lecture et réarme les marqueurs ; le temps n'est pas remis à 0.
				 * @param mode Le traitement de la fin du clip.
				 * @param speed Le facteur de vitesse (1 : temps réel).
				 */
				void Play(NkPlayMode mode = NkPlayMode::NK_PlayMode_Loop, float32 speed = 1.f);
				/**
				 * @brief Suspend la lecture ; le temps est gardé.
				 */
				void Pause();
				/**
				 * @brief Arrête la lecture et remet le temps à 0.
				 */
				void Stop();
				/**
				 * @brief Place le temps courant, sans le borner ; pendant la lecture, Update le ramène selon le mode de
				 * lecture.
				 * @param t Le temps, en secondes.
				 */
				void SeekTo(float32 t);

				/**
				 * @brief Indique si la lecture est en cours.
				 * @return true si la lecture est en cours.
				 */
				bool IsPlaying() const {
					return mPlaying;
				}

				/**
				 * @brief Le temps courant dans le clip.
				 * @return Le temps, en secondes.
				 */
				float32 GetTime() const {
					return mTime;
				}

				/**
				 * @brief Le temps courant rapporté à la durée du clip.
				 * @return Le temps divisé par la durée ; 0 sans clip ou si la durée est nulle.
				 */
				float32 GetNormTime() const;
				/**
				 * @brief L'image courante.
				 * @return Le temps multiplié par la cadence du clip, tronqué ; 0 sans clip.
				 */
				int32 GetFrame() const;

				/**
				 * @brief Avance le temps, déclenche les marqueurs atteints, échantillonne le clip (et le fondu en
				 * cours), applique la torsion, puis calcule l'UV du sprite et la matrice de transformation. Sans clip,
				 * ne fait rien.
				 * @param dt Le pas de temps, en secondes.
				 */
				void Update(float32 dt);

				/**
				 * @brief L'état évalué au dernier Update.
				 * @return Une référence valable tant que le lecteur vit ; son contenu change à chaque Update.
				 */
				const NkAnimationState &GetState() const {
					return mState;
				}

				/**
				 * @brief Fond vers un autre clip pendant `blendDur` secondes ; à la fin du fondu, il devient le clip
				 * joué. Les deux clips sont échantillonnés au même temps courant.
				 * @param next Le clip suivant, non possédé.
				 * @param blendDur La durée du fondu, en secondes.
				 */
				void BlendTo(const NkAnimationClip *next, float32 blendDur = 0.25f);

				/**
				 * @brief Indique si un fondu est en cours.
				 * @return true pendant un fondu.
				 */
				bool IsBlending() const {
					return mBlendT > 0.f;
				}

				/**
				 * @brief La fonction appelée quand un marqueur temporel est atteint ; elle reçoit son nom.
				 */
				using MarkerFn = NkFunction<void(const NkString &)>;
				/**
				 * @brief Ajoute un marqueur temporel : un événement nommé, déclenché une fois quand le temps l'atteint
				 * ; Play réarme les marqueurs.
				 * @param t Le temps du marqueur, en secondes.
				 * @param ev Le nom de l'événement.
				 */
				void AddMarker(float32 t, const NkString &ev);

				/**
				 * @brief La fonction appelée par Update à chaque marqueur atteint.
				 * @param fn La fonction, copiée ; vide pour aucune.
				 */
				void SetMarkerCallback(MarkerFn fn) {
					mMarkerCb = fn;
				}

			private:
				const NkTwistConstraint *mTwist = nullptr; ///< (08/12/2026) la torsion du squelette, non possedee
				const NkAnimationClip *mClip = nullptr;
				const NkAnimationClip *mNextClip = nullptr;
				float32 mTime = 0.f;
				float32 mSpeed = 1.f;
				bool mPlaying = false;
				NkPlayMode mMode = NkPlayMode::NK_PlayMode_Loop;
				float32 mBlendT = 0.f;
				float32 mBlendDur = 0.f;
				NkAnimationState mState;
				NkAnimationState mBlendState;
				MarkerFn mMarkerCb;

				struct Marker {
						float32 time;
						NkString name;
						bool fired = false;
				};

				NkVector<Marker> mMarkers;

				void Evaluate(const NkAnimationClip *clip, float32 t, NkAnimationState &out);
				void BlendStates(NkAnimationState &a, const NkAnimationState &b, float32 w);
				void WrapTime(float32 &t, float32 dur);
				void ComputeSpriteUV(NkAnimationState &s, const NkAnimationClip *clip);
				void ComputeTransformMatrix(NkAnimationState &s);
		};

		// =========================================================================
		// NkBlendTree1D : blend space 1D (ex. idle / walk / run pilotes par la
		// vitesse). N clips places sur un axe parametrique ; SetParameter(x)
		// choisit les 2 voisins et les melange BONE-LOCAL (TRS-NLerp par os,
		// AVANT le FK) : le blend est donc correct sur les rotations, pas un
		// lerp de matrices de skinning. Les PHASES sont synchronisees : le temps
		// avance en NORMALISE (0..1) sur une duree interpolee entre les 2 clips
		// (le pied gauche du walk reste le pied gauche du run).
		// Prerequis : clips en mode skeletalLocal partageant le MEME squelette
		// (typiquement BakeClipFromGLTF du meme fichier, ex. Fox Survey/Walk/Run).
		// =========================================================================
		/**
		 * @brief Un espace de mélange 1D : des clips placés sur un axe, mélangés selon un paramètre (par exemple repos,
		 *        marche et course pilotés par la vitesse).
		 * SetParameter choisit les deux voisins, mélangés en local par os (translation, rotation et échelle, avant la
		 * FK) : le mélange est juste sur les rotations. Les phases sont synchronisées : le temps avance en normalisé
		 * (0..1) sur une durée interpolée entre les deux clips.
		 * @note Les clips sont en mode skeletalLocal, sur le même squelette ; l'arbre ne les possède pas. Non
		 * synchronisé : un arbre par fil.
		 * @ingroup NKAnima
		 */
		class NkBlendTree1D {
			public:
				NkString name; ///< Nom de l'arbre.

				/**
				 * @brief La contrainte de torsion du squelette (nullptr : aucune), appliquée à la fin d'Update, après
				 * le mélange et la FK, par le même chemin que NkAnimationPlayer (ApplyToSkin).
				 * @param twist La contrainte, non possédée ; nullptr pour aucune.
				 */
				void SetTwist(const NkTwistConstraint *twist) {
					mTwist = twist;
				}

				/**
				 * @brief La contrainte de torsion posée par SetTwist.
				 * @return La contrainte, ou nullptr.
				 */
				const NkTwistConstraint *GetTwist() const {
					return mTwist;
				}

			private:
				const NkTwistConstraint *mTwist = nullptr; ///< (08/12/2026) la torsion du squelette, non possedee

			public:
				/**
				 * @brief Ajoute un clip à la position `pos` de l'axe (insertion triée).
				 * @param clip Le clip, non possédé.
				 * @param pos Sa position sur l'axe du paramètre.
				 */
				void AddClip(const NkAnimationClip *clip, float32 pos);

				/**
				 * @brief Pose le paramètre de mélange, borné aux positions extrêmes des clips.
				 * @param x La valeur du paramètre ; gardée telle quelle si l'arbre est vide.
				 */
				void SetParameter(float32 x);

				/**
				 * @brief Le paramètre de mélange.
				 * @return La valeur, après bornage.
				 */
				float32 GetParameter() const {
					return mParam;
				}

				/**
				 * @brief Le facteur de vitesse de lecture.
				 * @param s Le facteur (1 : temps réel).
				 */
				void SetSpeed(float32 s) {
					mSpeed = s;
				}

				/**
				 * @brief Avance le temps normalisé et évalue la pose mélangée ; sans clip, ne fait rien.
				 * @param dt Le pas de temps, en secondes.
				 */
				void Update(float32 dt);

				/**
				 * @brief L'état évalué au dernier Update.
				 * @return Une référence valable tant que l'arbre vit.
				 */
				const NkAnimationState &GetState() const {
					return mState;
				}

				/**
				 * @brief Le temps normalisé commun aux clips.
				 * @return Le temps, de 0 à 1.
				 */
				float32 GetNormTime() const {
					return mNormTime;
				}

				/**
				 * @brief Place le temps normalisé ; seule sa partie fractionnaire est gardée.
				 * @param nt Le temps normalisé.
				 */
				void SeekNorm(float32 nt) {
					mNormTime = nt - floorf(nt);
				}

				/**
				 * @brief Le nombre de clips.
				 * @return Le nombre de clips posés.
				 */
				uint32 GetClipCount() const {
					return (uint32)mEntries.Size();
				}

				/**
				 * @brief La pose locale mélangée (avant la FK) : la machine à états s'en sert pour un fondu local juste
				 * entre états.
				 * @return Une matrice locale par os ; vide si les clips ne sont pas en mode skeletalLocal.
				 */
				const NkVector<NkMat4f> &GetLocalPose() const {
					return mLocalPose;
				}

				/**
				 * @brief Le clip de référence du squelette (parents, ordre, inverseBind), pour refaire la FK après un
				 * mélange extérieur des poses locales.
				 * @return Le clip de plus petite position, ou nullptr si l'arbre est vide.
				 */
				const NkAnimationClip *GetSkeletonClip() const {
					return mEntries.Empty() ? nullptr : mEntries[0].clip;
				}

			private:
				struct Entry {
						const NkAnimationClip *clip = nullptr;
						float32 pos = 0.f;
				};

				NkVector<Entry> mEntries; // triees par pos croissante
				float32 mParam = 0.f;
				float32 mNormTime = 0.f; // temps normalise 0..1 (phases synchro)
				float32 mSpeed = 1.f;
				NkAnimationState mState;
				NkVector<NkMat4f> mLocalPose; // pose locale melangee (pre-FK)
				NkVector<NkMat4f> mScratch;	  // locaux du clip B pendant le blend
		};

		// =========================================================================
		// NkBlendTree2D : blend space 2D (ex. direction × vitesse d'un perso).
		// N clips places a des POINTS 2D ; SetParameter(x, y) melange les clips
		// par ponderation inverse-distance normalisee (Shepard, puissance 2
		// simple et robuste pour des echantillons epars ; hit exact = clip pur).
		// Meme discipline que le 1D : blend BONE-LOCAL cumulatif avant FK,
		// phases synchronisees sur la duree ponderee. Prerequis identiques
		// (clips skeletalLocal, meme squelette).
		// =========================================================================
		/**
		 * @brief Un espace de mélange 2D : des clips placés en des points du plan, mélangés selon un paramètre 2D (par
		 *        exemple direction et vitesse).
		 * Les poids suivent l'inverse du carré de la distance, normalisés (méthode de Shepard) ; un paramètre posé sur
		 * un point donne le clip pur. Même discipline que le 1D : mélange local par os avant la FK, phases
		 * synchronisées sur la durée pondérée.
		 * @note Les clips sont en mode skeletalLocal, sur le même squelette ; l'arbre ne les possède pas. Non
		 * synchronisé : un arbre par fil.
		 * @ingroup NKAnima
		 */
		class NkBlendTree2D {
			public:
				NkString name; ///< Nom de l'arbre.

				/**
				 * @brief La contrainte de torsion du squelette (nullptr : aucune), appliquée à la fin d'Update, après
				 * le mélange et la FK, par le même chemin que NkAnimationPlayer (ApplyToSkin).
				 * @param twist La contrainte, non possédée ; nullptr pour aucune.
				 */
				void SetTwist(const NkTwistConstraint *twist) {
					mTwist = twist;
				}

				/**
				 * @brief La contrainte de torsion posée par SetTwist.
				 * @return La contrainte, ou nullptr.
				 */
				const NkTwistConstraint *GetTwist() const {
					return mTwist;
				}

			private:
				const NkTwistConstraint *mTwist = nullptr; ///< (08/12/2026) la torsion du squelette, non possedee

			public:
				/**
				 * @brief Ajoute un clip au point `pos`.
				 * @param clip Le clip, non possédé.
				 * @param pos Sa position dans le plan du paramètre.
				 */
				void AddClip(const NkAnimationClip *clip, NkVec2f pos);
				/**
				 * @brief Pose le paramètre 2D, sans bornage.
				 * @param p Le point du paramètre.
				 */
				void SetParameter(NkVec2f p);

				/**
				 * @brief Le paramètre 2D.
				 * @return Le point posé par SetParameter.
				 */
				NkVec2f GetParameter() const {
					return mParam;
				}

				/**
				 * @brief Le facteur de vitesse de lecture.
				 * @param s Le facteur (1 : temps réel).
				 */
				void SetSpeed(float32 s) {
					mSpeed = s;
				}

				/**
				 * @brief Calcule les poids, avance le temps normalisé et évalue la pose mélangée ; sans clip, ne fait
				 * rien.
				 * @param dt Le pas de temps, en secondes.
				 */
				void Update(float32 dt);

				/**
				 * @brief L'état évalué au dernier Update.
				 * @return Une référence valable tant que l'arbre vit.
				 */
				const NkAnimationState &GetState() const {
					return mState;
				}

				/**
				 * @brief La pose locale mélangée (avant la FK), pour le fondu local de la machine à états.
				 * @return Une matrice locale par os ; vide si les clips ne sont pas en mode skeletalLocal.
				 */
				const NkVector<NkMat4f> &GetLocalPose() const {
					return mLocalPose;
				}

				/**
				 * @brief Le clip de référence du squelette, pour refaire la FK après un mélange extérieur des poses
				 * locales.
				 * @return Le premier clip ajouté, ou nullptr si l'arbre est vide.
				 */
				const NkAnimationClip *GetSkeletonClip() const {
					return mEntries.Empty() ? nullptr : mEntries[0].clip;
				}

				/**
				 * @brief Le nombre de clips.
				 * @return Le nombre de clips posés.
				 */
				uint32 GetClipCount() const {
					return (uint32)mEntries.Size();
				}

			private:
				struct Entry {
						const NkAnimationClip *clip = nullptr;
						NkVec2f pos = {0.f, 0.f};
						float32 weight = 0.f; // poids normalise de la derniere eval
				};

				NkVector<Entry> mEntries;
				NkVec2f mParam = {0.f, 0.f};
				float32 mNormTime = 0.f;
				float32 mSpeed = 1.f;
				NkAnimationState mState;
				NkVector<NkMat4f> mLocalPose;
				NkVector<NkMat4f> mScratch;
		};

		// =========================================================================
		// NkAnimStateMachine : machine a etats HIERARCHIQUE d'animation (HFSM).
		// -------------------------------------------------------------------------
		// Un etat FEUILLE porte un clip, un blend tree (1D/2D) ou rien (etat vide,
		// utile quand le consommateur lit l'ETIQUETTE de l'etat : Unkeny y range
		// le clip de sprite a jouer). Un etat COMPOSITE est une sous-machine : il
		// contient d'autres etats et entre par son etat d'entree (le premier
		// ajoute, ou celui de SetEntryState). Les poses ne viennent que des
		// feuilles ; une transition vers un composite descend jusqu'a sa feuille
		// d'entree, et le fondu se fait entre FEUILLES, quel que soit leur niveau.
		//
		// Les transitions sont declenchees par des parametres PARTAGES par tous
		// les niveaux (une sous-machine n'a pas de parametres a elle) : bool,
		// seuil float, declencheur CONSOMME au tir, temps passe dans l'etat. Une
		// transition peut porter plusieurs conditions (ET) ; pour un OU, deux
		// transitions. Le crossfade dure `fadeDur` secondes : BONE-LOCAL (blend
		// TRS par os puis un seul FK, correct sur les rotations) quand les deux
		// feuilles exposent leur pose locale sur le meme squelette, sinon
		// fallback matriciel (fondus courts). Evenements via SetTransitionCallback.
		//
		// ⚠️ ORDRE DE CHOIX, et il est ecrit parce qu'il decide des conflits :
		//   a chaque Update (hors fondu), parmi les transitions APPLICABLES
		//   celles dont l'etat source est sur le chemin actif (la feuille courante
		//   ou l'un de ses ancetres), et les « any-state » dont la portee est sur
		//   ce chemin (la racine l'est toujours) : dont la cible n'est pas deja
		//   active et dont toutes les conditions tiennent, on prend :
		//     1. la plus haute `priority` ;
		//     2. a priorite egale, le niveau le plus ENGLOBANT (quitter « Sol »
		//        l'emporte sur passer de « idle » a « marche » a l'interieur) ;
		//     3. a egalite encore, la premiere ajoutee.
		//   L'API plate d'avant le 2026-09-29 (tout a la racine, priorite 0) tombe
		//   donc exactement sur son ancienne regle : la premiere transition vraie
		//   dans l'ordre d'ajout.
		//
		// Update(dt) : teste les transitions, evalue la feuille courante, avance
		// le fondu. GetState() = pose finale a soumettre au renderer.
		// =========================================================================

		// ── Les MUTATIONS des bancs (le negatif dans le meme binaire) ─────────────
		/**
		 * @brief Les mutations de banc de la machine à états : chacune remet un ancien comportement, pour qu'un banc
		 * prouve qu'il le distingue du neuf. Un champ de bits posé par NkAnimStateMachineSetMutations ; 0 en usage
		 * normal.
		 * @ingroup NKAnima
		 */
		enum NkAnimStateMachineMutation : uint32 {
			NK_AnimStateMachineMutation_None = 0u, ///< Aucune contre-épreuve : le produit.
			NK_AnimStateMachineMutation_Exit_From_Fade_End =
				1u << 0, ///< NK_CondKind_Time_In_State compte depuis la FIN du fondu d'entree (l'ancien contrat)
		};

		/**
		 * @brief Pose les mutations de banc actives.
		 * @param bits Le champ de bits de NkAnimStateMachineMutation ; 0 rend le comportement normal.
		 * @note Réglage global, non synchronisé : à poser avant les Update, depuis un seul fil. Réservé aux bancs.
		 * @ingroup NKAnima
		 */
		void NkAnimStateMachineSetMutations(uint32 bits) noexcept;
		/**
		 * @brief Les mutations de banc actives.
		 * @return Le champ de bits posé ; 0 par défaut.
		 * @ingroup NKAnima
		 */
		[[nodiscard]] uint32 NkAnimStateMachineMutations() noexcept;

		/**
		 * @brief La machine à états hiérarchique d'animation : des états feuilles (un clip, un arbre de mélange ou
		 * rien) rangés dans des sous-machines, reliés par des transitions à conditions sur des paramètres partagés. Les
		 * poses ne viennent que des feuilles ; une transition vers une sous-machine descend jusqu'à sa feuille
		 * d'entrée, et le fondu se fait entre feuilles, quel que soit leur niveau : local par os quand les deux
		 * feuilles exposent leur pose locale sur le même squelette, matriciel sinon. Les indices d'états sont globaux,
		 * une seule numérotation pour tous les niveaux. Entre transitions applicables, l'ordre de choix est écrit
		 * au-dessus de la classe : la plus haute priorité, puis le niveau le plus englobant, puis l'ordre d'ajout.
		 * @note La définition (états, transitions, paramètres) est séparée de l'exécution (NkRuntime) : une définition
		 * sert N personnages. La machine ne possède ni les clips ni les arbres de mélange. Non synchronisée : une
		 * machine par fil.
		 * @note Explications (ordre de choix, temps dans un état, fichier .nkanimctl) :
		 *       Docs/reference/fr/NKAnima/NkAnimStateMachine.md
		 * @ingroup NKAnima
		 */
		class NkAnimStateMachine {
			public:
				// La racine n'est pas un etat : c'est le conteneur implicite de tout
				// ce qu'on ajoute sans parent. -1 la designe partout ou un parent ou
				// une portee est attendu : la valeur du `from = -1` de l'API plate,
				// qui voulait deja dire « depuis n'importe ou ».
				/**
				 * @brief La racine (-1) : le conteneur implicite de tout état ajouté sans parent ; elle n'est pas un
				 * état.
				 */
				static constexpr int32 NK_ROOT = -1;

				// Profondeur maximale (les etats de la racine sont au niveau 0).
				// Bornee pour que l'etat d'execution (NkRuntime) reste une valeur de
				// taille FIXE, copiable bit a bit : c'est ce qui permet a Unkeny de
				// le ranger dans un composant, donc de le sauvegarder.
				/**
				 * @brief La profondeur maximale des sous-machines (les états de la racine sont au niveau 0), qui garde
				 *        NkRuntime de taille fixe.
				 */
				static constexpr int32 NK_MAX_DEPTH = 8;

				// ── Etats de la racine (API plate, inchangee) ───────────────────
				/**
				 * @brief Ajoute à la racine un état qui joue un clip.
				 * @param name Le nom de l'état.
				 * @param clip Le clip, non possédé ; nullptr : l'état ne pose rien.
				 * @return L'indice global de l'état.
				 */
				int32 AddState(const NkString &name, const NkAnimationClip *clip);
				/**
				 * @brief Ajoute à la racine un état qui joue un arbre de mélange 1D.
				 * @param name Le nom de l'état.
				 * @param tree L'arbre, non possédé.
				 * @return L'indice global de l'état.
				 */
				int32 AddState(const NkString &name, NkBlendTree1D *tree);
				/**
				 * @brief Ajoute à la racine un état qui joue un arbre de mélange 2D.
				 * @param name Le nom de l'état.
				 * @param tree2d L'arbre, non possédé.
				 * @return L'indice global de l'état.
				 */
				int32 AddState(const NkString &name, NkBlendTree2D *tree2d);

				// ── Hierarchie (2026-09-29) ─────────────────────────────────────
				/**
				 * @brief Ajoute une sous-machine (un état composite) sous `parent`.
				 * @param name Le nom de la sous-machine.
				 * @param parent NK_ROOT ou l'indice d'une sous-machine.
				 * @return L'indice global, ou -1 (journalisé) si `parent` n'est pas une sous-machine ou si la
				 * profondeur dépasserait NK_MAX_DEPTH.
				 */
				int32 AddSubMachine(const NkString &name, int32 parent = NK_ROOT);
				/**
				 * @brief Ajoute sous `parent` un état qui joue un clip.
				 * @param parent NK_ROOT ou l'indice d'une sous-machine.
				 * @param name Le nom de l'état.
				 * @param clip Le clip, non possédé ; nullptr : l'état ne pose rien.
				 * @return L'indice global, ou -1 (journalisé) si `parent` n'est pas une sous-machine ou si la
				 * profondeur dépasserait NK_MAX_DEPTH.
				 */
				int32 AddState(int32 parent, const NkString &name, const NkAnimationClip *clip);
				/**
				 * @brief Ajoute sous `parent` un état qui joue un arbre de mélange 1D.
				 * @param parent NK_ROOT ou l'indice d'une sous-machine.
				 * @param name Le nom de l'état.
				 * @param tree L'arbre, non possédé.
				 * @return L'indice global, ou -1 (journalisé) si `parent` n'est pas une sous-machine ou si la
				 * profondeur dépasserait NK_MAX_DEPTH.
				 */
				int32 AddState(int32 parent, const NkString &name, NkBlendTree1D *tree);
				/**
				 * @brief Ajoute sous `parent` un état qui joue un arbre de mélange 2D.
				 * @param parent NK_ROOT ou l'indice d'une sous-machine.
				 * @param name Le nom de l'état.
				 * @param tree2d L'arbre, non possédé.
				 * @return L'indice global, ou -1 (journalisé) si `parent` n'est pas une sous-machine ou si la
				 * profondeur dépasserait NK_MAX_DEPTH.
				 */
				int32 AddState(int32 parent, const NkString &name, NkBlendTree2D *tree2d);
				/**
				 * @brief Ajoute un état sans pose : le consommateur lit son étiquette (SetStateTag).
				 * @param name Le nom de l'état.
				 * @param parent NK_ROOT ou l'indice d'une sous-machine.
				 * @return L'indice global, ou -1 (journalisé) si `parent` n'est pas une sous-machine ou si la
				 * profondeur dépasserait NK_MAX_DEPTH.
				 */
				int32 AddEmptyState(const NkString &name, int32 parent = NK_ROOT);

				/**
				 * @brief Choisit l'état d'entrée d'une sous-machine ou de la racine ; par défaut, c'est son premier
				 * enfant.
				 * @param machine NK_ROOT ou l'indice d'une sous-machine.
				 * @param state Un enfant direct de `machine`.
				 * @return false (journalisé) si `state` n'est pas un enfant direct de `machine`.
				 */
				bool SetEntryState(int32 machine, int32 state);
				/**
				 * @brief L'état d'entrée d'une sous-machine ou de la racine.
				 * @param machine NK_ROOT ou l'indice d'une sous-machine.
				 * @return L'état d'entrée (celui de SetEntryState, sinon le premier enfant), ou -1 si `machine` n'est
				 * pas valide ou n'a aucun enfant.
				 */
				int32 GetEntryState(int32 machine) const;

				/**
				 * @brief Pose l'étiquette libre d'un état (0 par défaut) ; la machine ne la lit pas, elle la rend.
				 * Unkeny y range l'indice du clip de sprite à jouer.
				 * @param state L'indice de l'état ; hors bornes, rien ne change.
				 * @param tag L'étiquette.
				 */
				void SetStateTag(int32 state, int32 tag);
				/**
				 * @brief L'étiquette libre d'un état.
				 * @param state L'indice de l'état.
				 * @return L'étiquette, ou 0 si `state` est hors bornes.
				 */
				int32 GetStateTag(int32 state) const;

				// ── Transitions ─────────────────────────────────────────────────
				// Transition from -> to declenchee quand :
				//   - param bool `paramName` == true (kind BOOL), ou
				//   - param float `paramName` >  threshold (kind NK_CondKind_Float_Greater), ou
				//   - param float `paramName` <  threshold (kind NK_CondKind_Float_Less).
				// from = -1 : depuis N'IMPORTE quel etat (any-state transition).
				//
				// ⚠️ Les trois premieres valeurs sont figees (0, 1, 2) : ce sont
				// celles des appelants existants ET du fichier .nkanim v3. Les
				// ajouts du 2026-09-29 viennent APRES, jamais entre.
				/**
				 * @brief Le genre d'une condition de transition : booléen vrai ou faux, flottant au-dessus ou
				 * au-dessous d'un seuil, déclencheur consommé au tir, temps passé dans l'état source. Les trois
				 * premières valeurs sont figées ; les ajouts viennent après. Time_In_State compte depuis le début du
				 * clip de l'état source, fondu d'entrée compris.
				 */
				enum class NkCondKind : uint8 {
					NK_CondKind_Bool_True, ///< Le booléen est vrai.
					NK_CondKind_Float_Greater, ///< Le flottant dépasse le seuil.
					NK_CondKind_Float_Less, ///< Le flottant est sous le seuil.
					NK_CondKind_Bool_False, ///< param bool == false (absent = false : la condition tient)
					NK_CondKind_Trigger,	///< declencheur pose par SetTrigger, CONSOMME quand la transition tire
					/// @brief NK_CondKind_Time_In_State, // l'etat source est actif depuis au moins `threshold` s
					/// (10/12/2026) Le temps se compte depuis le DEBUT du clip de l'etat source, fondu d'entree
					/// compris,
					/// comme le temps de sortie de Unity : `threshold` 1,4 part quand le clip a joue 1,4 s. Avant, il
					/// se
					/// comptait depuis la FIN du fondu d'entree (1,4 s + le fondu). Contre-epreuve :
					/// NK_AnimStateMachineMutation_Exit_From_Fade_End (NkAnimStateMachineSetMutations).
					NK_CondKind_Time_In_State,
				};
				/**
				 * @brief Ajoute une transition à une seule condition (l'API plate).
				 * @param from L'état source ; -1 : depuis n'importe quel état (any-state de la racine).
				 * @param to L'état cible.
				 * @param paramName Le paramètre testé, déclaré au passage.
				 * @param kind Le genre de condition.
				 * @param threshold Le seuil d'une condition sur flottant, ou le temps de Time_In_State, en secondes.
				 * @param fadeDur La durée du fondu, en secondes.
				 */
				void AddTransition(int32 from, int32 to, const NkString &paramName, NkCondKind kind,
								   float32 threshold = 0.f, float32 fadeDur = 0.25f);

				/**
				 * @brief Ajoute une transition sans condition, à compléter par AddCondition (toutes doivent tenir : ET)
				 * ; sans aucune condition, elle tire dès que son état source est actif. `from` peut être une
				 * sous-machine : la transition tient alors tant que la feuille courante est dedans.
				 * @param from L'état source ; négatif : any-state de la racine, comme dans l'API plate.
				 * @param to L'état cible.
				 * @param fadeDur La durée du fondu, en secondes.
				 * @param priority La priorité ; la plus haute l'emporte.
				 * @return L'indice de la transition.
				 */
				int32 AddTransitionEx(int32 from, int32 to, float32 fadeDur = 0.25f, int32 priority = 0);
				/**
				 * @brief Ajoute une transition « depuis n'importe quel état » de la sous-machine `scope`, applicable
				 * tant que la feuille courante est dans `scope`.
				 * @param scope NK_ROOT (de partout) ou l'indice d'une sous-machine.
				 * @param to L'état cible.
				 * @param fadeDur La durée du fondu, en secondes.
				 * @param priority La priorité ; la plus haute l'emporte.
				 * @return L'indice de la transition, ou -1 si `scope` n'est pas une sous-machine.
				 */
				int32 AddAnyStateTransition(int32 scope, int32 to, float32 fadeDur = 0.25f, int32 priority = 0);
				/**
				 * @brief La courbe du fondu d'une transition (linéaire par défaut), écrite en section 'FADE'.
				 * @param transition L'indice de la transition.
				 * @param curve La courbe.
				 * @return false si `transition` ou `curve` est hors bornes.
				 */
				bool SetTransitionCurve(int32 transition, NkFadeCurve curve);
				/**
				 * @brief La courbe du fondu d'une transition.
				 * @param transition L'indice de la transition.
				 * @return La courbe ; linéaire si `transition` est hors bornes.
				 */
				NkFadeCurve GetTransitionCurve(uint32 transition) const;
				/**
				 * @brief La transition qui mène de `from` à `to` : la première, any-state comprises, sur le chemin de
				 * `from`. Pour un mélangeur.
				 * @param from L'état source.
				 * @param to L'état cible.
				 * @return L'indice de la transition, ou -1.
				 */
				int32 FindTransitionTo(int32 from, int32 to) const;
				/**
				 * @brief Ajoute une condition à une transition ; le paramètre est déclaré au passage, du genre que la
				 * condition implique.
				 * @param transition L'indice rendu par AddTransitionEx ou AddAnyStateTransition.
				 * @param param Le nom du paramètre.
				 * @param kind Le genre de condition.
				 * @param threshold Le seuil d'une condition sur flottant, ou le temps de Time_In_State, en secondes.
				 * @return false si `transition` est hors bornes.
				 */
				bool AddCondition(int32 transition, const NkString &param, NkCondKind kind, float32 threshold = 0.f);

				/**
				 * @brief Le nombre de transitions.
				 * @return Le nombre de transitions, any-state comprises.
				 */
				uint32 GetTransitionCount() const {
					return (uint32)mTransitions.Size();
				}

				// ── Parametres pilotes par le gameplay ──────────────────────────
				/**
				 * @brief Le genre d'un paramètre : booléen, flottant ou déclencheur.
				 * Un même nom peut exister dans plusieurs genres : ce sont des paramètres distincts.
				 */
				enum class NkParamKind : uint8 { NK_ParamKind_Bool, NK_ParamKind_Float, NK_ParamKind_Trigger };

				/**
				 * @brief Pose un paramètre booléen, déclaré au passage.
				 * @param name Le nom du paramètre.
				 * @param v La valeur.
				 */
				void SetBool(const NkString &name, bool v);
				/**
				 * @brief Pose un paramètre flottant, déclaré au passage.
				 * @param name Le nom du paramètre.
				 * @param v La valeur.
				 */
				void SetFloat(const NkString &name, float32 v);
				/**
				 * @brief La valeur d'un paramètre flottant.
				 * @param name Le nom du paramètre.
				 * @return La valeur, ou 0 si le paramètre n'existe pas.
				 */
				float32 GetFloat(const NkString &name) const;
				/**
				 * @brief La valeur d'un paramètre booléen.
				 * @param name Le nom du paramètre.
				 * @return La valeur, ou false si le paramètre n'existe pas.
				 */
				bool GetBool(const NkString &name) const;

				/**
				 * @brief Pose un déclencheur : il reste posé jusqu'à ce qu'une transition le consomme (ou ResetTrigger)
				 * ; posé pendant un fondu, il tirera à la fin du fondu.
				 * @param name Le nom du déclencheur.
				 */
				void SetTrigger(const NkString &name);
				/**
				 * @brief Baisse un déclencheur sans qu'une transition le consomme.
				 * @param name Le nom du déclencheur.
				 */
				void ResetTrigger(const NkString &name);
				/**
				 * @brief Indique si un déclencheur est posé.
				 * @param name Le nom du déclencheur.
				 * @return true s'il est posé ; false s'il est baissé ou n'existe pas.
				 */
				bool GetTrigger(const NkString &name) const;

				/**
				 * @brief Déclare un paramètre, son genre et sa valeur par défaut. Facultatif (Set* et AddCondition
				 * déclarent aussi) : sert à la sauvegarde et à l'inspecteur, qui veulent la liste complète.
				 * @param name Le nom du paramètre.
				 * @param kind Son genre.
				 * @param defaultValue Sa valeur par défaut (0 ou 1 pour un booléen ou un déclencheur).
				 */
				void DeclareParam(const NkString &name, NkParamKind kind, float32 defaultValue = 0.f);
				/**
				 * @brief Le nombre de paramètres, ceux du propriétaire si les paramètres sont partagés.
				 * @return Le nombre de paramètres.
				 */
				uint32 GetParamCount() const;
				/**
				 * @brief Le nom du paramètre `i`.
				 * @param i L'indice du paramètre.
				 * @return Le nom ; une chaîne vide si `i` est hors bornes.
				 */
				const NkString &GetParamName(uint32 i) const;
				/**
				 * @brief Le genre du paramètre `i`.
				 * @param i L'indice du paramètre.
				 * @return Le genre ; flottant si `i` est hors bornes.
				 */
				NkParamKind GetParamKind(uint32 i) const;
				/**
				 * @brief La valeur du paramètre `i` ; un booléen ou un déclencheur vaut 0 ou 1.
				 * @param i L'indice du paramètre.
				 * @return La valeur, ou 0 si `i` est hors bornes.
				 */
				float32 GetParamValue(uint32 i) const;
				/**
				 * @brief Pose la valeur du paramètre `i`.
				 * @param i L'indice du paramètre ; hors bornes, rien ne change.
				 * @param v La valeur (0 ou 1 pour un booléen ou un déclencheur).
				 */
				void SetParamValue(uint32 i, float32 v);
				/**
				 * @brief L'indice du paramètre de nom `name` et de genre `kind`.
				 * @param name Le nom du paramètre.
				 * @param kind Son genre.
				 * @return L'indice, ou -1 s'il n'existe pas.
				 */
				int32 FindParam(const NkString &name, NkParamKind kind) const;
				/**
				 * @brief Ramène toutes les valeurs à leur défaut ; les déclencheurs sont baissés.
				 */
				void ResetParams();

				/**
				 * @brief Partage les paramètres : cette machine lit et écrit désormais ceux de `owner` (couches haut du
				 * corps et locomotion d'un même personnage). Si `owner` partage déjà ceux d'une autre machine, c'est à
				 * cette dernière qu'on se relie. Un déclencheur partagé est consommé par la première machine qui tire
				 * dessus.
				 * @param owner La machine qui tient les paramètres, non possédée ; nullptr pour revenir aux siens.
				 * @return false si le partage créerait un cycle.
				 */
				bool ShareParametersWith(NkAnimStateMachine *owner);

				// ── Etat courant ────────────────────────────────────────────────
				/**
				 * @brief Force un état sans transition (départ, téléportation) ; une sous-machine y entre par son état
				 * d'entrée.
				 * @param idx L'indice de l'état.
				 */
				void ForceState(int32 idx);
				/**
				 * @brief Revient à l'entrée de la racine, sans fondu ; les paramètres sont gardés.
				 */
				void Reset();

				/**
				 * @brief La feuille courante ; pendant un fondu, celle qu'on quitte.
				 * @return Son indice, ou -1 avant le départ de la machine.
				 */
				int32 GetCurrentState() const {
					return mCurrent;
				}

				/**
				 * @brief Le nom de la feuille courante.
				 * @return Le nom, ou une chaîne vide s'il n'y a pas de feuille courante.
				 */
				const NkString &GetCurrentStateName() const;

				/**
				 * @brief La feuille visée pendant un fondu.
				 * @return Son indice, ou -1 hors fondu.
				 */
				int32 GetNextState() const {
					return mNext;
				}

				/**
				 * @brief L'avancement du fondu en cours.
				 * @return De 0 à 1 ; 0 hors fondu.
				 */
				float32 GetFadeWeight() const;
				/**
				 * @brief Indique si `state` est la feuille courante ou l'un de ses ancêtres.
				 * @param state Une feuille ou une sous-machine.
				 * @return true si `state` est sur le chemin actif.
				 */
				bool IsInState(int32 state) const;
				/**
				 * @brief Le chemin actif : les noms de la racine à la feuille, séparés par « / » (par exemple «
				 * Sol/marche »).
				 * @return Le chemin.
				 */
				NkString GetCurrentPath() const;
				/**
				 * @brief Le temps passé dans `state` s'il est actif, depuis le début de son clip, fondu d'entrée
				 * compris (avant le 10/12/2026 : depuis la fin du fondu d'entrée).
				 * @param state Une feuille ou une sous-machine.
				 * @return Le temps, en secondes, ou -1 si `state` n'est pas actif.
				 */
				float32 GetTimeInState(int32 state) const;

				// ── Lecture de la structure (inspecteur, sauvegarde) ────────────
				/**
				 * @brief Le nombre d'états.
				 * @return Le nombre d'états, sous-machines comprises.
				 */
				int32 GetStateCount() const {
					return (int32)mStates.Size();
				}

				/**
				 * @brief Le nom d'un état.
				 * @param state L'indice de l'état.
				 * @return Le nom ; une chaîne vide si `state` est hors bornes.
				 */
				const NkString &GetStateName(int32 state) const;
				/**
				 * @brief Le parent d'un état.
				 * @param state L'indice de l'état.
				 * @return L'indice de la sous-machine parente ; NK_ROOT pour un état de la racine ou hors bornes.
				 */
				int32 GetStateParent(int32 state) const;
				/**
				 * @brief La profondeur d'un état.
				 * @param state L'indice de l'état.
				 * @return Le niveau, 0 à la racine ; -1 si `state` est hors bornes.
				 */
				int32 GetStateDepth(int32 state) const;
				/**
				 * @brief Indique si un état est une sous-machine.
				 * @param state L'indice de l'état.
				 * @return true si c'est une sous-machine ; false pour une feuille ou hors bornes.
				 */
				bool IsSubMachine(int32 state) const;
				/**
				 * @brief L'état désigné par son nom (« marche ») ou par son chemin (« Sol/marche »).
				 * @param nameOrPath Le nom ou le chemin.
				 * @return L'indice de l'état, ou -1 s'il est absent.
				 */
				int32 FindState(const NkString &nameOrPath) const;

				// ── Lecture complete, pour un EDITEUR (2026-10-01, page Animateur) ──
				// Ce qu'il faut pour redessiner la machine en graphe sans rien perdre :
				// la reference d'un etat, chaque transition et chacune de ses
				// conditions, le defaut d'un parametre. Lecture seule : l'editeur
				// RECONSTRUIT une machine neuve par les Add* quand on enregistre.
				// Genre de reference : 0 vide, 1 clip, 2 arbre 1D, 3 arbre 2D.
				/**
				 * @brief Le genre de référence d'un état : 0 vide, 1 clip, 2 arbre 1D, 3 arbre 2D.
				 * @param state L'indice de l'état.
				 * @return Le genre ; 0 si `state` est hors bornes.
				 */
				uint8 GetStateRefKind(int32 state) const;
				/**
				 * @brief Le nom du clip ou de l'arbre qu'un état désigne, gardé pour la sauvegarde.
				 * @param state L'indice de l'état.
				 * @return Le nom ; une chaîne vide si `state` est hors bornes.
				 */
				const NkString &GetStateRef(int32 state) const;
				/**
				 * @brief Fait d'un état un état-clip désigné par son nom (genre 1), le clip résolu ou non : ce qu'écrit
				 * un éditeur qui n'a pas le clip en mémoire.
				 * @param state Une feuille ; une sous-machine ou un indice hors bornes est ignoré.
				 * @param clipName Le nom du clip.
				 * @param clip Le clip résolu, non possédé ; nullptr : l'état ne pose rien, comme un clip non résolu.
				 */
				void SetStateClipRef(int32 state, const NkString &clipName, const NkAnimationClip *clip = nullptr);
				/**
				 * @brief L'état joue un arbre de mélange désigné par son nom (un NkBlendSpaceDef du contrôleur,
				 *        Blend/NkAnimMix.h), sans pointeur : le mélangeur le résout.
				 * @param state Une feuille ; une sous-machine ou un indice hors bornes est ignoré.
				 * @param spaceName Le nom de l'arbre.
				 * @param dims 1 (arbre 1D, genre 2) ou 2 (arbre 2D, genre 3).
				 */
				void SetStateBlendRef(int32 state, const NkString &spaceName, uint8 dims = 1);
				/**
				 * @brief L'état source d'une transition.
				 * @param t L'indice de la transition.
				 * @return L'état source, ou -1 si `t` est hors bornes.
				 */
				int32 GetTransitionFrom(uint32 t) const;
				/**
				 * @brief L'état cible d'une transition.
				 * @param t L'indice de la transition.
				 * @return L'état cible, ou -1 si `t` est hors bornes.
				 */
				int32 GetTransitionTo(uint32 t) const;
				/**
				 * @brief Indique si une transition part « de n'importe quel état ».
				 * @param t L'indice de la transition.
				 * @return true pour une any-state ; false sinon ou hors bornes.
				 */
				bool IsAnyStateTransition(uint32 t) const;
				/**
				 * @brief La portée d'une transition any-state.
				 * @param t L'indice de la transition.
				 * @return NK_ROOT ou l'indice de la sous-machine ; NK_ROOT si `t` est hors bornes.
				 */
				int32 GetTransitionScope(uint32 t) const;
				/**
				 * @brief La durée du fondu d'une transition.
				 * @param t L'indice de la transition.
				 * @return La durée, en secondes ; 0 si `t` est hors bornes.
				 */
				float32 GetTransitionFade(uint32 t) const;
				/**
				 * @brief La priorité d'une transition.
				 * @param t L'indice de la transition.
				 * @return La priorité ; 0 si `t` est hors bornes.
				 */
				int32 GetTransitionPriority(uint32 t) const;
				/**
				 * @brief Le nombre de conditions d'une transition.
				 * @param t L'indice de la transition.
				 * @return Le nombre de conditions ; 0 si `t` est hors bornes.
				 */
				uint32 GetConditionCount(uint32 t) const;
				/**
				 * @brief La condition `k` de la transition `t`.
				 * @param t L'indice de la transition.
				 * @param k L'indice de la condition.
				 * @param param Reçoit le nom du paramètre.
				 * @param kind Reçoit le genre de condition.
				 * @param threshold Reçoit le seuil.
				 * @return false si `t` ou `k` est hors bornes ; les sorties ne sont alors pas écrites.
				 */
				bool GetCondition(uint32 t, uint32 k, NkString &param, NkCondKind &kind, float32 &threshold) const;
				/**
				 * @brief La valeur par défaut du paramètre `i`.
				 * @param i L'indice du paramètre.
				 * @return La valeur par défaut ; 0 si `i` est hors bornes.
				 */
				float32 GetParamDefault(uint32 i) const;

				// ── Disposition dans l'EDITEUR (2026-10-01) ─────────────────────
				// La place de chaque etat dans le graphe, et celle des deux pseudo-
				// noeuds d'un niveau (« Entree », « N'importe quel etat »). La machine
				// ne les lit pas ; elle les GARDE et les ecrit dans une section a part
				// ('GRPH') du .nkanimctl, sautee par un lecteur qui ne la connait pas.
				// Une machine sans disposition s'ecrit octet pour octet comme avant.
				/**
				 * @brief Pose la place d'un état dans le graphe de l'éditeur ; la machine la garde et l'écrit, sans la
				 * lire.
				 * @param state L'indice de l'état.
				 * @param x L'abscisse, dans l'unité de l'éditeur.
				 * @param y L'ordonnée, dans l'unité de l'éditeur.
				 */
				void SetStatePosition(int32 state, float32 x, float32 y);
				/**
				 * @brief La place d'un état dans le graphe de l'éditeur.
				 * @param state L'indice de l'état.
				 * @param x Reçoit l'abscisse.
				 * @param y Reçoit l'ordonnée.
				 * @return false si l'état n'a pas de place posée ou si `state` est hors bornes.
				 */
				bool GetStatePosition(int32 state, float32 &x, float32 &y) const;
				/**
				 * @brief Pose la place d'un pseudo-nœud d'un niveau dans le graphe : « Entrée » ou « N'importe quel
				 * état ».
				 * @param machine NK_ROOT ou une sous-machine ; sinon, rien ne change.
				 * @param pseudo 0 : Entrée ; 1 : N'importe quel état.
				 * @param x L'abscisse, dans l'unité de l'éditeur.
				 * @param y L'ordonnée, dans l'unité de l'éditeur.
				 */
				void SetPseudoPosition(int32 machine, int32 pseudo, float32 x, float32 y);
				/**
				 * @brief La place d'un pseudo-nœud d'un niveau dans le graphe.
				 * @param machine NK_ROOT ou une sous-machine.
				 * @param pseudo 0 : Entrée ; 1 : N'importe quel état.
				 * @param x Reçoit l'abscisse.
				 * @param y Reçoit l'ordonnée.
				 * @return false si ce pseudo-nœud n'a pas de place posée.
				 */
				bool GetPseudoPosition(int32 machine, int32 pseudo, float32 &x, float32 &y) const;

				/**
				 * @brief La contrainte de torsion du squelette (nullptr : aucune), appliquée à la fin d'Update, après
				 * l'état, le fondu et la FK, par le même chemin que NkAnimationPlayer.
				 * @param twist La contrainte, non possédée ; nullptr pour aucune.
				 */
				void SetTwist(const NkTwistConstraint *twist) {
					mTwist = twist;
				}

				/**
				 * @brief La contrainte de torsion posée par SetTwist.
				 * @return La contrainte, ou nullptr.
				 */
				const NkTwistConstraint *GetTwist() const {
					return mTwist;
				}

			private:
				const NkTwistConstraint *mTwist = nullptr; ///< (08/12/2026) la torsion du squelette, non possedee

			public:
				/**
				 * @brief Avance la machine : teste les transitions (hors fondu), évalue la feuille courante, avance le
				 * fondu et applique la torsion.
				 * @param dt Le pas de temps, en secondes.
				 */
				void Update(float32 dt);

				/**
				 * @brief La pose finale du dernier Update, à soumettre au rendu.
				 * @return Une référence valable tant que la machine vit.
				 */
				const NkAnimationState &GetState() const {
					return mState;
				}

				/**
				 * @brief La fonction d'événement de transition : appelée au déclenchement (`finished` faux) puis à la
				 * fin du fondu (`finished` vrai), avec les noms des feuilles. Sert au jeu : sons de pas, verrous
				 * d'entrée pendant une action.
				 */
				using TransitionFn = NkFunction<void(const NkString &from, const NkString &to, bool finished)>;

				/**
				 * @brief Pose la fonction d'événement de transition.
				 * @param fn La fonction, copiée ; vide pour aucune.
				 */
				void SetTransitionCallback(TransitionFn fn) {
					mTransitionCb = fn;
				}

				// ── Etat d'EXECUTION, separe de la DEFINITION ───────────────────
				// Tout ce qui change pendant Update, et rien d'autre : une valeur de
				// taille fixe, copiable bit a bit. Sert a sauvegarder une partie, et
				// a faire tourner UNE definition pour N personnages (Unkeny : un
				// modele partage, l'etat de chacun dans son composant).
				// ⚠️ Les parametres n'y sont PAS (le consommateur les tient), ni
				// l'horloge interne des blend trees, qui appartiennent a l'appelant.
				/**
				 * @brief L'état d'exécution de la machine : tout ce qui change pendant Update, et rien d'autre, dans
				 * une valeur de taille fixe copiable bit à bit. Sert à sauvegarder une partie et à faire tourner une
				 * définition pour N personnages. Les paramètres n'y sont pas, ni l'horloge des arbres de mélange.
				 */
				struct NkRuntime {
						int32 current = -1; ///< -1 = pas encore demarree : entrera par la racine
						int32 next = -1; ///< État vers lequel on fond (-1 : aucun fondu en cours).
						float32 fadeT = 0.f; ///< Temps écoulé du fondu, en secondes.
						float32 fadeDur = 0.f; ///< Durée du fondu, en secondes.
						float32 clock = 0.f; ///< Horloge de la machine, en secondes.
						float32 currentTime = 0.f; ///< temps local du clip de la feuille courante
						float32 nextTime = 0.f; ///< Temps local du clip de l'état suivant.
						float32 enteredAt[NK_MAX_DEPTH] = {}; ///< horloge a l'entree de l'etat actif de chaque niveau
				};

				/**
				 * @brief Copie l'état d'exécution.
				 * @return Une valeur indépendante de la machine.
				 */
				NkRuntime GetRuntime() const;
				/**
				 * @brief Rétablit un état d'exécution ; un indice hors bornes (définition changée depuis) fait repartir
				 * la machine de son entrée.
				 * @param rt L'état d'exécution, copié.
				 */
				void SetRuntime(const NkRuntime &rt);

				// ── Sauvegarde .nkanimctl (2026-09-30) ──────────────────────────
				// La machine a SON format et SON extension, `.nkanimctl` (« controleur
				// d'animation », decision de Rihen du 30/09 : un clip et une machine
				// ne se deposent pas au meme endroit avec le meme effet). Le fichier
				// se reconnait a son magic 'NKAC' ; l'appelant le NOMME en .nkanimctl
				// (NkAssetExtensionFor(NkAssetType::NK_AssetType_Animation_Controller), dans
				// NKSerialization : NKAnima ne tire pas ce module).
				// Contenu, section 'HFSM' : etats, hierarchie, entrees, etiquettes,
				// parametres et leurs defauts, transitions et conditions. Les clips et
				// blend trees sont designes par leur NOM : `resolver` les retrouve au
				// chargement (un nom non resolu laisse l'etat vide, et le dit).
				// LoadBinary relit AUSSI le .nkanim v3 du 29/09 (meme contenu, ancien
				// emballage) ; il refuse proprement un .nkanim v1/v2, qui est un clip.
				/**
				 * @brief Les fonctions qui retrouvent par leur nom les clips et les arbres de mélange au chargement ;
				 * un nom non résolu laisse l'état vide, et le journal le dit.
				 */
				struct NkResolver {
						/// @brief Retrouve un clip par son nom ; nullptr s'il est inconnu.
						NkFunction<const NkAnimationClip *(const NkString &)> clip;
						/// @brief Retrouve un arbre de mélange 1D par son nom ; nullptr s'il est inconnu.
						NkFunction<NkBlendTree1D *(const NkString &)> tree1D;
						/// @brief Retrouve un arbre de mélange 2D par son nom ; nullptr s'il est inconnu.
						NkFunction<NkBlendTree2D *(const NkString &)> tree2D;
				};

				/**
				 * @brief Écrit la définition de la machine au format .nkanimctl (magic 'NKAC'), sans l'état
				 * d'exécution.
				 * @param path Le chemin du fichier ; l'appelant le nomme en .nkanimctl.
				 * @return false (journalisé) si le fichier n'a pas pu être écrit.
				 */
				bool SaveBinary(const NkString &path) const;
				/**
				 * @brief Lit une machine .nkanimctl (ou un .nkanim v3 de même contenu) et remplace la définition.
				 * @param path Le chemin du fichier.
				 * @param resolver Retrouve les clips et les arbres nommés.
				 * @return false (journalisé) si le fichier est absent, vide ou illisible ; un .nkanim v1 ou v2, qui est
				 * un clip, est refusé.
				 */
				bool LoadBinary(const NkString &path, const NkResolver &resolver = NkResolver());
				/**
				 * @brief Écrit la définition de la machine en mémoire, au même format que SaveBinary.
				 * @param out Reçoit les octets ; son contenu précédent est remplacé.
				 */
				void SaveToBytes(NkVector<nk_uint8> &out) const;
				/**
				 * @brief Lit une définition depuis la mémoire, au même format que LoadBinary.
				 * @param data Les octets, non possédés.
				 * @param size Leur nombre.
				 * @param resolver Retrouve les clips et les arbres nommés.
				 * @return false (journalisé) si rien n'est à lire ou si le contenu est illisible.
				 */
				bool LoadFromBytes(const nk_uint8 *data, usize size, const NkResolver &resolver = NkResolver());

			private:
				struct State {
						NkString name;
						const NkAnimationClip *clip = nullptr;
						NkBlendTree1D *tree = nullptr;	 // possede par l'appelant
						NkBlendTree2D *tree2d = nullptr; // possede par l'appelant
						float32 time = 0.f;				 // temps local (clips)
						// Hierarchie (2026-09-29).
						int32 parent = NK_ROOT;
						int32 depth = 0;
						int32 entry = -1; // sous-machine : etat d'entree explicite (-1 = premier enfant)
						int32 tag = 0;
						bool composite = false;
						uint8 refKind = 0; // 0 vide, 1 clip, 2 arbre 1D, 3 arbre 2D (sauvegarde)
						NkString ref;	   // nom du clip / de l'arbre, garde pour la sauvegarde
						// Disposition dans l'editeur (2026-10-01) : lue et ecrite, jamais interpretee.
						float32 edX = 0.f, edY = 0.f;
						bool edPlaced = false;
				};

				// Les pseudo-noeuds d'un niveau dans l'editeur (2026-10-01).
				struct Pseudo {
						int32 machine = NK_ROOT;
						float32 x[2] = {0.f, 0.f};
						float32 y[2] = {0.f, 0.f};
						bool placed[2] = {false, false};
				};

				struct Condition {
						NkString param;
						NkCondKind kind = NkCondKind::NK_CondKind_Bool_True;
						float32 threshold = 0.f;
				};

				struct Transition {
						int32 from = -1;
						int32 to = -1;
						bool any = false;	   // « depuis n'importe ou » dans `scope`
						int32 scope = NK_ROOT; // portee d'une any-state
						NkVector<Condition> conds;
						float32 fadeDur = 0.25f;
						int32 priority = 0;
						NkFadeCurve curve = NkFadeCurve::NK_FadeCurve_Linear; ///< (01/10 soir)
				};

				struct Param {
						NkString name;
						NkParamKind kind = NkParamKind::NK_ParamKind_Float;
						float32 value = 0.f;
						float32 defaultValue = 0.f;
				};

				// Evalue l'etat : avance son horloge, remplit `out` (bones finaux +
				// morphs). Si l'etat expose une pose BONE-LOCALE (clip skeletalLocal
				// ou blend tree), `outLocal` la recoit et `outSkel` pointe le clip
				// squelette : sinon outLocal reste vide (fallback matriciel).
				void EvalState(int32 idx, float32 dt, NkAnimationState &out, NkVector<NkMat4f> &outLocal,
							   const NkAnimationClip *&outSkel);
				bool CondTrue(const Condition &c, int32 source) const;

				int32 AddStateImpl(int32 parent, const NkString &name, bool composite);
				bool ValidParent(int32 parent) const;
				int32 EntryOf(int32 machine) const;
				int32 ResolveLeaf(int32 state) const;
				// Remplit path[0..n-1] (niveau 0 -> feuille) ; rend n.
				int32 BuildPath(int32 leaf, int32 *path) const;
				// Note l'entree dans les niveaux ou `to` quitte le chemin de `from`.
				// void MarkEntered(int32 from, int32 to);
				// (10/12/2026) `depuis` : les secondes que `to` a DEJA jouees (son fondu d'entree) ; l'entree est datee
				// d'autant plus tot, pour que NK_CondKind_Time_In_State compte depuis le debut du clip.
				void MarkEntered(int32 from, int32 to, float32 since = 0.f);
				void EnsureStarted();
				int32 PickTransition() const;

				NkVector<Param> &Params();
				const NkVector<Param> &Params() const;
				Param *FindParamPtr(const NkString &name, NkParamKind kind);
				const Param *FindParamPtr(const NkString &name, NkParamKind kind) const;
				Param &DeclareParamRef(const NkString &name, NkParamKind kind);

				NkVector<State> mStates;
				NkVector<Transition> mTransitions;
				NkVector<Param> mParams;
				NkVector<Pseudo> mPseudos;				   // disposition des pseudo-noeuds (editeur)
				NkAnimStateMachine *mParamOwner = nullptr; // non nul : parametres partages (ShareParametersWith)
				int32 mRootEntry = -1;
				int32 mCurrent = -1;
				int32 mNext = -1;	  // etat cible pendant un fondu (-1 = aucun)
				float32 mFadeT = 0.f; // temps restant du fondu
				float32 mFadeDur = 0.f;
				NkFadeCurve mFadeCurve = NkFadeCurve::NK_FadeCurve_Linear; ///< celle du fondu en cours
				float32 mClock = 0.f;
				float32 mEnteredAt[NK_MAX_DEPTH] = {};
				bool mStarted = false; // faux tant qu'aucun Update / ForceState n'a fixe l'etat
				NkAnimationState mState;
				NkAnimationState mNextState;
				NkVector<NkMat4f> mLocalA, mLocalB; // poses locales pour crossfade bone-local
				TransitionFn mTransitionCb;
		};

		/**
		 * @brief Mélange deux matrices locales d'os par translation, rotation et échelle : décomposition, interpolation
		 *        linéaire de T et S, NLerp de la rotation par le chemin court.
		 * Partagé par le lecteur (interpolation des clés), NkBlendTree1D (mélange entre clips) et la machine à états.
		 * @param A La matrice à a = 0.
		 * @param B La matrice à a = 1.
		 * @param a La part de B, de 0 à 1.
		 * @return La matrice mélangée.
		 * @ingroup NKAnima
		 */
		NkMat4f NkBlendLocalTRS(const NkMat4f &A, const NkMat4f &B, float32 a);

	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMATION_NKANIMATION_H__
