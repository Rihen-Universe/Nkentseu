// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Applications/NkTexGrapheBanc/src/agent_jeu4.inl
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// JEU 4 (écrit le 16/12/2026 à 06 h, AVANT de lancer l'assistant libre avec un seul modèle, et avant tout
// réglage). Vingt conversations comme on parle : des demandes, des questions, des hésitations, des corrections.
// `||` sépare les messages d'une même conversation. Une conversation compte RÉUSSIE si l'image ET les
// réponses lues à l'œil font ce que dit `oeil`. Objectif : 16 sur 20. Joué UNE fois pour l'examen.

struct Jeu4 {
		const char *depart;	 ///< une matière de la bibliothèque, ou vide : l'accueil
		const char *before;	 ///< des commandes jouées d'abord, comme à la main
		const char *phrases; ///< les messages, séparés par ||
		const char *oeil;	 ///< ce qu'une personne doit voir et lire
};

static const Jeu4 kJeu4[] = {
	{"metal", "", "Pourquoi c'est aussi brillant ?", "RÉPONSE juste (la surface est lisse, en métal), la matière n'a pas changé."},
	{"", "", "Je voudrais le sol d'un vieux café, des carreaux noirs et blancs un peu usés.", "Un damier noir et blanc, usé ou sali."},
	{"briques", "", "C'est trop neuf. On dirait que ça sort de l'usine.", "Les mêmes briques, salies, usées ou moussues."},
	{"bois", "", "tu peux m'expliquer comment c'est fait, cette matière ?", "RÉPONSE qui parle des lames, des veines ou des couleurs ; rien n'a changé."},
	{"bois", "", "Assombris un peu.||non, là c'est trop, reviens entre les deux", "Plus sombre que le départ, plus clair qu'après le premier message."},
	{"", "", "fais moi une pierre de lave encore chaude, avec des fissures qui rougeoient", "Roche sombre avec des fissures orange ou rouges."},
	{"cuir", "", "Je le veux vert bouteille et plus patiné, comme un fauteuil de club anglais.", "Cuir vert foncé, usé ou plus brillant."},
	{"pierre", "", "Ajoute de la neige dessus, mais seulement un peu.", "La pierre se voit encore, des taches blanches éparses."},
	{"pierre", "couche mousse motif=taches couleur=mousse quantite=0.5", "enlève la mousse et dis-moi ce qui reste en dessous", "Plus de mousse ; la réponse parle de pierre."},
	{"", "", "J'hésite entre un béton et un enduit pour un mur de chambre. Montre-moi quelque chose de doux et clair.", "Un mur clair peu contrasté, ou des variantes, ou une question."},
	{"carrelage", "", "Les joints sont trop larges et je préfère des carreaux plus petits, bleu pétrole.", "Petits carreaux bleu pétrole, joints fins."},
	{"lin", "", "est-ce que ça se raccorde bien si je le répète sur un grand canapé ?", "RÉPONSE juste (pas de couture) ; rien n'a changé."},
	{"", "", "une peau de crocodile bordeaux pour un sac", "Des écailles bordeaux."},
	{"metal", "", "Mets de la rouille.||Plus de rouille que ça, et seulement par taches.||Parfait. Tu peux l'enregistrer ?", "Métal avec de larges taches de rouille ; l'enregistrement refusé ou fait est DIT."},
	{"herbe", "", "On est en fin d'été, il n'a pas plu depuis deux mois.", "Une herbe jaunie, sèche."},
	{"", "", "du papier peint rayé, deux tons de vert, assez discret", "Des rayures vertes peu contrastées."},
	{"beton", "", "Propose-moi plusieurs ambiances et je choisirai.||la deuxième me plaît", "Des variantes montrées, puis la deuxième posée."},
	{"bois", "", "Fais-le bouger comme de l'eau.", "Le refus du mouvement est DIT, clairement ; au mieux une variante fixe."},
	{"briques", "", "Peins le mur en blanc mais je veux encore sentir les briques dessous.", "Mur blanc, relief des briques visible."},
	{"", "", "Un truc pour habiller un vaisseau spatial : des panneaux métalliques avec des joints et quelques rayures.", "Des panneaux de métal séparés par des joints, rayés."},
};
