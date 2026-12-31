/**
 * @file NkGLTFLoader.h
 * @brief Le chargeur glTF 2.0 (.gltf et .glb) écrit sans la bibliothèque standard, vers le format commun
 *        NkGLTFMeshData.
 * @details NKRenderer v4.0  (Mesh/)
 *
 *          Loader glTF 2.0 from-scratch (MVP geometrie) zero-STL.
 *
 *          Supporte :
 *            - .gltf (JSON + buffers externes .bin + data URI base64)
 *            - .glb  (conteneur binaire : header + chunk JSON + chunk BIN)
 *            - Attributs : POSITION (obligatoire), NORMAL (sinon calcule par-face),
 *              TANGENT, TEXCOORD_0, TEXCOORD_1, COLOR_0 (sinon blanc).
 *            - Indices : u8/u16/u32 -> promus en uint32. Sinon indices sequentiels.
 *            - Sortie : NkVector<NkVertex3D> entrelaces (layout Default3D) +
 *              NkVector<uint32> + un NkSubMesh par primitive + NkAABB global/par-submesh.
 *
 *          DIFFERE (non implemente : voir ROADMAP) :
 *            - Materiaux / textures glTF (NkMaterialSystem est en cours de reecriture).
 *              subMesh.material reste invalide ; importMaterials est ignore pour le MVP.
 *            - Skinning (JOINTS_0 / WEIGHTS_0), animations, morph targets.
 *            - Cameras / lights / KHR extensions / sparse accessors.
 *            - Transformations de noeuds (scene graph) : les primitives sont chargees
 *              en espace local de leur mesh, sans appliquer les matrices de node.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKGLTFLOADER_H__
#define __NKENTSEU_NKRENDERER_NKGLTFLOADER_H__
#include "NKRenderer/Core/NkRendererTypes.h"
#include "NKRenderer/Mesh/NkMeshSystem.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKImage/Core/NkImage.h"

namespace nkentseu {
	namespace renderer {

		// ── Materiau PBR glTF (pbrMetallicRoughness + extensions de base) ─────
		/// @brief Extrait depuis la section glTF `materials[]`. Les *Image* sont des
		/// index dans NkGLTFMeshData::images (-1 = pas de texture pour ce slot).
		/// Les facteurs/couleurs suivent la spec glTF 2.0 (lineaire, sauf
		/// baseColor qui est sRGB cote texture).
		struct NkGLTFMaterial {
				NkVec4f baseColorFactor = {1.f, 1.f, 1.f, 1.f}; ///< Couleur de base.
				float32 metallicFactor = 1.f; ///< Métallicité.
				float32 roughnessFactor = 1.f; ///< Rugosité.
				NkVec3f emissiveFactor = {0.f, 0.f, 0.f}; ///< Couleur émise.
				float32 emissiveStrength = 1.f;	 ///< KHR_materials_emissive_strength
				float32 normalScale = 1.f;		 ///< normalTexture.scale
				float32 occlusionStrength = 1.f; ///< occlusionTexture.strength
				float32 alphaCutoff = 0.5f; ///< Seuil de découpe par alpha.
				int32 alphaMode = 0; ///< 0=OPAQUE 1=MASK 2=BLEND
				bool doubleSided = false; ///< Vrai pour afficher les deux faces.
				int32 baseColorImage = -1;		   ///< index dans images[]
				int32 metallicRoughnessImage = -1; ///< glTF : G=rough, B=metal (ORM-like)
				int32 normalImage = -1; ///< Image des normales, -1 sans image.
				int32 emissiveImage = -1; ///< Image d'émission, -1 sans image.
				int32 occlusionImage = -1; ///< R = AO
				NkString name; ///< Nom du matériau.
		};

		// ── Image decodee referencee par les materiaux glTF ──────────────────
		/// @brief Source possible : URI externe (relatif au .gltf), data URI base64, ou
		/// bufferView (.glb embarque). `decoded` contient les pixels RGBA8 si le
		/// decodage NKImage a reussi (sinon valid()==false : slot a ignorer).
		///
		/// (19/11/2026, nkavatar-h19-3) `encodedPng` : les OCTETS D'ORIGINE de l'image quand
		/// elle est embarquee (bufferView ou data URI) ET qu'elle est deja un PNG (signature
		/// verifiee) ; vide sinon. Un import qui copie l'image sans la transformer ecrit ces
		/// octets tels quels au lieu de re-encoder `decoded` (un .glb de 3 textures 4096^2 :
		/// 38 s de re-encodage sur 39 s d'import, mesure du 19/11).
		struct NkGLTFImage {
				NkImage decoded;			///< pixels CPU (RGBA recommande via desiredChannels=4)
				NkString uri;				///< pour diagnostic (vide si embarque)
				NkVector<uint8> encodedPng; ///< octets PNG d'origine (embarque seulement), sinon vide
				bool valid = false; ///< Vrai si l'image a été décodée.
		};

		// Resultat CPU d'un chargement glTF : geometrie prete a passer a
		// NkMeshSystem::Create via NkMeshDesc. Les buffers sont possedes par
		// cette struct (NkVector) ; la duree de vie doit couvrir l'appel a
		// Create (qui copie les donnees dans des NkBuffer GPU).
		// ── Animation glTF (squelettique) ────────────────────────────────────
		/// @brief Echantillonneur d'un canal : keyframes (input=temps) -> valeurs
		/// (output : VEC3 translation/scale, VEC4 quaternion rotation).
		enum class NkGLTFPath : uint8 {
			NK_GLTFPath_Translation, ///< Courbe de translation.
			NK_GLTFPath_Rotation, ///< Courbe de rotation.
			NK_GLTFPath_Scale, ///< Courbe d'échelle.
			NK_GLTFPath_Weights ///< Courbe des poids des formes clés.
		};
		/// @brief Façon d'interpoler entre deux clés.
		enum class NkGLTFInterp : uint8 { NK_GLTFInterp_Linear, NK_GLTFInterp_Step, NK_GLTFInterp_Cubicspline };

		/// @brief Une courbe d'animation d'un nœud.
		struct NkGLTFAnimChannel {
				int32 node = -1; ///< node cible
				NkGLTFPath path = NkGLTFPath::NK_GLTFPath_Translation; ///< Propriété animée.
				NkGLTFInterp interp = NkGLTFInterp::NK_GLTFInterp_Linear; ///< Interpolation.
				NkVector<float32> times;  ///< input (n keyframes)
				NkVector<NkVec4f> values; ///< output (n) : .xyz (T/S) ou .xyzw (quat)
				/// @brief WEIGHTS (morph targets) : poids PLATS, n keyframes × nbTargets
				/// (values reste vide pour ce path). nbTargets = weightValues/times.
				NkVector<float32> weightValues;
				/// @brief (24/11/2026, nkcraft-import-complet) SANS PERTE : l'interpolation DU FICHIER et, en
				///        CUBICSPLINE, les
				/// tangentes d'entree et de sortie de chaque cle (memes unites que les valeurs, par seconde). `interp`
				/// reste LINEAR pour les consommateurs d'avant (EvaluateGLTFPose...) ; l'import de NKCraft lit
				/// celles-ci.
				NkGLTFInterp fileInterp = NkGLTFInterp::NK_GLTFInterp_Linear;
				NkVector<NkVec4f> inTangents, outTangents; ///< T/R/S en CUBICSPLINE (sinon vides)
				NkVector<float32> weightIn, weightOut;	   ///< WEIGHTS en CUBICSPLINE (n cles x nbTargets)
		};

		/// @brief Une animation.
		struct NkGLTFAnimation {
				NkString name; ///< Nom.
				float32 duration = 0.f; ///< Durée, en secondes.
				NkVector<NkGLTFAnimChannel> channels; ///< Les courbes.
		};

		/// @brief Transform local d'un node (TRS) + hierarchie. Sert a evaluer la pose
		/// et a baker les transforms de scene-graph dans les meshes statiques.
		struct NkGLTFNode {
				// Nom du node : vide = pas de nom, jamais invente. Rempli par le
				// chemin FBX (nom du Model, ex. "Skeleton_torso_joint_1", #70) ET
				// par le chemin glTF (cle "name" optionnelle, ParseGLTFNodes, #69 :
				// les joints d'un skin sont des nodes, leurs noms alimentent la
				// distribution de masse anthropometrique cote editeur,
				// NKAnimPhysics::NkPoseMass::SetAnthropometric). UN SEUL membre :
				// #69 et #70 l'avaient chacun ajoute a deux endroits de la struct,
				// sans conflit textuel : git a garde les deux (« duplicate member
				// 'name' », NKRenderer ne compilait plus sur main). Corrige deux fois
				// (#68 cote Noge, 41f75ba0 cote NKRenderer), refusionne ici (2026-08-17).
				//
				// ⚠ QUATRIEME occurrence corrigee le 2026-08-21, cette fois sur main
				// lui-meme (la fusion ec69f2ac de feat/nkanimation l avait reintroduite ;
				// NKRenderer ne compilait plus, 11 fichiers, 22 erreurs). Le commentaire
				// ci-dessus decrivait DEJA l accident et ne l a pas empeche : une fusion
				// ne lit pas les commentaires. La seule parade qui marche est mecanique --
				// AVANT d ajouter un membre a cette struct, faire
				//     grep -nE "^[[:space:]]*NkString name;" NkGLTFLoader.h
				// et verifier qu il y en a exactement TROIS, un par struct (NkGLTFMaterial,
				// NkGLTFAnimation, NkGLTFNode).
				//
				// ⚠ L ancre "^[[:space:]]*" n est pas un ornement. La parade a ete ecrite
				// d abord sans elle -- grep -n "NkString name;" -- et elle rendait QUATRE
				// resultats sur un fichier sain, parce que la ligne de commentaire
				// ci-dessus CONTIENT le motif qu elle demande de chercher. Une consigne
				// qui echoue quand on la suit a la lettre est pire que pas de consigne :
				// le lecteur conclut qu il reste un doublon, ou apprend a ignorer le
				// chiffre. L ancre exclut les lignes de commentaire, donc la parade ne se
				// compte plus elle-meme. Verifie le 2026-08-21 : 3, pas 4.
				//
				// Deux membres de meme nom ajoutes a deux
				// ENDROITS differents de la struct ne produisent AUCUN conflit textuel :
				// git garde sagement les deux, et l erreur n apparait qu a la compilation.
				// 4e occurrence le 2026-08-21 : le merge ec69f2ac (feat/nkanimation) a
				// remis les deux membres, NKRenderer ne compilait plus sur main (22
				// erreurs, 11 fichiers). Si tu ajoutes un nom ici, CHERCHE d abord.
				//
				// ── LIMITE CONNUE, ECRITE FAUTE DE PARADE (2026-08-22) ──────────────
				/// @brief Le 21/08 au soir, `main` et huit branches ont ete corrigees puis
				/// propagees par cherry-pick aux dix arbres. Cela couvre les POINTES des
				/// branches : une fusion depuis l'une d'elles ne peut plus reintroduire le
				/// doublon.
				///
				/// ⚠️ CE QUE CA NE COUVRE PAS : une branche creee a partir d'une base
				/// ANTERIEURE au correctif. Le reservoir n'est pas dans les branches
				/// vivantes, il est dans l'HISTORIQUE : et l'historique ne se corrige pas.
				/// Une telle branche reintroduira le doublon a sa fusion.
				///
				/// Pourquoi aucune parade n'est posee ici. Un membre double EST DEJA une
				/// erreur de compilation : une parade n'ajouterait aucune detection, elle
				/// changerait seulement le MOMENT et le LIEU ou on l'apprend. Le cout des
				/// quatre recidives n'a jamais ete « on ne savait pas », c'est « on l'a su
				/// trop tard et ailleurs » : a la compilation, souvent sur la branche de
				/// quelqu'un d'autre.
				///
				/// La seule parade qui tienne seule a ete REPRODUITE ET MESUREE dans un
				/// depot jetable : `.gitattributes` avec `merge=binary` sur ce fichier rend
				/// un vrai CONFLICT a la fusion, et il est versionne donc present dans les
				/// dix arbres sans installation. Son cout : toute edition concurrente de ce
				/// fichier devient un conflit manuel, soit ~7 changements legitimes par mois.
				/// (Le crochet `pre-merge-commit` a ete teste et ELIMINE : silencieux en
				/// avance rapide, muet sur rebase/cherry-pick, et non versionne.)
				/// Cinq agents editent ce depot en parallele : cette taxe est une decision
				/// de Rodolf, elle lui est posee. Tant qu'elle n'est pas prise, la limite
				/// ci-dessus est ce qu'il faut savoir.
				NkString name;
				NkVec3f translation = {0, 0, 0}; ///< Translation locale.
				NkVec4f rotation = {0, 0, 0, 1}; ///< quaternion (x,y,z,w)
				NkVec3f scale = {1, 1, 1}; ///< Échelle locale.
				bool hasMatrix = false; ///< Vrai si le nœud donne une matrice.
				NkMat4f matrix = NkMat4f::Identity(); ///< La matrice locale.
				int32 mesh = -1; ///< index dans meshes[] (-1 = aucun)
				NkVector<int32> children; ///< Les enfants.
				/// @brief (08/12/2026, K4) L'OS DE TORSION (extras.twistSource, extras.twistFraction du
				/// noeud, ecrits par NkWriteGLB) : vide et 0 si le fichier n'en porte pas. Hors du chemin de rendu.
				NkString twistSource;
				float32 twistFraction = 0.f; ///< Part de la torsion reportée sur le nœud.
				/// @brief (08/12/2026) L'OS D'AIDE (extras.swingSource, extras.swingFraction du noeud, ecrits
				/// par NkWriteGLB seulement si la source n'est pas vide) : vide et 0 sinon. Hors du chemin de rendu.
				NkString swingSource;
				float32 swingFraction = 0.f; ///< Part du basculement reportée sur le nœud.
		};

		/// @brief Le maillage et la scène lus d'un fichier glTF.
		struct NkGLTFMeshData {
				NkVector<NkVertex3D> vertices; ///< Les sommets.
				NkVector<uint32> indices; ///< Les indices.
				NkVector<NkSubMesh> subMeshes;		///< un par primitive
				NkVector<int32> subMeshMaterial;	///< index materiau glTF par submesh (-1 = aucun)
				NkVector<NkGLTFMaterial> materials; ///< section glTF materials[]
				NkVector<NkGLTFImage> images;		///< images decodees (CPU)
				NkAABB bounds;						///< englobant global
				NkString debugName; ///< Nom pour la mise au point.

				// ── Skinning (rempli si JOINTS_0/WEIGHTS_0 + skins[] presents) ────
				bool isSkinned = false; ///< Vrai si le maillage est lié à un squelette.
				NkVector<NkVertexSkinned> skinnedVertices; ///< parallele a `vertices`
				NkVector<int32> skinJoints;				   ///< skins[0].joints[] = node indices
				NkVector<NkMat4f> inverseBind;			   ///< inverseBindMatrices[] (par joint)
				int32 skinRootNode = -1;				   ///< skins[0].skeleton (optionnel)
				/// @brief (08/12/2026) Les influences 5 a 8 (JOINTS_1, WEIGHTS_1), 4 par sommet,
				/// paralleles a skinnedVertices ; VIDES si aucune primitive n'en a (plus courtes : les manquants
				/// valent 0). Poids BRUTS du fichier (les 8 font 1) ; boneWeight, lui, reste renormalise sur
				/// les 4 premieres pour le GPU, comme avant. Le poids brut k (0 a 3) du fichier vaut donc
				/// boneWeight[k] * (1 - somme des 4 poids d'ici).
				NkVector<float32> extraJoints;
				NkVector<float32> extraWeights; ///< Poids des os au-delà des quatre premiers.

				// ── Morph targets (rempli si primitives[].targets presents) ──────
				/// @brief Deltas PAR VERTEX GLOBAL (paralleles a `vertices`, memes offsets
				/// baseVertex que les submeshes ; zeros pour les primitives sans
				/// targets). Deltas BAKES world comme les positions/normales.
				struct NkGLTFMorphTarget {
						NkVector<NkVec3f> dPos;	   ///< delta POSITION (taille = vertices)
						NkVector<NkVec3f> dNormal; ///< delta NORMAL (taille = vertices, zeros si absent)
				};

				bool hasMorphs = false; ///< Vrai si le maillage porte des formes clés.
				NkVector<NkGLTFMorphTarget> morphTargets; ///< Les formes clés.
				NkVector<float32> morphDefaultWeights; ///< mesh.weights (0 si absent)
				/// @brief (2026-10-02, rig 3D) Les NOMS des cibles : mesh.extras.targetNames, la
				/// convention de Blender et des exporteurs courants. VIDE si le fichier
				/// n'en donne pas (les cibles restent indexees).
				NkVector<NkString> morphNames;
				int32 morphNode = -1; ///< node portant le mesh morphe (cible WEIGHTS)

				// ── Scene graph + animations (pour evaluer la pose a un temps t) ──
				NkVector<NkGLTFNode> nodes;			  ///< tous les nodes (TRS + children)
				NkVector<NkGLTFAnimation> animations; ///< animations[]

				/// @brief ── (24/11/2026, nkcraft-import-complet) LA HIERARCHIE DU FICHIER, pour un import qui la garde
				///        ──
				/// Membres AJOUTES (les lecteurs et consommateurs d'avant ne les voient pas). `subMeshNode`, parallele
				/// a
				/// `subMeshes` : le node qui porte la tranche (-1 : aucun, tranche qu'aucun node ne reference).
				/// `subMeshBaked` (parallele) : 1 si la matrice MONDE de ce node a ete CUITE dans les sommets de la
				/// tranche, 0 sinon (tranche skinnee : la norme glTF ignore la transformation de son node).
				/// `sceneRoots`
				/// : les racines de la scene, dans l'ordre du fichier. VIDES chez un lecteur qui ne les remplit pas :
				/// l'import de NKCraft garde alors son chemin a plat (NkImportCreate).
				NkVector<int32> subMeshNode;
				NkVector<uint8> subMeshBaked; ///< Vrai pour chaque sous-maillage dont la pose a été cuite.
				NkVector<int32> sceneRoots; ///< Les nœuds racines de la scène.
				/// @brief (etape 2) `subMeshSkinned`, parallele a `subMeshes` : 1 si la tranche est REELLEMENT skinnee
				///        (ses
				/// sommets suivent des os) -- distinct de « non cuite » : un objet statique d'un fichier a peau n'est
				/// pas cuit non plus (FBX), et il ne doit pas recevoir de peau.
				NkVector<uint8> subMeshSkinned;
				/// @brief (24/11/2026, etape 2) `nodeWorld` (optionnel, parallele a `nodes`) : le MONDE de chaque node
				///        dans
				/// l'espace final du pivot quand le lecteur le connait mieux que la composition de ses TRS (FBX :
				/// pivots, unite et axes du fichier). VIDE : l'import compose les TRS (glTF).
				NkVector<NkMat4f> nodeWorld;

				/// @brief Copie desactivee (NkImage non copiable) : passe par reference.
				NkGLTFMeshData() = default;
				/// @brief Pas de copie.
				NkGLTFMeshData(const NkGLTFMeshData &) = delete;
				/// @brief Pas d'affectation par copie.
				NkGLTFMeshData &operator=(const NkGLTFMeshData &) = delete;
				/// @brief (05/10) Deplacable : la scene de NkAnimaEditor echange ses personnages.
				NkGLTFMeshData(NkGLTFMeshData &&) = default;
				/// @brief Affectation par déplacement.
				NkGLTFMeshData &operator=(NkGLTFMeshData &&) = default;

				/// @brief Dit si le chargement a donné un maillage.
				/// @return Vrai si oui.
				bool IsValid() const {
					return !vertices.Empty();
				}
		};

		// ── Evaluation de pose squelettique ──────────────────────────────────
		/// @brief Echantillonne l'animation `animIdx` au temps `t` (boucle sur la duree),
		/// recompose les transforms locales de chaque node, calcule les transforms
		/// globales (hierarchie), puis ecrit dans `outBones` (taille = nb joints)
		/// les joint matrices = globalTransform(joint) * inverseBind(joint).
		/// Si `animIdx < 0` ou aucune animation : produit la BIND POSE (joints a
		/// partir des TRS statiques des nodes).
		/// Retourne false si data non skinnee.
		bool EvaluateGLTFPose(const NkGLTFMeshData &data, int32 animIdx, float32 t, NkVector<NkMat4f> &outBones);

		// ── Transforms MONDE par joint (pour l'IK + rendu squelette) ──────────
		/// @brief Comme EvaluateGLTFPose mais sort les matrices MONDE de chaque joint
		/// (= globalTransform(joint), SANS l'inverseBind) dans `outWorld`, et le
		/// parent de chaque joint EN INDICE DE JOINT (ou -1) dans `outParentJoint`.
		/// La position monde d'un joint = colonne translation de outWorld[j].
		/// Sert a NkIKSystem (chaine sur un membre reel) et au debug-draw squelette.
		/// Retourne false si data non skinnee.
		bool EvaluateGLTFWorldJoints(const NkGLTFMeshData &data, int32 animIdx, float32 t, NkVector<NkMat4f> &outWorld,
									 NkVector<int32> &outParentJoint);

		// ── Morph targets ─────────────────────────────────────────────────────
		// Echantillonne les canaux WEIGHTS de l'animation `animIdx` au temps `t`
		// (boucle sur la duree) et ecrit les poids dans `outWeights` (taille =
		// nb de morph targets). Si animIdx < 0, pas d'animation ou pas de canal
		// WEIGHTS : sort morphDefaultWeights (ou des zeros). LINEAR/STEP ;
		// CUBICSPLINE traite comme LINEAR (valeur centrale). Retourne false si
		// data sans morph targets.
		/// @brief Évalue les poids des formes clés d'une animation.
		/// @param data Le modèle.
		/// @param animIdx Rang de l'animation.
		/// @param t Instant, en secondes.
		/// @param outWeights Reçoit les poids.
		/// @return Faux si l'animation ne porte pas de poids.
		bool EvaluateGLTFMorphWeights(const NkGLTFMeshData &data, int32 animIdx, float32 t,
									  NkVector<float32> &outWeights);

		/// @brief Applique les morph targets sur CPU : outVerts = vertices de base +
		/// somme(weights[i] * deltas[i]) (positions ET normales, normales
		/// renormalisees). `outVerts` est redimensionne. Le resultat s'uploade
		/// via NkMeshSystem::UpdateVertices(mesh, outVerts.Data(), count).
		/// count = min(weightCount, morphTargets.Size()). Retourne false si
		/// data sans morph targets.
		bool ApplyGLTFMorphCPU(const NkGLTFMeshData &data, const float32 *weights, uint32 weightCount,
							   NkVector<NkVertex3D> &outVerts);

		/// @brief Variante SKINNEE : base = data.skinnedVertices (parallele a vertices,
		/// memes deltas par index global). Le morph s'applique AVANT le skinning
		/// GPU : uploader outVerts sur le VBO skinne (mesh dynamic), les bones
		/// (boneIdx/boneWeight) sont preserves tels quels. C'est le chemin
		/// "visage morphe sur personnage squelette" (NkAnima).
		bool ApplyGLTFMorphCPUSkinned(const NkGLTFMeshData &data, const float32 *weights, uint32 weightCount,
									  NkVector<NkVertexSkinned> &outVerts);

		/// @brief Charge un fichier glTF 2.0 (.gltf ou .glb) dans `out`.
		/// path : chemin du fichier (les .bin externes sont resolus relativement
		///        au dossier de `path`).
		/// Retourne true si au moins une primitive a ete chargee.
		/// En cas d'echec (fichier introuvable, JSON invalide, aucune geometrie),
		/// retourne false et log un warning ; `out` reste vide.
		/// (02/12/2026) L'ENROULEMENT RENDU EST CELUI DU DEPOT, pas celui du fichier : la norme glTF
		/// enroule CCW vu de dehors, le depot a l'inverse (le dessus de NkMeshSystem::CreatePlaneMesh) ; les deux
		/// derniers indices de chaque triangle sont echanges au chargement, les sommets et les normales ne changent
		/// pas. Un appelant ne retourne donc plus rien lui-meme. NK_IMPORT_GLTF_SANS_ENROULEMENT=1 garde l'ordre du
		/// fichier (la contre-epreuve). Banc : NkIslandDemo --banc=enroulement (e6).
		bool LoadGLTF(const NkString &path, NkGLTFMeshData &out);

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKGLTFLOADER_H__
