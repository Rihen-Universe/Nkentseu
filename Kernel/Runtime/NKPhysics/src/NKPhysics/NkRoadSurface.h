// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
#pragma once
// =============================================================================
// NkRoadSurface.h — la chaussée telle que la ROUE la sent (16/11/2026).
//
// Demande de Rodolf (13/11, RECONSTRUCTION_3D_VIDEO.md §7) : « modéliser les trous
// et la nature dégradée de la route, avec leurs effets quand les véhicules
// roulent ». Ce fichier porte la partie PHYSIQUE ; le relevé tiré d'une vidéo
// viendra remplir la même carte plus tard.
//
// CE QUE LE VÉHICULE NE SAVAIT PAS FAIRE (mesuré dans le code le 16/11) :
//   - chaque roue lance bien son rayon, mais un terrain en champ de hauteur
//     (NK_ShapeType_Heightfield_3D) est lu par le rayon du monde comme SA BOÎTE ENGLOBANTE
//     (NkCollisionWorld.cpp, « concave non géré -> AABB ») : une route au
//     centimètre aurait été lue plate ;
//   - une roue y est un POINT : une fissure de 1 cm l'aurait fait tomber ;
//   - un seul `mu` pour les quatre roues : aucune matière sous la roue.
//
// LE CHOIX : une SURCOUCHE posée sur le sol que le rayon touche déjà.
//   La carte ne remplace pas le sol de collision (boîte, plan, trimesh) : elle
//   dit de combien la chaussée s'écarte de lui (`relief`, + bosse, − trou), ce
//   qu'elle est (`matiere`) et l'eau qui la couvre (`eau`). Le véhicule garde son
//   rayon ; quand une carte est posée, il corrige le point touché. Sans carte, il
//   n'appelle rien d'ici : le chemin d'avant, au bit.
//
// LA ROUE EST UN ANNEAU, PAS UN POINT (l'« enveloppe » du pneu) :
//   un anneau rigide de rayon R ne descend pas dans une fente plus étroite que
//   lui. Pour une position s le long de l'avant de la roue, le sol au point s ne
//   peut soulever le centre que de relief(s) − (R − sqrt(R² − s²)). Le centre
//   repose sur le MAXIMUM de cette quantité sur la bande |s| <= 0,7 R, et sur la
//   largeur du pneu (trois lignes). Conséquences voulues, et mesurées par le banc :
//     - une fissure de 1 cm ne fait presque rien (l'anneau la franchit) ;
//     - un nid-de-poule de 30 cm fait plonger la roue ;
//     - au bord d'une marche, le contact est EN AVANT de l'axe : la normale
//       penche vers l'arrière et freine la voiture (le choc d'un rebord).
//
// LES MATIÈRES : deux facteurs par matière, sur le `mu` du pneu et sur la
// résistance au roulement. Les valeurs sont des ORDRES DE GRANDEUR de la
// littérature courante (bitume sec 0,8-0,9 ; mouillé 0,5-0,6 ; gravier 0,6 ;
// terre 0,6-0,7 ; boue 0,2-0,4 ; roulement : bitume 0,010-0,015, gravier 0,02,
// piste 0,03-0,05, boue 0,1 et plus) : à CALER sur mesure, pas des constantes
// établies. Écrites ici une seule fois, lues partout.
// =============================================================================
#include "NKPhysics/NkPhysicsTypes.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace physics {

		enum class NkRoadMaterial : uint8 {
			NK_BITUME = 0,		 // bitume sec, la référence (facteurs 1, 1)
			NK_BITUME_FISSURE,	 // faïençage : un peu moins d'adhérence, un peu plus de roulement
			NK_LATERITE,		 // la couche de fond mise à nu (sèche)
			NK_GRAVIER,			 // graviers libres
			NK_BOUE,			 // latérite mouillée : la saison des pluies
			NK_FLAQUE,			 // eau sur la chaussée (le fond peut être un trou)
			NK_COUNT
		};

		struct NkRoadMaterialLaw {
				float32 grip = 1.f;	   // facteur sur le mu du pneu
				float32 rolling = 1.f; // facteur sur la résistance au roulement C_rr
		};

		// La table, une seule fois. Matière inconnue -> bitume (1, 1).
		NkRoadMaterialLaw NkRoadMaterialLawOf(NkRoadMaterial m) noexcept;
		const char *NkRoadMaterialName(NkRoadMaterial m) noexcept;

		// Ce que la chaussée rend à UNE roue, à un instant.
		struct NkRoadContact {
				float32 offset = 0.f; // m : hauteur de l'enveloppe au-dessus du sol touché (+ bosse, − trou)
				float32 sAlong = 0.f; // m : où l'anneau touche, le long de l'avant de la roue (0 = sous l'axe)
				float32 grip = 1.f;	  // facteurs de la matière sous l'axe
				float32 rolling = 1.f;
				float32 water = 0.f; // m d'eau sous l'axe (0 = sec)
				NkRoadMaterial material = NkRoadMaterial::NK_BITUME;
		};

		class NkRoadSurface {
			public:
				// Coin (x min, z min) en MONDE, pas de cellule (m), nombre de cellules.
				// La carte est posée à plat dans le plan XZ du monde ; elle s'ajoute au
				// sol que le rayon touche, quelle que soit sa hauteur.
				void Create(float32 originX, float32 originZ, float32 cell, uint32 nx, uint32 nz);
				// (25/11/2026, monde-ouvert-4) DÉPLACE la carte sans réallouer : nouvelle origine, mêmes
				// cellule et taille, valeurs remises à celles d'une carte neuve (Clear). Create, lui,
				// réalloue ses trois tableaux : ~2 ms pour 481 x 481 nœuds, mesuré par le banc de la
				// chaussée de l'île (NkIleDemo --banc=chaussee, c4), où une carte locale suit la voiture.
				void Recaler(float32 originX, float32 originZ) noexcept;

				uint32 Nx() const noexcept { return mNx; }
				uint32 Nz() const noexcept { return mNz; }
				float32 Cell() const noexcept { return mCell; }
				float32 OriginX() const noexcept { return mX0; }
				float32 OriginZ() const noexcept { return mZ0; }
				float32 SizeX() const noexcept { return mCell * (float32)(mNx > 0 ? mNx - 1u : 0u); }
				float32 SizeZ() const noexcept { return mCell * (float32)(mNz > 0 ? mNz - 1u : 0u); }

				// Accès aux échantillons (i le long de X, k le long de Z). Après des
				// écritures directes, appeler RefreshBounds().
				float32 &Relief(uint32 i, uint32 k) noexcept { return mRelief[Idx(i, k)]; }
				float32 Relief(uint32 i, uint32 k) const noexcept { return mRelief[Idx(i, k)]; }
				float32 &Water(uint32 i, uint32 k) noexcept { return mWater[Idx(i, k)]; }
				float32 Water(uint32 i, uint32 k) const noexcept { return mWater[Idx(i, k)]; }
				NkRoadMaterial Material(uint32 i, uint32 k) const noexcept { return (NkRoadMaterial)mMat[Idx(i, k)]; }
				void SetMaterial(uint32 i, uint32 k, NkRoadMaterial m) noexcept { mMat[Idx(i, k)] = (uint8)m; }
				// Remet la carte à neuf : relief 0, pas d'eau, bitume partout.
				void Clear() noexcept;
				// Bosse la plus haute (m, >= 0) : le véhicule allonge son rayon d'autant.
				void RefreshBounds() noexcept;
				float32 MaxBump() const noexcept { return mMaxBump; }

				// Lectures en un point du monde. Hors carte : relief 0, sec, bitume.
				bool Inside(float32 x, float32 z) const noexcept;
				float32 SampleRelief(float32 x, float32 z) const noexcept;	// bilinéaire
				float32 SampleWater(float32 x, float32 z) const noexcept;	// bilinéaire
				float32 SampleVisible(float32 x, float32 z) const noexcept; // relief + eau : ce que l'œil voit
				NkRoadMaterial SampleMaterial(float32 x, float32 z) const noexcept; // cellule la plus proche

				// L'ENVELOPPE : anneau rigide de rayon `radius`, de largeur `width`, dont
				// l'axe est au-dessus de (x, z) et qui avance selon (fx, fz) (horizontal,
				// normalisé ici). Rend false hors carte (le véhicule ne change alors rien).
				bool Contact(float32 x, float32 z, float32 fx, float32 fz, float32 radius, float32 width,
							 NkRoadContact &out) const noexcept;

			private:
				uint32 Idx(uint32 i, uint32 k) const noexcept { return k * mNx + i; }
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
		struct NkRoadWear {
				uint32 graine = 1;
				float32 usure = 0.f; // 0 = route neuve, 1 = route détruite
				float32 pluie = 0.f; // 0 = sec, 1 = saison des pluies : les trous sont pleins à ras bord
		};
		// Remplit toute la carte (la route occupe sa largeur en X, sa longueur en Z).
		void NkRoadDegrade(NkRoadSurface &s, const NkRoadWear &w) noexcept;

	} // namespace physics
} // namespace nkentseu
