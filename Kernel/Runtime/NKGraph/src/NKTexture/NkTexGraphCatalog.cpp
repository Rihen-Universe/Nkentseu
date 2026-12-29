// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexGraphCatalog.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// LE CATALOGUE des noeuds de texture (voir NkTexGraph.h) : des donnees. Le calcul
// de chaque noeud est dans NkTexGraph.cpp ; un noeud ajoute ici sans calcul la-bas
// est refuse par le banc (« chaque noeud du catalogue se calcule »).

#include "NKTexture/NkTexGraph.h"
#include "NKTexture/NkTexInternal.h"

namespace nkentseu {
	namespace textures {

		namespace {
			using G = NkTexCategory;

			const NkTexKind kTable[] = {
				// ── SOURCES ──────────────────────────────────────────────────────
				{"uniforme",
				 "Couleur unie",
				 "Source",
				 "Une couleur partout.",
				 "couleur|color|rgb|aplat",
				 {},
				 0,
				 {{"couleur", true}},
				 0,
				 {{"couleur", G::NK_TexCategory_Color, 0.f, 1.f, 0.f, "#808080", "la couleur, en #rrggbb"}},
				 0},
				{"valeur",
				 "Valeur",
				 "Source",
				 "Un gris partout, de 0 à 1.",
				 "value|constante|gris",
				 {},
				 0,
				 {{"valeur"}},
				 0,
				 {{"valeur", G::NK_TexCategory_Real, 0.f, 1.f, 0.5f, nullptr, "le gris, 0 noir, 1 blanc"}},
				 0},
				{"image",
				 "Image",
				 "Source",
				 "Lit une image du disque (PNG, JPG).",
				 "fichier|photo|texture",
				 {},
				 0,
				 {{"couleur", true}},
				 0,
				 {{"fichier", G::NK_TexCategory_Text, 0.f, 1.f, 0.f, "", "le chemin du fichier"},
				  // un calque de PEINTURE : une image peinte par carte, et un masque peint (le pinceau viendra ; le
				  // format est la)
				  {"role", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f, "photo|peinture",
				   "une image du disque, ou ce qu'un pinceau a peint", true}},
				 0},

				// ── MOTIFS ───────────────────────────────────────────────────────
				{"bruit",
				 "Bruit",
				 "Motif",
				 "Nuages et grains : somme d'octaves. Échelles différentes en x et y : des fibres.",
				 "noise|fbm|nuage|perlin|grain|fibre|fibres",
				 {},
				 0,
				 {{"valeur"}},
				 0,
				 {{"echelle_x", G::NK_TexCategory_Integer, 1.f, 1024.f, 8.f, nullptr,
				   "taches sur la largeur : grand = fin"},
				  {"echelle_y", G::NK_TexCategory_Integer, 1.f, 1024.f, 8.f, nullptr,
				   "taches sur la hauteur : grand = fin"},
				  {"octaves", G::NK_TexCategory_Integer, 1.f, 8.f, 4.f, nullptr, "niveaux de détail"},
				  {"graine", G::NK_TexCategory_Integer, 0.f, 99999.f, 1.f, nullptr,
				   "une autre graine, un autre tirage"}},
				 0},
				{"cellules",
				 "Cellules",
				 "Motif",
				 "Cellules irrégulières : pierres, cuir, écailles, craquelures.",
				 "voronoi|worley|cellule|pierres|cailloux",
				 {},
				 0,
				 {{"distance"}, {"bords"}, {"identite"}},
				 0,
				 {{"echelle_x", G::NK_TexCategory_Integer, 1.f, 512.f, 8.f, nullptr, "cellules sur la largeur"},
				  {"echelle_y", G::NK_TexCategory_Integer, 1.f, 512.f, 8.f, nullptr, "cellules sur la hauteur"},
				  {"desordre", G::NK_TexCategory_Real, 0.f, 1.f, 0.7f, nullptr, "0 grille parfaite, 1 très irrégulier"},
				  {"graine", G::NK_TexCategory_Integer, 0.f, 99999.f, 1.f, nullptr,
				   "une autre graine, un autre tirage"}},
				 0},
				{"briques",
				 "Briques et lames",
				 "Motif",
				 "Briques, carreaux, pavé, lames de parquet : masque (1 brique, 0 joint), identité (un gris par "
				 "brique), profil (bombé).",
				 "brick|brique|carrelage|carreaux|lames|planches|pave|parquet",
				 {},
				 0,
				 {{"masque"}, {"identite"}, {"profil"}},
				 0,
				 {{"colonnes", G::NK_TexCategory_Integer, 1.f, 128.f, 4.f, nullptr, "briques sur la largeur"},
				  {"rangees", G::NK_TexCategory_Integer, 1.f, 128.f, 8.f, nullptr, "rangées sur la hauteur"},
				  {"decalage", G::NK_TexCategory_Real, 0.f, 1.f, 0.5f, nullptr,
				   "décalage d'une rangée sur deux : 0 aligne, 0.5 en quinconce"},
				  {"decalage_alea", G::NK_TexCategory_Real, 0.f, 1.f, 0.f, nullptr,
				   "décalage tiré au hasard par rangée (parquet)"},
				  {"joint", G::NK_TexCategory_Real, 0.f, 0.2f, 0.012f, nullptr,
				   "largeur du joint, en fraction de la tuile"},
				  {"adouci", G::NK_TexCategory_Real, 0.0001f, 0.2f, 0.006f, nullptr, "douceur du bord de la brique"},
				  {"graine", G::NK_TexCategory_Integer, 0.f, 99999.f, 1.f, nullptr,
				   "une autre graine, un autre tirage"},
				  {"sens", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f, "horizontal|vertical",
				   "vertical : des lames debout"}},
				 0},
				{"damier",
				 "Damier",
				 "Motif",
				 "Cases alternées noir et blanc.",
				 "checker|echiquier|cases",
				 {},
				 0,
				 {{"valeur"}},
				 0,
				 {{"colonnes", G::NK_TexCategory_Integer, 1.f, 256.f, 8.f, nullptr,
				   "cases sur la largeur (pair pour le raccord)"},
				  {"rangees", G::NK_TexCategory_Integer, 1.f, 256.f, 8.f, nullptr,
				   "cases sur la hauteur (pair pour le raccord)"}},
				 0},
				{"onde",
				 "Ondes et rayures",
				 "Motif",
				 "Rayures régulières ; la prise champ les fait onduler (cernes du bois, marbre).",
				 "wave|rayures|rayure|stries|sinus|bandes",
				 {{"champ", false, 0.f}},
				 0,
				 {{"valeur"}},
				 0,
				 {{"repeter_x", G::NK_TexCategory_Integer, 0.f, 512.f, 8.f, nullptr, "rayures sur la largeur"},
				  {"repeter_y", G::NK_TexCategory_Integer, 0.f, 512.f, 0.f, nullptr, "rayures sur la hauteur"},
				  {"ondulation", G::NK_TexCategory_Real, 0.f, 64.f, 0.f, nullptr,
				   "combien de périodes le champ déplace"},
				  {"phase", G::NK_TexCategory_Real, 0.f, 1.f, 0.f, nullptr, "décalage, en période"},
				  {"profil", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f, "sinus|triangle|scie|creneau",
				   "la forme d'une rayure"}},
				 0},
				{"degrade",
				 "Dégradé",
				 "Motif",
				 "Un passage de 0 à 1 ; les miroirs se raccordent.",
				 "gradient|fondu",
				 {},
				 0,
				 {{"valeur"}},
				 0,
				 {{"forme", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f, "miroir_x|miroir_y|horizontal|vertical|radial",
				   "le sens du passage"}},
				 0},
				{"forme",
				 "Forme",
				 "Motif",
				 "Une forme au centre de la tuile, à répéter ou à semer (répartition).",
				 "shape|disque|cercle|etoile|polygone|motif",
				 {},
				 0,
				 {{"masque"}, {"profil"}},
				 0,
				 {{"genre", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f,
				   "disque|carre|polygone|etoile|losange|anneau|feuille|brin", "la forme"},
				  {"taille", G::NK_TexCategory_Real, 0.01f, 1.f, 0.8f, nullptr, "largeur, en fraction de la tuile"},
				  {"cotes", G::NK_TexCategory_Integer, 3.f, 24.f, 6.f, nullptr,
				   "côtés du polygone, branches de l'étoile"},
				  {"creux", G::NK_TexCategory_Real, 0.f, 1.f, 0.5f, nullptr,
				   "étoile : profondeur des branches ; anneau : largeur du trou ; feuille, brin : minceur"},
				  {"rotation", G::NK_TexCategory_Real, -360.f, 360.f, 0.f, nullptr, "en degrés"},
				  {"douceur", G::NK_TexCategory_Real, 0.001f, 1.f, 0.02f, nullptr, "bord net (0) ou fondu (1)"}},
				 0},
				{"tissage",
				 "Tissage",
				 "Motif",
				 "Fils croisés : lin, toile, serge, vannerie.",
				 "weave|tissu|trame|toile|raphia|vannerie",
				 {},
				 0,
				 {{"hauteur"}, {"identite"}, {"dessus"}},
				 0,
				 {{"fils_x", G::NK_TexCategory_Integer, 4.f, 512.f, 64.f, nullptr,
				   "fils sur la largeur (multiple de 4 pour le raccord)"},
				  {"fils_y", G::NK_TexCategory_Integer, 4.f, 512.f, 64.f, nullptr,
				   "fils sur la hauteur (multiple de 4 pour le raccord)"},
				  {"armure", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f, "toile|serge|vannerie",
				   "comment les fils passent dessus et dessous"},
				  {"irregulier", G::NK_TexCategory_Real, 0.f, 1.f, 0.5f, nullptr,
				   "épaisseur qui varie le long d'un fil (lin)"},
				  {"graine", G::NK_TexCategory_Integer, 0.f, 99999.f, 1.f, nullptr,
				   "une autre graine, un autre tirage"}},
				 0},
				{"repartition",
				 "Répartition",
				 "Motif",
				 "Sème un motif : feuilles, gravier, clous, gouttes. Garde le plus haut.",
				 "scatter|semis|semer|disperser|splatter",
				 {{"motif", false, 1.f}, {"densite", false, 1.f}},
				 0,
				 {{"valeur"}, {"identite"}},
				 0,
				 {{"colonnes", G::NK_TexCategory_Integer, 1.f, 64.f, 8.f, nullptr, "semis sur la largeur"},
				  {"rangees", G::NK_TexCategory_Integer, 1.f, 64.f, 8.f, nullptr, "semis sur la hauteur"},
				  {"taille", G::NK_TexCategory_Real, 0.05f, 3.f, 1.f, nullptr, "taille d'un motif ; 1 = une case"},
				  {"taille_alea", G::NK_TexCategory_Real, 0.f, 1.f, 0.3f, nullptr, "variation de la taille"},
				  {"rotation_alea", G::NK_TexCategory_Real, 0.f, 180.f, 180.f, nullptr,
				   "rotation au hasard, en degrés"},
				  {"desordre", G::NK_TexCategory_Real, 0.f, 1.f, 0.8f, nullptr, "0 en grille, 1 au hasard"},
				  {"presence", G::NK_TexCategory_Real, 0.f, 1.f, 1.f, nullptr, "part des cases garnies"},
				  {"graine", G::NK_TexCategory_Integer, 0.f, 99999.f, 1.f, nullptr,
				   "une autre graine, un autre tirage"},
				  {"empiler", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f, "haut|hasard",
				   "haut : le plus haut gagne ; hasard : posés les uns sur les autres (feuilles)"}},
				 0},

				// ── FILTRES ──────────────────────────────────────────────────────
				{"niveaux",
				 "Niveaux",
				 "Filtre",
				 "Étire ou serre les gris : noir et blanc d'entrée, gamma, noir et blanc de sortie.",
				 "levels|contraste|plage|map_range|remap",
				 {{"entree", false, 0.5f}},
				 0,
				 {{"valeur"}},
				 0,
				 {{"noir", G::NK_TexCategory_Real, -1.f, 2.f, 0.f, nullptr, "ce qui devient sortie_bas"},
				  {"blanc", G::NK_TexCategory_Real, -1.f, 2.f, 1.f, nullptr, "ce qui devient sortie_haut"},
				  {"gamma", G::NK_TexCategory_Real, 0.1f, 10.f, 1.f, nullptr,
				   "plus de 1 éclaircit, moins de 1 assombrit"},
				  {"sortie_bas", G::NK_TexCategory_Real, 0.f, 1.f, 0.f, nullptr, "le gris le plus sombre rendu"},
				  {"sortie_haut", G::NK_TexCategory_Real, 0.f, 1.f, 1.f, nullptr, "le gris le plus clair rendu"}},
				 0},
				{"seuil",
				 "Seuil doux",
				 "Filtre",
				 "Sépare en noir et blanc avec un bord doux ; bas plus grand que haut : inverse.",
				 "smoothstep|threshold|marche|step",
				 {{"entree", false, 0.5f}},
				 0,
				 {{"valeur"}},
				 0,
				 {{"bas", G::NK_TexCategory_Real, -1.f, 2.f, 0.4f, nullptr, "en dessous : noir"},
				  {"haut", G::NK_TexCategory_Real, -1.f, 2.f, 0.6f, nullptr, "au-dessus : blanc"}},
				 0},
				{"rampe",
				 "Rampe de couleurs",
				 "Filtre",
				 "Donne des couleurs à un gris.",
				 "color_ramp|colorramp|gradient_map|coloriser|rampe_couleur",
				 {{"entree", false, 0.5f}},
				 0,
				 {{"couleur", true}},
				 0,
				 {{"arrets", G::NK_TexCategory_Ramp, 0.f, 1.f, 0.f, "0 #000000; 1 #ffffff",
				   "position puis couleur, séparés par des points-virgules"},
				  {"lissage", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f, "lineaire|lisse|palier",
				   "le passage entre deux arrêts"}},
				 0},
				{"teinte",
				 "Teinte et saturation",
				 "Filtre",
				 "Tourne la teinte, change la saturation et la lumière.",
				 "hsv|hue|saturation|luminosite",
				 {{"entree", true, 0.5f}},
				 0,
				 {{"couleur", true}},
				 0,
				 {{"teinte", G::NK_TexCategory_Real, -180.f, 180.f, 0.f, nullptr, "rotation de la teinte, en degrés"},
				  {"saturation", G::NK_TexCategory_Real, 0.f, 4.f, 1.f, nullptr, "0 gris, 1 inchangé"},
				  {"lumiere", G::NK_TexCategory_Real, 0.f, 4.f, 1.f, nullptr, "multiplie la couleur"}},
				 0},
				{"flou",
				 "Flou",
				 "Filtre",
				 "Adoucit (gaussien), sans couture.",
				 "blur|gaussien|adoucir",
				 {{"entree", true, 0.5f}},
				 0,
				 {{"sortie", true}},
				 0,
				 {{"rayon", G::NK_TexCategory_Real, 0.f, 0.1f, 0.01f, nullptr, "écart type, en fraction de la tuile"}},
				 0},
				{"deformation",
				 "Déformation",
				 "Filtre",
				 "Déplace l'image selon un champ : bords irréguliers, marbre, usure.",
				 "warp|distortion|distordre|deformer",
				 {{"entree", true, 0.5f}, {"champ", false, 0.5f}},
				 0,
				 {{"sortie", true}},
				 0,
				 {{"force", G::NK_TexCategory_Real, 0.f, 1.f, 0.05f, nullptr,
				   "déplacement maximal, en fraction de la tuile"},
				  {"mode", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f, "glisser|pente",
				   "glisser : selon l'angle ; pente : vers le haut du champ"},
				  {"angle", G::NK_TexCategory_Real, -360.f, 360.f, 0.f, nullptr, "direction du glissement, en degrés"}},
				 0},
				{"transformer",
				 "Transformer",
				 "Filtre",
				 "Répète, décale, tourne d'un quart, retourne.",
				 "transform|mapping|mappage|repeter|tile",
				 {{"entree", true, 0.5f}},
				 0,
				 {{"sortie", true}},
				 0,
				 {{"repeter", G::NK_TexCategory_Integer, 1.f, 32.f, 1.f, nullptr, "répétitions dans la tuile"},
				  {"decaler_x", G::NK_TexCategory_Real, -1.f, 1.f, 0.f, nullptr, "en fraction de la tuile"},
				  {"decaler_y", G::NK_TexCategory_Real, -1.f, 1.f, 0.f, nullptr, "en fraction de la tuile"},
				  {"tourner", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f, "0|90|180|270", "en degrés"},
				  {"miroir", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f, "non|x|y|livre",
				   "retourne l'image ; livre : une répétition sur deux, comme un placage"},
				  {"repeter_y", G::NK_TexCategory_Integer, 0.f, 32.f, 0.f, nullptr,
				   "répétitions en hauteur ; 0 : comme répéter"}},
				 0},
				{"mosaique",
				 "Mosaïque",
				 "Filtre",
				 "Une couleur unie par case : perles, tesselles, point de croix.",
				 "pixeliser|pixelate|mosaic|pixels",
				 {{"entree", true, 0.5f}},
				 0,
				 {{"sortie", true}},
				 0,
				 {{"colonnes", G::NK_TexCategory_Integer, 1.f, 512.f, 32.f, nullptr, "cases sur la largeur"},
				  {"rangees", G::NK_TexCategory_Integer, 1.f, 512.f, 32.f, nullptr, "cases sur la hauteur"}},
				 0},
				{"inverser",
				 "Inverser",
				 "Filtre",
				 "1 moins l'image.",
				 "invert|negatif",
				 {{"entree", true, 0.5f}},
				 0,
				 {{"sortie", true}},
				 0,
				 {},
				 0},
				{"separer",
				 "Séparer",
				 "Filtre",
				 "Une couleur en trois gris : rouge, vert, bleu.",
				 "separate|split|canaux",
				 {{"couleur", true, 0.5f}},
				 0,
				 {{"r"}, {"v"}, {"b"}},
				 0,
				 {},
				 0},
				{"normale",
				 "Hauteur vers normale",
				 "Filtre",
				 "Le relief d'une hauteur, en carte de normales.",
				 "normal|normal_map|relief|height_to_normal|bump",
				 {{"hauteur", false, 0.5f}},
				 0,
				 {{"normale", true}},
				 0,
				 {{"relief", G::NK_TexCategory_Real, 0.f, 100.f, 2.f, nullptr,
				   "du plus bas au plus haut, en millimètres"}},
				 0},

				// ── MELANGES ─────────────────────────────────────────────────────
				{"melange",
				 "Mélange",
				 "Melange",
				 "Pose dessus sur fond, la ou le masque est blanc.",
				 "mix|blend|mixer|melanger|fusion",
				 {{"fond", true, 0.f}, {"dessus", true, 1.f}, {"masque", false, 1.f}},
				 0,
				 {{"sortie", true}},
				 0,
				 {{"mode", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f,
				   "normal|multiplier|ecran|ajouter|soustraire|superposer|eclaircir|assombrir|difference|lumiere_douce",
				   "comment dessus se mélange"},
				  {"opacite", G::NK_TexCategory_Real, 0.f, 1.f, 1.f, nullptr, "force du mélange"},
				  // la pile des calques (NkTexStack.cpp) ; muets a leur defaut, donc absents des matieres d'avant
				  {"visible", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f, "oui|non", "l'œil du calque", true},
				  {"canal", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f, "oui|non", "le calque touche cette carte", true},
				  {"calque", G::NK_TexCategory_Real, 0.f, 1.f, 1.f, nullptr, "l'opacité du calque entier", true},
				  {"rang", G::NK_TexCategory_Integer, 0.f, 9999.f, 0.f, nullptr, "sa place dans la pile", true},
				  {"dossier", G::NK_TexCategory_Text, 0.f, 1.f, 0.f, "", "le dossier du calque", true},
				  {"dossier_visible", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f, "oui|non", "l'œil du dossier", true},
				  {"dossier_opacite", G::NK_TexCategory_Real, 0.f, 1.f, 1.f, nullptr, "l'opacité du dossier", true},
				  {"masque_dit", G::NK_TexCategory_Text, 0.f, 1.f, 0.f, "",
				   "le masque tel qu'on l'a demandé : motif, quantité, échelle, tirage, inverse", true}},
				 0},
				{"math",
				 "Calcul",
				 "Melange",
				 "Une opération entre deux gris, pixel par pixel.",
				 "maths|calcul|operation",
				 {{"a", false, 0.5f}, {"b", false, 0.5f}},
				 0,
				 {{"valeur"}},
				 0,
				 {{"operation", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f,
				   "multiplier|ajouter|soustraire|diviser|minimum|maximum|puissance|difference|moyenne", "l'operation"},
				  {"borner", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f, "oui|non", "garder le résultat entre 0 et 1"}},
				 0},
				{"combiner",
				 "Combiner",
				 "Melange",
				 "Trois gris en une couleur.",
				 "combine|rgb_combine",
				 {{"r", false, 0.f}, {"v", false, 0.f}, {"b", false, 0.f}},
				 0,
				 {{"couleur", true}},
				 0,
				 {},
				 0},

				// ── SORTIE ───────────────────────────────────────────────────────
				{"sortie",
				 "Sortie de la matière",
				 "Sortie",
				 "Les cartes de la matière. Une seule par graphe, nommée sortie.",
				 "output|resultat|matiere",
				 {{"couleur", true, 0.5f},
				  {"rugosite", false, 0.5f},
				  {"metal", false, 0.f},
				  {"hauteur", false, 0.5f},
				  {"occlusion", false, 1.f},
				  {"normale", true, 0.5f, true},
				  {"opacite", false, 1.f}},
				 0,
				 {},
				 0,
				 {{"relief", G::NK_TexCategory_Real, 0.f, 100.f, 2.f, nullptr,
				   "du plus bas au plus haut de la hauteur, en millimètres"}},
				 0},
			};
			constexpr uint32 kCount = (uint32)(sizeof(kTable) / sizeof(kTable[0]));

			// Les comptes se DERIVENT des tableaux : tenus a la main, l'un d'eux
			// mentirait un jour en silence (la lecon de kProtoCount).
			struct Table {
					NkVector<NkTexKind> n;

					void AddAll(const NkTexKind *t, uint32 count) {
						for (uint32 i = 0; i < count; ++i) {
							NkTexKind q = t[i];
							while (q.nInputs < NK_TEX_INPUTS_MAX && q.inputs[q.nInputs].name)
								++q.nInputs;
							while (q.nOutputs < NK_TEX_OUTPUTS_MAX && q.outputs[q.nOutputs].name)
								++q.nOutputs;
							while (q.nSettings < NK_TEX_SETTINGS_MAX && q.settings[q.nSettings].name)
								++q.nSettings;
							n.PushBack(q);
						}
					}

					Table() {
						n.Reserve(kCount + 96u);
						AddAll(kTable, kCount);
						static const NkTexKind *(*const kFamilies[])(uint32 &) = {
							NkTexShapeNodes,  NkTexNoiseNodes, NkTexBaseNodes, NkTexDeformNodes,
							NkTexReliefNodes, NkTexColorNodes, NkTexBlendNodes};
						for (const auto f : kFamilies) {
							uint32 count = 0;
							const NkTexKind *const t = f(count);
							AddAll(t, count);
						}
					}
			};

			const Table &GetTable() {
				static const Table t;
				return t;
			}

			bool Equal(const char *a, const char *b) {
				while (*a && *b && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			/// `word` est-il un des « a|b|c » de `list` ?
			bool InList(const char *list, const char *word) {
				if (!list || !word || !*word)
					return false;
				const char *p = list;
				while (*p) {
					const char *m = word;
					while (*p && *p != '|' && *m && *p == *m) {
						++p;
						++m;
					}
					if (!*m && (!*p || *p == '|'))
						return true;
					while (*p && *p != '|')
						++p;
					if (*p == '|')
						++p;
				}
				return false;
			}
		} // namespace

		uint32 NkTexKindCount() {
			return (uint32)GetTable().n.Size();
		}

		const NkTexKind &NkTexKindAt(uint32 i) {
			const Table &t = GetTable();
			return t.n[i < t.n.Size() ? i : 0];
		}

		const NkTexKind *NkTexFindKind(const char *key) {
			const NkString c = NkTexNormalize(key);
			const Table &t = GetTable();
			for (usize i = 0; i < t.n.Size(); ++i)
				if (Equal(t.n[i].key, c.CStr()))
					return &t.n[i];
			for (usize i = 0; i < t.n.Size(); ++i)
				if (InList(t.n[i].synonyms, c.CStr()))
					return &t.n[i];
			return nullptr;
		}

		int32 NkTexKind::FindInput(const char *name) const {
			for (uint32 i = 0; i < nInputs; ++i)
				if (Equal(inputs[i].name, name))
					return (int32)i;
			return -1;
		}

		int32 NkTexKind::FindOutput(const char *name) const {
			for (uint32 i = 0; i < nOutputs; ++i)
				if (Equal(outputs[i].name, name))
					return (int32)i;
			return -1;
		}

		int32 NkTexKind::FindSetting(const char *name) const {
			for (uint32 i = 0; i < nSettings; ++i)
				if (Equal(settings[i].name, name))
					return (int32)i;
			return -1;
		}

		NkString NkTexNormalize(const char *s) {
			NkString out;
			if (!s)
				return out;
			for (const uint8 *p = (const uint8 *)s; *p; ++p) {
				if (*p == 0xC3u && p[1]) {				   // U+00C0..U+00FF : les lettres accentuees du francais
					const uint8 c = (uint8)(p[1] | 0x20u); // 0x80..0x9F (capitales) -> 0xA0..0xBF
					++p;
					char a = '?';
					if (c >= 0xA0u && c <= 0xA5u)
						a = 'a';
					else if (c == 0xA7u)
						a = 'c';
					else if (c >= 0xA8u && c <= 0xABu)
						a = 'e';
					else if (c >= 0xACu && c <= 0xAFu)
						a = 'i';
					else if (c >= 0xB2u && c <= 0xB6u)
						a = 'o';
					else if (c >= 0xB9u && c <= 0xBCu)
						a = 'u';
					out.Append(a);
				} else if (*p >= 'A' && *p <= 'Z')
					out.Append((char)(*p + 32));
				else if (*p == '-')
					out.Append('_');
				else
					out.Append((char)*p);
			}
			return out;
		}

	} // namespace textures
} // namespace nkentseu
