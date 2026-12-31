/**
 * @file NkRoadSurface.h
 * @brief Chaussée telle que la roue la sent : carte de relief, d'eau et de matières posée sur le sol, enveloppe du
 *        pneu, route dégradée par calcul.
 * @details Demande de Rodolf (13/11, RECONSTRUCTION_3D_VIDEO.md §7) : « modéliser les trous
 *          et la nature dégradée de la route, avec leurs effets quand les véhicules
 *          roulent ». Ce fichier porte la partie PHYSIQUE ; le relevé tiré d'une vidéo
 *          viendra remplir la même carte plus tard.
 *
 *          CE QUE LE VÉHICULE NE SAVAIT PAS FAIRE (mesuré dans le code le 16/11) :
 *            - chaque roue lance bien son rayon, mais un terrain en champ de hauteur
 *              (NK_ShapeType_Heightfield_3D) est lu par le rayon du monde comme SA BOÎTE ENGLOBANTE
 *              (NkCollisionWorld.cpp, « concave non géré -> AABB ») : une route au
 *              centimètre aurait été lue plate ;
 *            - une roue y est un POINT : une fissure de 1 cm l'aurait fait tomber ;
 *            - un seul `mu` pour les quatre roues : aucune matière sous la roue.
 *
 *          LE CHOIX : une SURCOUCHE posée sur le sol que le rayon touche déjà.
 *            La carte ne remplace pas le sol de collision (boîte, plan, trimesh) : elle
 *            dit de combien la chaussée s'écarte de lui (`relief`, + bosse, − trou), ce
 *            qu'elle est (`matiere`) et l'eau qui la couvre (`eau`). Le véhicule garde son
 *            rayon ; quand une carte est posée, il corrige le point touché. Sans carte, il
 *            n'appelle rien d'ici : le chemin d'avant, au bit.
 *
 *          LA ROUE EST UN ANNEAU, PAS UN POINT (l'« enveloppe » du pneu) :
 *            un anneau rigide de rayon R ne descend pas dans une fente plus étroite que
 *            lui. Pour une position s le long de l'avant de la roue, le sol au point s ne
 *            peut soulever le centre que de relief(s) − (R − sqrt(R² − s²)). Le centre
 *            repose sur le MAXIMUM de cette quantité sur la bande |s| <= 0,7 R, et sur la
 *            largeur du pneu (trois lignes). Conséquences voulues, et mesurées par le banc :
 *              - une fissure de 1 cm ne fait presque rien (l'anneau la franchit) ;
 *              - un nid-de-poule de 30 cm fait plonger la roue ;
 *              - au bord d'une marche, le contact est EN AVANT de l'axe : la normale
 *                penche vers l'arrière et freine la voiture (le choc d'un rebord).
 *
 *          LES MATIÈRES : deux facteurs par matière, sur le `mu` du pneu et sur la
 *          résistance au roulement. Les valeurs sont des ORDRES DE GRANDEUR de la
 *          littérature courante (bitume sec 0,8-0,9 ; mouillé 0,5-0,6 ; gravier 0,6 ;
 *          terre 0,6-0,7 ; boue 0,2-0,4 ; roulement : bitume 0,010-0,015, gravier 0,02,
 *          piste 0,03-0,05, boue 0,1 et plus) : à CALER sur mesure, pas des constantes
 *          établies. Écrites ici une seule fois, lues partout.
 * @ingroup PhysicsModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKPHYSICS_NKROADSURFACE_H__
#define __NKENTSEU_NKPHYSICS_NKROADSURFACE_H__
#include "NKPhysics/NkPhysicsTypes.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace physics {

		/**
		 * @brief Matières de la chaussée sous une roue : bitume sec (la référence), bitume fissuré, latérite, gravier,
		 *        boue, flaque (NK_RoadMaterial_Count en donne le nombre).
		 * @ingroup PhysicsModule
		 */
		enum class NkRoadMaterial : uint8 {
			NK_RoadMaterial_Asphalt = 0,   ///< bitume sec, la référence (facteurs 1, 1)
			NK_RoadMaterial_Asphalt_Crack, ///< faïençage : un peu moins d'adhérence, un peu plus de roulement
			NK_RoadMaterial_Laterite,	   ///< la couche de fond mise à nu (sèche)
			NK_RoadMaterial_Gravel,		   ///< graviers libres
			NK_RoadMaterial_Mud,		   ///< latérite mouillée : la saison des pluies
			NK_RoadMaterial_Puddle,		   ///< eau sur la chaussée (le fond peut être un trou)
			NK_RoadMaterial_Count ///< Nombre de matières.
		};

		/**
		 * @brief Loi d'une matière : facteur sur le mu du pneu (grip) et facteur sur la résistance au roulement
		 *        (rolling).
		 * @ingroup PhysicsModule
		 */
		struct NkRoadMaterialLaw {
				float32 grip = 1.f;	   ///< facteur sur le mu du pneu
				float32 rolling = 1.f; ///< facteur sur la résistance au roulement C_rr
		};

		// La table, une seule fois. Matière inconnue -> bitume (1, 1).
		/**
		 * @brief Loi d'une matière, lue dans la table unique du module.
		 * @param m Matière.
		 * @return Les facteurs (adhérence, roulement) : bitume (1 ; 1), bitume fissuré (0,90 ; 1,2), latérite (0,70 ;
		 *         2,5), gravier (0,60 ; 2), boue (0,30 ; 8), flaque (0,55 ; 2) ; une matière inconnue vaut le bitume.
		 */
		NkRoadMaterialLaw NkRoadMaterialLawOf(NkRoadMaterial m) noexcept;
		/**
		 * @brief Nom court d'une matière.
		 * @param m Matière.
		 * @return « bitume », « bitume_fissure », « laterite », « gravier », « boue », « flaque », ou « inconnue ».
		 */
		const char *NkRoadMaterialName(NkRoadMaterial m) noexcept;

		// Ce que la chaussée rend à UNE roue, à un instant.
		/**
		 * @brief Ce que la chaussée rend à une roue à un instant : hauteur de l'enveloppe au-dessus du sol touché,
		 *        point de contact le long de l'avant de la roue, facteurs de la matière sous l'axe, eau sous l'axe,
		 *        matière.
		 * @ingroup PhysicsModule
		 */
		struct NkRoadContact {
				float32 offset = 0.f; ///< m : hauteur de l'enveloppe au-dessus du sol touché (+ bosse, − trou)
				float32 sAlong = 0.f; ///< m : où l'anneau touche, le long de l'avant de la roue (0 = sous l'axe)
				float32 grip = 1.f;	  ///< facteurs de la matière sous l'axe
				float32 rolling = 1.f; ///< Facteur de résistance au roulement sous l'axe.
				float32 water = 0.f; ///< m d'eau sous l'axe (0 = sec)
				NkRoadMaterial material = NkRoadMaterial::NK_RoadMaterial_Asphalt; ///< Matière sous l'axe.
		};

		/**
		 * @brief Carte de chaussée posée à plat dans le plan XZ du monde, par-dessus le sol que les rayons des roues
		 *        touchent : relief (+ bosse, − trou, relatif à ce sol), profondeur d'eau et matière en chaque nœud
		 *        d'une grille régulière.
		 * @ingroup PhysicsModule
		 */
		class NkRoadSurface {
			public:
				// Coin (x min, z min) en MONDE, pas de cellule (m), nombre de NŒUDS par axe (l'étendue vaut
				// pas × (nœuds − 1) : SizeX, SizeZ ; « nombre de cellules » écrit ici avant le 24/12 était inexact).
				// La carte est posée à plat dans le plan XZ du monde ; elle s'ajoute au
				// sol que le rayon touche, quelle que soit sa hauteur.
				/**
				 * @brief Alloue la carte et la remet à neuf (relief 0, pas d'eau, bitume partout).
				 * @param originX Abscisse x du premier nœud (coin x min), en repère monde.
				 * @param originZ Coordonnée z du premier nœud (coin z min), en repère monde.
				 * @param cell Pas de la grille en mètres (1e-4 au moins).
				 * @param nx Nombre de nœuds le long de X (2 au moins pour une carte lisible).
				 * @param nz Nombre de nœuds le long de Z (2 au moins pour une carte lisible).
				 */
				void Create(float32 originX, float32 originZ, float32 cell, uint32 nx, uint32 nz);
				// (25/11/2026) DÉPLACE la carte sans réallouer : nouvelle origine, mêmes
				// cellule et taille, valeurs remises à celles d'une carte neuve (Clear). Create, lui,
				// réalloue ses trois tableaux : ~2 ms pour 481 x 481 nœuds, mesuré par le banc de la
				// chaussée de l'île (NkIslandDemo --banc=chaussee, c4), où une carte locale suit la voiture.
				/**
				 * @brief Déplace la carte sans réallouer : nouvelle origine, même pas et même taille, valeurs remises à
				 *        neuf (Clear).
				 * @param originX Nouvelle abscisse x du premier nœud, en repère monde.
				 * @param originZ Nouvelle coordonnée z du premier nœud, en repère monde.
				 */
				void Realign(float32 originX, float32 originZ) noexcept;

				/**
				 * @brief Nombre de nœuds le long de X.
				 * @return Ce nombre.
				 */
				uint32 Nx() const noexcept {
					return mNx;
				}

				/**
				 * @brief Nombre de nœuds le long de Z.
				 * @return Ce nombre.
				 */
				uint32 Nz() const noexcept {
					return mNz;
				}

				/**
				 * @brief Pas de la grille.
				 * @return Le pas, en mètres.
				 */
				float32 Cell() const noexcept {
					return mCell;
				}

				/**
				 * @brief Abscisse x du premier nœud.
				 * @return L'abscisse, en repère monde.
				 */
				float32 OriginX() const noexcept {
					return mX0;
				}

				/**
				 * @brief Coordonnée z du premier nœud.
				 * @return La coordonnée, en repère monde.
				 */
				float32 OriginZ() const noexcept {
					return mZ0;
				}

				/**
				 * @brief Étendue de la carte le long de X.
				 * @return Pas × (nœuds − 1), en mètres ; 0 pour une carte vide.
				 */
				float32 SizeX() const noexcept {
					return mCell * (float32)(mNx > 0 ? mNx - 1u : 0u);
				}

				/**
				 * @brief Étendue de la carte le long de Z.
				 * @return Pas × (nœuds − 1), en mètres ; 0 pour une carte vide.
				 */
				float32 SizeZ() const noexcept {
					return mCell * (float32)(mNz > 0 ? mNz - 1u : 0u);
				}

				// Accès aux échantillons (i le long de X, k le long de Z). Après des
				// écritures directes, appeler RefreshBounds().
				/**
				 * @brief Relief d'un nœud, en écriture. Après des écritures directes, appeler RefreshBounds.
				 * @param i Indice du nœud le long de X, inférieur à Nx() (aucun contrôle).
				 * @param k Indice du nœud le long de Z, inférieur à Nz() (aucun contrôle).
				 * @return Le relief du nœud, en mètres (+ bosse, − trou).
				 */
				float32 &Relief(uint32 i, uint32 k) noexcept {
					return mRelief[Idx(i, k)];
				}

				/**
				 * @brief Relief d'un nœud.
				 * @param i Indice du nœud le long de X, inférieur à Nx() (aucun contrôle).
				 * @param k Indice du nœud le long de Z, inférieur à Nz() (aucun contrôle).
				 * @return Le relief du nœud, en mètres.
				 */
				float32 Relief(uint32 i, uint32 k) const noexcept {
					return mRelief[Idx(i, k)];
				}

				/**
				 * @brief Profondeur d'eau d'un nœud, en écriture.
				 * @param i Indice du nœud le long de X, inférieur à Nx() (aucun contrôle).
				 * @param k Indice du nœud le long de Z, inférieur à Nz() (aucun contrôle).
				 * @return La profondeur d'eau, en mètres.
				 */
				float32 &Water(uint32 i, uint32 k) noexcept {
					return mWater[Idx(i, k)];
				}

				/**
				 * @brief Profondeur d'eau d'un nœud.
				 * @param i Indice du nœud le long de X, inférieur à Nx() (aucun contrôle).
				 * @param k Indice du nœud le long de Z, inférieur à Nz() (aucun contrôle).
				 * @return La profondeur d'eau, en mètres.
				 */
				float32 Water(uint32 i, uint32 k) const noexcept {
					return mWater[Idx(i, k)];
				}

				/**
				 * @brief Matière d'un nœud.
				 * @param i Indice du nœud le long de X, inférieur à Nx() (aucun contrôle).
				 * @param k Indice du nœud le long de Z, inférieur à Nz() (aucun contrôle).
				 * @return La matière du nœud.
				 */
				NkRoadMaterial Material(uint32 i, uint32 k) const noexcept {
					return (NkRoadMaterial)mMat[Idx(i, k)];
				}

				/**
				 * @brief Change la matière d'un nœud.
				 * @param i Indice du nœud le long de X, inférieur à Nx() (aucun contrôle).
				 * @param k Indice du nœud le long de Z, inférieur à Nz() (aucun contrôle).
				 * @param m Nouvelle matière.
				 */
				void SetMaterial(uint32 i, uint32 k, NkRoadMaterial m) noexcept {
					mMat[Idx(i, k)] = (uint8)m;
				}

				// Remet la carte à neuf : relief 0, pas d'eau, bitume partout.
				/**
				 * @brief Remet la carte à neuf : relief 0, pas d'eau, bitume partout, plus haute bosse à 0.
				 */
				void Clear() noexcept;
				// Bosse la plus haute (m, >= 0) : le véhicule allonge son rayon d'autant.
				/**
				 * @brief Recalcule la plus haute bosse (le plus grand relief, 0 au moins) ; le véhicule allonge ses
				 *        rayons d'autant.
				 */
				void RefreshBounds() noexcept;

				/**
				 * @brief Plus haute bosse calculée par le dernier RefreshBounds (ou remise à 0 par Create et Clear).
				 * @return La hauteur, en mètres, 0 au moins.
				 */
				float32 MaxBump() const noexcept {
					return mMaxBump;
				}

				// Lectures en un point du monde. Hors carte : relief 0, sec, bitume.
				/**
				 * @brief Indique si un point du monde est sur la carte, bords compris.
				 * @param x Abscisse x du point, en repère monde.
				 * @param z Coordonnée z du point, en repère monde.
				 * @return true si le point est dans l'étendue de la carte ; false sinon, ou si la carte a moins de deux
				 *         nœuds sur un axe.
				 */
				bool Inside(float32 x, float32 z) const noexcept;
				/**
				 * @brief Relief en un point du monde, interpolé bilinéairement.
				 * @param x Abscisse x du point, en repère monde.
				 * @param z Coordonnée z du point, en repère monde.
				 * @return Le relief en mètres ; 0 hors carte.
				 */
				float32 SampleRelief(float32 x, float32 z) const noexcept; // bilinéaire
				/**
				 * @brief Profondeur d'eau en un point du monde, interpolée bilinéairement.
				 * @param x Abscisse x du point, en repère monde.
				 * @param z Coordonnée z du point, en repère monde.
				 * @return La profondeur en mètres ; 0 hors carte.
				 */
				float32 SampleWater(float32 x, float32 z) const noexcept; // bilinéaire
				/**
				 * @brief Hauteur visible en un point du monde : relief plus eau.
				 * @param x Abscisse x du point, en repère monde.
				 * @param z Coordonnée z du point, en repère monde.
				 * @return La hauteur en mètres ; 0 hors carte.
				 */
				float32 SampleVisible(float32 x, float32 z) const noexcept; // relief + eau : ce que l'œil voit
				/**
				 * @brief Matière du nœud le plus proche d'un point du monde.
				 * @param x Abscisse x du point, en repère monde.
				 * @param z Coordonnée z du point, en repère monde.
				 * @return La matière ; NK_RoadMaterial_Asphalt hors carte.
				 */
				NkRoadMaterial SampleMaterial(float32 x, float32 z) const noexcept; // cellule la plus proche

				// L'ENVELOPPE : anneau rigide de rayon `radius`, de largeur `width`, dont
				// l'axe est au-dessus de (x, z) et qui avance selon (fx, fz) (horizontal,
				// normalisé ici). Rend false hors carte (le véhicule ne change alors rien).
				/**
				 * @brief Contact de l'enveloppe d'une roue : un anneau rigide de rayon radius et de largeur width, dont
				 *        l'axe est au-dessus de (x, z) et qui avance selon (fx, fz). Le centre repose sur le maximum de
				 *        relief(s) − (R − √(R² − s²)) le long de la bande |s| ≤ 0,7 R, lu sur trois lignes à travers la
				 *        largeur ; une fente plus étroite que l'anneau est franchie.
				 * @param x Abscisse x de l'axe de la roue, en repère monde.
				 * @param z Coordonnée z de l'axe de la roue, en repère monde.
				 * @param fx Composante x de la direction d'avance (horizontale, normalisée ici ; nulle, elle devient
				 *           +z).
				 * @param fz Composante z de la direction d'avance.
				 * @param radius Rayon de la roue, en mètres (1 mm au moins).
				 * @param width Largeur du pneu, en mètres ; 0 ou moins : une seule ligne, sous l'axe.
				 * @param out Reçoit le contact (hauteur de l'enveloppe, point de contact, matière, facteurs et eau sous
				 *            l'axe).
				 * @return false si l'axe est hors carte (out n'est pas touché) ; true sinon.
				 */
				bool Contact(float32 x, float32 z, float32 fx, float32 fz, float32 radius, float32 width,
							 NkRoadContact &out) const noexcept;

			private:
				uint32 Idx(uint32 i, uint32 k) const noexcept {
					return k * mNx + i;
				}

				float32 Bilinear(const NkVector<float32> &a, float32 x, float32 z) const noexcept;

				float32 mX0 = 0.f, mZ0 = 0.f, mCell = 0.01f;
				uint32 mNx = 0, mNz = 0;
				NkVector<float32> mRelief; // m, + bosse, − trou (relatif au sol touché)
				NkVector<float32> mWater;  // m, profondeur d'eau (>= 0)
				NkVector<uint8> mMat;	   // NkRoadMaterial
				float32 mMaxBump = 0.f;
		};

		// ── LA DÉGRADATION PAR CALCUL (Rodolf : « c'est même aussi ce que je dis ») ──
		// Une route usée, DÉTERMINISTE depuis (graine, usure, pluie) : la même graine
		// donne la même route au bit. Les défauts possibles sont TOUS tirés d'abord
		// (positions, tailles, seuils), quelle que soit l'usure ; un défaut n'est
		// ACTIF que si son seuil est sous l'usure. Donc la route à usure 0,8 contient
		// les défauts de la route à usure 0,4, plus d'autres, plus profonds : une
		// route ne guérit pas en vieillissant.
		/**
		 * @brief Réglages d'une route usée par calcul : graine, usure (0 neuve, 1 détruite), pluie (0 sec, 1 saison des
		 *        pluies, trous pleins). Tous les défauts possibles sont tirés d'abord ; un défaut n'est actif que si
		 *        son seuil est sous l'usure, donc une route plus usée garde les défauts d'une route moins usée.
		 * @ingroup PhysicsModule
		 */
		struct NkRoadWear {
				uint32 seed = 1; ///< Graine du tirage.
				float32 wear = 0.f; ///< 0 = route neuve, 1 = route détruite
				float32 rain = 0.f; ///< 0 = sec, 1 = saison des pluies : les trous sont pleins à ras bord
		};

		// Remplit toute la carte (la route occupe sa largeur en X, sa longueur en Z).
		/**
		 * @brief Remplit toute la carte d'une route usée, déterministe : la même graine donne la même route au bit. La
		 *        route occupe la largeur de la carte en X et sa longueur en Z. Commence par Clear et finit par
		 *        RefreshBounds ; une carte de moins de deux nœuds sur un axe reste vide.
		 * @param s Carte remplie.
		 * @param w Réglages d'usure.
		 */
		void NkRoadDegrade(NkRoadSurface &s, const NkRoadWear &w) noexcept;

	} // namespace physics
} // namespace nkentseu

#endif // __NKENTSEU_NKPHYSICS_NKROADSURFACE_H__
