// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
//
// NkWebSocketProtocol.cpp
// =============================================================================
// Description :
//   La RFC 6455, commune au serveur et au client (voir l'en-tête).
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis — Rihen Universe.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

#include "pch.h"
#include "NKNetwork/Transport/NkWebSocketProtocol.h"

#include "NKContainers/String/Encoding/NkBase64.h"
#include "NKContainers/String/Encoding/NkUTF8.h"
#include "NKContainers/String/NkStringHash.h"
#include "NKMemory/NkFunction.h"

namespace nkentseu {
	namespace net {

		namespace {
			using Code = NkWebSocketOpcode;
			using Lu = NkWebSocketReadResult;
			using Fin = NkWebSocketCloseCode;

			/// La charge la plus longue d'une trame de contrôle, RFC 6455 § 5.5.
			constexpr usize kControleMax = 125u;

			bool EstControle(uint8 code) {
				return (code & 0x08u) != 0u;
			}

			bool CodeConnu(uint8 code) {
				return code <= static_cast<uint8>(Code::NK_WebSocketOpcode_Binary) ||
					   (code >= static_cast<uint8>(Code::NK_WebSocketOpcode_Close) && code <= static_cast<uint8>(Code::NK_WebSocketOpcode_Pong));
			}

			/// Les codes qu'un pair a le droit d'écrire dans une trame (1005, 1006 et 1015 ne circulent jamais).
			bool CodeDeFermetureAdmis(uint16 code) {
				return (code >= 1000u && code <= 1003u) || (code >= 1007u && code <= 1011u) || (code >= 3000u && code <= 4999u);
			}

			bool EstEspace(char c) {
				return c == ' ' || c == '\t';
			}
		} // namespace

		void NkWebSocketAppendFrame(NkVector<uint8> &sortie, NkWebSocketOpcode code, const void *donnees, usize taille, const uint8 *masque) {
			uint8 entete[14];
			usize n = 0u;
			entete[n++] = static_cast<uint8>(0x80u | static_cast<uint8>(code));
			const uint8 bitMasque = masque != nullptr ? 0x80u : 0x00u;
			if (taille < 126u) {
				entete[n++] = static_cast<uint8>(bitMasque | taille);
			} else if (taille <= 0xFFFFu) {
				entete[n++] = static_cast<uint8>(bitMasque | 126u);
				entete[n++] = static_cast<uint8>(taille >> 8);
				entete[n++] = static_cast<uint8>(taille & 0xFFu);
			} else {
				entete[n++] = static_cast<uint8>(bitMasque | 127u);
				for (int32 i = 7; i >= 0; --i) {
					entete[n++] = static_cast<uint8>((static_cast<uint64>(taille) >> (i * 8)) & 0xFFu);
				}
			}
			for (usize i = 0u; masque != nullptr && i < 4u; ++i) {
				entete[n++] = masque[i];
			}
			const usize debut = sortie.Size();
			const usize total = debut + n + taille;
			if (total > sortie.Capacity()) {
				// Reserve prend la taille exacte : sans doubler, une longue file se recopierait à chaque trame.
				const usize double_ = sortie.Capacity() * 2u;
				sortie.Reserve(total > double_ ? total : double_);
			}
			sortie.Resize(total);
			uint8 *ou = sortie.Data() + debut;
			memory::NkCopy(ou, entete, n);
			if (taille == 0u) {
				return;
			}
			ou += n;
			const uint8 *octets = static_cast<const uint8 *>(donnees);
			if (masque == nullptr) {
				memory::NkCopy(ou, octets, taille);
				return;
			}
			for (usize i = 0u; i < taille; ++i) {
				ou[i] = static_cast<uint8>(octets[i] ^ masque[i & 3u]);
			}
		}

		void NkWebSocketClosePayload(uint16 code, const NkString &phrase, NkVector<uint8> &sortie) {
			sortie.Clear();
			sortie.PushBack(static_cast<uint8>(code >> 8));
			sortie.PushBack(static_cast<uint8>(code & 0xFFu));
			usize n = phrase.Length();
			if (n > kControleMax - 2u) {
				n = kControleMax - 2u;
				// Un octet 10xxxxxx continue un caractère : on recule jusqu'à son début.
				while (n > 0u && (static_cast<uint8>(phrase[n]) & 0xC0u) == 0x80u) {
					--n;
				}
			}
			for (usize i = 0u; i < n; ++i) {
				sortie.PushBack(static_cast<uint8>(phrase[i]));
			}
		}

		bool NkWebSocketTextIsValid(const NkString &texte) {
			// NkIsValid lit jusqu'à trois octets après le dernier caractère : le zéro final de NkString l'arrête avant. Ne pas
			// lui donner un tampon qui n'en a pas.
			return encoding::utf8::NkIsValid(texte.CStr(), texte.Length());
		}

		NkString NkWebSocketAcceptKey(const NkString &cle) {
			const NkString reunie = cle + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11";
			uint8 empreinte[20] = {};
			string::NkHashSHA1(NkStringView(reunie.CStr(), reunie.Length()), empreinte);
			return encoding::base64::NkEncode(empreinte, sizeof(empreinte));
		}

		NkString NkHttpHeaderValue(const NkString &requete, const char *nom, uint32 *combien) {
			NkString valeur;
			uint32 trouves = 0u;
			const NkStringView cherche(nom != nullptr ? nom : "");
			usize debut = 0u;
			while (debut < requete.Length() && !cherche.Empty()) {
				usize fin = debut;
				while (fin < requete.Length() && requete[fin] != '\n') {
					++fin;
				}
				usize bout = fin;
				while (bout > debut && (requete[bout - 1u] == '\r' || EstEspace(requete[bout - 1u]))) {
					--bout;
				}
				const usize apres = debut + cherche.Length();
				if (apres < bout && requete[apres] == ':' && NkStringView(requete.CStr() + debut, cherche.Length()).EqualsIgnoreCase(cherche)) {
					++trouves;
					if (trouves == 1u) {
						usize i = apres + 1u;
						while (i < bout && EstEspace(requete[i])) {
							++i;
						}
						valeur = NkString(requete.CStr() + i, bout - i);
					}
				}
				debut = fin + 1u;
			}
			if (combien != nullptr) {
				*combien = trouves;
			}
			return valeur;
		}

		bool NkHttpListContains(const NkString &liste, const char *mot) {
			const NkStringView cherche(mot != nullptr ? mot : "");
			usize i = 0u;
			while (i < liste.Length()) {
				while (i < liste.Length() && (liste[i] == ',' || EstEspace(liste[i]))) {
					++i;
				}
				usize fin = i;
				while (fin < liste.Length() && liste[fin] != ',') {
					++fin;
				}
				usize bout = fin;
				while (bout > i && EstEspace(liste[bout - 1u])) {
					--bout;
				}
				if (bout > i && NkStringView(liste.CStr() + i, bout - i).EqualsIgnoreCase(cherche)) {
					return true;
				}
				i = fin;
			}
			return false;
		}

		// ── NkWebSocketReader ──

		void NkWebSocketReader::Reset(bool trames_masquees, uint32 octetsMax) {
			mMasked = trames_masquees;
			mMaxBytes = octetsMax;
			mHeaderSize = 0u;
			mHeaderNeeded = 2u;
			mInPayload = false;
			mMessageCode = 0u;
			mMessageOpen = false;
			mMessage.Clear();
			mControlSize = 0u;
			mCloseCode = 0u;
			mCloseText.Clear();
			mRefusalCode = 0u;
			mRefusalText = "";
		}

		bool NkWebSocketReader::Refuse(NkWebSocketCloseCode code, const char *phrase) {
			mRefusalCode = static_cast<uint16>(code);
			mRefusalText = phrase;
			mMessage.Clear();
			return false;
		}

		bool NkWebSocketReader::ReadHeader() {
			const uint8 b0 = mHeader[0];
			const uint8 b1 = mHeader[1];
			const uint8 court = static_cast<uint8>(b1 & 0x7Fu);
			if (mHeaderSize == 2u) {
				mFinal = (b0 & 0x80u) != 0u;
				mCode = static_cast<uint8>(b0 & 0x0Fu);
				const bool masquee = (b1 & 0x80u) != 0u;
				if ((b0 & 0x70u) != 0u) {
					return Refuse(Fin::NK_WebSocketCloseCode_Protocol_Error, "trame mal formée : bits réservés");
				}
				if (!CodeConnu(mCode)) {
					return Refuse(Fin::NK_WebSocketCloseCode_Protocol_Error, "trame mal formée : code inconnu");
				}
				if (masquee != mMasked) {
					return Refuse(Fin::NK_WebSocketCloseCode_Protocol_Error, mMasked ? "trame non masquée" : "trame masquée par un serveur");
				}
				if (EstControle(mCode) && (!mFinal || court > kControleMax)) {
					return Refuse(Fin::NK_WebSocketCloseCode_Protocol_Error, "trame de contrôle coupée en morceaux ou trop longue");
				}
				if (!EstControle(mCode) && (mCode == 0u) != mMessageOpen) {
					return Refuse(Fin::NK_WebSocketCloseCode_Protocol_Error,
								  mMessageOpen ? "nouveau message avant la fin du précédent" : "suite de message sans début");
				}
				const uint32 longueur = court == 126u ? 2u : (court == 127u ? 8u : 0u);
				mHeaderNeeded = 2u + longueur + (masquee ? 4u : 0u);
				if (mHeaderNeeded > 2u) {
					return true;
				}
			}
			uint64 taille = court;
			uint32 i = 2u;
			if (court >= 126u) {
				const uint32 fin = court == 126u ? 4u : 10u;
				for (taille = 0u; i < fin; ++i) {
					taille = (taille << 8) | mHeader[i];
				}
				// RFC 6455 § 5.2 : la forme la plus courte est obligatoire.
				if (taille < (court == 126u ? 126u : 0x10000u)) {
					return Refuse(Fin::NK_WebSocketCloseCode_Protocol_Error, "trame mal formée : longueur écrite trop long");
				}
			}
			if (mMasked) {
				memory::NkCopy(mMask, mHeader + i, 4u);
			}
			if (!EstControle(mCode)) {
				if (mCode != 0u) {
					mMessage.Clear();
				}
				// Refusé ICI, à la lecture de la longueur annoncée : la charge n'entre jamais en mémoire.
				if (taille > mMaxBytes || mMessage.Length() + taille > mMaxBytes) {
					return Refuse(Fin::NK_WebSocketCloseCode_Too_Big, "message trop long");
				}
				if (mCode != 0u) {
					mMessageCode = mCode;
					mMessageOpen = true;
				}
			} else {
				mControlSize = 0u;
			}
			mPayloadSize = taille;
			mPayloadRead = 0u;
			mInPayload = true;
			return true;
		}

		NkWebSocketReadResult NkWebSocketReader::FinishClose() {
			mCloseText.Clear();
			if (mControlSize == 0u) {
				mCloseCode = static_cast<uint16>(Fin::NK_WebSocketCloseCode_No_Status);
				return Lu::NK_WebSocketReadResult_Close;
			}
			mCloseCode = mControlSize >= 2u ? static_cast<uint16>((mControl[0] << 8) | mControl[1]) : 0u;
			if (!CodeDeFermetureAdmis(mCloseCode)) {
				(void)Refuse(Fin::NK_WebSocketCloseCode_Protocol_Error, "fermeture mal formée");
				return Lu::NK_WebSocketReadResult_Refused;
			}
			mCloseText = NkString(reinterpret_cast<const char *>(mControl) + 2, mControlSize - 2u);
			if (!NkWebSocketTextIsValid(mCloseText)) {
				(void)Refuse(Fin::NK_WebSocketCloseCode_Invalid_Text, "texte invalide dans une fermeture");
				return Lu::NK_WebSocketReadResult_Refused;
			}
			return Lu::NK_WebSocketReadResult_Close;
		}

		NkWebSocketReadResult NkWebSocketReader::FinishFrame() {
			mInPayload = false;
			mHeaderSize = 0u;
			mHeaderNeeded = 2u;
			switch (static_cast<Code>(mCode)) {
				case Code::NK_WebSocketOpcode_Ping:
					return Lu::NK_WebSocketReadResult_Ping;
				case Code::NK_WebSocketOpcode_Pong:
					return Lu::NK_WebSocketReadResult_Pong;
				case Code::NK_WebSocketOpcode_Close:
					return FinishClose();
				default:
					break;
			}
			if (!mFinal) {
				return Lu::NK_WebSocketReadResult_Need_More;
			}
			mMessageOpen = false;
			if (!Binary() && !NkWebSocketTextIsValid(mMessage)) {
				(void)Refuse(Fin::NK_WebSocketCloseCode_Invalid_Text, "texte invalide (pas de l'UTF-8)");
				return Lu::NK_WebSocketReadResult_Refused;
			}
			return Lu::NK_WebSocketReadResult_Message;
		}

		usize NkWebSocketReader::Read(const uint8 *octets, usize taille, NkWebSocketReadResult &resultat) {
			resultat = Lu::NK_WebSocketReadResult_Need_More;
			usize i = 0u;
			while (i < taille && resultat == Lu::NK_WebSocketReadResult_Need_More) {
				if (mRefusalCode != 0u) {
					resultat = Lu::NK_WebSocketReadResult_Refused;
					return taille;
				}
				if (!mInPayload) {
					mHeader[mHeaderSize++] = octets[i++];
					if (mHeaderSize < mHeaderNeeded) {
						continue;
					}
					if (!ReadHeader()) {
						resultat = Lu::NK_WebSocketReadResult_Refused;
					} else if (mInPayload && mPayloadSize == 0u) {
						resultat = FinishFrame();
					}
					continue;
				}
				uint8 clair[512];
				const uint64 reste = mPayloadSize - mPayloadRead;
				usize n = taille - i < sizeof(clair) ? taille - i : sizeof(clair);
				n = static_cast<uint64>(n) < reste ? n : static_cast<usize>(reste);
				for (usize k = 0u; k < n; ++k) {
					clair[k] = mMasked ? static_cast<uint8>(octets[i + k] ^ mMask[(mPayloadRead + k) & 3u]) : octets[i + k];
				}
				if (EstControle(mCode)) {
					memory::NkCopy(mControl + mControlSize, clair, n);
					mControlSize += static_cast<uint32>(n);
				} else {
					mMessage.Append(reinterpret_cast<const char *>(clair), n);
				}
				mPayloadRead += n;
				i += n;
				if (mPayloadRead == mPayloadSize) {
					resultat = FinishFrame();
				}
			}
			return i;
		}

	} // namespace net
} // namespace nkentseu
