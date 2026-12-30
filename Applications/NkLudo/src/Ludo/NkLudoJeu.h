/**
 * @file NkLudoJeu.h
 * @brief la classe application
 * @details A QUOI SERT CE FICHIER
 *            Il tient la partie (NkLudoRegles), calcule la geometrie et appelle le dessin
 *            (NkLudoEcran), recoit les entrees. Le SEUL fichier qui modifie l'etat.
 *
 *          LE TOUR DE LUDO N'EST PAS UN TOUR D'ECHECS
 *            Il se joue en DEUX temps : on lance le de, PUIS on choisit un pion. Entre
 *            les deux, l'etat `mDeLance` dit ou l'on en est — et le bouton change de
 *            libelle en consequence. Confondre les deux temps est le defaut classique :
 *            on relance le de en croyant jouer.
 *
 *          LES MODES : quatre sieges, chacun humain ou IA.
 *            1 joueur + 3 IA    le defaut          (--mode=solo)
 *            2 joueurs + 2 IA                      (--mode=duo)
 *            4 joueurs                             (--mode=quatre)
 *            4 IA                simulation        (--mode=ia)
 *
 *          OU AJOUTER LA PROCHAINE CHOSE
 *            - une regle du jeu   -> NkLudoRegles
 *            - un element visuel  -> NkLudoEcran
 *            - un cas de banc     -> NkLudoBanc
 *            - un enchainement    -> ici
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKLUDO_NKLUDOJEU_H__
#define __NKENTSEU_NKLUDO_NKLUDOJEU_H__

#include "Ludo/NkLudoEcran.h"
#include "Ludo/NkLudoRegles.h"
#include "NKCanvas/App/NkCanvasGuiApp.h"
#include "NKEvent/NkKeyboardEvent.h"
#include "NKCanvas/App/NkCanvasSplash.h"

namespace nkentseu {
	namespace jeux {
		namespace ludo {

			class NkLudoJeu : public renderer::NkCanvasGuiApp {
				public:
					NkLudoJeu();

				protected:
					NkOptional<int> OnCommandLine(const NkVector<NkString> &args) override;
					bool OnGuiInit() override;
					void OnLayout(const renderer::NkLayoutInfo &info) override;
					bool OnPointer(const NkPointer &p) override;
					/// La touche ECHAP -- et sur Android, la TOUCHE RETOUR du
					/// systeme, que `NkAndroidEventSystem` traduit en NK_ESCAPE.
					bool OnKeyPress(const NkKeyPressEvent &e) override;

					/// Volume du jeu avant la derniere coupure, pour que la
					/// bascule « couper le son » sache quoi restaurer. Une
					/// coupure qui perd la valeur d'avant oblige le joueur a
					/// re-regler a chaque fois.
					float32 mVolumeAvantCoupure = 1.f;
					void OnTick(float32 deltaTime) override;
					void OnDraw(nkgui::NkGuiDrawList &dl) override;

				private:
					void Rejouer();
					void ChoisirMode(NkMode mode);
					void AppliquerMode(const NkString &mode);
					void LancerLeDe();
					void PasserLaMain();
					void TerminerCoup();
					/// Arme l'animation d'un coup DEJA joue, le long de son chemin.
					void ArmerAnimation(int32 joueur, const NkLudoCoup &coup, int32 avancementAvant);
					NkLudoVue Vue() const;

					/// Peut-on lancer la partie avec la configuration courante ?
					///
					/// ⚠️ DEUX SIEGES UTILISABLES AU MINIMUM. Un ludo a un seul
					/// joueur ne se termine pas : il tourne indefiniment, et le
					/// symptome serait « le jeu se fige » alors que la regle est
					/// simplement absurde.
					bool PeutCommencer() const noexcept {
						int32 n = 0;
						for (int32 i = 0; i < NK_LUDO_JOUEURS; ++i) {
							if (mControleur[i] != NkControleur::NK_DESACTIVE) {
								++n;
							}
						}
						return n >= 2;
					}

					bool EstHumain(int32 siege) const noexcept {
						return mControleur[siege] == NkControleur::NK_HUMAIN;
					}

					NkLudoPartie mPartie;
					NkVector<NkLudoCoup> mCoups;
					NkLudoGeometrie mGeo;
					// ── L'OUVERTURE ──────────────────────────────────────────────
					// Marque RIHEN, puis le nom du jeu. Dessinee par primitives,
					// sans aucune texture : c'est ce qui la rend identique sur les
					// sept plateformes, y compris le Web ou chaque asset est un
					// telechargement de plus avant la premiere image.
					//
					// ⚠️ TOUJOURS SAUTABLE : un ecran d'ouverture qu'on ne peut pas
					// passer est une taxe payee a chaque lancement, y compris par
					// celui qui teste vingt fois par heure.
					renderer::NkCanvasSplash mSplash;

					NkEcran mEcran = NkEcran::NK_MENU; ///< on commence par CHOISIR
					NkLudoAnim mAnim;
					NkLudoDeAnim mDeAnim;

					/// Par defaut : vous etes le rouge, les trois autres sont l'IA.
					NkControleur mControleur[NK_LUDO_JOUEURS] = {NkControleur::NK_HUMAIN, NkControleur::NK_IA,
																 NkControleur::NK_IA, NkControleur::NK_IA};

					bool mDeLance = false;
					int32 mDernierDe = 0;
					bool mFinie = false;
					int32 mGagnant = -1;
					float32 mAttente = 0.f;
					// ── DEUX HASARDS, ET ILS NE SE MELANGENT PAS ────────────────
					// ⚠️ Ils partageaient la MEME graine, et `NkLudoChoisirCoup`
					// l'avance UNE FOIS PAR COUP CANDIDAT (NkLudoRegles.cpp:298).
					// Consequence : la suite des des dependait de QUI joue -- un
					// tour d'IA a quatre options consommait quatre tirages de
					// plus qu'un tour humain. Remplacer un siege humain par une
					// IA changeait donc tous les des de la partie.
					//
					// Rodolf, 2026-09-02 : « on doit avoir de l'aleatoire
					// identique pour tous les lancers de de, joueur ou IA, sans
					// distinction, et c'est la strategie de jeu qui fait la
					// difference. »
					//
					// Le de a donc sa graine, que RIEN d'autre ne touche ; la
					// strategie a la sienne. La suite des des est desormais la
					// meme quelle que soit la composition des sieges.
					uint32 mGraineDe = 20260901u;  ///< le de, et rien que le de
					uint32 mGraineIA = 987654321u; ///< departage les ex aequo de l'IA
			};

		} // namespace ludo
	} // namespace jeux
} // namespace nkentseu

#endif // __NKENTSEU_NKLUDO_NKLUDOJEU_H__
