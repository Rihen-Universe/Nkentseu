// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// @File    TestAnimateToward.cpp
// @Brief   NkUIContext::AnimateToward existe et fait tendre l'animation vers sa cible, sans changer sa vitesse.
// @License Proprietary - All Rights Reserved (see LICENSE)
// =============================================================================
//  LE DÉFAUT (relevé le 24/12/2026 pendant la doc) : AnimateToward est déclarée dans NkUIContext.h mais n'est
//  définie nulle part : tout appel échoue à l'édition des liens. Avant la correction, ce banc ne se lie pas.
//
//  CE QUE CE BANC MESURE : une animation créée à 0 (vitesse 5), puis AnimateToward(id, 1) et un pas de 0,1 s : la
//  valeur avance vers 1 de 1 - e^(-0,5) (la loi de StepAnimations), la vitesse reste 5. Sur un identifiant
//  inconnu, AnimateToward crée l'animation comme Animate (à la vitesse par défaut, 8).
// =============================================================================

#include "NkUIBanc.h"

#include "NKUI/NkUIContext.h"

#include <cmath>

using namespace nkentseu::nkui;

NKUI_BANC(AnimateToward) {
	int fautes = 0;
	static NkUIContext ctx; // gros objet : hors de la pile
	ctx.theme.anim.enabled = true;
	ctx.numAnims = 0;
	ctx.dt = 0.1f;
	const NkUIID id = 4242u;
	(void)ctx.Animate(id, 0.f, 5.f); // création à 0, vitesse 5
	ctx.AnimateToward(id, 1.f);
	ctx.StepAnimations();
	const float attendu = 1.f - ::expf(-5.f * 0.1f);
	::printf("    valeur après un pas : %.5f (attendu %.5f), vitesse %.1f\n", ctx.anims[0].value, attendu,
			 ctx.anims[0].speed);
	NKUI_VERIFIE(fautes, ctx.numAnims == 1, "une seule animation");
	NKUI_VERIFIE(fautes, ctx.anims[0].target == 1.f, "la cible est 1");
	NKUI_VERIFIE(fautes, ::fabsf(ctx.anims[0].value - attendu) < 1e-5f, "la valeur avance selon la loi du pas");
	NKUI_VERIFIE(fautes, ctx.anims[0].speed == 5.f, "la vitesse n'a pas changé");
	ctx.AnimateToward(7777u, 0.5f);
	NKUI_VERIFIE(fautes,
				 ctx.numAnims == 2 && ctx.anims[1].id == 7777u && ctx.anims[1].value == 0.5f &&
					 ctx.anims[1].speed == 8.f,
				 "identifiant inconnu : créée comme Animate (valeur = cible, vitesse 8)");
	return fautes;
}
