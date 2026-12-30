#pragma once

#ifndef __NKENTSEU_NKCONVERSE_NKCONVERSESPEECH_H__
#define __NKENTSEU_NKCONVERSE_NKCONVERSESPEECH_H__
// -----------------------------------------------------------------------------
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// @File    Kernel/System/NKConverse/src/NKConverse/NkConverseSpeech.h
// @Brief   LA VOIX D'EMPRUNT : un texte part vers un service LOCAL de synthèse (127.0.0.1), un WAV revient.
// @License Proprietary - All Rights Reserved (see LICENSE)
//
// (26/12/2026) Chantier « parler à nos agents à la voix », lot 2 (VOIX_POUR_NOS_AGENTS.md) : la réponse ÉCRITE de
// l'agent redevient parole en local. Aucun modèle de langue ici : le texte part tel que l'agent l'a écrit.
//
// LE SERVICE : tout programme qui parle le protocole « audio/speech » compatible OpenAI, servi en LOCAL :
//   GET  /health            {"status":"ok"} quand la voix est chargée
//   POST /v1/audio/speech   {"model","input","voice","response_format":"wav","speed","language"} -> le WAV
//                           (400 et {"error":{"message":"..."}} sinon)
// Port 11490 par défaut (oreilles : 11489, NKIa servir : 11488). Ce module n'embarque AUCUNE voix : le jour où la
// nôtre existe (NKTTSTrain, TAIM), elle prend ce protocole et rien ne change chez les applications.
//
// LES RÉGLAGES (l'environnement d'abord, puis `<magasin de l'utilisateur>/reglages.txt`, hors du dépôt) :
//   NK_SPEECH_URL          | voix.adresse          l'adresse (http://127.0.0.1:11490 par défaut)
//   NK_SPEECH_COMMAND      | voix.commande         la ligne qui lance le service sur le PROCESSEUR
//   NK_SPEECH_COMMAND_CARD | voix.commande.carte   la ligne qui le lance sur la CARTE ; NK_SPEECH_CARD_MB |
//   voix.carte.mo NK_SPEECH_VOICE        | voix.voix             la voix par défaut (le service choisit sinon)
//   NK_SPEECH_REMOTE       | voix.distant          1 : une autre machine est permise (sinon : refusée, nommée)
//   Le lancement, la carte et son repli : NkConverseLocalService.h (le même chemin que les oreilles).
//
// LE WAV REVENU est vérifié (NkWavInspect) : une réponse qui n'en est pas un rend une erreur NOMMÉE, jamais un son.
//
// Contre-épreuves (NK_SPEECH_MUTATION) : champ-texte (le texte part sous la clé « text » au lieu de « input »),
// sans-verification (la réponse n'est pas vérifiée), distant-ouvert, repli-ignore, repli-mort ; chacune doit faire
// rougir tests/test_transcription.cpp ou le banc de mesure.
// -----------------------------------------------------------------------------

// NkConverseTransport.h D'ABORD : il tire NkConverse.h, qui tient l'ordre winsock2.h puis windows.h pour tout le
// module.
#include "NKConverse/NkConverseTransport.h"
#include "NKConverse/NkConverseJson.h"
#include "NKConverse/NkConverseLocalService.h"
#include "NKConverse/NkConverseTranscription.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKFileSystem/NkFile.h"
#include "NKTime/NkChrono.h"

namespace nkentseu::converse {

	/// Le port de notre voix (oreilles : 11489).
	constexpr uint16 NK_SPEECH_PORT = 11490u;

	struct NkSpeechRequest {
			NkString text;	   ///< ce que l'agent a écrit, tel quel
			NkString voice;	   ///< vide : la voix réglée, sinon celle du service
			NkString language; ///< fr, en... ; vide : le service la déduit de la voix
			float32 speed = 1.0f;
			uint32 timeoutMs = 300000u;
	};

	struct NkSpeechResult {
			bool ok = false;
			NkVector<uint8> wav;		  ///< le WAV ENTIER, tel que le service l'a rendu
			NkWavInfo info;				  ///< son en-tête lu (durée, fréquence)
			uint32 status = 0u;			  ///< le statut HTTP ; 0 = personne n'a répondu
			NkString error;				  ///< ce qui a manqué, NOMMÉ ; vide quand `ok`
			float64 elapsedSeconds = 0.0; ///< l'aller-retour entier, vu du client
			/// (26/12/2026 soir) QUI a parlé, tel que le service le dit (en-têtes X-Voix et X-Moteur) : « nina » et
			/// « libra » pour le français sur la carte, « ff_siwis » et « kokoro » au repli. Vide : le service ne l'a
			/// pas dit.
			NkString voice;
			NkString engine;
	};

	namespace speechdetail {
		/// Deux noms d'en-tête égaux sans tenir compte de la casse (ASCII).
		inline bool SameHeader(const NkString &a, const char *b) {
			NkString::SizeType i = 0;
			for (; i < a.Length() && b[i]; ++i) {
				char x = a[i], y = b[i];
				if (x >= 'A' && x <= 'Z')
					x = static_cast<char>(x - 'A' + 'a');
				if (y >= 'A' && y <= 'Z')
					y = static_cast<char>(y - 'A' + 'a');
				if (x != y)
					return false;
			}
			return i == a.Length() && !b[i];
		}
	} // namespace speechdetail

	/// LE CLIENT DE LA VOIX : le texte part, le WAV revient, vérifié. Un objet par application suffit.
	class NkSpeechClient {
		public:
			NkSpeechClient() : mService(Names()) {
				using localservicedetail::Setting;
				const NkString a = Setting("NK_SPEECH_URL", "voix.adresse");
				mService.SetAddress(a.Empty() ? DefaultAddress() : a);
				mService.SetLaunchCommand(Setting("NK_SPEECH_COMMAND", "voix.commande"));
				const NkString mb = Setting("NK_SPEECH_CARD_MB", "voix.carte.mo");
				mService.SetCardCommand(Setting("NK_SPEECH_COMMAND_CARD", "voix.commande.carte"),
										mb.Empty() ? 1000u : localservicedetail::Digits(mb));
				mService.AllowRemote(localservicedetail::Yes(Setting("NK_SPEECH_REMOTE", "voix.distant")));
				mVoice = Setting("NK_SPEECH_VOICE", "voix.voix");
			}

			static NkLocalServiceNames Names() {
				NkLocalServiceNames n;
				n.what = "le service de voix";
				n.commandEnv = "NK_SPEECH_COMMAND";
				n.commandKey = "voix.commande";
				n.remoteEnv = "NK_SPEECH_REMOTE";
				n.remoteKey = "voix.distant";
				n.mutationEnv = "NK_SPEECH_MUTATION";
				n.declarationName = "service-voix";
				return n;
			}

			void SetCardSharing(const NkString &dir, uint32 reserveMb = 600u) {
				mService.SetCardSharing(dir, NkString(Names().declarationName), reserveMb);
			}

			void SetCardMargin(uint32 marginMb) {
				mService.SetCardMargin(marginMb);
			}

			bool StopLaunchedService(uint32 waitMs = 10000u) {
				return mService.StopLaunchedService(waitMs);
			}

			static NkString DefaultAddress() {
				return NkString::Format("http://127.0.0.1:%u", static_cast<unsigned>(NK_SPEECH_PORT));
			}

			void SetAddress(const NkString &url) {
				mService.SetAddress(url);
			}

			const NkString &Address() const {
				return mService.Address();
			}

			void SetLaunchCommand(const NkString &command) {
				mService.SetLaunchCommand(command);
			}

			void SetCardCommand(const NkString &command, uint32 needMb) {
				mService.SetCardCommand(command, needMb);
			}

			void AllowRemote(bool yes) {
				mService.AllowRemote(yes);
			}

			void SetDefaultVoice(const NkString &voice) {
				mVoice = voice;
			}

			uint32 LaunchedProcessId() const {
				return mService.LaunchedProcessId();
			}

			bool LaunchedOnCard() const {
				return mService.LaunchedOnCard();
			}

			const NkString &LaunchNote() const {
				return mService.LaunchNote();
			}

			void SetServiceLog(const NkString &path) {
				mService.SetServiceLog(path);
			}

			NkString ServiceLogPath() const {
				return mService.ServiceLogPath();
			}

			bool IsReady(NkString *error = nullptr, uint32 *status = nullptr) const {
				return mService.IsReady(error, status);
			}

			bool EnsureRunning(NkString &error, uint32 waitMs = 120000u) {
				return mService.EnsureRunning(error, waitMs);
			}

			/// Fait dire `rq.text`. `out.ok` : un WAV vérifié est revenu. Rien ne part si le texte est vide ou si
			/// l'adresse n'est pas locale.
			bool Synthesize(const NkSpeechRequest &rq, NkSpeechResult &out) const {
				out = NkSpeechResult();
				NkChrono clock;
				if (!mService.AddressAllowed(out.error))
					return false;
				if (storedetail::Trim(rq.text).Empty()) {
					out.error = NkString("texte vide : rien à dire");
					return false;
				}
				NkString body("{\"model\":\"kokoro\",\"");
				body.Append(mService.Mutation("champ-texte") ? "text" : "input");
				body.Append("\":");
				NkJsonString(rq.text, body);
				const NkString voice = rq.voice.Empty() ? mVoice : rq.voice;
				if (!voice.Empty()) {
					body.Append(",\"voice\":");
					NkJsonString(voice, body);
				}
				if (!rq.language.Empty()) {
					body.Append(",\"language\":");
					NkJsonString(rq.language, body);
				}
				body.Append(
					NkString::Format(",\"response_format\":\"wav\",\"speed\":%.2f}", static_cast<double>(rq.speed)));

				NkAIHttpRequest http;
				http.post = true;
				http.url = mService.Address() + "/v1/audio/speech";
				http.body = body; // Content-Type: application/json, posé par le transport
				http.timeoutMs = rq.timeoutMs;
				NkAIHttpResult res;
				(void)NkAIHttp(http, res);
				out.status = res.status;
				out.elapsedSeconds = clock.Elapsed().ToSeconds();
				if (res.status == 0u) {
					out.error = NkString("le service de voix ne répond pas sur ") + mService.Address() +
								(res.error.Empty() ? NkString() : NkString(" : ") + res.error);
					return false;
				}
				if (res.status != 200u) {
					NkJsonDoc doc;
					NkString said;
					if (doc.Read(res.body)) {
						said = doc.TextOf(doc.Root(), "error.message");
						if (said.Empty())
							said = doc.TextOf(doc.Root(), "error");
					}
					out.error =
						NkString::Format("le service de voix a refusé (%u) : ", static_cast<unsigned>(res.status)) +
						(said.Empty() ? res.body.SubStr(0, 200) : said);
					return false;
				}
				const uint8 *bytes = reinterpret_cast<const uint8 *>(res.body.CStr());
				const usize n = static_cast<usize>(res.body.Length());
				NkString why;
				if (!NkWavInspect(bytes, n, out.info, why) && !mService.Mutation("sans-verification")) {
					out.error = NkString("la réponse du service de voix n'est pas un WAV : ") + why;
					return false;
				}
				out.wav.Reserve(n);
				for (usize i = 0; i < n; ++i)
					out.wav.PushBack(bytes[i]);
				// Qui a parlé : lu dans les en-têtes (contre-épreuve « voix-ignoree » : non lu, le banc doit rougir).
				if (!mService.Mutation("voix-ignoree"))
					for (usize i = 0; i < res.responseHeaders.Size(); ++i) {
						if (speechdetail::SameHeader(res.responseHeaders[i].key, "x-voix"))
							out.voice = res.responseHeaders[i].value;
						else if (speechdetail::SameHeader(res.responseHeaders[i].key, "x-moteur"))
							out.engine = res.responseHeaders[i].value;
					}
				out.ok = true;
				return true;
			}

			/// Fait dire `rq.text` et écrit le WAV dans `path` (seulement s'il est vérifié).
			bool SynthesizeToFile(const NkSpeechRequest &rq, const char *path, NkSpeechResult &out) const {
				if (!Synthesize(rq, out))
					return false;
				NkVector<nk_uint8> copy;
				copy.Reserve(out.wav.Size());
				for (usize i = 0; i < out.wav.Size(); ++i)
					copy.PushBack(static_cast<nk_uint8>(out.wav[i]));
				if (!path || !*path || !NkFile::WriteAllBytes(path, copy)) {
					out.ok = false;
					out.error = NkString("WAV non écrit : ") + (path ? path : "");
					return false;
				}
				return true;
			}

		private:
			NkLocalService mService;
			NkString mVoice;
	};

} // namespace nkentseu::converse

#endif // __NKENTSEU_NKCONVERSE_NKCONVERSESPEECH_H__
