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
