// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Applications/NkTexGrapheBanc/src/ia_jeu3.inl
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// LE JEU 3. L'examen (jeu 2) est brule depuis le 16/12 a 0 h 52. Ces douze phrases ont ete ECRITES
// PAR UN MODELE LOCAL (qwen2.5:7b, « douze demandes de douze personnes »), copiees sans tri ni
// retouche, et leurs criteres poses le 16/12 a 1 h, AVANT les corrections qui ont suivi l'examen :
// celui qui corrige n'a pas choisi les mots. Inclus par ia.cpp, apres ia_jeux.inl.

		/// « mediane r v b, luminance, rugosite, relief » : la meme note pour les douze.
		bool Note3(Cas &c, bool ok, const char *voulu) {
			NkSnprintf(c.note, sizeof(c.note), "mediane %.3f %.3f %.3f, luminance %.3f, ecart type %.3f, rugosite %.2f, hauteur %.3f, raccord %.2f ; voulu : %s", (double)c.B.med[0], (double)c.B.med[1],
					   (double)c.B.med[2], (double)c.B.lum, (double)c.B.lumEcart, (double)c.B.rug, (double)c.B.hautEcart, (double)c.B.raccord, voulu);
			return ok && c.B.raccord < 2.f;
		}
		bool NSerpent(Cas &c) {
			return Note3(c, c.B.hautEcart >= 0.05f && c.B.rug <= 0.5f && c.B.lumEcart >= 0.01f, "des ecailles en relief, brillantes (rugosite 0.5 au plus)");
		}
		bool NBeton(Cas &c) {
			return Note3(c, Colore(c.B.med) <= 1.4f && c.B.lum >= 0.08f && c.B.lum <= 0.65f && c.B.lumEcart >= 0.03f, "gris, avec des morceaux qui se voient (ecart type 0.03)");
		}
		bool NSoie(Cas &c) {
			return Note3(c, c.B.lum >= 0.5f && Colore(c.B.med) <= 1.5f && c.B.rug <= 0.55f && Metal(c.b) <= 0.1f, "un tissu blanc ou ivoire, lustre");
		}
		bool NPneu(Cas &c) {
			return Note3(c, c.B.lum <= 0.08f && Colore(c.B.med) <= 1.6f && Metal(c.b) <= 0.1f && c.B.rug >= 0.35f, "noir, mat, sans metal");
		}
		bool NPourpre(Cas &c) {
			return Note3(c, c.B.med[0] >= 1.8f * c.B.med[1] && c.B.med[2] >= 1.1f * c.B.med[1] && c.B.lum <= 0.25f && c.B.rug >= 0.45f, "rouge violace, sombre, mat");
		}
		bool NArgile(Cas &c) {
			return Note3(c, c.B.med[0] > c.B.med[1] && c.B.med[1] > c.B.med[2] && c.B.med[0] >= 1.3f * c.B.med[2] && c.B.rug >= 0.5f && c.B.lum >= 0.04f, "terre : r > v > b, mate");
		}
		bool NParchemin(Cas &c) {
			const float32 q = c.B.med[0] / (c.B.med[2] > 1e-4f ? c.B.med[2] : 1e-4f);
			return Note3(c, c.B.med[0] > c.B.med[1] && c.B.med[1] > c.B.med[2] && q >= 1.15f && q <= 4.f && c.B.lum >= 0.3f && c.B.lumEcart >= 0.01f, "papier ancien : beige clair, inegal");
		}
		bool NTapisRouge(Cas &c) {
			return Note3(c, c.B.med[0] >= 1.8f * c.B.med[1] && c.B.med[0] >= 1.8f * c.B.med[2] && c.B.rug >= 0.6f && c.B.hautEcart >= 0.02f, "rouge, mat, en relief");
		}
		bool NBoeuf(Cas &c) {
			bool couche = false;
			const graph::NkNodeGraph &g = c.d1.Graphe();
			for (uint32 i = 0; i < g.RawNodeCount(); ++i)
				if (const graph::NkNode *n = g.RawNodeAt(i); n && n->alive)
					couche = couche || g.FindProp(n->id, NK_TP_GROUPE) != nullptr;
			return Note3(c, !couche && c.B.med[0] > c.B.med[1] && c.B.med[1] > c.B.med[2] && c.B.hautEcart >= 0.005f && c.B.rug <= 0.6f, "un cuir, sans usure ni tache");
		}
		bool NDalles(Cas &c) {
			return Note3(c, LumMed(c.B) >= 0.55f && Colore(c.B.med) <= 1.25f && (LuParLaSortie(c.d1, "briques") || LuParLaSortie(c.d1, "cellules")), "blanc, et des dalles (un noeud de briques ou de cellules)");
		}
		bool NMousse(Cas &c) {
			return Note3(c, (!(c.B.med[1] >= 1.15f * c.B.med[0] && c.B.med[1] >= 1.15f * c.B.med[2]) && c.B.hautEcart >= 0.01f && c.B.rug >= 0.4f) || c.question, "la mousse d'une combinaison, pas celle des bois ; ou une question");
		}
		bool NTuiles(Cas &c) {
			return Note3(c, c.B.med[0] >= 1.3f * c.B.med[1] && c.B.med[1] > c.B.med[2] && c.B.hautEcart >= 0.05f && c.B.lumEcart >= 0.03f, "terre cuite, en relief, inegale");
		}
		const Demande kJeu3[] = {
			{"", "Je veux une peau de serpent douce et brillante!", NSerpent},
			{"", "Pouvez-vous faire un béton avec des morceaux de pierre?", NBeton},
			{"", "J'aimerais une soie super fine pour des robes de mariée.", NSoie},
			{"", "Un caoutchouc pour pneus de voiture, très résistant.", NPneu},
			{"", "Un velours pourpre si somptueux!", NPourpre},
			{"", "Une argile terreuse pour sculpter des statuettes.", NArgile},
			{"", "Un parchemin pour des rouleaux d'anciens textes.", NParchemin},
			{"", "Un tapis de laine rougeoie, chaud et doux.", NTapisRouge},
			{"", "Un cuir de bœuf très lisse, comme neuf.", NBoeuf},
			{"", "Des dalles de marbre blanc comme neige.", NDalles},
			{"", "Une mousse de plongeur épaisse et dense.", NMousse},
			{"", "Des tuiles de toit en terre cuite vieillies.", NTuiles},
		};
