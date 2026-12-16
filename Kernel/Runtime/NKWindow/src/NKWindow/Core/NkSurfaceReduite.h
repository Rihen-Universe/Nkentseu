// =============================================================================
// NKWindow/Core/NkSurfaceReduite.h
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// (16/12/2026, nkora-vitesse-10) UNE SURFACE PLUS PETITE QUE L'ÉCRAN, agrandie par le système (Android : le compositeur, sans
// rien coûter à la carte graphique du jeu). Un téléphone modeste peint 0,44 fois les pixels d'un écran de 1080 de large.
// L'application pose la règle AVANT de créer sa fenêtre ; toute la fenêtre parle alors en pixels de la SURFACE : taille,
// touchers, zone sûre, densité, hauteur du clavier. Sans règle (le défaut), rien ne change. Ailleurs qu'Android : sans effet.
// À réserver aux applications dont l'orientation est bloquée : une rotation garderait les proportions d'avant.
#pragma once

#include "NKCore/NkTypes.h"

namespace nkentseu {
	/// La part de l'écran à dessiner (0,25 à 1) pour un petit côté de `px` pixels.
	using NkRegleSurface = float32 (*)(uint32 px);

	struct NkSurfaceReduite {
			NkRegleSurface regle = nullptr;
			float32 echelle = 1.f; ///< en vigueur (posée par la fenêtre)
	};
	inline NkSurfaceReduite &NkSurfaceReduiteEtat() noexcept {
		static NkSurfaceReduite e;
		return e;
	}
	inline void NkPoserRegleSurface(NkRegleSurface regle) noexcept {
		NkSurfaceReduiteEtat().regle = regle;
	}
	/// L'échelle en vigueur : 1 sans règle, ou avant la fenêtre.
	inline float32 NkEchelleSurface() noexcept {
		return NkSurfaceReduiteEtat().echelle;
	}
} // namespace nkentseu
