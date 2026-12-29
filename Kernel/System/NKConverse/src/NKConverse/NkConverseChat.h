#pragma once

#ifndef __NKENTSEU_NKCONVERSE_NKCONVERSECHAT_H__
#define __NKENTSEU_NKCONVERSE_NKCONVERSECHAT_H__
// -----------------------------------------------------------------------------
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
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
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief La conversation libre (tours, invite, transcription) et le document de spécification « nkuispec 1 ».
 * @ingroup ConverseModule
 */

#include "NKConverse/NkConverse.h"

namespace nkentseu::converse {

	// ── UN TOUR DE PAROLE ───────────────────────────────────────────────────
	/**
	 * @enum NkSpeaker
	 * @brief Qui parle dans un tour : l'humain (Moi) ou le dorsal (IA).
	 * @ingroup ConverseModule
	 */
	enum class NkSpeaker : nkentseu::uint8 {
		NK_Speaker_Me = 0, ///< l'humain
		NK_Speaker_AI,	   ///< le dorsal, quel qu'il soit
		NK_Speaker_Count
	};

	/**
	 * @fn NkSpeakerName
	 * @brief Le mot qui écrit l'orateur dans les fichiers : « moi » ou « ia ».
	 * @param q l'orateur.
	 * @return « moi » pour Moi, « ia » sinon.
	 */
	inline const char *NkSpeakerName(NkSpeaker q) {
		return q == NkSpeaker::NK_Speaker_Me ? "moi" : "ia";
	}

	/**
	 * @fn NkSpeakerParse
	 * @brief Relit un orateur écrit par NkSpeakerName.
	 * @param s le mot lu (peut être nul).
	 * @return IA si le texte commence par « ia », Moi sinon.
	 */
	inline NkSpeaker NkSpeakerParse(const char *s) {
		return (s && s[0] == 'i' && s[1] == 'a') ? NkSpeaker::NK_Speaker_AI : NkSpeaker::NK_Speaker_Me;
	}

	/**
	 * @struct NkConverseTurn
	 * @brief Un tour de parole : qui parle et ce qu'il dit.
	 * @ingroup ConverseModule
	 */
	struct NkConverseTurn {
			NkSpeaker speaker = NkSpeaker::NK_Speaker_Me;
			NkString text;
	};

	// ── L'ECHAPPEMENT DES SAUTS DE LIGNE ────────────────────────────────────
	// Un tour tient sur UNE ligne dans le fichier ; une reponse de modele, non.
	// On echappe donc `\n` en `\n` (deux caracteres) et `\` en `\\`. Le choix
	// est celui du moindre appareil : le format reste lisible a l'oeil et
	// l'aller-retour est EXACT — la sonde le prouve sur un texte qui contient
	// les deux caracteres pieges.
	/**
	 * @fn NkEscape
	 * @brief Écrit un texte sur une seule ligne : « \ » devient « \\ », un saut de ligne devient « \n », un CR seul
	 *        disparaît.
	 * L'aller-retour avec NkUnescape est exact.
	 * @param in le texte d'origine.
	 * @param out reçoit le texte échappé, à la suite de son contenu.
	 */
	inline void NkEscape(const NkString &in, NkString &out) {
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
	 * @fn NkUnescape
	 * @brief Rend le texte d'origine d'une ligne écrite par NkEscape.
	 * @param p la ligne échappée (peut être nulle).
	 * @param out reçoit le texte, à la suite de son contenu.
	 * @note Un antislash final est rendu tel quel.
	 */
	inline void NkUnescape(const char *p, NkString &out) {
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
	 * @class NkConverseConversation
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
			NkString subject;

			/**
			 * @fn Turns
			 * @brief Les tours de la conversation, dans l'ordre.
			 * @return une référence vers la liste des tours.
			 */
			const nkentseu::NkVector<NkConverseTurn> &Turns() const {
				return mTurns;
			}

			/**
			 * @fn Count
			 * @brief Le nombre de tours.
			 * @return le nombre de tours.
			 */
			nkentseu::uint32 Count() const {
				return (nkentseu::uint32)mTurns.Size();
			}

			/**
			 * @fn IsEmpty
			 * @brief Dit si la conversation n'a aucun tour.
			 * @return true si elle est vide.
			 */
			bool IsEmpty() const {
				return mTurns.Size() == 0;
			}

			/**
			 * @fn Clear
			 * @brief Retire tous les tours (le sujet reste).
			 */
			void Clear() {
				mTurns.Clear();
			}

			/**
			 * @fn Add
			 * @brief Pose un tour à la main, sans dorsal : pour rejouer une conversation enregistrée, ou pour un
			 *        banc.
			 * @param speaker l'orateur.
			 * @param text le texte du tour (vide si nul).
			 */
			void Add(NkSpeaker speaker, const char *text) {
				NkConverseTurn t;
				t.speaker = speaker;
				t.text = NkString(text ? text : "");
				mTurns.PushBack(t);
			}

			/**
			 * @fn Send
			 * @brief Envoie un tour humain : l'ajoute, demande au dorsal, puis ajoute sa réponse comme tour IA.
			 * @param backend le dorsal à appeler.
			 * @param text ce que l'humain a tapé.
			 * @param error vidé, puis reçoit la raison d'un échec.
			 * @return false si le texte est vide, s'il n'y a pas de dorsal ou si le dorsal refuse.
			 * @note Sur un refus du dorsal, le tour humain reste et aucun tour IA n'est ajouté : l'utilisateur ne
			 *       perd pas sa phrase.
			 * @note Explication longue : Docs/reference/fr/NKConverse/NkConverseConversation.md.
			 */
			bool Send(NkIConverseBackend *backend, const char *text, NkString &error) {
				error = NkString("");
				if (!text || !*text) {
					error = NkString("rien a envoyer : l'invite est vide");
					return false;
				}
				Add(NkSpeaker::NK_Speaker_Me, text);
				if (!backend) {
					error = NkString("aucun dorsal branche");
					return false;
				}
				NkConverseRequest req;
				BuildPrompt(req.prompt);
				NkConverseReply resp;
				if (!backend->Complete(req, resp) || resp.text.Length() == 0) {
					error = resp.error.Length() > 0 ? resp.error : NkString("le dorsal n'a rien rendu");
					return false;
				}
				Add(NkSpeaker::NK_Speaker_AI, resp.text.Data());
				return true;
			}

			/**
			 * @fn Transcribe
			 * @brief La transcription lisible, une ligne par tour (« moi> ... », « ia> ... »), pour le panneau et la
			 *        spécification.
			 * @param out reçoit la transcription, à la suite de son contenu.
			 */
			void Transcribe(NkString &out) const {
				for (nkentseu::uint32 i = 0; i < (nkentseu::uint32)mTurns.Size(); ++i) {
					out.Append(NkSpeakerName(mTurns[i].speaker));
					out.Append("> ");
					out.Append(mTurns[i].text);
					out.Append('\n');
				}
			}

			/**
			 * @fn BuildPrompt
			 * @brief L'invite de conversation : poser des questions et résumer les besoins, sans produire de
			 *        document.
			 * Publique pour que les bancs puissent la lire.
			 * @param out reçoit l'invite (son contenu précédent est remplacé).
			 * @note Explication longue : Docs/reference/fr/NKConverse/NkConverseConversation.md.
			 */
			void BuildPrompt(NkString &out) const {
				out = NkString("Tu aides a DEFINIR une interface avant de la dessiner.\n");
				out.Append("Tu ne produis AUCUN document, AUCUN code, AUCUNE maquette a ce stade.\n");
				out.Append("Tu poses des questions courtes et tu resumes les besoins, en francais.\n\n");
				if (subject.Length() > 0) {
					out.Append("Sujet : ");
					out.Append(subject);
					out.Append('\n');
				}
				out.Append("\nEchange :\n");
				Transcribe(out);
				out.Append("\nReponds au dernier tour, en francais, en trois phrases au plus.\n");
			}

		private:
			nkentseu::NkVector<NkConverseTurn> mTurns;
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
	 * @struct NkSpecification
	 * @brief Le document de spécification (format « nkuispec 1 ») : un nom, un titre, des exigences et les tours
	 *        d'origine.
	 * Même patron que « nkuidoc 1 » : une ligne d'en-tête, puis des lignes « clé = valeur ».
	 * @ingroup ConverseModule
	 * @note Exemple compilé : Docs/exemples/System/NKConverse/conversation.cpp (tirer, affiner, écrire, relire).
	 */
	struct NkSpecification {
			NkString name;	///< l'identite. VIDE = pas de specification.
			NkString title; ///< lisible, pour l'affichage
			nkentseu::NkVector<NkString> requirements;
			nkentseu::NkVector<NkConverseTurn> turns; ///< la tracabilite : d'ou viennent les exigences

			/**
			 * @fn IsEmpty
			 * @brief Dit si la spécification est vide (pas de nom).
			 * @return true si le nom est vide.
			 */
			bool IsEmpty() const {
				return name.Length() == 0;
			}

			/**
			 * @fn CountRequirements
			 * @brief Le nombre d'exigences.
			 * @return le nombre d'exigences.
			 */
			nkentseu::uint32 CountRequirements() const {
				return (nkentseu::uint32)requirements.Size();
			}

			// ── FABRIQUER, SANS AUCUN MODELE ────────────────────────────────
			/**
			 * @fn FromConversation
			 * @brief Fabrique une spécification sans modèle : chaque tour humain non vide devient une exigence.
			 * Les réponses du dorsal ne deviennent pas des exigences ; elles restent dans les tours, pour la
			 * traçabilité.
			 * @param c la conversation.
			 * @param specName le nom de la spécification (vide si nul).
			 * @param out reçoit la spécification (son contenu précédent est remplacé).
			 */
			static void FromConversation(const NkConverseConversation &c, const char *specName, NkSpecification &out) {
				out = NkSpecification();
				out.name = NkString(specName ? specName : "");
				out.title = c.subject;
				const nkentseu::NkVector<NkConverseTurn> &t = c.Turns();
				for (nkentseu::uint32 i = 0; i < (nkentseu::uint32)t.Size(); ++i) {
					out.turns.PushBack(t[i]);
					if (t[i].speaker == NkSpeaker::NK_Speaker_Me && t[i].text.Length() > 0)
						out.requirements.PushBack(t[i].text);
				}
			}

			// ── AFFINER AVEC UN DORSAL — et n'ecraser QUE si ca reussit ──────
			/**
			 * @fn Refine
			 * @brief Demande au dorsal de reformuler l'échange en exigences, une par ligne.
			 * @param c la conversation.
			 * @param backend le dorsal à appeler.
			 * @param spec reçoit les exigences lues ; elle n'est pas touchée en cas d'échec.
			 * @param why vidé, puis reçoit la raison d'un échec.
			 * @return true seulement si au moins une exigence a été lue dans la réponse.
			 * @note Le critère porte sur ce qu'on a su lire, pas sur une réponse non vide : « Bien sûr ! Voici : »
			 *       sans liste échoue.
			 * @note Explication longue : Docs/reference/fr/NKConverse/NkSpecification.md.
			 */
			static bool Refine(const NkConverseConversation &c, NkIConverseBackend *backend, NkSpecification &spec,
							   NkString &why) {
				why = NkString("");
				if (!backend) {
					why = NkString("aucun dorsal branche");
					return false;
				}
				NkConverseRequest req;
				req.prompt = NkString("Voici un echange sur une interface a concevoir.\n");
				req.prompt.Append("Reformule-le en EXIGENCES, une par ligne, chacune commencant\n");
				req.prompt.Append("par « - ». Pas d'introduction, pas de conclusion, pas de code.\n\n");
				if (c.subject.Length() > 0) {
					req.prompt.Append("Sujet : ");
					req.prompt.Append(c.subject);
					req.prompt.Append('\n');
				}
				req.prompt.Append("\nEchange :\n");
				c.Transcribe(req.prompt);

				NkConverseReply resp;
				if (!backend->Complete(req, resp) || resp.text.Length() == 0) {
					why = resp.error.Length() > 0 ? resp.error : NkString("le dorsal n'a rien rendu");
					return false;
				}
				nkentseu::NkVector<NkString> read;
				ReadRequirements(resp.text.Data(), read);
				if (read.Size() == 0) {
					why = NkString("aucune exigence lisible dans la reponse "
								   "(attendu : des lignes commencant par « - »)");
					return false;
				}
				spec.requirements = read;
				return true;
			}

			/**
			 * @fn ReadRequirements
			 * @brief Relève les lignes qui commencent par « - », « * » ou un nombre suivi de « . » ou « ) ».
			 * @param text le texte à lire.
			 * @param out vidé, puis reçoit le contenu de chaque ligne retenue.
			 */
			static void ReadRequirements(const char *text, nkentseu::NkVector<NkString> &out) {
				out.Clear();
				const char *l = text;
				while (l && *l) {
					const char *p = l;
					while (*p == ' ' || *p == '\t')
						++p;
					const char *content = nullptr;
					if (*p == '-' || *p == '*') {
						content = p + 1;
					} else if (*p >= '0' && *p <= '9') {
						const char *q = p;
						while (*q >= '0' && *q <= '9')
							++q;
						if (*q == '.' || *q == ')')
							content = q + 1;
					}
					if (content) {
						while (*content == ' ' || *content == '\t')
							++content;
						const char *end = content;
						while (*end && *end != '\n' && *end != '\r')
							++end;
						if (end > content) {
							NkString e;
							e.Append(content, (NkString::SizeType)(end - content));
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
			 * @fn Write
			 * @brief Écrit la spécification au format « nkuispec 1 » (exigences et tours échappés sur une ligne).
			 * @param out reçoit le texte du fichier (son contenu précédent est remplacé).
			 */
			void Write(NkString &out) const {
				out = NkString("nkuispec 1\n");
				out.Append("nom = ");
				out.Append(name);
				out.Append("\ntitre = ");
				out.Append(title);
				out.Append('\n');
				for (nkentseu::uint32 i = 0; i < (nkentseu::uint32)requirements.Size(); ++i) {
					out.Append("exigence = ");
					NkEscape(requirements[i], out);
					out.Append('\n');
				}
				for (nkentseu::uint32 i = 0; i < (nkentseu::uint32)turns.Size(); ++i) {
					out.Append("tour ");
					out.Append(NkSpeakerName(turns[i].speaker));
					out.Append(" = ");
					NkEscape(turns[i].text, out);
					out.Append('\n');
				}
			}

			/**
			 * @fn Read
			 * @brief Relit un texte au format « nkuispec 1 » ; la spécification est d'abord remise à vide.
			 * @param text le texte du fichier.
			 * @return true si l'en-tête « nkuispec 1 » a été trouvé ; false pour un autre fichier ou un texte nul.
			 */
			bool Read(const char *text) {
				*this = NkSpecification();
				if (!text)
					return false;
				const char *l = text;
				bool inHeader = false;
				while (*l) {
					const char *end = l;
					while (*end && *end != '\n' && *end != '\r')
						++end;
					NkString line;
					line.Append(l, (NkString::SizeType)(end - l));
					const char *s = line.Data() ? line.Data() : "";
					if (!inHeader) {
						if (!StartsWith(s, "nkuispec"))
							return false; // pas notre fichier : on ne devine pas
						inHeader = true;
					} else if (StartsWith(s, "nom = ")) {
						name = NkString(s + 6);
					} else if (StartsWith(s, "titre = ")) {
						title = NkString(s + 8);
					} else if (StartsWith(s, "exigence = ")) {
						NkString e;
						NkUnescape(s + 11, e);
						requirements.PushBack(e);
					} else if (StartsWith(s, "tour moi = ") || StartsWith(s, "tour ia = ")) {
						NkConverseTurn t;
						const bool me = s[5] == 'm';
						t.speaker = me ? NkSpeaker::NK_Speaker_Me : NkSpeaker::NK_Speaker_AI;
						NkUnescape(s + (me ? 11 : 10), t.text);
						turns.PushBack(t);
					}
					l = end;
					while (*l == '\n' || *l == '\r')
						++l;
				}
				return inHeader;
			}

			/**
			 * @fn ForGenerator
			 * @brief Le texte envoyé au générateur : le titre et la liste des exigences, sans la transcription.
			 * @param out reçoit le texte ; vide si la spécification est vide.
			 */
			void ForGenerator(NkString &out) const {
				out = NkString("");
				if (IsEmpty())
					return;
				out.Append("Specification « ");
				out.Append(title.Length() > 0 ? title : name);
				out.Append(" » — l'interface doit respecter :\n");
				for (nkentseu::uint32 i = 0; i < (nkentseu::uint32)requirements.Size(); ++i) {
					out.Append("- ");
					out.Append(requirements[i]);
					out.Append('\n');
				}
			}

			/**
			 * @fn StartsWith
			 * @brief Dit si une chaîne commence par un préfixe.
			 * @param s la chaîne (peut être nulle).
			 * @param prefix le préfixe (peut être nul).
			 * @return true si s commence par prefixe ; false si l'un des deux est nul.
			 */
			static bool StartsWith(const char *s, const char *prefix) {
				if (!s || !prefix)
					return false;
				while (*prefix)
					if (*s++ != *prefix++)
						return false;
				return true;
			}
	};

} // namespace nkentseu::converse

#endif // __NKENTSEU_NKCONVERSE_NKCONVERSECHAT_H__
