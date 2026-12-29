#pragma once

#ifndef __NKENTSEU_NKANIMA_NKRIGDOCUMENT_H__
#define __NKENTSEU_NKANIMA_NKRIGDOCUMENT_H__
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// Rig/ — le rig 3D : armature editable (tete/queue/roulis), rig automatique, document du rig.
// -----------------------------------------------------------------------------
// FICHIER: NKAnima/Rig/NkRigDocument.h
// DESCRIPTION: LE DOCUMENT DU RIG : un maillage, son armature, ses poids, ses
//   formes, les reperes du rig automatique et ses controles -- et UNE pile
//   d'annulation pour tout ce qu'on y fait.
//
//   Chaque operation (editer un os, peindre un trait, placer un repere, creer
//   une forme, faire le rig automatique...) prend une PHOTO des parties qu'elle
//   touche AVANT d'agir. Annuler rend la photo ; refaire rend l'etat d'apres.
//   C'est ce que l'interface (Ctrl+Z) et l'IA (« chaque action passe par
//   l'annulation ») appellent : aucun des deux n'ecrit de code d'annulation.
//
//   Un trait de pinceau est UNE entree (BeginStroke ... EndStroke), un curseur
//   qu'on glisse aussi (les valeurs successives d'une meme forme fusionnent).
//
// Aucune interface ici : le document se teste sans fenetre (NKAnima_Tests).
// -----------------------------------------------------------------------------

/**
 * @file NkRigDocument.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le document du rig : un maillage, son armature, ses poids, ses formes, les repères du rig automatique et ses
 *        contrôles, avec une seule pile d'annulation pour tout.
 * @ingroup NKAnima
 */

#include "NKAnima/Morph/NkShapeKeys.h"
#include "NKAnima/Rig/NkArmature.h"
#include "NKAnima/Rig/NkAutoRig.h"
#include "NKAnima/Skin/NkSkinMesh.h"
#include "NKAnima/Skin/NkSkinWeights.h"

namespace nkentseu {
	namespace anim {

		/**
		 * @brief Les PARTIES d'un document (ce qu'une photo d'annulation garde).
		 */
		enum NkRigPart : uint32 {
			NK_RigPart_Armature = 1u,
			NK_RigPart_Weights = 2u,
			NK_RigPart_Shapes = 4u,
			NK_RigPart_Landmarks = 8u,
			NK_RigPart_Controls = 16u,
			NK_RigPart_All = 31u,
			/// (27/12/2026, rig du visage) Les VALEURS des formes seules (pas leurs sommets) : la photo d'un glisser de
			/// poignee du visage. Avec ~100 formes de 33 306 sommets, une photo « Formes » pese ~40 Mo ; celle-ci 400
			/// octets. Rendre une photo de valeurs touche NK_RigPart_Shapes (les sommets affiches changent).
			NK_RigPart_Values = 32u,
		};

		/**
		 * @brief Le document du rig, et sa pile d'annulation.
		 * Chaque opération prend une photo des parties qu'elle touche avant d'agir ; annuler rend la photo, refaire
		 * rend l'état d'après. L'interface (Ctrl+Z) et l'IA appellent ces opérations : aucune n'écrit de code
		 * d'annulation. Un trait de pinceau est une seule entrée (BeginStroke à EndStroke), un curseur qu'on glisse
		 * aussi. Sans interface ; utilisé depuis un seul fil.
		 * @ingroup NKAnima
		 */
		class NkRigDocument {
			public:
				NkSkinMesh mesh; ///< la topologie ne change pas : elle n'entre pas dans les photos
				NkArmature armature;
				NkSkinWeights weights;
				NkShapeKeySet shapes;
				NkVector<NkRigLandmark> landmarks;
				NkRigTemplate rigTemplate = NkRigTemplate::NK_RigTemplate_Humanoid;
				/// (08/12/2026, D8) poids par la chaleur : visibilite vers la partie de l'os qui
				/// est DANS le volume (NkAutoWeightOptions::innerVisibility). Faux par defaut : la chaleur d'avant.
				bool weightInnerVisibility = false;
				/// (08/12/2026, D8) reperes : la profondeur de l'epaule au milieu du corps
				/// (NkAutoRigOptions::landmarksInsideVolume). Faux par defaut : les reperes d'avant.
				bool landmarksInsideVolume = false;
				NkVector<NkRigControl> controls;
				/// La SYMETRIE X des gestes (os, reperes, peinture, sculpture).
				bool symmetry = true;

				/// Change a chaque modification (l'interface resynchronise le GPU).
				uint32 revision = 0;
				/// Les parties touchees depuis le dernier `TakeChanges` (masque NkRigPart).
				uint32 changes = 0;

				/**
				 * @brief Les parties touchées depuis le dernier appel, puis remise à zéro.
				 * @return Un masque de NkRigPart.
				 */
				uint32 TakeChanges() {
					const uint32 c = changes;
					changes = 0;
					return c;
				}

				// ── Le maillage ─────────────────────────────────────────────────
				/**
				 * @brief Pose le maillage : topologie, miroir, normales, base des formes, poids redimensionnés. Vide
				 *        l'historique.
				 * @param pos Les positions de repos, dans l'espace du modèle (copiées).
				 * @param n Le nombre de sommets.
				 * @param idx Les indices des triangles (copiés).
				 * @param nIdx Le nombre d'indices.
				 */
				void SetMesh(const math::NkVec3f *pos, uint32 n, const uint32 *idx, uint32 nIdx);

				// ── L'annulation ────────────────────────────────────────────────
				/**
				 * @brief Prend la photo des parties avant une opération.
				 * @param label Le nom de l'opération, montré par l'interface (copié).
				 * @param parts Les parties gardées (masque de NkRigPart).
				 * @param fusion 0 pour une nouvelle entrée ; une clé non nulle, répétée juste après la même, reste dans
				 * la même entrée (un curseur).
				 */
				void Begin(const char *label, uint32 parts, uint32 fusion = 0);
				/**
				 * @brief L'operation n'a rien change : la photo est retiree.
				 */
				void Cancel();
				/**
				 * @brief Marque des parties modifiées (revision, changes). Les opérations l'appellent ; à appeler après
				 * une modification directe des champs.
				 * @param parts Les parties modifiées (masque de NkRigPart).
				 */
				void Touch(uint32 parts);

				/**
				 * @brief Une opération peut-elle être annulée ?
				 * @return true si la pile d'annulation n'est pas vide.
				 */
				bool CanUndo() const {
					return !mUndo.Empty();
				}

				/**
				 * @brief Une opération peut-elle être rétablie ?
				 * @return true si la pile de rétablissement n'est pas vide.
				 */
				bool CanRedo() const {
					return !mRedo.Empty();
				}

				/**
				 * @brief Annule la dernière opération.
				 * @return false si rien n'est à annuler ou si un trait est en cours.
				 */
				bool Undo();
				/**
				 * @brief Rétablit la dernière opération annulée.
				 * @return false si rien n'est à rétablir ou si un trait est en cours.
				 */
				bool Redo();
				/**
				 * @brief Le nom de la prochaine opération à annuler.
				 * @return Le nom, possédé par le document ; "" sans opération.
				 */
				const char *UndoLabel() const;
				/**
				 * @brief Le nom de la prochaine opération à rétablir.
				 * @return Le nom, possédé par le document ; "" sans opération.
				 */
				const char *RedoLabel() const;

				/**
				 * @brief La profondeur de la pile d'annulation.
				 * @return Le nombre d'opérations annulables.
				 */
				uint32 UndoDepth() const {
					return (uint32)mUndo.Size();
				}

				/**
				 * @brief Vide l'historique (annuler et rétablir).
				 */
				void ClearHistory() {
					mUndo.Clear();
					mRedo.Clear();
					mFusion = 0;
				}

				// ── Le mode Edition (os) ────────────────────────────────────────
				/**
				 * @brief Ajoute un os ; annulable.
				 * @param name Le nom voulu, rendu unique.
				 * @param head La tête, dans l'espace du modèle.
				 * @param tail La queue.
				 * @param parent L'indice du parent ; -1 pour une racine.
				 * @param connected true : la tête est collée à la queue du parent.
				 * @param fusion Une clé non nulle : le geste qui suit (la queue qui suit la souris, même clé) reste
				 * dans la même entrée.
				 * @return L'indice du nouvel os.
				 */
				int32 AddBone(const char *name, const math::NkVec3f &head, const math::NkVec3f &tail, int32 parent,
							  bool connected, uint32 fusion = 0);
				/**
				 * @brief Ajoute un enfant connecté qui part de la queue d'un os ; annulable.
				 * @param i L'indice de l'os parent.
				 * @param tail La queue du nouvel os.
				 * @param fusion La clé de fusion (0 : nouvelle entrée).
				 * @return L'indice du nouvel os, ou -1.
				 */
				int32 ExtrudeBone(uint32 i, const math::NkVec3f &tail, uint32 fusion = 0);
				/**
				 * @brief Coupe un os en `cuts + 1` os connectés ; annulable.
				 * @param i L'indice de l'os.
				 * @param cuts Le nombre de coupes, de 1 à 64.
				 * @return false si l'opération est refusée.
				 */
				bool SubdivideBone(uint32 i, uint32 cuts);
				/**
				 * @brief Supprime un os : ses poids passent à son parent ; annulable.
				 * @param i L'indice de l'os.
				 * @return false hors bornes.
				 */
				bool DeleteBone(uint32 i);
				/**
				 * @brief Déplace la tête d'un os ; avec la symétrie, le miroir suit ; annulable.
				 * @param i L'indice de l'os.
				 * @param p La nouvelle tête, dans l'espace du modèle.
				 * @param fusion La clé de fusion (0 : nouvelle entrée).
				 */
				void MoveHead(uint32 i, const math::NkVec3f &p, uint32 fusion = 0);
				/**
				 * @brief Déplace la queue d'un os ; avec la symétrie, le miroir suit ; annulable.
				 * @param i L'indice de l'os.
				 * @param p La nouvelle queue, dans l'espace du modèle.
				 * @param fusion La clé de fusion (0 : nouvelle entrée).
				 */
				void MoveTail(uint32 i, const math::NkVec3f &p, uint32 fusion = 0);
				/**
				 * @brief Déplace l'os entier ; avec la symétrie, le miroir suit ; annulable.
				 * @param i L'indice de l'os.
				 * @param d Le déplacement, dans l'espace du modèle.
				 * @param fusion La clé de fusion (0 : nouvelle entrée).
				 */
				void TranslateBone(uint32 i, const math::NkVec3f &d, uint32 fusion = 0);
				/**
				 * @brief Règle le roulis d'un os ; annulable.
				 * @param i L'indice de l'os.
				 * @param radians Le roulis, en radians.
				 * @param fusion La clé de fusion (0 : nouvelle entrée).
				 */
				void SetRoll(uint32 i, float32 radians, uint32 fusion = 0);
				/**
				 * @brief Change le parent d'un os ; refuse un cycle ; annulable.
				 * @param i L'indice de l'os.
				 * @param parent L'indice du nouveau parent, ou -1.
				 * @param connected true : la tête saute à la queue du parent.
				 * @return false si l'opération est refusée.
				 */
				bool SetParent(uint32 i, int32 parent, bool connected);
				/**
				 * @brief Renomme un os ; annulable.
				 * @param i L'indice de l'os.
				 * @param name Le nom voulu, rendu unique.
				 * @return Le nom posé ; vide hors bornes.
				 */
				NkString RenameBone(uint32 i, const char *name);
				/**
				 * @brief Dit si un os déforme la peau ; annulable.
				 * @param i L'indice de l'os ; hors bornes ou sans changement, rien n'est fait.
				 * @param deform true pour un os déformant.
				 */
				void SetDeform(uint32 i, bool deform);
				/**
				 * @brief Crée ou met à jour le miroir d'un os et de ses descendants de côté ; annulable.
				 * @param i L'indice de l'os.
				 * @return L'indice du miroir ; -1 pour un os du centre.
				 */
				int32 SymmetrizeBone(uint32 i);
				/**
				 * @brief Tous les os d'un côté vers l'autre ; annulable.
				 * @return Le nombre de miroirs.
				 */
				uint32 SymmetrizeAll();
				/**
				 * @brief L'os miroir d'un os, par le nom.
				 * @param i L'indice de l'os.
				 * @return L'indice du miroir, ou -1.
				 */
				int32 MirrorBone(uint32 i) const;

				// ── Le rig automatique ──────────────────────────────────────────
				/**
				 * @brief Détecte les repères du rig automatique sur le maillage ; annulable.
				 * @param t Le gabarit.
				 * @param report Optionnel (nullptr) : reçoit le compte rendu.
				 * @return false si la détection échoue.
				 */
				bool DetectLandmarks(NkRigTemplate t, NkAutoRigReport *report = nullptr);
				/**
				 * @brief Déplace un repère (avec la symétrie, son miroir suit) ; annulable.
				 * @param id L'id du repère.
				 * @param p La nouvelle position, dans l'espace du modèle.
				 * @param fusion La clé de fusion (0 : nouvelle entrée).
				 * @return false si l'id n'existe pas.
				 */
				bool MoveLandmark(const char *id, const math::NkVec3f &p, uint32 fusion = 0);
				/**
				 * @brief Construit l'armature et les contrôles depuis les repères, et les poids si demandé : une seule
				 * entrée d'annulation pour le tout.
				 * @param t Le gabarit.
				 * @param autoWeights true pour calculer aussi les poids.
				 * @param method La méthode des poids automatiques.
				 * @param report Optionnel (nullptr) : reçoit le compte rendu des poids.
				 * @return false si la construction échoue.
				 */
				bool BuildRig(NkRigTemplate t, bool autoWeights, NkAutoWeightMethod method,
							  NkAutoWeightReport *report = nullptr);
				/**
				 * @brief L'armature depuis des joints existants (un glTF déjà riggé), sans annulation.
				 * @param world Le repère monde de chaque joint.
				 * @param parent Le parent de chaque joint.
				 * @param names Le nom de chaque joint.
				 * @param n Le nombre de joints.
				 */
				void ImportJoints(const math::NkMat4f *world, const int32 *parent, const NkString *names, uint32 n);
				/**
				 * @brief Les contrôles du gabarit sur l'armature telle qu'elle est, par les noms du gabarit : un rig
				 * importé puis renommé reçoit ses IK ; annulable.
				 * @param t Le gabarit.
				 * @return Le nombre de contrôles ; 0 si aucun nom n'est reconnu (rien n'est fait).
				 */
				uint32 GenerateControls(NkRigTemplate t);

				// ── La peau ──────────────────────────────────────────────────────
				/**
				 * @brief Calcule les poids automatiques ; annulable.
				 * @param method La méthode.
				 * @param report Optionnel (nullptr) : reçoit le compte rendu.
				 * @return false si le calcul échoue (rien ne change).
				 */
				bool AutoWeights(NkAutoWeightMethod method, NkAutoWeightReport *report = nullptr);
				/**
				 * @brief Ouvre un trait de pinceau : une seule entrée d'annulation jusqu'à EndStroke.
				 * @param label Le nom de l'opération (copié).
				 */
				void BeginStroke(const char *label = "Peinture des poids");
				/**
				 * @brief Une touche de pinceau de poids, dans le trait en cours (ouvert au besoin).
				 * @param bone L'os peint.
				 * @param brush Les réglages du pinceau.
				 * @param verts Les sommets touchés.
				 * @param factors Le facteur de chaque sommet, de 0 à 1.
				 * @param n Le nombre de sommets.
				 * @return Le nombre de sommets changés.
				 */
				uint32 Dab(int32 bone, const NkWeightBrush &brush, const uint32 *verts, const float32 *factors,
						   uint32 n);
				/**
				 * @brief Fin du trait ; un trait qui n'a rien change est retire de l'historique.
				 */
				void EndStroke();

				/**
				 * @brief Un trait est-il en cours ?
				 * @return true entre BeginStroke et EndStroke.
				 */
				bool InStroke() const {
					return mStroke;
				}

				/**
				 * @brief Pose le poids d'un os sur un sommet ; annulable.
				 * @param v L'indice du sommet.
				 * @param bone L'indice de l'os.
				 * @param w Le poids.
				 * @param normalize true pour renormaliser le sommet ensuite.
				 * @return false si le sommet ou l'os est hors bornes.
				 */
				bool SetVertexWeight(uint32 v, int32 bone, float32 w, bool normalize);
				/**
				 * @brief Normalise tous les poids ; annulable.
				 */
				void NormalizeWeights();
				/**
				 * @brief Limite chaque sommet à `n` influences ; annulable.
				 * @param n Le nombre d'influences gardées.
				 */
				void LimitWeights(uint32 n);
				/**
				 * @brief Retire les poids sous un seuil ; annulable.
				 * @param threshold Le seuil.
				 * @return Le nombre d'influences retirées.
				 */
				uint32 PruneWeights(float32 threshold);
				/**
				 * @brief Le miroir X des poids ; annulable.
				 * @param fromLeft true : les sommets en x > 0 donnent leurs poids.
				 * @return Le nombre de sommets écrits.
				 */
				uint32 MirrorWeights(bool fromLeft);

				/**
				 * @brief Vérifie les poids.
				 * @return Le résultat de NkCheckWeights.
				 */
				NkWeightCheck CheckWeights() const {
					return NkCheckWeights(weights, armature);
				}

				// ── Les formes ───────────────────────────────────────────────────
				/**
				 * @brief Ajoute une forme, copie de la base ; annulable.
				 * @param name Le nom voulu, rendu unique.
				 * @return L'indice de la forme, ou -1.
				 */
				int32 AddShape(const char *name);
				/**
				 * @brief Ajoute une forme depuis des positions données ; annulable.
				 * @param name Le nom voulu, rendu unique.
				 * @param pos Les positions absolues.
				 * @param n Le nombre de sommets.
				 * @return L'indice de la forme, ou -1.
				 */
				int32 AddShapeFromPositions(const char *name, const math::NkVec3f *pos, uint32 n);
				/**
				 * @brief Le mélange courant devient une forme ; annulable.
				 * @param name Le nom voulu, rendu unique.
				 * @return L'indice de la forme, ou -1.
				 */
				int32 AddShapeFromMix(const char *name);
				/**
				 * @brief Retire une forme ; annulable.
				 * @param k L'indice de la forme.
				 * @return false pour la base ou hors bornes.
				 */
				bool RemoveShape(uint32 k);
				/**
				 * @brief Renomme une forme ; annulable.
				 * @param k L'indice de la forme.
				 * @param name Le nom voulu, rendu unique.
				 * @return Le nom posé.
				 */
				NkString RenameShape(uint32 k, const char *name);
				/**
				 * @brief La valeur d'une forme, comme un curseur : les valeurs successives d'une même forme fusionnent
				 * en une entrée.
				 * @param k L'indice de la forme.
				 * @param v La valeur.
				 */
				void SetShapeValue(uint32 k, float32 v);
				/**
				 * @brief La forme de référence d'une forme ; annulable.
				 * @param k L'indice de la forme.
				 * @param relativeTo L'indice de la référence.
				 * @return false pour la base, hors bornes, ou si la référence est la forme elle-même.
				 */
				bool SetShapeRelative(uint32 k, int32 relativeTo);
				/**
				 * @brief Le pilote d'une forme ; annulable.
				 * @param k L'indice de la forme.
				 * @param d Le pilote.
				 * @return false pour la base ou hors bornes.
				 */
				bool SetShapeDriver(uint32 k, const NkShapeDriver &d);
				/**
				 * @brief Déplace des sommets d'une forme (avec la symétrie du document) ; annulable.
				 * @param k L'indice de la forme.
				 * @param verts Les sommets.
				 * @param factors Le facteur de chaque sommet, de 0 à 1.
				 * @param n Le nombre de sommets.
				 * @param delta Le déplacement, dans l'espace du modèle.
				 * @param fusion La clé de fusion (0 : nouvelle entrée).
				 */
				void MoveShapeVertices(uint32 k, const uint32 *verts, const float32 *factors, uint32 n,
									   const math::NkVec3f &delta, uint32 fusion = 0);
				/**
				 * @brief Un coup de pinceau de sculpture (Lisser, Gonfler, Dégonfler, Effacer) ; avec la même clé
				 * `fusion`, le trait entier est une seule entrée.
				 * @param k L'indice de la forme.
				 * @param brush Le pinceau.
				 * @param verts Les sommets touchés.
				 * @param factors Le facteur de chaque sommet, de 0 à 1.
				 * @param n Le nombre de sommets.
				 * @param amount La hauteur de Gonfler ou Dégonfler, dans l'unité du maillage.
				 * @param fusion La clé de fusion (0 : nouvelle entrée).
				 */
				void SculptShape(uint32 k, NkShapeBrush brush, const uint32 *verts, const float32 *factors, uint32 n,
								 float32 amount, uint32 fusion = 0);
				/**
				 * @brief Verrouille ou libère les poids d'un os ; annulable.
				 * @param bone L'indice de l'os.
				 * @param on true pour verrouiller.
				 */
				void LockBoneWeights(uint32 bone, bool on);
				/**
				 * @brief Le dégradé : des poids visés par sommet (NkApplyWeightValues), en une seule entrée
				 * d'annulation.
				 * @param bone L'os peint.
				 * @param verts Les sommets.
				 * @param values Le poids visé de chaque sommet.
				 * @param n Le nombre de sommets.
				 * @param force La part du chemin faite, de 0 à 1.
				 * @param brush Les réglages (normalisation, symétrie).
				 * @return Le nombre de sommets changés.
				 */
				uint32 WeightValues(int32 bone, const uint32 *verts, const float32 *values, uint32 n, float32 force,
									const NkWeightBrush &brush);
				/**
				 * @brief Le miroir X d'une forme ; annulable.
				 * @param k L'indice de la forme.
				 * @return L'indice de la forme miroir, ou -1.
				 */
				int32 MirrorShape(uint32 k);
				/**
				 * @brief Des formes de visage de départ, par déformation de zones de la tête (au-dessus du repère «
				 * menton », ou de l'os « head ») ; annulable.
				 * @param names Les formes voulues, parmi FaceShapeNames.
				 * @param reason Optionnel (nullptr) : reçoit la raison d'un refus.
				 * @return Le nombre de formes créées.
				 */
				uint32 AddFaceShapes(const NkVector<NkString> &names, NkString *reason = nullptr);
				/**
				 * @brief Les noms des formes de visage connues (machoire_ouverte, sourire, joues_gonflees,
				 * sourcils_leves, clin_oeil.L, clin_oeil.R, levres_pincees).
				 * @param n Reçoit le nombre de noms.
				 * @return Les noms, chaînes statiques.
				 */
				static const char *const *FaceShapeNames(uint32 &n);

			private:
				struct Photo {
						NkString label;
						uint32 parts = 0;
						NkArmature armature;
						NkSkinWeights weights;
						NkShapeKeySet shapes;
						NkVector<NkRigLandmark> landmarks;
						NkVector<NkRigControl> controls;
						NkRigTemplate rigTemplate = NkRigTemplate::NK_RigTemplate_Humanoid;
						NkVector<float32> shapeValues; ///< (27/12/2026) NK_RigPart_Values
				};

				Photo Capture(const char *label, uint32 parts) const;
				void Restore(const Photo &p);
				NkVector<Photo> mUndo, mRedo;
				uint32 mFusion = 0;
				bool mStroke = false;
				uint32 mStrokeChanges = 0;
		};

	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKRIGDOCUMENT_H__
