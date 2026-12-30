/**
 * @file NkMeshR32.h
 * @brief Les adresses stables sur la peau d'une créature, et la pile d'opérations rejouée par-dessus une base
 *        régénérée (palier G0 du générateur de créatures).
 * @details R32 : adresses stables sur la peau d'une creature, et pile
 *                       d'operations (C3) rejouee par-dessus une base regeneree (C2).
 *                       Palier G0 du generateur de creatures de NKCraft.
 *          VERSION: 0.1.0
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

//
// SPECIFICATION
//   Applications/NKCraft/design/04-generateur-creatures-nkcraft.md :
//   §3.2 (l'adresse), §3.2bis (ce qui la casse), §10 (humain <-> IA), §14 G0.
//   Tools/Genia/FORMAT_SCENE.md §8 (R32, les designations).
//
//     document -> BASE regeneree (C2) + PILE D'OPERATIONS rejouee (C3)
//
// L'INVARIANT (04 §3.2bis)
//   Une adresse (os, s, a) survit a toute regeneration qui preserve le NOM de
//   l'os, son PARAMETRAGE (s = 0 racine, s = 1 extremite) et sa REFERENCE
//   D'ORIENTATION. Les cinq cas qui la cassent passent par la LIGNEE :
//     1 renomme   -> report propose, a confirmer ; refuse => orpheline
//     2 coupe     -> report CALCULE (s renormalise dans le bon morceau)
//     3 fusionne  -> report calcule ; les collisions sont SIGNALEES
//     4 reference -> 🔴 le seul DANGEREUX : sans garde, le report est faux SANS
//                    RIEN DIRE. Chaque operation GELE (version, vecteur) de la
//                    reference a sa creation ; une reorientation versionnee est
//                    reportee AVEC une alerte ; une reference changee hors
//                    versionnement est REFUSEE (orpheline montree).
//     5 disparu   -> orpheline montree, jamais effacee
//
// ⚠️ CE QUE CE MODULE NE FAIT PAS : ECRIT AVANT QU'ON LE DECOUVRE
//   - La peau n'est PAS celle du §5 : ni boucles d'articulation, ni jonctions
//     (un tube separe par os, ferme par un n-gone a chaque bout), ni volumes
//     C1. C'est G1, G2, G3. Elle existe pour PORTER DES ADRESSES.
//   - La reference d'orientation est un vecteur du repere du DOCUMENT (pose de
//     repos). L'exprimer dans le repere du parent, pour suivre une pose, releve
//     du rig (G4).
//   - `adresse:` ne vise que des faces de tube encore D'ORIGINE ; la geometrie
//     creee par une operation se vise par `groupe:` ou `faces:`.
//   - Pas de symetrie (_g -> _d), pas de sculpt C4 (G3), pas de `zone:` ni de
//     `boucle:` (refus nomme).
//
// NOMMAGE DES VALEURS D'ENUMERATION (Rodolf, 29/09) : `Nk_<Type sans Nk>_<Valeur>`
//   (NkR32Status::NK_R32Status_Orphan). Elles se distinguent ainsi d'un coup
//   d'oeil des macros et constantes (`NK_...`) et des types (`NkPascal`).
//
// MUTATIONS VIVANTES : le banc NKR32Harness doit rougir sous CHACUNE
//   NK_R32_MUTE=1  ignorer la reference (ni decalage de version, ni refus)
//   NK_R32_MUTE=2  coupe sans renormaliser s
//   NK_R32_MUTE=3  une orpheline ARRETE le rejeu
//   NK_R32_MUTE=4  renommage reporte SANS confirmation
//   (Le rejeu par INDICES n'est pas une mutation : le banc le mesure en
//   rejouant tel quel le journal classique, NkR32State::journal.)
// -----------------------------------------------------------------------------

#pragma once

#ifndef NK_NKRENDERER_SRC_NKRENDERER_MESH_NKMESHR32_H_INCLUDED
#define NK_NKRENDERER_SRC_NKRENDERER_MESH_NKMESHR32_H_INCLUDED

// ============================================================
// INCLUDES
// ============================================================

// Nkentseu headers
#include "NKRenderer/Mesh/NkEditMesh.h"

// ============================================================
// DECLARATIONS
// ============================================================

namespace nkentseu {
	namespace renderer {

		// ========================================
		// CONSTANTS
		// ========================================

		/** @brief Longueur maximale d'un nom d'os ou de groupe (zero final compris). */
		static const uint32 NK_R32_NAME_MAX = 32u;
		/** @brief Longueur maximale d'une designation ecrite. */
		static const uint32 NK_R32_TARGET_MAX = 128u;
		/** @brief Longueur maximale d'un message de resultat. */
		static const uint32 NK_R32_MESSAGE_MAX = 256u;
		/** @brief Alerte : une reorientation VERSIONNEE a ete reportee (a verifier). */
		static const uint8 NK_R32_WARNING_REORIENTATION = 1u;
		/** @brief Alerte : deux retouches visent le meme endroit apres une fusion. */
		static const uint8 NK_R32_WARNING_COLLISION = 2u;

		// ========================================
		// C0 : LE SQUELETTE MINIMAL
		// ========================================

		/**
		 * @brief Une clef de profil : la section (largeur x hauteur, dimensions
		 *        TOTALES) a la position `s` le long de l'os (04 §4.2, `profil ... clefs`).
		 */
		struct NkR32Clef {
				float32 s = 0.f; ///< Position de la clef le long de l'os, de 0 à 1.
				float32 width = 0.2f; ///< Largeur totale de la section.
				float32 height = 0.2f; ///< Hauteur totale de la section.
		};

		/**
		 * @brief Un os nomme du squelette C0.
		 *
		 * L'os va de sa racine a son extremite ; `s` le parametre (0 a la racine,
		 * 1 a l'extremite) et `a` tourne autour de lui a partir de la reference
		 * d'orientation projetee perpendiculairement a l'os.
		 *
		 * @invariant `versionReference` ne change que par NkR32Document::ReorienterOs.
		 */
		struct NkR32Bone {
				/** @brief Nom unique : c'est la cle de toute adresse. */
				char name[NK_R32_NAME_MAX] = {0};
				/** @brief Vide = racine posee a `racine` ; sinon l'os part de l'extremite du parent. */
				char parent[NK_R32_NAME_MAX] = {0};
				NkVec3f root = {0.f, 0.f, 0.f}; ///< Point de départ de l'os, s'il n'a pas de parent.
				/** @brief Normalisee a la construction de la peau. */
				NkVec3f direction = {0.f, 1.f, 0.f};
				float32 length = 1.f; ///< Longueur de l'os.
				/** @brief Rayon a s = 0. */
				float32 radius0 = 0.1f;
				/** @brief Rayon a s = 1. */
				float32 radius1 = 0.1f;
				/**
				 * @brief La reference d'orientation : fixe a = 0 autour de l'os.
				 * @warning GELEE. La changer autrement que par ReorienterOs est le cas 4
				 *          du §3.2bis : le rejeu le DETECTE et refuse le report.
				 */
				NkVec3f reference = {0.f, 0.f, 1.f};
				uint32 versionReference = 1u; ///< Version de la référence d'orientation.
				/**
				 * @brief Le profil (G1). VIDE = cercle de rayon rayon0 -> rayon1 (le cas G0).
				 *        Sinon la section est une superellipse de dimensions interpolees
				 *        entre les clefs, triees par s croissant.
				 */
				NkVector<NkR32Clef> clefs;
				/** @brief Exposant de la superellipse : 2 = ellipse, plus = plus carre. */
				float32 exposant = 2.f;
		};

		/** @brief Nature d'une entree de lignee (ce que le squelette est devenu). */
		enum class NkR32LineageType : uint8 {
			NK_R32LineageType_Renamed = 0, ///< a -> b
			NK_R32LineageType_Cut,		   ///< a -> b (s < t) + c (s >= t)
			NK_R32LineageType_Merge,	   ///< a (haut) + b (bas) -> c ; t = part de a
			NK_R32LineageType_Reoriented,  ///< reference de a : versionBefore -> versionAfter
			NK_R32LineageType_Removed	   ///< a disparait
		};

		/**
		 * @brief Une entree de la lignee du squelette.
		 *
		 * Ecrite par les methodes de NkR32Document, dans l'ordre. Une operation
		 * de la pile retient la longueur de la lignee a sa creation (`epoque`) :
		 * au rejeu, seules les entrees POSTERIEURES la concernent.
		 */
		struct NkR32Lineage {
				NkR32LineageType type = NkR32LineageType::NK_R32LineageType_Renamed; ///< Nature de l'entrée.
				char a[NK_R32_NAME_MAX] = {0}; ///< Premier os concerné.
				char b[NK_R32_NAME_MAX] = {0}; ///< Second os concerné (renommage, coupe, fusion).
				char c[NK_R32_NAME_MAX] = {0}; ///< Troisième os (seconde moitié d'une coupe, résultat d'une fusion).
				float32 t = 0.5f; ///< Position de la coupe, ou part du premier os dans une fusion.
				NkVec3f refBefore = {0.f, 0.f, 1.f}; ///< Référence d'orientation avant le changement.
				NkVec3f refAfter = {0.f, 0.f, 1.f}; ///< Référence d'orientation après le changement.
				/** @brief Axe de l'os au moment de la reorientation (l'angle se mesure autour). */
				NkVec3f axis = {0.f, 1.f, 0.f};
				uint32 versionBefore = 0u; ///< Version de la référence avant le changement.
				uint32 versionAfter = 0u; ///< Version de la référence après le changement.
		};

		/**
		 * @brief Le document C0 dont G0 a besoin (la partie squelette du `.nkscene` v2).
		 *
		 * @warning Les operations de squelette passent par les methodes : elles
		 *          ECRIVENT LA LIGNEE. Modifier `os` directement reste possible (c'est
		 *          ce que fait un editeur de texte) : et c'est precisement le cas que
		 *          le rejeu doit DETECTER au lieu de reporter faux.
		 */
		struct NkR32Document {
				NkVector<NkR32Bone> os; ///< Les os du squelette.
				NkVector<NkR32Lineage> lignee; ///< La lignée : ce que le squelette est devenu, dans l'ordre.
				/** @brief Sommets par anneau (M). PAIR, au moins 4 (04 §5.4). */
				uint32 anneaux = 12u;
				/**
				 * @brief Anneaux le long de l'os, par unite de longueur. 0 = AUTOMATIQUE
				 *        (G1) : l'espacement suit le pas autour de l'os, pour des quads
				 *        proches du carre (04 §5.9 « la resolution suit la forme »).
				 */
				float32 density = 8.f;
				/**
				 * @brief La peau a construire : 1 = un tube par os (G0, porte les adresses) ;
				 *        2 = un tube continu par CHAINE, boucles d'articulation, capuchons en
				 *        quads (G1, 04 §5.1-5.4).
				 */
				uint32 generateur = 1u;
				/** @brief Boucles par articulation (G1). 3 seulement en G1. */
				uint32 loops = 3u;
				/**
				 * @brief Demi-largeur de la bande de pli (G1), en RAYONS de la section au
				 *        joint : les boucles se posent a +-foldWidth x rayon du joint. 0 =
				 *        un demi-pas (serre au maximum).
				 */
				float32 creaseWidth = 0.f;
				/** @brief Nom de la creature (`creature "..."`). */
				char name[64] = {0};

				/** @brief Indice de l'os `nom`, ou -1. */
				int32 Find(const char *name) const;
				/** @brief Ajoute un os. Refus nomme : nom vide ou en double, parent inconnu, longueur ou rayon nuls. */
				bool AddBone(const NkR32Bone &o, char *why, uint32 cap);
				/** @brief Cas 1. Ecrit la lignee ; les enfants suivent le nouveau nom. */
				bool RenameBone(const char *old, const char *fresh, char *why, uint32 cap);
				/**
				 * @brief Cas 2 : insere une articulation a `t` ; `nom` devient `haut` [0, t] + `bas` [t, 1].
				 * @pre 0 < t < 1 ; `haut` et `bas` n'existent pas.
				 */
				bool SplitBone(const char *name, float32 t, const char *top, const char *bas, char *why,
							  uint32 cap);
				/**
				 * @brief Cas 3 : `haut` + `bas` -> `nouveau`.
				 * @pre `bas` a `haut` pour parent, `haut` n'a pas d'autre enfant, et les deux
				 *      ont la MEME reference (sinon refus nomme : reorienter d'abord).
				 */
				bool MergeBones(const char *top, const char *bas, const char *fresh, char *why, uint32 cap);
				/**
				 * @brief Cas 4, la seule voie legitime : versionnee, ecrite dans la lignee ;
				 *        le rejeu reporte en decalant `a` et PREVIENT (alerte).
				 */
				bool ReorienterOs(const char *name, const NkVec3f &newReference, char *why, uint32 cap);
				/** @brief Cas 5. Refus nomme si l'os a des enfants. */
				bool RemoveBone(const char *name, char *why, uint32 cap);
		};

		// ========================================
		// C2 : LA PEAU ADRESSEE
		// ========================================

		/** @brief Ou se trouve une face de base sur son os. */
		enum class NkR32Place : uint8 {
			NK_R32Place_Tube = 0, ///< La face est sur le tube, le long de l'os.
			NK_R32Place_Start_End, ///< le n-gone qui ferme s = 0
			NK_R32Place_Far_End	   ///< le n-gone qui ferme s = 1
		};

		/**
		 * @brief Adresse d'une face de la base : son os et son etendue en (s, a).
		 *
		 * `a` est dans [0, 1[, mesure depuis la reference, dans le sens
		 * reference -> (direction x reference).
		 */
		struct NkR32FaceAddress {
				uint16 os = 0; ///< Rang de l'os dans le document.
				NkR32Place lieu = NkR32Place::NK_R32Place_Tube; ///< Partie de la peau qui porte la face.
				float32 s0 = 0.f; ///< Début de l'étendue le long de l'os.
				float32 s1 = 0.f; ///< Fin de l'étendue le long de l'os.
				float32 a0 = 0.f; ///< Début de l'étendue autour de l'os.
				float32 a1 = 0.f; ///< Fin de l'étendue autour de l'os.
		};

		/**
		 * @brief Adresse d'un SOMMET de la peau (G1) : sert aux mesures du §6 (boucles
		 *        d'articulation, distance des poles aux bandes de pli, poids par
		 *        construction du banc de pose).
		 */
		struct NkR32VertexAddress {
				uint16 os = 0; ///< Rang de l'os dans le document.
				NkR32Place lieu = NkR32Place::NK_R32Place_Tube; ///< Partie de la peau qui porte le sommet.
				float32 s = 0.f; ///< Position le long de l'os.
				float32 a = 0.f; ///< Position autour de l'os.
				/** @brief Indice de l'anneau LE LONG DE LA CHAINE (capuchon : au-dela des bouts). */
				int32 ring = 0;
				/** @brief Indice de la chaine. */
				uint16 chain = 0;
				/** @brief 1 si l'anneau est une boucle d'articulation (bande de pli). */
				uint8 isLoop = 0u;
		};

		/**
		 * @brief La peau C2 : le maillage de base et l'adresse de chacune de ses faces.
		 * @invariant maillage.faces[f].origine == f + 1 a la sortie de NkR32BuildSkin.
		 */
		struct NkR32Skin {
				NkEditMesh mesh; ///< Le maillage de base.
				NkVector<NkR32FaceAddress> adresses; ///< L'adresse de chaque face, dans l'ordre des faces.
				/** @brief Copie des os au moment de la construction. */
				NkVector<NkR32Bone> os;
				/** @brief Adresse de chaque sommet (G1 ; vide en G0). */
				NkVector<NkR32VertexAddress> vertices;
		};

		/** @brief Le repere d'un os dans le document (rest pose). */
		struct NkR32Frame {
				NkVec3f root; ///< Origine du repère : la racine de l'os.
				NkVec3f axis; ///< Direction de l'os.
				/** @brief a = 0 */
				NkVec3f e1;
				/** @brief a = 1/4 */
				NkVec3f e2;
				float32 length = 1.f; ///< Longueur de l'os.
		};

		/** @brief Reperes de tous les os (dans l'ordre du document). Refus nomme si un repere n'est pas defini. */
		bool NkR32ComputeFrames(const NkR32Document &doc, NkVector<NkR32Frame> &reps, char *why, uint32 cap);

		/** @brief Demi-axes de la section de `o` a `s` (profil, ou cercle rayon0 -> rayon1). */
		void NkR32Section(const NkR32Bone &o, float32 s, float32 &halfWidth, float32 &halfHeight);

		/**
		 * @brief Point de la peau analytique de l'os `o` a (s, a), et sa normale sortante.
		 * @note Superellipse : x = A sgn(c)|c|^(2/n), y = B sgn(s)|s|^(2/n), theta = 2 pi a.
		 */
		NkVec3f NkR32PointSection(const NkR32Frame &r, const NkR32Bone &o, float32 s, float32 a, NkVec3f *normal);

		/**
		 * @brief Construit la peau C2 minimale depuis le document.
		 *
		 * @param[in]  doc Le document.
		 * @param[out] out La peau.
		 * @param[out] why Refus nomme (anneaux impair, reference parallele a l'os,
		 *                      parent declare apres son enfant...).
		 * @return false si la peau ne se construit pas.
		 * @post Deterministe : meme document -> meme maillage AU BIT.
		 */
		bool NkR32BuildSkin(const NkR32Document &doc, NkR32Skin &out, char *why, uint32 cap);

		/**
		 * @brief Point et normale ANALYTIQUES de la peau a (os, s, a).
		 *
		 * @note Sert aux bancs a juger un report SANS passer par la resolution de
		 *       R32 : sinon le juge et l'accuse seraient la meme fonction.
		 */
		bool NkR32PointAnalytique(const NkR32Document &doc, const char *os, float32 s, float32 a, NkVec3f &point,
								  NkVec3f &normal, float32 *radius = nullptr);

		/** @brief Coordonnees (s, a, rho) d'un point autour d'un os (rho = distance a l'axe). */
		bool NkR32Projeter(const NkR32Document &doc, const char *os, const NkVec3f &p, float32 &s, float32 &a,
						   float32 &rho);

		// ========================================
		// C3 : LA PILE D'OPERATIONS
		// ========================================

		/** @brief Qui a ecrit l'operation (04 §10.2). */
		enum class NkR32Auteur : uint8 { NK_R32Auteur_Humain = 0, NK_R32Auteur_Auto, NK_R32Auteur_Ia };

		/** @brief Les verbes de G0. */
		enum class NkR32Verb : uint8 {
			NK_R32Verb_Extrude = 0, ///< valeur = distance le long de la normale moyenne
			NK_R32Verb_Move,		///< local = (normale, tangente de l'os, bitangente)
			NK_R32Verb_Scale,		///< valeur = facteur, autour du centre de la cible
			NK_R32Verb_Insert,		///< valeur = epaisseur, valeur2 = profondeur
			NK_R32Verb_Delete ///< Supprime les faces visées.
		};

		/**
		 * @brief Une operation C3, ciblee SANS INDICE.
		 *
		 * Designations : `partie:<os>`, `adresse:(<os>, s0..s1, a0..a1)`,
		 * `faces:normale>+Y[:seuil][@partie:<os>]`, `groupe:<nom>`.
		 * `zone:` et `boucle:` sont reconnues et REFUSEES NOMMEMENT (pas en G0).
		 */
		struct NkR32Operation {
				NkR32Auteur auteur = NkR32Auteur::NK_R32Auteur_Humain; ///< Qui a écrit l'opération.
				NkR32Verb verbe = NkR32Verb::NK_R32Verb_Extrude; ///< Le verbe à appliquer.
				/** @brief La designation, LISIBLE (04 §3.2 : une adresse s'ecrit et se lit). */
				char target[NK_R32_TARGET_MAX] = {0};
				/** @brief Nom du resultat, reutilisable par `groupe:` ("" = aucun). */
				char group[NK_R32_NAME_MAX] = {0};
				float32 value = 0.f; ///< Première valeur du verbe.
				float32 value2 = 0.f; ///< Seconde valeur du verbe.
				NkVec3f local = {0.f, 0.f, 0.f}; ///< Déplacement local : normale, tangente de l'os, bitangente.
				/** @brief GELE : longueur de la lignee a la creation. */
				uint32 epoque = 0u;
				/** @brief GELE : version de la reference de l'os vise (0 = aucun os vise). */
				uint32 refVersion = 0u;
				/** @brief GELE : le vecteur de reference lui-meme. */
				NkVec3f refInstantane = {0.f, 0.f, 0.f};
		};

		/** @brief La pile C3 : rejouee dans l'ordre apres chaque regeneration. */
		struct NkR32Stack {
				NkVector<NkR32Operation> ops; ///< Les opérations, dans l'ordre d'application.

				/**
				 * @brief Ajoute une operation en GELANT son epoque et la reference de l'os vise.
				 * @return false (refus nomme) si la designation ne se lit pas, ou si l'os vise n'existe pas.
				 */
				bool Add(const NkR32Document &doc, const NkR32Operation &op, char *why, uint32 cap);
		};

		/**
		 * @brief Ecrit la pile en texte, une operation par ligne (04 §4.1 : `retouches fichier "x.nkr"`).
		 * @note Nombres ecrits SANS dependre de la locale (pas de virgule decimale en fr-FR).
		 */
		void NkR32StackWrite(const NkR32Stack &p, char *out, uint32 cap);
		/** @brief Relit une pile ecrite par NkR32StackWrite (ou a la main). */
		bool NkR32StackRead(const char *text, NkR32Stack &p, char *why, uint32 cap);

		/** @brief Reponse humaine a un renommage propose (cas 1). */
		struct NkR32Confirmation {
				char old[NK_R32_NAME_MAX] = {0}; ///< Ancien nom de l'os.
				char fresh[NK_R32_NAME_MAX] = {0}; ///< Nouveau nom proposé.
				bool isAccepted = false; ///< Vrai si le renommage est accepté.
		};

		/** @brief Ce qu'il est advenu d'une operation au rejeu. */
		enum class NkR32Status : uint8 {
			NK_R32Status_Applied = 0, ///< cible trouvee telle quelle
			NK_R32Status_Postponed,	  ///< cible trouvee APRES un report de lignee
			NK_R32Status_Orphan,	  ///< gardee, montree, NON appliquee
			NK_R32Status_To_Confirm	  ///< renommage propose, en attente (non appliquee)
		};

		/** @brief Pourquoi une operation n'a pas ete appliquee. */
		enum class NkR32Cause : uint8 {
			NK_R32Cause_None = 0, ///< Aucune cause : l'opération s'applique.
			NK_R32Cause_OS_Disparu, ///< L'os visé a disparu.
			NK_R32Cause_Renommage_A_Confirmer, ///< Un renommage attend une confirmation.
			NK_R32Cause_Renommage_Refuse, ///< Le renommage a été refusé.
			NK_R32Cause_Reference_Changed_Outside_Version, ///< La référence d'orientation a changé hors des versions.
			NK_R32Cause_Target_Empty, ///< La désignation ne trouve aucune face.
			NK_R32Cause_Unknown_Designation, ///< La désignation ne se lit pas.
			NK_R32Cause_Designation_Pas_En_G0, ///< La désignation n'existe pas encore à ce stade (G0).
			NK_R32Cause_Unknown_Group, ///< Le groupe nommé n'existe pas.
			NK_R32Cause_Operation_Echouee, ///< L'opération géométrique a échoué.
			NK_R32Cause_Rejeu_Interrompu ///< seulement sous NK_R32_MUTE=3
		};

		/** @brief Le compte rendu d'une operation : ce qui se MONTRE a l'artiste. */
		struct NkR32Result {
				NkR32Status status = NkR32Status::NK_R32Status_Orphan; ///< Ce qu'il est advenu de l'opération.
				NkR32Cause cause = NkR32Cause::NK_R32Cause_None; ///< Pourquoi elle n'a pas été appliquée.
				/** @brief Combinaison de NK_R32_ALERTE_* : prevenir n'empeche pas d'appliquer. */
				uint8 alertes = 0u;
				uint32 facesVisees = 0u; ///< Nombre de faces visées.
				char message[NK_R32_MESSAGE_MAX] = {0}; ///< Message montré à l'artiste.
		};

		/**
		 * @brief Role d'une face derivee par rapport a sa mere.
		 *
		 * Une face d'extrusion a pour adresse « la face (os, s, a) de la base,
		 * prolongee par l'operation k, en bout (ou en flanc) ». Stable d'une
		 * regeneration a l'autre, puisque l'operation est rejouee.
		 */
		enum class NkR32Role : uint8 { NK_R32Role_Base = 0, NK_R32Role_Bout, NK_R32Role_Flanc };

		/** @brief Identite d'une face : ce que porte `Face::origine` (identifiant = indice + 1). */
		struct NkR32Origin {
				/** @brief Identifiant d'origine de la mere (0 = aucune). */
				uint32 parent = 0u;
				/** @brief Indice de la face de base ancetre. */
				uint32 faceBase = 0u;
				int32 op = -1; ///< Rang de l'opération qui a créé la face, -1 pour une face de base.
				NkR32Role role = NkR32Role::NK_R32Role_Base; ///< Rôle de la face dérivée.
		};

		/** @brief Un resultat nomme, que `groupe:` retrouve par ses origines (jamais par indices). */
		struct NkR32Group {
				char name[NK_R32_NAME_MAX] = {0}; ///< Nom du groupe.
				NkVector<uint32> origines; ///< Identifiants d'origine des faces du groupe.
		};

		/** @brief L'etat apres un rejeu. */
		struct NkR32State {
				/** @brief La base C2 regeneree. */
				NkR32Skin skin;
				/** @brief Base + pile rejouee. */
				NkEditMesh mesh;
				/** @brief origines[id - 1]. */
				NkVector<NkR32Origin> origines;
				NkVector<NkR32Group> groups; ///< Les résultats nommés.
				/** @brief Un par operation, dans l'ordre de la pile. */
				NkVector<NkR32Result> resultats;
				/**
				 * @brief Les commandes EFFECTIVEMENT appliquees, cibles resolues en INDICES.
				 *
				 * C'est le journal classique de l'editeur. Le rejouer tel quel sur une
				 * autre base est le temoin « rejeu par indices » du banc.
				 */
				NkMeshEditRecorder logOnce;
		};

		/**
		 * @brief Regenere la base depuis `doc` et rejoue `pile` par-dessus.
		 *
		 * @return false seulement si la BASE ne se construit pas. Une operation qui
		 *         ne trouve pas sa cible devient une orpheline (resultats), et les
		 *         autres continuent (R32.7).
		 * @post Pile vide => `maillage` identique AU BIT a `peau.maillage`.
		 */
		bool NkR32Rejouer(const NkR32Document &doc, const NkR32Stack &stack, const NkR32Confirmation *confirmations,
						  uint32 nbConfirmations, NkR32State &out, char *why, uint32 cap);

		/**
		 * @brief Selection libre -> adresse (04 §10.3).
		 *
		 * Des faces choisies a la main deviennent une designation `adresse:(...)`
		 * qui survit a la regeneration.
		 *
		 * @return false (refus nomme) si une face n'est pas une face de tube d'origine,
		 *         si la selection couvre plusieurs os, ou si elle n'est pas une boite
		 *         en (s, a) : G0 ne sait pas la convertir sans en changer le sens.
		 */
		bool NkR32ConvertSelection(const NkR32State &state, const uint8 *faceSel, uint32 nbFaces, char *outTarget,
									 uint32 targetCap, char *why, uint32 cap);

		/** @brief Les faces du maillage COURANT que designe `cible` (sans lignee). */
		bool NkR32Designer(const NkR32State &state, const char *target, NkVector<uint32> &faces, char *why,
						   uint32 cap);

		/**
		 * @brief Empreinte 64 bits du maillage : positions AU BIT et boucles des faces.
		 * @note A imprimer en hexadecimal (identique sur toutes les plateformes).
		 */
		uint64 NkR32Fingerprint(const NkEditMesh &m);

		/// @brief Le nom lisible d'un statut de rejeu.
		/// @param s Le statut.
		/// @return Le nom, texte statique.
		const char *NkR32StatusName(NkR32Status s);
		/// @brief Le nom lisible d'une cause de rejet.
		/// @param c La cause.
		/// @return Le nom, texte statique.
		const char *NkR32CauseName(NkR32Cause c);

	} // namespace renderer
} // namespace nkentseu

#endif // NK_NKRENDERER_SRC_NKRENDERER_MESH_NKMESHR32_H_INCLUDED
