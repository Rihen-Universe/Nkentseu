#pragma once
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Applications/NkTexGrapheBanc/src/ia.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------

/// Les demandes jouees par un vrai modele local (ia.cpp). Rend 0 si la course est allee au bout :
/// le compte reussi est une MESURE, il se lit dans la sortie.
int BancIA(int argc, char **argv);
/// Les cas de NkTexIA et de la couche sans aucun modele (ia_cas.cpp). Rend le nombre de rouges.
unsigned BancIASansModele(unsigned *cas);
/// La copie du canevas et le document (ecart_cas.cpp). Rend le nombre de rouges.
unsigned BancEcart(unsigned *cas);
/// L'atelier sans son ecran, et le fil de calcul (atelier_cas.cpp). Rend le nombre de rouges.
unsigned BancAtelier(unsigned *cas);
/// L'assistant libre : ses outils, sa boucle, et des conversations entieres jouees par un faux serveur de modele sur
/// 127.0.0.1 (agent_cas.cpp). Rend le nombre de rouges.
unsigned BancAgent(unsigned *cas);
/// La pile de calques (pile_cas.cpp). Rend le nombre de rouges.
unsigned BancPile(unsigned *cas);
/// Les reglages : une image sur un nombre, les reglages de la matiere (reglages_cas.cpp). Rend le nombre de rouges.
unsigned BancReglages(unsigned *cas);
/// Les noeuds des familles, un par un (noeuds_cas.cpp). Rend le nombre de rouges.
unsigned BancNoeuds(unsigned *cas);
/// --noeuds <dossier> : leurs images, pour les planches.
int BancNoeudsImages(int argc, char **argv);
int BancMotifs(const char *fichier, const char *dossier);
int BancMatieres(int argc, char **argv);
/// Le jeu 4 joue par un vrai modele, ou une conversation libre (agent_jeu.cpp).
int BancAgentModele(int argc, char **argv);
/// Un faux Ollama aux tours ecrits d'avance, pour regarder NKCraft sans charger de modele (agent_jeu.cpp).
int BancFaux(int argc, char **argv);
