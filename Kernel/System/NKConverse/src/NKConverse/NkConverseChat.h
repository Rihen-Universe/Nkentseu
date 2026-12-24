#pragma once
// -----------------------------------------------------------------------------
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// @File    Kernel/System/NKConverse/src/NKConverse/NkConverseChat.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
//
// LA CONVERSATION : des tours, un historique, et le dorsal qu'on interroge.
// Extrait de `NKUIDesign/DesignChat.h`, ou la mesure a montre ZERO occurrence
// du document : ce fichier etait deja neutre, il ne le savait pas.
// -----------------------------------------------------------------------------

/**
 * @file NkConverseChat.h
 * @brief La conversation libre (tours, invite, transcription) et le document de spécification « nkuispec 1 ».
 * @ingroup ConverseModule
 */

#include "NKConverse/NkConverse.h"

namespace nkentseu::converse {


	// ── UN TOUR DE PAROLE ───────────────────────────────────────────────────
	/**
	 * @brief Qui parle dans un tour : l'humain (Moi) ou le dorsal (IA).
	 * @ingroup ConverseModule
	 */
	enum class NkQui : nkentseu::uint8 {
		Moi = 0,  ///< l'humain
		IA,		  ///< le dorsal, quel qu'il soit
		Count
	};

	/**
	 * @brief Le mot qui écrit l'orateur dans les fichiers : « moi » ou « ia ».
	 * @param q l'orateur.
	 * @return « moi » pour Moi, « ia » sinon.
	 */
	inline const char *NkQuiNom(NkQui q) {
		return q == NkQui::Moi ? "moi" : "ia";
	}
	/**
	 * @brief Relit un orateur écrit par NkQuiNom.
	 * @param s le mot lu (peut être nul).
	 * @return IA si le texte commence par « ia », Moi sinon.
	 */
	inline NkQui NkQuiParse(const char *s) {
		return (s && s[0] == 'i' && s[1] == 'a') ? NkQui::IA : NkQui::Moi;
	}

	/**
	 * @brief Un tour de parole : qui parle et ce qu'il dit.
	 * @ingroup ConverseModule
	 */
	struct NkConverseTour {
			NkQui qui = NkQui::Moi;
			NkString texte;
	};

	// ── L'ECHAPPEMENT DES SAUTS DE LIGNE ────────────────────────────────────
	// Un tour tient sur UNE ligne dans le fichier ; une reponse de modele, non.
	// On echappe donc `\n` en `\n` (deux caracteres) et `\` en `\\`. Le choix
	// est celui du moindre appareil : le format reste lisible a l'oeil et
	// l'aller-retour est EXACT — la sonde le prouve sur un texte qui contient
	// les deux caracteres pieges.
	/**
	 * @brief Écrit un texte sur une seule ligne : « \ » devient « \\ », un saut de ligne devient « \n », un CR seul
	 *        disparaît.
	 * L'aller-retour avec NkDesechapper est exact.
	 * @param in le texte d'origine.
	 * @param out reçoit le texte échappé, à la suite de son contenu.
	 */
	inline void NkEchapper(const NkString &in, NkString &out) {
		const char *p = in.Data() ? in.Data() : "";
		for (; *p; ++p) {
			if (*p == '\\')
				out.Append("\\\\");
			else if (*p == '\n')
				out.Append("\\n");
			else if (*p == '\r')
				continue; // un CR seul n'a jamais rien signifie ici
			else
				out.Append(*p);
		}
	}
	/**
	 * @brief Rend le texte d'origine d'une ligne écrite par NkEchapper.
	 * @param p la ligne échappée (peut être nulle).
	 * @param out reçoit le texte, à la suite de son contenu.
	 * @note Un antislash final est rendu tel quel.
	 */
	inline void NkDesechapper(const char *p, NkString &out) {
		for (; p && *p; ++p) {
			if (*p != '\\') {
				out.Append(*p);
				continue;
			}
			++p;
			if (*p == 'n')
				out.Append('\n');
			else if (*p == '\\')
				out.Append('\\');
			else if (!*p) // un antislash final : on le rend tel quel
				return (void)out.Append('\\');
			else {
				out.Append('\\');
				out.Append(*p);
			}
		}
	}

	// ═══════════════════════════════════════════════════════════════════════
	//  LA CONVERSATION
	// ═══════════════════════════════════════════════════════════════════════
	//  ⚠️ ELLE NE PREND AUCUN DOCUMENT EN PARAMETRE, et ce n'est pas un oubli :
	//     c'est la seule facon de rendre VRAI par construction « discuter ne
	//     dessine pas ». Une conversation qui aurait acces au document
	//     finirait, un jour, par le modifier « juste un peu ».
	/**
	 * @brief Une conversation libre avec un dorsal, pour définir une interface avant de la dessiner.
	 * Elle ne prend aucun document en paramètre : discuter ne dessine pas, par construction.
	 * @ingroup ConverseModule
	 * @note Exemple compilé : Docs/exemples/System/NKConverse/conversation.cpp.
	 */
	class NkConverseConversation {
		public:
			/**
			 * @brief Le sujet, posé une fois : de quoi on parle. Il entre dans l'invite à chaque tour (le dorsal n'a
			 *        pas de mémoire garantie).
			 */
			NkString sujet;

			/**
			 * @brief Les tours de la conversation, dans l'ordre.
			 * @return une référence vers la liste des tours.
			 */
			const nkentseu::NkVector<NkConverseTour> &Tours() const {
				return mTours;
			}
			/**
			 * @brief Le nombre de tours.
			 * @return le nombre de tours.
			 */
			nkentseu::uint32 Count() const {
				return (nkentseu::uint32)mTours.Size();
			}
			/**
			 * @brief Dit si la conversation n'a aucun tour.
			 * @return true si elle est vide.
			 */
			bool Vide() const {
				return mTours.Size() == 0;
			}
			/**
			 * @brief Retire tous les tours (le sujet reste).
			 */
			void Effacer() {
				mTours.Clear();
			}
			/**
			 * @brief Pose un tour à la main, sans dorsal : pour rejouer une conversation enregistrée, ou pour un
			 *        banc.
			 * @param qui l'orateur.
			 * @param texte le texte du tour (vide si nul).
			 */
			void Ajouter(NkQui qui, const char *texte) {
				NkConverseTour t;
				t.qui = qui;
				t.texte = NkString(texte ? texte : "");
				mTours.PushBack(t);
			}

			/**
			 * @brief Envoie un tour humain : l'ajoute, demande au dorsal, puis ajoute sa réponse comme tour IA.
			 * @param dorsal le dorsal à appeler.
			 * @param texte ce que l'humain a tapé.
			 * @param erreur vidé, puis reçoit la raison d'un échec.
			 * @return false si le texte est vide, s'il n'y a pas de dorsal ou si le dorsal refuse.
			 * @note Sur un refus du dorsal, le tour humain reste et aucun tour IA n'est ajouté : l'utilisateur ne
			 *       perd pas sa phrase.
			 * @note Explication longue : Docs/reference/fr/NKConverse/NkConverseConversation.md.
			 */
			bool Envoyer(NkIConverseBackend *dorsal, const char *texte, NkString &erreur) {
				erreur = NkString("");
				if (!texte || !*texte) {
					erreur = NkString("rien a envoyer : l'invite est vide");
					return false;
				}
				Ajouter(NkQui::Moi, texte);
				if (!dorsal) {
					erreur = NkString("aucun dorsal branche");
					return false;
				}
				NkConverseRequest req;
				BatirInvite(req.prompt);
				NkConverseReply rep;
				if (!dorsal->Complete(req, rep) || rep.text.Length() == 0) {
					erreur = rep.error.Length() > 0
								 ? rep.error
								 : NkString("le dorsal n'a rien rendu");
					return false;
				}
				Ajouter(NkQui::IA, rep.text.Data());
				return true;
			}

			/**
			 * @brief La transcription lisible, une ligne par tour (« moi> ... », « ia> ... »), pour le panneau et la
			 *        spécification.
			 * @param out reçoit la transcription, à la suite de son contenu.
			 */
			void Transcrire(NkString &out) const {
				for (nkentseu::uint32 i = 0; i < (nkentseu::uint32)mTours.Size(); ++i) {
					out.Append(NkQuiNom(mTours[i].qui));
					out.Append("> ");
					out.Append(mTours[i].texte);
					out.Append('\n');
				}
			}

			/**
			 * @brief L'invite de conversation : poser des questions et résumer les besoins, sans produire de
			 *        document.
			 * Publique pour que les bancs puissent la lire.
			 * @param out reçoit l'invite (son contenu précédent est remplacé).
			 * @note Explication longue : Docs/reference/fr/NKConverse/NkConverseConversation.md.
			 */
			void BatirInvite(NkString &out) const {
				out = NkString("Tu aides a DEFINIR une interface avant de la dessiner.\n");
				out.Append("Tu ne produis AUCUN document, AUCUN code, AUCUNE maquette a ce stade.\n");
				out.Append("Tu poses des questions courtes et tu resumes les besoins, en francais.\n\n");
				if (sujet.Length() > 0) {
					out.Append("Sujet : ");
					out.Append(sujet);
					out.Append('\n');
				}
				out.Append("\nEchange :\n");
				Transcrire(out);
				out.Append("\nReponds au dernier tour, en francais, en trois phrases au plus.\n");
			}

		private:
			nkentseu::NkVector<NkConverseTour> mTours;
	};

	// ═══════════════════════════════════════════════════════════════════════
	//  LE DOCUMENT DE SPECIFICATION
	// ═══════════════════════════════════════════════════════════════════════
	//  Format `nkuispec 1` — volontairement le MEME patron que `nkuidoc 1` :
	//  une ligne d'en-tete, des cles `nom = valeur`, un mot-cle par element de
	//  liste. Un second style de fichier dans la meme application aurait fait
	//  deux analyseurs a tenir d'accord.
	//
	//      nkuispec 1
	//      nom = <l'identite ; c'est ce qui atterrit dans `origine`>
	//      titre = <lisible>
	//      exigence = <une par ligne>
	//      tour moi = <echappe>
	//      tour ia  = <echappe>
	/**
	 * @brief Le document de spécification (format « nkuispec 1 ») : un nom, un titre, des exigences et les tours
	 *        d'origine.
	 * Même patron que « nkuidoc 1 » : une ligne d'en-tête, puis des lignes « clé = valeur ».
	 * @ingroup ConverseModule
	 * @note Exemple compilé : Docs/exemples/System/NKConverse/conversation.cpp (tirer, affiner, écrire, relire).
	 */
	struct NkSpecification {
			NkString nom;   ///< l'identite. VIDE = pas de specification.
			NkString titre; ///< lisible, pour l'affichage
			nkentseu::NkVector<NkString> exigences;
			nkentseu::NkVector<NkConverseTour> tours; ///< la tracabilite : d'ou viennent les exigences

			/**
			 * @brief Dit si la spécification est vide (pas de nom).
			 * @return true si le nom est vide.
			 */
			bool Vide() const {
				return nom.Length() == 0;
			}
			/**
			 * @brief Le nombre d'exigences.
			 * @return le nombre d'exigences.
			 */
			nkentseu::uint32 CountExigences() const {
				return (nkentseu::uint32)exigences.Size();
			}

			// ── FABRIQUER, SANS AUCUN MODELE ────────────────────────────────
			/**
			 * @brief Fabrique une spécification sans modèle : chaque tour humain non vide devient une exigence.
			 * Les réponses du dorsal ne deviennent pas des exigences ; elles restent dans les tours, pour la
			 * traçabilité.
			 * @param c la conversation.
			 * @param nomSpec le nom de la spécification (vide si nul).
			 * @param out reçoit la spécification (son contenu précédent est remplacé).
			 */
			static void DepuisConversation(const NkConverseConversation &c, const char *nomSpec,
										   NkSpecification &out) {
				out = NkSpecification();
				out.nom = NkString(nomSpec ? nomSpec : "");
				out.titre = c.sujet;
				const nkentseu::NkVector<NkConverseTour> &t = c.Tours();
				for (nkentseu::uint32 i = 0; i < (nkentseu::uint32)t.Size(); ++i) {
					out.tours.PushBack(t[i]);
					if (t[i].qui == NkQui::Moi && t[i].texte.Length() > 0)
						out.exigences.PushBack(t[i].texte);
				}
			}

			// ── AFFINER AVEC UN DORSAL — et n'ecraser QUE si ca reussit ──────
			/**
			 * @brief Demande au dorsal de reformuler l'échange en exigences, une par ligne.
			 * @param c la conversation.
			 * @param dorsal le dorsal à appeler.
			 * @param spec reçoit les exigences lues ; elle n'est pas touchée en cas d'échec.
			 * @param pourquoi vidé, puis reçoit la raison d'un échec.
			 * @return true seulement si au moins une exigence a été lue dans la réponse.
			 * @note Le critère porte sur ce qu'on a su lire, pas sur une réponse non vide : « Bien sûr ! Voici : »
			 *       sans liste échoue.
			 * @note Explication longue : Docs/reference/fr/NKConverse/NkSpecification.md.
			 */
			static bool Affiner(const NkConverseConversation &c, NkIConverseBackend *dorsal,
								NkSpecification &spec, NkString &pourquoi) {
				pourquoi = NkString("");
				if (!dorsal) {
					pourquoi = NkString("aucun dorsal branche");
					return false;
				}
				NkConverseRequest req;
				req.prompt = NkString("Voici un echange sur une interface a concevoir.\n");
				req.prompt.Append("Reformule-le en EXIGENCES, une par ligne, chacune commencant\n");
				req.prompt.Append("par « - ». Pas d'introduction, pas de conclusion, pas de code.\n\n");
				if (c.sujet.Length() > 0) {
					req.prompt.Append("Sujet : ");
					req.prompt.Append(c.sujet);
					req.prompt.Append('\n');
				}
				req.prompt.Append("\nEchange :\n");
				c.Transcrire(req.prompt);

				NkConverseReply rep;
				if (!dorsal->Complete(req, rep) || rep.text.Length() == 0) {
					pourquoi = rep.error.Length() > 0 ? rep.error
													  : NkString("le dorsal n'a rien rendu");
					return false;
				}
				nkentseu::NkVector<NkString> lues;
				LireExigences(rep.text.Data(), lues);
				if (lues.Size() == 0) {
					pourquoi = NkString("aucune exigence lisible dans la reponse "
										"(attendu : des lignes commencant par « - »)");
					return false;
				}
				spec.exigences = lues;
				return true;
			}

			/**
			 * @brief Relève les lignes qui commencent par « - », « * » ou un nombre suivi de « . » ou « ) ».
			 * @param texte le texte à lire.
			 * @param out vidé, puis reçoit le contenu de chaque ligne retenue.
			 */
			static void LireExigences(const char *texte, nkentseu::NkVector<NkString> &out) {
				out.Clear();
				const char *l = texte;
				while (l && *l) {
					const char *p = l;
					while (*p == ' ' || *p == '\t')
						++p;
					const char *contenu = nullptr;
					if (*p == '-' || *p == '*') {
						contenu = p + 1;
					} else if (*p >= '0' && *p <= '9') {
						const char *q = p;
						while (*q >= '0' && *q <= '9')
							++q;
						if (*q == '.' || *q == ')')
							contenu = q + 1;
					}
					if (contenu) {
						while (*contenu == ' ' || *contenu == '\t')
							++contenu;
						const char *fin = contenu;
						while (*fin && *fin != '\n' && *fin != '\r')
							++fin;
						if (fin > contenu) {
							NkString e;
							e.Append(contenu, (NkString::SizeType)(fin - contenu));
							out.PushBack(e);
						}
					}
					while (*l && *l != '\n')
						++l;
					if (*l)
						++l;
				}
			}

			// ── ECRIRE ET RELIRE ────────────────────────────────────────────
			/**
			 * @brief Écrit la spécification au format « nkuispec 1 » (exigences et tours échappés sur une ligne).
			 * @param out reçoit le texte du fichier (son contenu précédent est remplacé).
			 */
			void Ecrire(NkString &out) const {
				out = NkString("nkuispec 1\n");
				out.Append("nom = ");
				out.Append(nom);
				out.Append("\ntitre = ");
				out.Append(titre);
				out.Append('\n');
				for (nkentseu::uint32 i = 0; i < (nkentseu::uint32)exigences.Size(); ++i) {
					out.Append("exigence = ");
					NkEchapper(exigences[i], out);
					out.Append('\n');
				}
				for (nkentseu::uint32 i = 0; i < (nkentseu::uint32)tours.Size(); ++i) {
					out.Append("tour ");
					out.Append(NkQuiNom(tours[i].qui));
					out.Append(" = ");
					NkEchapper(tours[i].texte, out);
					out.Append('\n');
				}
			}

			/**
			 * @brief Relit un texte au format « nkuispec 1 » ; la spécification est d'abord remise à vide.
			 * @param texte le texte du fichier.
			 * @return true si l'en-tête « nkuispec 1 » a été trouvé ; false pour un autre fichier ou un texte nul.
			 */
			bool Lire(const char *texte) {
				*this = NkSpecification();
				if (!texte)
					return false;
				const char *l = texte;
				bool enTete = false;
				while (*l) {
					const char *fin = l;
					while (*fin && *fin != '\n' && *fin != '\r')
						++fin;
					NkString ligne;
					ligne.Append(l, (NkString::SizeType)(fin - l));
					const char *s = ligne.Data() ? ligne.Data() : "";
					if (!enTete) {
						if (!Commence(s, "nkuispec"))
							return false; // pas notre fichier : on ne devine pas
						enTete = true;
					} else if (Commence(s, "nom = ")) {
						nom = NkString(s + 6);
					} else if (Commence(s, "titre = ")) {
						titre = NkString(s + 8);
					} else if (Commence(s, "exigence = ")) {
						NkString e;
						NkDesechapper(s + 11, e);
						exigences.PushBack(e);
					} else if (Commence(s, "tour moi = ") || Commence(s, "tour ia = ")) {
						NkConverseTour t;
						const bool moi = s[5] == 'm';
						t.qui = moi ? NkQui::Moi : NkQui::IA;
						NkDesechapper(s + (moi ? 11 : 10), t.texte);
						tours.PushBack(t);
					}
					l = fin;
					while (*l == '\n' || *l == '\r')
						++l;
				}
				return enTete;
			}

			/**
			 * @brief Le texte envoyé au générateur : le titre et la liste des exigences, sans la transcription.
			 * @param out reçoit le texte ; vide si la spécification est vide.
			 */
			void PourLeGenerateur(NkString &out) const {
				out = NkString("");
				if (Vide())
					return;
				out.Append("Specification « ");
				out.Append(titre.Length() > 0 ? titre : nom);
				out.Append(" » — l'interface doit respecter :\n");
				for (nkentseu::uint32 i = 0; i < (nkentseu::uint32)exigences.Size(); ++i) {
					out.Append("- ");
					out.Append(exigences[i]);
					out.Append('\n');
				}
			}

			/**
			 * @brief Dit si une chaîne commence par un préfixe.
			 * @param s la chaîne (peut être nulle).
			 * @param prefixe le préfixe (peut être nul).
			 * @return true si s commence par prefixe ; false si l'un des deux est nul.
			 */
			static bool Commence(const char *s, const char *prefixe) {
				if (!s || !prefixe)
					return false;
				while (*prefixe)
					if (*s++ != *prefixe++)
						return false;
				return true;
			}
	};

} // namespace nkentseu::converse
