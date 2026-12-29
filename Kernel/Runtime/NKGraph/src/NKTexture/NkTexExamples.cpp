// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexExamples.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// CHAQUE TYPE DE NOEUD, MONTRE PAR LUI-MEME : la vignette du catalogue n'est pas un dessin, c'est l'image que le noeud
// calcule dans ce petit graphe. Le noeud montre s'appelle « vue » ; a 96 pixels, des motifs assez gros pour se lire.

#include "NKTexture/NkTexWorkshop.h"

namespace nkentseu {
	namespace textures {

		namespace {
			// Deux sujets : des feuilles en couleur (ce qu'on deplace, repete, retourne) et un nuage (ce qu'on etire,
			// seuille).
#define NK_LEAVES                                                                                                      \
	"ajouter forme f genre=feuille taille=0.8 creux=0.4\najouter repartition s colonnes=3 rangees=3 "                  \
	"taille=1.2\nrelier f.profil -> s.motif\najouter rampe c arrets=\"0 #1d2b22; 0.3 #2f7a43; 1 #d6c24a\"\nrelier s "  \
	"-> c.entree\n"
#define NK_CLOUD "ajouter bruit n echelle=4 octaves=5 graine=3\n"
#define NK_CHECKER "ajouter damier d colonnes=4 rangees=4\n"
#define NK_STONES                                                                                                      \
	"ajouter facettes p genre=pierre echelle=3 graine=4\najouter seuil m bas=0.1 haut=0.2\nrelier p.bords -> "         \
	"m.entree\n"
#define NK_SPOTS "ajouter eclaboussures t echelle=2 graine=3\n"

			const struct {
					const char *key, *lines;
			} kExamples[] = {
				{"uniforme", "ajouter uniforme vue couleur=#c8643c"},
				{"valeur", "ajouter valeur vue valeur=0.6"},
				{"bruit", "ajouter bruit vue echelle=4 octaves=5 graine=3"},
				{"cellules", "ajouter cellules vue echelle=4 desordre=0.8 graine=2"},
				{"briques", "ajouter briques vue colonnes=3 rangees=6 joint=0.03 adouci=0.01"},
				{"damier", "ajouter damier vue colonnes=4 rangees=4"},
				{"onde", NK_CLOUD "ajouter onde vue repeter_x=5 ondulation=1.2\nrelier n -> vue.champ"},
				{"degrade", "ajouter degrade vue forme=horizontal"},
				{"forme", "ajouter forme vue genre=etoile cotes=5 taille=0.9"},
				{"tissage", "ajouter tissage vue fils_x=12 fils_y=12 armure=vannerie irregulier=0.2"},
				{"repartition", "ajouter forme f genre=feuille taille=0.9 creux=0.4\najouter repartition vue "
								"colonnes=4 rangees=4 taille=1.1\nrelier f.profil -> vue.motif"},
				{"niveaux", NK_CLOUD "ajouter niveaux vue noir=0.35 blanc=0.65\nrelier n -> vue.entree"},
				{"seuil", NK_CLOUD "ajouter seuil vue bas=0.48 haut=0.52\nrelier n -> vue.entree"},
				{"rampe",
				 NK_CLOUD "ajouter niveaux l noir=0.25 blanc=0.75\nrelier n -> l.entree\najouter rampe vue arrets=\"0 "
						  "#20204a; 0.45 #b03a5b; 0.75 #f2993f; 1 #fff0b0\"\nrelier l -> vue.entree"},
				{"teinte", NK_LEAVES "ajouter teinte vue teinte=150 saturation=1.2\nrelier c -> vue.entree"},
				{"flou", NK_LEAVES "ajouter flou vue rayon=0.04\nrelier c -> vue.entree"},
				{"deformation", NK_CLOUD "ajouter damier d colonnes=4 rangees=4\najouter deformation vue "
										 "force=0.25\nrelier d -> vue.entree\nrelier n -> vue.champ"},
				{"transformer", NK_LEAVES "ajouter transformer vue repeter=2 miroir=livre\nrelier c -> vue.entree"},
				{"mosaique", NK_LEAVES "ajouter mosaique vue colonnes=10 rangees=10\nrelier c -> vue.entree"},
				{"inverser", NK_LEAVES "ajouter inverser vue\nrelier c -> vue.entree"},
				{"separer", NK_LEAVES "ajouter separer vue\nrelier c -> vue.couleur"},
				{"normale", "ajouter forme f genre=feuille taille=0.9 creux=0.4\najouter repartition s colonnes=3 "
							"rangees=3 taille=1.2\nrelier f.profil -> s.motif\najouter flou l rayon=0.01\nrelier s -> "
							"l.entree\najouter normale vue relief=60\nrelier l -> vue.hauteur"},
				{"melange", NK_CLOUD
				 "ajouter seuil m bas=0.46 haut=0.54\nrelier n -> m.entree\najouter damier d colonnes=6 "
				 "rangees=6\najouter melange vue dessus=#e08a2c\nrelier d -> vue.fond\nrelier m -> vue.masque"},
				{"math", NK_CLOUD "ajouter damier d colonnes=4 rangees=4\najouter math vue "
								  "operation=multiplier\nrelier d -> vue.a\nrelier n -> vue.b"},
				{"combiner", NK_CLOUD "ajouter degrade x forme=horizontal\najouter degrade y forme=vertical\najouter "
									  "combiner vue\nrelier x -> vue.r\nrelier y -> vue.v\nrelier n -> vue.b"},
				{"semeur", "ajouter semeur vue colonnes=4 rangees=5 decalage=0.5 espacement=0.02 taille=1 "
						   "taille_alea=0.3 rotation_alea=12 forme=pave relief_alea=0.4"},
				{"semeur_cercle",
				 "ajouter semeur_cercle vue nombre=12 couronnes=2 rayon=0.34 taille=0.26 largeur=0.5 forme=fuseau"},
				{"semeur_trait", "ajouter semeur_trait vue lignes=3 nombre=14 creux=0.09 taille=0.1 largeur=0.75 "
								 "hauteur=0.55 forme=pave"},
				{"plier", NK_CHECKER "ajouter plier vue\nrelier d -> vue.entree"},
				// les familles du 16/12/2026 : un sujet qui montre ce que fait le noeud
				{"tourbillon", NK_CHECKER "ajouter transformer b decaler_x=0.125 decaler_y=0.125\nrelier d -> "
										  "b.entree\najouter tourbillon vue\nrelier b -> vue.entree"},
				{"flou_direction", NK_LEAVES "ajouter flou_direction vue angle=35\nrelier c -> vue.entree"},
				{"flou_pente", NK_CLOUD NK_STONES
				 "ajouter flou_pente vue force=0.5 mode=creuser\nrelier m -> vue.entree\nrelier n -> vue.champ"},
				{"coulures", NK_SPOTS "ajouter coulures vue\nrelier t.masque -> vue.entree"},
				{"deformation_xy", NK_CHECKER NK_CLOUD
				 "ajouter bruit m echelle=3 octaves=3 graine=9\najouter deformation_xy vue force_x=0.25 "
				 "force_y=0.25\nrelier d -> vue.entree\nrelier n -> vue.en_x\nrelier m -> vue.en_y"},
				{"dilater", "ajouter craquelures k echelle=3 graine=2\najouter dilater vue rayon=0.02\nrelier "
							"k.fissures -> vue.entree"},
				{"distance", NK_SPOTS "ajouter distance vue cote=les_deux portee=0.12\nrelier t.masque -> vue.entree"},
				{"semeur_libre", "ajouter semeur_libre vue nombre=60 taille=0.34 petits=0.9 relief_alea=0.3"},
				{"empiler",
				 "ajouter semeur_libre a nombre=14 taille=0.4 graine=2\najouter semeur b colonnes=6 rangees=6 "
				 "forme=pave rotation=45\najouter bruit c echelle=4 octaves=3\najouter onde k repeter_x=3 "
				 "repeter_y=3\najouter empiler vue monter_2=-0.2 monter_4=-0.35\nrelier c -> vue.relief_1\nrelier "
				 "b.hauteur -> vue.relief_2\nrelier a.hauteur -> vue.relief_3\nrelier k -> vue.relief_4"},
				{"symetrie", NK_LEAVES "ajouter symetrie vue genre=kaleidoscope\nrelier c -> vue.entree"},
				{"tremble", NK_CHECKER "ajouter tremble vue force=0.05\nrelier d -> vue.entree"},
				{"cases_alea", NK_LEAVES "ajouter cases_alea vue tourner=quarts ecart=0.5\nrelier c -> vue.entree"},
				{"courbure", NK_STONES "ajouter courbure vue\nrelier p.hauteur -> vue.hauteur"},
				{"occlusion", NK_STONES "ajouter occlusion vue relief=0.2\nrelier p.hauteur -> vue.hauteur"},
				{"usure_aretes", "ajouter semeur s colonnes=2 rangees=3 decalage=0.5 espacement=0.03 forme=pave "
								 "taille=1\najouter usure_aretes vue quantite=0.85\nrelier s.hauteur -> vue.hauteur"},
				{"pente", NK_CLOUD "ajouter pente vue\nrelier n -> vue.hauteur"},
				{"ombrage", NK_CLOUD "ajouter ombrage vue relief=0.2\nrelier n -> vue.hauteur"},
				{"biseau", NK_SPOTS "ajouter biseau vue profil=rond\nrelier t.masque -> vue.entree"},
				{"normale_detail",
				 NK_STONES "ajouter tissage w fils_x=24 fils_y=24\najouter normale a relief=60\nrelier p.hauteur -> "
						   "a.hauteur\najouter normale b relief=20\nrelier w.hauteur -> b.hauteur\najouter "
						   "normale_detail vue\nrelier a -> vue.normale\nrelier b -> vue.detail"},
				{"terrasses",
				 NK_CLOUD "ajouter etirer l\nrelier n -> l.entree\najouter terrasses vue\nrelier l -> vue.hauteur"},
				{"remplir", NK_STONES "ajouter remplir vue\nrelier m -> vue.entree"},
				{"passe_haut", NK_CLOUD "ajouter passe_haut vue force=3\nrelier n -> vue.entree"},
				{"courbe", "ajouter semeur_libre s nombre=20 taille=0.5 petits=0.8\najouter courbe vue sombre=0.9 "
						   "moyen=0.35 clair=0.8 blanc=0.4\nrelier s.hauteur -> vue.entree"},
				{"balance", NK_LEAVES "ajouter balance vue chaleur=1 rose=0.6 ombres=0.3\nrelier c -> vue.couleur"},
				{"masque_couleur",
				 NK_LEAVES "ajouter masque_couleur vue cherchee=#c8bb48 tolerance=0.1\nrelier c -> vue.couleur"},
				{"accorder",
				 NK_LEAVES NK_CLOUD "ajouter rampe q arrets=\"0.3 #3b1d12; 0.7 #f0a04a\"\nrelier n -> "
									"q.entree\najouter accorder vue\nrelier c -> vue.couleur\nrelier q -> vue.modele"},
				{"couleurs_alea", NK_STONES "ajouter couleurs_alea vue\nrelier p.identite -> vue.identite"},
				{"varier_couleur",
				 NK_STONES "ajouter uniforme w couleur=#b5623c\najouter varier_couleur vue teinte=40 saturation=0.4 "
						   "lumiere=0.5\nrelier w -> vue.couleur\nrelier p.identite -> vue.identite"},
				{"melange_hauteur", NK_STONES
				 "ajouter cailloux s echelle=9 graine=4\najouter melange_hauteur vue fond=#7d5a3c dessus=#d9c79a "
				 "niveau=-0.15\nrelier p.hauteur -> vue.haut_fond\nrelier s.hauteur -> vue.haut_dessus"},
				{"comparer", NK_CLOUD "ajouter bruit m echelle=3 octaves=3 graine=9\najouter comparer vue\nrelier n -> "
									  "vue.a\nrelier m -> vue.b"},
				{"quantite", NK_CLOUD "ajouter quantite vue\nrelier n -> vue.entree"},
				{"tranche", NK_CLOUD "ajouter tranche vue largeur=0.06\nrelier n -> vue.entree"},
				{"formule", NK_CLOUD NK_CHECKER "ajouter formule vue formule=\"melange(a, fraction(6 * a), "
												"b)\"\nrelier n -> vue.a\nrelier d -> vue.b"},
				{"sortie", NK_LEAVES "relier c -> sortie.couleur"},
			};
		} // namespace

		bool NkTexKindExample(const NkTexKind &n, NkTexDocument &d, graph::NkNodeId &node) {
			d.New();
			NkString t, r;
			const NkString key(n.key);
			for (const auto &k : kExamples)
				if (key == NkString(k.key))
					t = NkString(k.lines);
			if (t.Empty()) { // un type ajoute sans son exemple : ses entrees recoivent les sujets, selon leur prise
				t = NkString(NK_CLOUD NK_LEAVES "ajouter ") + key + NkString(" vue\n");
				for (uint32 i = 0; i < n.nInputs; ++i)
					t = t + NkString(n.inputs[i].color ? "relier c -> vue." : "relier n -> vue.") +
						NkString(n.inputs[i].name) + NkString("\n");
			}
			const bool ok = d.ExecuteText(t.CStr(), r, true) == 0u;
			node = d.FindNode(key == NkString("sortie") ? "sortie" : "vue");
			return ok && node != graph::NK_NODE_INVALID;
		}

		const char *NkTexHowItIsMade(const char *key) {
			static const struct {
					const char *key, *lines;
			} kRedone[] = {
				// les brins d'une maille penchent d'un cote puis de l'autre : des rayures, branchees sur la rotation
				{"maille", "ajouter onde cote repeter_x=14 profil=creneau\n"
						   "ajouter semeur refait colonnes=28 rangees=18 largeur=1.05 hauteur=1.75 taille=1 "
						   "forme=fuseau empiler=haut\n"
						   "prise refait rotation -24 24\nrelier cote -> refait.rotation\n"},
				// un morceau de canne couche, seme en rangees decalees, puis un quart de tour ; le noeud du bambou : le
				// bout de l'element
				{"cannes",
				 "ajouter onde rond repeter_x=0 repeter_y=1 phase=0.75\n"
				 "ajouter semeur pose colonnes=2 rangees=8 decalage_alea=1 taille=1 hauteur=0.94 relief_alea=0.25\n"
				 "relier rond -> pose.forme_1\n"
				 "ajouter seuil bague bas=0 haut=0.045\nrelier pose.position_x -> bague.entree\n"
				 "ajouter niveaux creux sortie_bas=0.45\nrelier bague -> creux.entree\n"
				 "ajouter math canne operation=multiplier\nrelier pose.hauteur -> canne.a\nrelier creux -> canne.b\n"
				 "ajouter transformer refait tourner=90\nrelier canne -> refait.entree\n"},
				// des disques allonges en quinconce ; la rangee du haut couvre celle du bas
				{"ecailles", "ajouter semeur refait colonnes=8 rangees=10 decalage=0.5 largeur=1.06 hauteur=1.95 "
							 "taille=1 forme=disque empiler=rangee pencher=0.6 relief_alea=0.15\n"},
				// un fil sur deux tourne d'un quart : il passe dessus, puis dessous
				{"grillage", "ajouter forme_reglable fil largeur=1 hauteur=1 arrondi=0 bord=1 profil=rond\n"
							 "ajouter semeur refait colonnes=8 rangees=8 largeur=0.2 hauteur=2.1 taille=1 alterner=90 "
							 "pencher=0 empiler=haut\n"
							 "relier fil.hauteur -> refait.forme_1\n"},
				// deux dessins en damier : une fleur (semeur en cercle) et un losange
				{"pagne",
				 "ajouter semeur_cercle fleur nombre=8 couronnes=2 rayon=0.34 taille=0.3 largeur=0.55 forme=fuseau "
				 "decalage=0.5\n"
				 "ajouter forme_reglable losange genre=polygone cotes=4 largeur=0.8 hauteur=0.8 arrondi=0.1 bord=0.5\n"
				 "ajouter semeur refait colonnes=4 rangees=4 taille=1 choix=damier\n"
				 "relier fleur.hauteur -> refait.forme_1\nrelier losange.hauteur -> refait.forme_2\n"},
				// la frise d'un pagne : des triangles tete-beche rangee par rangee, des losanges entre eux, un lisere
				// entre les bandes
				{"frise",
				 "ajouter forme_reglable triangle genre=polygone cotes=3 largeur=1 hauteur=1 arrondi=0 bord=0\n"
				 "ajouter forme_reglable losange genre=polygone cotes=4 largeur=1 hauteur=1 arrondi=0 bord=0.6\n"
				 "ajouter semeur dessins colonnes=8 rangees=6 largeur=0.95 hauteur=0.72 taille=1 choix=rangees\n"
				 "relier triangle.hauteur -> dessins.forme_1\nrelier losange.hauteur -> dessins.forme_2\n"
				 "ajouter onde trait repeter_x=0 repeter_y=6 phase=0.25\n"
				 "ajouter seuil lisere bas=0.93 haut=0.96\nrelier trait -> lisere.entree\n"
				 "ajouter math refait operation=maximum\nrelier dessins.hauteur -> refait.a\nrelier lisere -> "
				 "refait.b\n"},
				// des bombes inegales, jetees en desordre, dont une image fait trembler le bord
				{"cailloux",
				 "ajouter forme_reglable galet genre=polygone cotes=5 largeur=0.95 hauteur=0.95 arrondi=0.35 bord=1 "
				 "profil=rond\n"
				 "ajouter forme_reglable eclat genre=polygone cotes=7 largeur=0.95 hauteur=0.8 arrondi=0.2 bord=0.8 "
				 "profil=rond\n"
				 "ajouter semeur gros colonnes=5 rangees=5 taille=1.5 taille_alea=0.5 proportion_alea=0.4 "
				 "rotation_alea=180 desordre=1 relief_alea=0.2 presence=0.8 empiler=haut\n"
				 "relier galet.hauteur -> gros.forme_1\nrelier eclat.hauteur -> gros.forme_2\n"
				 "ajouter semeur petits colonnes=16 rangees=16 taille=1.6 taille_alea=0.6 proportion_alea=0.4 "
				 "rotation_alea=180 desordre=1.2 relief_alea=0.6 graine=5 empiler=haut\n"
				 "relier galet.hauteur -> petits.forme_1\nrelier eclat.hauteur -> petits.forme_2\n"
				 "ajouter niveaux plus_bas sortie_haut=0.45\nrelier petits.hauteur -> plus_bas.entree\n"
				 "ajouter math refait operation=maximum\nrelier gros.hauteur -> refait.a\nrelier plus_bas -> "
				 "refait.b\n"},
			};

			for (const auto &k : kRedone)
				if (NkString(k.key) == NkString(key))
					return k.lines;
			return nullptr;
		}

		NkString NkTexRemakeText(const NkTexDocument &d, const char *key, NkString &last) {
			const char *const recipe = NkTexHowItIsMade(key);
			if (!recipe)
				return NkString();
			auto Letter = [](char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_'; };
			NkVector<NkString> words; // les mots de la recette, et ce qui les separe, dans l'ordre
			for (const char *p = recipe; *p;) {
				NkString w;
				const bool l = Letter(*p);
				for (; *p && Letter(*p) == l; ++p)
					w.Append(*p);
				words.PushBack(w);
			}
			NkVector<NkString> names; // « ajouter type nom »
			for (usize i = 0; i + 4 < words.Size(); ++i)
				if (words[i] == NkString("ajouter"))
					names.PushBack(words[i + 4]);
			NkString rest; // le meme suffixe pour tous : le graphe se relit comme un tout
			for (int32 k = 2;; ++k) {
				bool free = true;
				for (const NkString &n : names)
					free = free && d.FindNode((n + rest).CStr()) == graph::NK_NODE_INVALID;
				if (free)
					break;
				rest = NkString("_") + NkString::Format("%d", (int)k);
			}
			NkString t;
			for (const NkString &w : words) {
				t = t + w;
				for (const NkString &n : names)
					if (n == w)
						t = t + rest;
			}
			last = NkString("refait") + rest;
			return t;
		}

#undef NK_CHECKER
#undef NK_STONES
#undef NK_SPOTS
#undef NK_LEAVES
#undef NK_CLOUD

	} // namespace textures
} // namespace nkentseu
