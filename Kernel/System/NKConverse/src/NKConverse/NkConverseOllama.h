#pragma once

#ifndef __NKENTSEU_NKCONVERSE_NKCONVERSEOLLAMA_H__
#define __NKENTSEU_NKCONVERSE_NKCONVERSEOLLAMA_H__
// -----------------------------------------------------------------------------
// @File    NkConverseOllama.h
// @Brief   LE DORSAL OLLAMA -- un service HTTP local qui tient le modele.
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// @Author  TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// @License Proprietary - All Rights Reserved (see LICENSE)
//
// =============================================================================
//  POURQUOI CE DORSAL EXISTE, ET CE QU'IL LEVE
// =============================================================================
//  Le depot portait une dette nommee : « aucune MESURE de modele n'est possible
//  sur cette machine tant que NKDesignLLM exige un GPU ». Ollama expose un
//  service HTTP local, decide LUI-MEME de la repartition carte/processeur, et
//  decharge le modele apres un delai d'inactivite. Le chemin processeur n'a donc
//  plus a etre ecrit ici : il existe, il est juste chez quelqu'un d'autre.
//
//  ⚠️ LE NOM DU MODELE EST UN REGLAGE, JAMAIS UNE CONSTANTE. Le cap est
//     explicite : le modele est un reglage, l'OUTILLAGE est le produit. Un nom
//     grave dans ce fichier en ferait un dorsal-a-un-modele, et il faudrait
//     recompiler pour en essayer un autre.
//
//  ⚠️ TROIS REFUS NOMMES, ET AUCUN REPLI MUET. Un dorsal qui rend une reponse
//     vide en annoncant un succes fait passer un modele ABSENT pour un modele
//     SILENCIEUX -- et on cherche alors le defaut dans l'invite pendant des
//     heures. Les trois cas sont distingues parce qu'ils se reparent a trois
//     endroits differents :
//       (1) le SERVICE ne repond pas     -> on nomme l'hote et le port
//       (2) le MODELE n'est pas la       -> on nomme le modele et le code HTTP
//       (3) la reponse est VIDE          -> ce n'est PAS un succes
//
//  ⚠️ IL INCLUT CE QU'IL UTILISE -- regle 2 du module. La faute inverse a coute
//     20 erreurs a NKPA : un en-tete comptait sur ses consommateurs pour tirer
//     sa dependance, et ca marchait PAR CHANCE chez les deux qu'il avait.
// =============================================================================

/**
 * @file NkConverseOllama.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le dorsal Ollama : un service HTTP local qui tient le modèle (le seul dorsal qui dépend de NKNetwork).
 * @ingroup ConverseModule
 */

#include "NKConverse/NkConverse.h"
#include "NKNetwork/HTTP/NkHTTPClient.h"

#include <cstdio>

namespace nkentseu::converse {

	/**
	 * @class NkConverseBackendOllama
	 * @brief Dorsal Ollama : il envoie l'invite à un service Ollama local par HTTP (NKNetwork) et lit sa réponse.
	 * L'hôte et le modèle sont des réglages ; le délai vient de NK_OLLAMA_DELAI (300 s par défaut, car le premier
	 * appel charge le modèle depuis le disque).
	 * @ingroup ConverseModule
	 */
	class NkConverseBackendOllama final : public NkIConverseBackend {
		public:
			/** @brief L'hôte du service. UN RÉGLAGE : un autre poste, un autre port. */
			NkString host = NkString("http://127.0.0.1:11434");
			/** @brief Le modèle. UN RÉGLAGE (voir l'en-tête), jamais une constante. */
			NkString model = NkString("qwen2.5:7b-instruct");
			/**
			 * @brief Le délai d'un appel, en millisecondes : NK_OLLAMA_DELAI (lu ici seulement), 300 s par défaut,
			 *        car le premier appel charge le modèle depuis le disque.
			 * @note Explication longue : Docs/reference/fr/NKConverse/NkConverseBackendOllama.md.
			 */
			nkentseu::uint32 timeoutMs = ReadTimeoutSetting();

			/**
			 * @fn ReadTimeoutSetting
			 * @brief Lit le délai d'appel dans NK_OLLAMA_DELAI, en millisecondes.
			 * @return la valeur lue ; 300000 si la variable est absente, vide, nulle ou contient autre chose que des
			 *         chiffres.
			 */
			static nkentseu::uint32 ReadTimeoutSetting() {
				const char *v = std::getenv("NK_OLLAMA_DELAI");
				if (!v || !*v)
					return 300000u;
				// Pas `atoi` : on veut distinguer « absent » de « zero », et un
				// zero rendrait toute requete impossible sans le dire.
				nkentseu::uint32 n = 0u;
				for (const char *p = v; *p; ++p) {
					if (*p < '0' || *p > '9')
						return 300000u;
					n = n * 10u + (nkentseu::uint32)(*p - '0');
				}
				return n > 0u ? n : 300000u;
			}

			/**
			 * @brief La température : -1 ne pose rien (le modèle garde son réglage) ; 0 rend la génération
			 *        reproductible, le réglage des bancs.
			 * @note Explication longue : Docs/reference/fr/NKConverse/NkConverseBackendOllama.md.
			 */
			float32 temperature = -1.f;
			/**
			 * @brief LE BUDGET DE RÉPONSE (`options.num_predict`), posé par l'EFFORT du panneau IA. -1 =
			 *        aucun plafond écrit : le service garde le sien.
			 */
			nkentseu::int32 numPredict = -1;
			/**
			 * @brief Le raisonnement à voix haute (champ « think » d'Ollama) : -1 non écrit, 0 false, 1 true ;
			 *        seulement pour un modèle qui annonce la capacité « thinking ».
			 * @note Explication longue : Docs/reference/fr/NKConverse/NkConverseBackendOllama.md.
			 */
			nkentseu::int32 think = -1;
			/**
			 * @brief LES IMAGES de la requête, en base64 (champ `images` d'Ollama) : seul un modèle qui annonce
			 *        la capacité « vision » les lit.
			 */
			nkentseu::NkVector<NkString> images;
			/**
			 * @brief Publiés pour que l'appelant puisse les IMPRIMER : un temps de réponse sans sa condition ne vaut
			 *        rien.
			 */
			mutable nkentseu::uint32 lastCode = 0u;
			nkentseu::uint64 lastMs = 0u;
			/**
			 * @brief Le corps exact de la dernière requête : la preuve compare les octets envoyés, pas l'état du
			 *        panneau.
			 * @note Explication longue : Docs/reference/fr/NKConverse/NkConverseBackendOllama.md.
			 */
			NkString lastBody;
			/**
			 * @brief Ce que le service a MESURÉ du dernier tour (champs de /api/generate) : la fenêtre
			 *        « Utilisation » les montre, rien n'est estimé.
			 */
			nkentseu::uint64 lastTokens = 0u; ///< eval_count
			nkentseu::uint64 lastGenNs = 0u;  ///< eval_duration
			nkentseu::uint64 lastLoadNs = 0u; ///< load_duration (0 = deja en memoire)
			/** @brief Le raisonnement rendu à part quand `think` est vrai (champ `thinking`). */
			NkString lastReasoning;

			/**
			 * @fn BodyFor
			 * @brief Le corps JSON que Complete enverrait pour cette invite, bâti par la même fonction.
			 * Sert aux bancs à vérifier la requête sans appeler le service.
			 * @param prompt l'invite complète.
			 * @param out reçoit le corps JSON.
			 */
			void BodyFor(const NkString &prompt, NkString &out) const {
				BuildBody(prompt, out);
			}

			bool Complete(const NkConverseRequest &req, NkConverseReply &out) override {
				out.success = false;
				out.text = NkString("");
				out.error = NkString("");
				lastCode = 0u;
				lastMs = 0u;
				lastTokens = lastGenNs = lastLoadNs = 0u;
				lastReasoning = NkString();
				if (model.Length() == 0) {
					out.error = NkString("REFUS : aucun modele nomme (le modele est un reglage, pas un defaut)");
					return false;
				}
				// L'invite COMPLETE, assemblee par la MEME fonction que les deux
				// autres dorsaux. Deux assemblages auraient diverge au premier
				// champ ajoute a `NkConverseRequest`, et une reponse rejouee a la
				// main n'aurait plus correspondu a celle du service.
				NkString full;
				NkConverseBackendProcess::WriteRequest(req, full);
				mLastPrompt = full; // les octets envoyes, seule verite

				NkString body;
				BuildBody(full, body);
				lastBody = body;

				nkentseu::net::NkHTTPClient http;
				nkentseu::net::NkHTTPClient::Config cfg;
				cfg.defaultTimeoutMs = timeoutMs;
				http.Configure(cfg);

				NkString url = host;
				url.Append("/api/generate");
				const nkentseu::net::NkHTTPResponse r = http.Post(url.Data(), body.Data());
				lastCode = r.statusCode;
				lastMs = (nkentseu::uint64)r.timeMs;

				// (1) LE SERVICE NE REPOND PAS. `statusCode == 0` est, d'apres
				//     l'en-tete de `NkHTTPResponse`, « aucune reponse recue
				//     (erreur reseau) » -- a distinguer d'un code HTTP d'erreur,
				//     qui prouve au contraire que quelqu'un a repondu.
				if (r.statusCode == 0u) {
					// 🔴 DEUX SILENCES QUI N'ONT RIEN A VOIR, ET ON LES CONFONDAIT.
					//    « personne n'ecoute » et « NOUS avons cesse d'attendre »
					//    portaient le meme message -- « le service ne repond pas
					//    (le service est-il lance ?) ». Le second est FAUX : le
					//    service tourne, c'est notre plafond qui a tranche.
					//    Mesure du 20/09 : 8 depassements sur 9 rendent en 10 a 48 s
					//    quand on rejoue. *Le plafond est une decision de notre
					//    part, pas un fait sur le modele.*
					const bool cap =
						r.error.Find("timeout", 0) != NkString::npos || r.error.Find("Timeout", 0) != NkString::npos;
					if (cap) {
						// ⚠️ LE GESTE QUI REPARE EN TETE. Un message se tronque a
						//    l'affichage, et ce qui survit doit etre ce qu'on peut
						//    FAIRE -- pas la plainte. Lecon payee par le modeleur
						//    ce matin.
						// ⚠️ « 1 secondes » : un message d'erreur qui ecorche la
						//    langue se lit comme un message qu'on n'a pas relu.
						//    Sous 10 s on donne une decimale, sinon l'entier, et
						//    l'accord suit.
						char duration[40];
						if (timeoutMs < 10000u)
							snprintf(duration, sizeof(duration), "%.1f seconde%s", (double)timeoutMs / 1000.0,
									 timeoutMs >= 2000u ? "s" : "");
						else
							snprintf(duration, sizeof(duration), "%u secondes", (unsigned)(timeoutMs / 1000u));
						char b[256];
						snprintf(b, sizeof(b),
								 "Reessayez : pas de reponse en %s. C'est NOTRE plafond "
								 "d'attente, pas une panne du modele -- il repond souvent au "
								 "second essai. (reglable par NK_OLLAMA_DELAI, en millisecondes)",
								 duration);
						out.error = NkString(b);
						return false;
					}
					out.error = NkString("Verifiez que le service de modeles est lance : "
										 "personne ne repond a ");
					out.error.Append(url);
					if (r.error.Length() > 0) {
						out.error.Append(" -- ");
						out.error.Append(r.error);
					}
					return false;
				}

				// (2) LE MODELE N'EST PAS INSTALLE. On NOMME le modele : « erreur
				//     404 » seul enverrait chercher un defaut de reseau.
				if (r.statusCode != 200u) {
					char b[96];
					snprintf(b, sizeof(b), "REFUS : le service rend %u pour le modele ", (unsigned)r.statusCode);
					out.error = NkString(b);
					out.error.Append(model);
					out.error.Append(" -- est-il installe ? ");
					AppendBounded(out.error, r.body, 200u);
					return false;
				}

				// ⚠️ LE MOTIF DISAIT « champ `response` absent » POUR UN CHAMP
				//    PRESENT. Mesure du 20/09 : le corps affiche a cote du refus
				//    contenait `"response":"nkuidoc 1\ntitre = Jeu..."`. Le champ
				//    etait la ; c'est sa chaine qui n'etait jamais FERMEE, parce que
				//    le client HTTP s'arretait a la fin des en-tetes. *Un message
				//    d'erreur qui nomme un coupable est une hypothese de
				//    l'instrument, pas une mesure* -- et celui-ci accusait le modele
				//    d'un defaut de notre pile reseau. Les trois cas sont desormais
				//    distingues, et aucun ne designe le modele.
				if (!ExtractField(r.body, "response", out.text)) {
					const bool present = r.body.Find("\"response\":", 0) != NkString::npos;
					if (r.body.Length() == 0u) {
						out.error = NkString("REFUS : 200 avec un corps VIDE -- le service a repondu "
											 "sans rien dire (cadrage de la reponse ?)");
					} else if (present) {
						char b[160];
						snprintf(b, sizeof(b),
								 "REFUS : 200, champ `response` PRESENT mais sa chaine n'est jamais "
								 "fermee sur %u octets de corps -- corps TRONQUE, pas modele muet -- ",
								 (unsigned)r.body.Length());
						out.error = NkString(b);
					} else {
						char b[128];
						snprintf(b, sizeof(b), "REFUS : 200, aucun champ `response` dans %u octets de corps -- ",
								 (unsigned)r.body.Length());
						out.error = NkString(b);
					}
					AppendBounded(out.error, r.body, 200u);
					return false;
				}

				// LES MESURES DU SERVICE, et le raisonnement s'il a ete demande
				lastTokens = JsonNumber(r.body, "eval_count");
				lastGenNs = JsonNumber(r.body, "eval_duration");
				lastLoadNs = JsonNumber(r.body, "load_duration");
				if (think == 1)
					(void)ExtractField(r.body, "thinking", lastReasoning);
				// (3) UNE REPONSE VIDE N'EST PAS UN SUCCES. Le depot a deja nomme
				//     cette faute plus haut dans la chaine : « un modele qui repond
				//     "Bien sur ! Voici :" sans liste rendrait une reponse non vide
				//     et une specification VIDE ». Ici on tient le PREMIER maillon.
				if (out.text.Length() == 0) {
					out.error = NkString("REFUS : le modele ");
					out.error.Append(model);
					out.error.Append(" a repondu 200 avec un texte VIDE -- ce n'est pas un succes");
					return false;
				}
				out.success = true;
				return true;
			}

			/**
			 * @brief Interroge le service, avec un délai court, au lieu de supposer : un service éteint rend false.
			 * @note Explication longue : Docs/reference/fr/NKConverse/NkConverseBackendOllama.md.
			 */
			bool IsAvailable() const override {
				nkentseu::net::NkHTTPClient http;
				nkentseu::net::NkHTTPClient::Config cfg;
				cfg.defaultTimeoutMs = 3000u;
				http.Configure(cfg);
				NkString url = host;
				url.Append("/api/tags");
				const nkentseu::net::NkHTTPResponse r = http.Get(url.Data());
				lastCode = r.statusCode;
				return r.statusCode == 200u;
			}

			const char *Name() const override {
				return "ollama";
			}

		private:
			static nkentseu::uint64 JsonNumber(const NkString &j, const char *key) {
				NkString pattern("\"");
				pattern.Append(key);
				pattern.Append("\":");
				const NkString::SizeType i = j.Find(pattern.Data(), 0);
				if (i == NkString::npos)
					return 0u;
				nkentseu::uint64 v = 0u;
				for (NkString::SizeType k = i + pattern.Length(); k < j.Length() && j[k] >= '0' && j[k] <= '9'; ++k)
					v = v * 10u + (nkentseu::uint64)(j[k] - '0');
				return v;
			}

			/**
			 * @brief Le corps JSON. `stream=false` : UNE réponse, pas un flux ; le contrat de `NkIConverseBackend`
			 *        est « une invite, une réponse ».
			 */
			void BuildBody(const NkString &prompt, NkString &out) const {
				out = NkString("{\"model\":\"");
				Escape(model, out);
				out.Append("\",\"prompt\":\"");
				Escape(prompt, out);
				out.Append("\"");
				if (images.Size() > 0) {
					out.Append(",\"images\":[");
					for (nkentseu::usize i = 0; i < images.Size(); ++i) {
						if (i)
							out.Append(",");
						out.Append("\"");
						out.Append(images[i]);
						out.Append("\"");
					}
					out.Append("]");
				}
				out.Append(",\"stream\":false");
				// LES PROPRIETES DU PANNEAU AGISSENT ICI, et nulle part ailleurs : le
				// corps est la seule chose que le service lit. Une propriete affichee
				// qui ne changerait pas ces octets serait pire qu'absente.
				if (think >= 0)
					out.Append(think ? ",\"think\":true" : ",\"think\":false");
				if (temperature >= 0.f || numPredict > 0) {
					char t[96];
					if (temperature >= 0.f && numPredict > 0)
						snprintf(t, sizeof(t), ",\"options\":{\"temperature\":%.3f,\"num_predict\":%d}",
								 (double)temperature, (int)numPredict);
					else if (temperature >= 0.f)
						snprintf(t, sizeof(t), ",\"options\":{\"temperature\":%.3f}", (double)temperature);
					else
						snprintf(t, sizeof(t), ",\"options\":{\"num_predict\":%d}", (int)numPredict);
					out.Append(t);
				}
				out.Append("}");
			}

			/**
			 * @brief Échappe un texte pour une chaîne JSON ; indispensable, car l'invite contient guillemets et sauts
			 *        de ligne.
			 * @note Explication longue : Docs/reference/fr/NKConverse/NkConverseBackendOllama.md.
			 */
			static void Escape(const NkString &in, NkString &out) {
				char b[8];
				for (NkString::SizeType i = 0; i < in.Length(); ++i) {
					const char c = in.Data()[i];
					if (c == '"') {
						out.Append("\\\"");
					} else if (c == '\\') {
						out.Append("\\\\");
					} else if (c == '\n') {
						out.Append("\\n");
					} else if (c == '\r') {
						out.Append("\\r");
					} else if (c == '\t') {
						out.Append("\\t");
					} else if ((unsigned char)c < 0x20u) {
						snprintf(b, sizeof(b), "\\u%04X", (unsigned)(unsigned char)c);
						out.Append(b);
					} else {
						const char two[2] = {c, '\0'};
						out.Append(two);
					}
				}
			}

			/**
			 * @brief Lit un champ texte d'un objet JSON plat, en le déséchappant ; rend false dès qu'il ne le trouve
			 *        pas.
			 * @note Ce n'est pas un analyseur JSON général, et c'est voulu (voir NkJsonDoc pour un analyseur
			 *       complet).
			 * @note Explication longue : Docs/reference/fr/NKConverse/NkConverseBackendOllama.md.
			 */
			static bool ExtractField(const NkString &json, const char *key, NkString &out) {
				out = NkString("");
				NkString pattern = NkString("\"");
				pattern.Append(key);
				pattern.Append("\":");
				NkString::SizeType i = json.Find(pattern.Data(), 0);
				if (i == NkString::npos)
					return false;
				i += pattern.Length();
				while (i < json.Length() && (json.Data()[i] == ' ' || json.Data()[i] == '\t'))
					++i;
				if (i >= json.Length() || json.Data()[i] != '"')
					return false;
				++i;
				for (; i < json.Length(); ++i) {
					const char c = json.Data()[i];
					if (c == '"')
						return true; // chaine fermee : ce qu'on a lu est le champ
					if (c != '\\') {
						const char two[2] = {c, '\0'};
						out.Append(two);
						continue;
					}
					++i;
					if (i >= json.Length())
						return false;
					const char e = json.Data()[i];
					if (e == 'n') {
						out.Append("\n");
					} else if (e == 't') {
						out.Append("\t");
					} else if (e == 'r') {
						out.Append("\r");
					} else if (e == 'u') {
						// ⚠️ ON SAUTE LES QUATRE CHIFFRES, ET ON LE DIT. Decoder
						//    l'UTF-16 echappe demanderait de gerer les paires de
						//    substitution ; le service rend de l'UTF-8 brut pour
						//    tout le reste, et nos documents sont en ASCII + UTF-8
						//    direct. Le jour ou un modele echappera ses accents,
						//    c'est ICI qu'il faudra regarder.
						i += 4u;
					} else {
						const char two[2] = {e, '\0'};
						out.Append(two);
					}
				}
				return false; // chaine jamais fermee : on refuse, on n'invente pas
			}

			/**
			 * @brief Ajoute au plus `max` caracteres : un corps d'erreur de 40 ko dans un message de refus rend le
			 *        refus illisible, donc inutile.
			 */
			static void AppendBounded(NkString &dst, const NkString &src, nkentseu::uint32 max) {
				for (NkString::SizeType i = 0; i < src.Length() && i < (NkString::SizeType)max; ++i) {
					const char two[2] = {src.Data()[i], '\0'};
					dst.Append(two);
				}
			}
	};

} // namespace nkentseu::converse

#endif // __NKENTSEU_NKCONVERSE_NKCONVERSEOLLAMA_H__
