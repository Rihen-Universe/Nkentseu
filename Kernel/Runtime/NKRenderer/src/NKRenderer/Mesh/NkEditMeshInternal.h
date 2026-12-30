/**
 * @file NkEditMeshInternal.h
 * @brief NkEditMesh : ce que ses unités de compilation partagent (table à plat et aides géométriques).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once


#include "NkEditMesh.h"
#include "NKRenderer/Mesh/NkMeshCleanup.h" // (18/11/2026) commandes de nettoyage
#include "NKRenderer/Tools/MeshSculpt/NkMeshSculpt.h"
#include "NKContainers/Associative/NkHashMap.h"
#include "NKTime/NkChrono.h" // sonde de phases de l'entonnoir (NK_BFP_PHASES)
#include <cstdlib>			 // getenv

#include <stddef.h> // offsetof : parametres adressables par nom
#include <cmath>	// cosf / sinf / atan2f : profils d'arc du bevel, rotations du spin

namespace nkentseu {
	namespace renderer {

		// ── TABLE PLATE uint64 -> uint32, POUR LES TROIS POINTS CHAUDS ────────
		/// @brief POURQUOI UNE TABLE DE PLUS ALORS QUE `NkHashMap` EXISTE, ET MARCHE
		/// `NkHashMap` est CORRECT ici depuis la correction du melangeur (Q73). Ce
		/// qu'on lui reproche n'est pas sa justesse mais son COUT PAR ENTREE : c'est
		/// une table CHAINEE, un noeud alloue par insertion. Le banc `--perf` le
		/// mesure hors moteur : 131 072 insertions, MEME avec `Reserve`, 25,6 ms
		/// soit ~195 ns par entree. Une extrusion de 3 faces sur 65 536 faces passe
		/// par 262 144 de ces insertions (LinkTwins) plus 66 049 (BuildVertexMerge) :
		/// la table EST le cout de l'operation.
		///
		/// Ici : adressage ouvert, sondage lineaire, un seul bloc contigu, AUCUNE
		/// allocation par entree. 16 octets par case, donc 4 cases par ligne de
		/// cache : un sondage rate reste dans la ligne deja chargee.
		///
		/// ⚠ CE QU'ELLE NE CHANGE PAS, ET C'EST LA CONDITION POUR L'ADOPTER.
		/// Les trois appelants ont tous la meme regle : LA PREMIERE INSERTION GAGNE
		/// (`canon[i] = i` au premier passage, `map.Find(opp)` avant d'inserer,
		/// `seen.Find(key)` avant de creer l'arete). Cette regle ne depend QUE de
		/// l'ordre de la boucle appelante, jamais de l'ordre des seaux : donc
		/// remplacer la table ne peut pas changer un seul resultat. C'est
		/// exactement ce que la reference du harnais (274 lignes, dont les cinq
		/// empreintes `aretes/`) est la pour attester : elle est comparee octet pour
		/// octet, et le hachage de Catmull-Clark a deja montre en Q73 qu'un
		/// changement d'ordre d'iteration s'y voit.
		///
		/// Elle n'expose ni iteration ni suppression : les trois appelants n'en ont
		/// pas besoin, et une iteration reintroduirait precisement la dependance a
		/// l'ordre des seaux qui a coute une re-etalonnage de reference en Q73.
		class NkEmFlatMap {
			public:
				/// @brief Construit une table de hachage plate.
				/// @param hint Borne supérieure du nombre de clés.
				explicit NkEmFlatMap(uint32 hint) {
					uint32 cap = 16u;
					// Charge maximale 1/2 : au-dela, le sondage lineaire s'allonge
					// vite. `hint` est une BORNE SUPERIEURE chez les trois appelants,
					// donc la table ne grandira normalement jamais.
					while (cap < (hint + 1u) * 2u && cap < 0x40000000u)
						cap <<= 1;
					Alloc(cap);
				}

				/// @brief Cherche une clé.
				/// @param k La clé.
				/// @return L'adresse de la valeur, ou nul si la clé est absente.
				const uint32 *Find(uint64 k) const {
					uint32 i = Slot(k);
					while (mSlots[i].used) {
						if (mSlots[i].key == k)
							return &mSlots[i].val;
						i = (i + 1u) & mMask;
					}
					return nullptr;
				}

				/// @brief N'ECRASE PAS une cle deja presente : c'est la regle « la premiere
				/// insertion gagne » des trois appelants, posee ici une seule fois
				/// plutot que re-decidee trois fois par un `if (!found)` a cote.
				void Insert(uint64 k, uint32 v) {
					if (mSize * 2u >= mCap)
						Grow();
					uint32 i = Slot(k);
					while (mSlots[i].used) {
						if (mSlots[i].key == k)
							return;
						i = (i + 1u) & mMask;
					}
					mSlots[i].key = k;
					mSlots[i].val = v;
					mSlots[i].used = 1u;
					++mSize;
				}

				/// @brief Le nombre de clés rangées.
				/// @return Le compte.
				uint32 Size() const {
					return mSize;
				}

			private:
				struct Case {
						uint64 key = 0;
						uint32 val = 0;
						uint32 used = 0;
				};

				// splitmix64 : le MEME finisseur que celui pose dans NkHashMap en Q73,
				// et pour la meme raison : la cle d'arete `(lo << 32) | hi` a des bits
				// bas qui valent `lo ^ hi`, minuscules entre sommets voisins. Un modulo
				// par puissance de deux ne regarderait que ceux-la : 131 072 aretes dans
				// 18 seaux. Ce n'est pas une precaution, c'est le defaut deja paye.
				static uint64 Blend(uint64 x) {
					x += 0x9E3779B97F4A7C15ull;
					x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
					x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
					return x ^ (x >> 31);
				}

				uint32 Slot(uint64 k) const {
					return (uint32)(Blend(k) & (uint64)mMask);
				}

				void Alloc(uint32 cap) {
					mCap = cap;
					mMask = cap - 1u;
					mSize = 0;
					mStore.Resize(cap);
					for (uint32 i = 0; i < cap; ++i) {
						mStore[i].key = 0;
						mStore[i].val = 0;
						mStore[i].used = 0;
					}
					mSlots = mStore.Data();
				}

				void Grow() {
					NkVector<Case> old;
					old.Resize(mCap);
					for (uint32 i = 0; i < mCap; ++i)
						old[i] = mStore[i];
					const uint32 oldCapacity = mCap;
					Alloc(mCap << 1);
					for (uint32 i = 0; i < oldCapacity; ++i)
						if (old[i].used)
							Insert(old[i].key, old[i].val);
				}

				NkVector<Case> mStore;
				Case *mSlots = nullptr;
				uint32 mCap = 0, mMask = 0, mSize = 0;
		};

		/// @brief Une tangente unitaire perpendiculaire à une normale.
		/// @param n La normale.
		/// @return La tangente.
		NkVec3f NkEmOrthoTangent(const NkVec3f &n);
		/// @brief Produit vectoriel des deux côtés d'un triangle.
		/// @param p0 Premier sommet.
		/// @param p1 Deuxième sommet.
		/// @param p2 Troisième sommet.
		/// @return La normale non normalisée, de norme double de l'aire.
		NkVec3f NkEmFaceCross(const NkVec3f &p0, const NkVec3f &p1, const NkVec3f &p2);
		/// @brief Les attributs d'une face neuve déduits de ses voisines.
		/// @param mats Matériaux des voisines.
		/// @param smooths Lissages des voisines.
		/// @param traits Autres attributs des voisines.
		/// @param weights Poids (aire) des voisines.
		/// @param n Nombre de voisines.
		/// @param outLost Reçoit le nombre de voisines dont le matériau est perdu.
		/// @return Les attributs retenus.
		NkEditMesh::FaceAttrib EMAttribFromNeighbours(const uint16 *mats, const uint8 *smooths,
															  const uint8 *traits, const float32 *weights, uint32 n,
															  uint32 *outLost);
		/// @brief Le matériau dominant par le poids.
		/// @param mats Matériaux.
		/// @param weights Poids.
		/// @param n Nombre.
		/// @return Le matériau retenu.
		uint16 EMMaterialDominant(const uint16 *mats, const float32 *weights, uint32 n);
		/// @brief Le lissage d'une face fusionnée.
		/// @param smooths Lissages des faces.
		/// @param n Nombre.
		/// @return Le lissage retenu.
		uint8 EMSmoothMerged(const uint8 *smooths, uint32 n);
		/// @brief Compte les faces dont le matériau n'est pas gardé.
		/// @param mats Matériaux.
		/// @param n Nombre.
		/// @param kept Matériau gardé.
		/// @return Le compte.
		uint32 EMMaterialLost(const uint16 *mats, uint32 n, uint16 kept);
		/// @brief Convertit le maillage en polygones à sommets soudés.
		/// @param m Le maillage.
		/// @param pv Reçoit les sommets soudés.
		/// @param fs Reçoit le début de chaque face.
		/// @param fv Reçoit les sommets des faces.
		/// @param vsel Reçoit la sélection des sommets.
		/// @param wmap Reçoit la table ancien sommet vers sommet soudé.
		/// @param ofm Reçoit les attributs des faces, nul si inutiles.
		void EMToWeldedPolygons(const NkEditMesh &m, NkVector<NkVertex3D> &pv, NkVector<uint32> &fs,
										NkVector<uint32> &fv, NkVector<uint8> &vsel, NkVector<uint32> &wmap,
										NkVector<NkEditMesh::FaceAttrib> *ofm = nullptr);
		/// @brief La diagonale de la boîte englobante des sommets.
		/// @param pv Les sommets.
		/// @return La longueur.
		float32 EMBBoxDiag(const NkVector<NkVertex3D> &pv);
		/// @brief Normalise un vecteur.
		/// @param v Le vecteur.
		/// @return Le vecteur unitaire.
		NkVec3f EMNorm(const NkVec3f &v);
	} // namespace renderer
} // namespace nkentseu
