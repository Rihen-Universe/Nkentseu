// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexExemples.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// CHAQUE TYPE DE NOEUD, MONTRE PAR LUI-MEME : la vignette du catalogue n'est pas un dessin, c'est l'image que le noeud
// calcule dans ce petit graphe. Le noeud montre s'appelle « vue » ; a 96 pixels, des motifs assez gros pour se lire.

#include "NKTexture/NkTexAtelier.h"

namespace nkentseu {
	namespace textures {

		namespace {
			// Deux sujets : des feuilles en couleur (ce qu'on deplace, repete, retourne) et un nuage (ce qu'on etire, seuille).
#define NK_FEUILLES "ajouter forme f genre=feuille taille=0.8 creux=0.4\najouter repartition s colonnes=3 rangees=3 taille=1.2\nrelier f.profil -> s.motif\najouter rampe c arrets=\"0 #1d2b22; 0.3 #2f7a43; 1 #d6c24a\"\nrelier s -> c.entree\n"
#define NK_NUAGE "ajouter bruit n echelle=4 octaves=5 graine=3\n"
			const struct {
					const char *cle, *lignes;
			} kExemples[] = {
				{"uniforme", "ajouter uniforme vue couleur=#c8643c"},
				{"valeur", "ajouter valeur vue valeur=0.6"},
				{"bruit", "ajouter bruit vue echelle=4 octaves=5 graine=3"},
				{"cellules", "ajouter cellules vue echelle=4 desordre=0.8 graine=2"},
				{"briques", "ajouter briques vue colonnes=3 rangees=6 joint=0.03 adouci=0.01"},
				{"damier", "ajouter damier vue colonnes=4 rangees=4"},
				{"onde", NK_NUAGE "ajouter onde vue repeter_x=5 ondulation=1.2\nrelier n -> vue.champ"},
				{"degrade", "ajouter degrade vue forme=horizontal"},
				{"forme", "ajouter forme vue genre=etoile cotes=5 taille=0.9"},
				{"tissage", "ajouter tissage vue fils_x=12 fils_y=12 armure=vannerie irregulier=0.2"},
				{"repartition", "ajouter forme f genre=feuille taille=0.9 creux=0.4\najouter repartition vue colonnes=4 rangees=4 taille=1.1\nrelier f.profil -> vue.motif"},
				{"niveaux", NK_NUAGE "ajouter niveaux vue noir=0.35 blanc=0.65\nrelier n -> vue.entree"},
				{"seuil", NK_NUAGE "ajouter seuil vue bas=0.48 haut=0.52\nrelier n -> vue.entree"},
				{"rampe", NK_NUAGE "ajouter niveaux l noir=0.25 blanc=0.75\nrelier n -> l.entree\najouter rampe vue arrets=\"0 #20204a; 0.45 #b03a5b; 0.75 #f2993f; 1 #fff0b0\"\nrelier l -> vue.entree"},
				{"teinte", NK_FEUILLES "ajouter teinte vue teinte=150 saturation=1.2\nrelier c -> vue.entree"},
				{"flou", NK_FEUILLES "ajouter flou vue rayon=0.04\nrelier c -> vue.entree"},
				{"deformation", NK_NUAGE "ajouter damier d colonnes=4 rangees=4\najouter deformation vue force=0.25\nrelier d -> vue.entree\nrelier n -> vue.champ"},
				{"transformer", NK_FEUILLES "ajouter transformer vue repeter=2 miroir=livre\nrelier c -> vue.entree"},
				{"mosaique", NK_FEUILLES "ajouter mosaique vue colonnes=10 rangees=10\nrelier c -> vue.entree"},
				{"inverser", NK_FEUILLES "ajouter inverser vue\nrelier c -> vue.entree"},
				{"separer", NK_FEUILLES "ajouter separer vue\nrelier c -> vue.couleur"},
				{"normale", "ajouter forme f genre=feuille taille=0.9 creux=0.4\najouter repartition s colonnes=3 rangees=3 taille=1.2\nrelier f.profil -> s.motif\najouter flou l rayon=0.01\nrelier s -> l.entree\najouter normale vue relief=60\nrelier l -> vue.hauteur"},
				{"melange", NK_NUAGE "ajouter seuil m bas=0.46 haut=0.54\nrelier n -> m.entree\najouter damier d colonnes=6 rangees=6\najouter melange vue dessus=#e08a2c\nrelier d -> vue.fond\nrelier m -> vue.masque"},
				{"math", NK_NUAGE "ajouter damier d colonnes=4 rangees=4\najouter math vue operation=multiplier\nrelier d -> vue.a\nrelier n -> vue.b"},
				{"combiner", NK_NUAGE "ajouter degrade x forme=horizontal\najouter degrade y forme=vertical\najouter combiner vue\nrelier x -> vue.r\nrelier y -> vue.v\nrelier n -> vue.b"},
				{"sortie", NK_FEUILLES "relier c -> sortie.couleur"},
			};
		} // namespace

		bool NkTexNatureExemple(const NkTexNature &n, NkTexDocument &d, graph::NkNodeId &noeud) {
			d.Nouveau();
			NkString t, r;
			const NkString cle(n.cle);
			for (const auto &k : kExemples)
				if (cle == NkString(k.cle))
					t = NkString(k.lignes);
			if (t.Empty()) { // un type ajoute sans son exemple : ses entrees recoivent les sujets, selon leur prise
				t = NkString(NK_NUAGE NK_FEUILLES "ajouter ") + cle + NkString(" vue\n");
				for (uint32 i = 0; i < n.nEntrees; ++i)
					t = t + NkString(n.entrees[i].couleur ? "relier c -> vue." : "relier n -> vue.") + NkString(n.entrees[i].nom) + NkString("\n");
			}
			const bool ok = d.ExecuterTexte(t.CStr(), r, true) == 0u;
			noeud = d.Trouve(cle == NkString("sortie") ? "sortie" : "vue");
			return ok && noeud != graph::NK_NODE_INVALID;
		}
#undef NK_FEUILLES
#undef NK_NUAGE

	} // namespace textures
} // namespace nkentseu
