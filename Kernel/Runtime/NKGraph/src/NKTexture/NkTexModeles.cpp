// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexModeles.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// LA BIBLIOTHEQUE DE DEPART des textures nodales : des documents, dans la langue des
// commandes (NkTexDocument.h). Une matiere ajoutee ici est aussitot proposee par
// « modeles », a l'interface comme a une IA ; le banc verifie que chacune se lit, se
// calcule et se raccorde.

#include "NKTexture/NkTexDocument.h"

namespace nkentseu {
	namespace textures {

		namespace {
			const NkTexModele kModeles[] = {
				{"bois", "Lames de bois", "parquet|planche|plancher|lame|chene|acajou|iroko|noyer|bardage|menuiserie|wood",
				 "titre \"Lames de bois\"\ntuile 1\n"
				 "ajouter bruit fibres echelle_x=160 echelle_y=4 octaves=3 graine=97\n"
				 "ajouter bruit veines echelle_x=10 echelle_y=2 octaves=3 graine=101\n"
				 "ajouter onde cernes repeter_x=15 ondulation=2.2\n"
				 "ajouter briques lames colonnes=5 rangees=2 sens=vertical decalage=0.37 decalage_alea=0.2 joint=0.003 adouci=0.003 graine=89\n"
				 "ajouter math grain operation=moyenne\n"
				 "ajouter rampe couleur_bois arrets=\"0 #5a3a22; 0.5 #8a5f3c; 1 #b98a5c\"\n"
				 "ajouter niveaux nuance sortie_bas=0.72\n"
				 "ajouter melange teinte_lame mode=multiplier\n"
				 "ajouter melange avec_joint fond=#1c120a\n"
				 "ajouter melange relief fond=0.1 mode=normal\n"
				 "ajouter niveaux rugosite sortie_bas=0.45 sortie_haut=0.65\n"
				 "relier veines -> cernes.champ\nrelier fibres -> grain.a\nrelier cernes -> grain.b\nrelier grain -> couleur_bois.entree\n"
				 "relier lames.identite -> nuance.entree\nrelier couleur_bois -> teinte_lame.fond\nrelier nuance -> teinte_lame.dessus\n"
				 "relier teinte_lame -> avec_joint.dessus\nrelier lames.masque -> avec_joint.masque\nrelier grain -> relief.dessus\nrelier lames.masque -> relief.masque\n"
				 "relier fibres -> rugosite.entree\nrelier avec_joint -> sortie.couleur\nrelier rugosite -> sortie.rugosite\nrelier relief -> sortie.hauteur\n"},
				{"pierre", "Parement de pierre", "roche|moellon|caillou|granit|mur|stone|pave",
				 "titre \"Parement de pierre\"\ntuile 1.4\n"
				 "ajouter cellules pierres echelle_x=5 echelle_y=4 graine=61\n"
				 "ajouter seuil joint bas=0.03 haut=0.1\n"
				 "ajouter bruit detail echelle_x=24 echelle_y=24 graine=73\n"
				 "ajouter math nuance operation=moyenne\n"
				 "ajouter rampe couleur_pierre arrets=\"0 #6f675c; 0.5 #978d7e; 1 #bdb3a2\"\n"
				 "ajouter melange avec_joint fond=#57524a\n"
				 "ajouter melange relief fond=0.05\n"
				 "ajouter niveaux rugosite sortie_bas=0.95 sortie_haut=0.86\n"
				 "ajouter niveaux creux sortie_bas=0.7\n"
				 "relier pierres.bords -> joint.entree\nrelier pierres.identite -> nuance.a\nrelier detail -> nuance.b\nrelier nuance -> couleur_pierre.entree\n"
				 "relier couleur_pierre -> avec_joint.dessus\nrelier joint -> avec_joint.masque\nrelier detail -> relief.dessus\nrelier joint -> relief.masque\n"
				 "relier joint -> rugosite.entree\nrelier joint -> creux.entree\n"
				 "relier avec_joint -> sortie.couleur\nrelier relief -> sortie.hauteur\nrelier rugosite -> sortie.rugosite\nrelier creux -> sortie.occlusion\nregler sortie relief=4\n"},
				{"lin", "Lin tisse", "tissu|toile|coton|etoffe|rideau|fabric|raphia",
				 "titre \"Lin tisse\"\ntuile 0.12\n"
				 "ajouter tissage fils fils_x=96 fils_y=96 graine=191\n"
				 "ajouter bruit duvet echelle_x=256 echelle_y=256 octaves=2 graine=211\n"
				 "ajouter math mele operation=moyenne\n"
				 "ajouter rampe couleur_lin arrets=\"0 #6f6350; 0.6 #b3a588; 1 #dccfb2\"\n"
				 "ajouter niveaux creux sortie_bas=0.62\n"
				 "relier fils.hauteur -> mele.a\nrelier duvet -> mele.b\nrelier mele -> couleur_lin.entree\nrelier fils.hauteur -> creux.entree\n"
				 "relier couleur_lin -> sortie.couleur\nrelier fils.hauteur -> sortie.hauteur\nrelier creux -> sortie.occlusion\nregler sortie rugosite=0.9 relief=0.4\n"},
				{"carrelage", "Carrelage", "carreau|faience|sol|salle_de_bain|tile|ceramique",
				 "titre \"Carrelage\"\ntuile 1.2\n"
				 "ajouter briques carreaux colonnes=2 rangees=2 decalage=0 joint=0.003 adouci=0.0012 graine=107\n"
				 "ajouter bruit veine echelle_x=4 echelle_y=4 octaves=5 graine=109\n"
				 "ajouter rampe couleur_carreau arrets=\"0 #d8d2c6; 1 #f2eee6\"\n"
				 "ajouter melange avec_joint fond=#8a857c\n"
				 "ajouter niveaux rugosite sortie_bas=0.8 sortie_haut=0.2\n"
				 "relier veine -> couleur_carreau.entree\nrelier couleur_carreau -> avec_joint.dessus\nrelier carreaux.masque -> avec_joint.masque\n"
				 "relier carreaux.masque -> rugosite.entree\nrelier avec_joint -> sortie.couleur\nrelier rugosite -> sortie.rugosite\nrelier carreaux.masque -> sortie.hauteur\n"},
			};
			constexpr uint32 kCount = (uint32)(sizeof(kModeles) / sizeof(kModeles[0]));
		} // namespace

		uint32 NkTexModeleCount() {
			return kCount;
		}
		const NkTexModele &NkTexModeleAt(uint32 i) {
			return kModeles[i < kCount ? i : 0];
		}
		const NkTexModele *NkTexTrouveModele(const char *cle) {
			const NkString c = NkTexNormalise(cle);
			for (uint32 i = 0; i < kCount; ++i) {
				if (c == NkString(kModeles[i].cle))
					return &kModeles[i];
				NkString mot; // « parquet » mene au bois
				for (const char *p = kModeles[i].motsCles;; ++p) {
					if (*p && *p != '|') {
						mot.Append(*p);
						continue;
					}
					if (mot == c)
						return &kModeles[i];
					mot = NkString();
					if (!*p)
						break;
				}
			}
			return nullptr;
		}

	} // namespace textures
} // namespace nkentseu
