/**
 * @file ai.h
 * @brief @File    Applications/NkTexGrapheBanc/src/ai.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKTEXGRAPHEBANC_AI_H__
#define __NKENTSEU_NKTEXGRAPHEBANC_AI_H__

/// Les demandes jouees par un vrai modele local (ai.cpp). Rend 0 si la course est allee au bout :
/// le compte reussi est une MESURE, il se lit dans la sortie.
int BenchAI(int argc, char **argv);
/// Les cas de NkTexIA et de la couche sans aucun modele (ai_cases.cpp). Rend le nombre de rouges.
unsigned BenchAINoModel(unsigned *cas);
/// La copie du canevas et le document (gap_cases.cpp). Rend le nombre de rouges.
unsigned BenchGap(unsigned *cas);
/// L'atelier sans son ecran, et le fil de calcul (workshop_cases.cpp). Rend le nombre de rouges.
unsigned BenchWorkshop(unsigned *cas);
/// L'assistant libre : ses outils, sa boucle, et des conversations entieres jouees par un faux serveur de modele sur
/// 127.0.0.1 (agent_cases.cpp). Rend le nombre de rouges.
unsigned BenchAgent(unsigned *cas);
/// La pile de calques (stack_cases.cpp). Rend le nombre de rouges.
unsigned BenchStack(unsigned *cas);
/// Les reglages : une image sur un nombre, les reglages de la matiere (settings_cases.cpp). Rend le nombre de rouges.
unsigned BenchSettings(unsigned *cas);
/// Les noeuds des familles, un par un (node_cases.cpp). Rend le nombre de rouges.
unsigned BenchNodes(unsigned *cas);
/// --noeuds <dossier> : leurs images, pour les planches.
int BenchImageNodes(int argc, char **argv);
int BenchPatterns(const char *file, const char *dossier);
int BenchSubstances(int argc, char **argv);
/// Le jeu 4 joue par un vrai modele, ou une conversation libre (agent_set.cpp).
int BenchAgentModel(int argc, char **argv);
/// Un faux Ollama aux tours ecrits d'avance, pour regarder NKCraft sans charger de modele (agent_set.cpp).
int BenchFake(int argc, char **argv);

#endif // __NKENTSEU_NKTEXGRAPHEBANC_AI_H__
