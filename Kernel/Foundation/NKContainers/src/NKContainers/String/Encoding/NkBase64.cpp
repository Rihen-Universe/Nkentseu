// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkBase64.cpp
// =============================================================================
// Description :
//   L'encodage et le décodage en base 64 (RFC 4648).
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

// -----------------------------------------------------------------------------
// FICHIER: NKContainers/String/Encoding/NkBase64.cpp
// DESCRIPTION: Base64 (RFC 4648) — implementation.
//
// Le header declarait ces quatre fonctions depuis fevrier 2026 SANS aucune
// implementation : personne ne les avait encore appelees, et une declaration
// jamais liee ne provoque aucune erreur. Le premier appel reel (poignee de main
// WebSocket, NKNetwork) a fait apparaitre le manque a l'edition de liens.
// -----------------------------------------------------------------------------
#include "NKContainers/String/Encoding/NkBase64.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace encoding {
		namespace base64 {

			namespace {
				const char *const kAlphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

				// -1 = caractere hors alphabet. Table construite une fois.
				const int8 *DecodeTable() {
					static int8 t[256];
					static bool ready = false;
					if (!ready) {
						for (int32 i = 0; i < 256; ++i)
							t[i] = -1;
						for (int32 i = 0; i < 64; ++i)
							t[static_cast<uint8>(kAlphabet[i])] = static_cast<int8>(i);
						ready = true;
					}
					return t;
				}

				// Alphabet des adresses web (RFC 4648 §5) : '-' et '_' à la place de '+' et '/'.
				const char *const kAlphabetURL = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";

				// Même table que DecodeTable, pour l'alphabet des adresses web ('+' et '/' y sont refusés).
				const int8 *DecodeTableURL() {
					static int8 t[256];
					static bool ready = false;
					if (!ready) {
						for (int32 i = 0; i < 256; ++i)
							t[i] = -1;
						for (int32 i = 0; i < 64; ++i)
							t[static_cast<uint8>(kAlphabetURL[i])] = static_cast<int8>(i);
						ready = true;
					}
					return t;
				}

				// Le codage de NkEncode, pour un alphabet donné (écrit le 25/12/2026 pour NkEncodeURLSafe ; NkEncode
				// garde son propre corps, inchangé).
				NkString EncodeWith(const uint8 *data, usize length, const char *alphabet) {
					NkString out;
					if (!data || length == 0)
						return out;
					out.Reserve(((length + 2) / 3) * 4);
					usize i = 0;
					for (; i + 2 < length; i += 3) {
						const uint32 v = (static_cast<uint32>(data[i]) << 16) |
										 (static_cast<uint32>(data[i + 1]) << 8) | static_cast<uint32>(data[i + 2]);
						out += alphabet[(v >> 18) & 0x3F];
						out += alphabet[(v >> 12) & 0x3F];
						out += alphabet[(v >> 6) & 0x3F];
						out += alphabet[v & 0x3F];
					}
					const usize remaining = length - i;
					if (remaining == 1) {
						const uint32 v = static_cast<uint32>(data[i]) << 16;
						out += alphabet[(v >> 18) & 0x3F];
						out += alphabet[(v >> 12) & 0x3F];
						out += '=';
						out += '=';
					} else if (remaining == 2) {
						const uint32 v = (static_cast<uint32>(data[i]) << 16) | (static_cast<uint32>(data[i + 1]) << 8);
						out += alphabet[(v >> 18) & 0x3F];
						out += alphabet[(v >> 12) & 0x3F];
						out += alphabet[(v >> 6) & 0x3F];
						out += '=';
					}
					return out;
				}

				// Le décodage de NkDecode, pour une table donnée (même tolérance : '=' et blancs ignorés).
				bool DecodeWith(NkStringView base64, uint8 *out, usize *outLength, const int8 *t) {
					if (!outLength)
						return false;
					const char *s = base64.Data();
					const usize n = base64.Size();
					usize written = 0;
					uint32 acc = 0;
					int32 bits = 0;
					for (usize i = 0; i < n; ++i) {
						const char c = s[i];
						if (c == '=' || c == '\n' || c == '\r' || c == ' ' || c == '\t')
							continue;
						const int8 v = t[static_cast<uint8>(c)];
						if (v < 0)
							return false;
						acc = (acc << 6) | static_cast<uint32>(v);
						bits += 6;
						if (bits >= 8) {
							bits -= 8;
							if (out)
								out[written] = static_cast<uint8>((acc >> bits) & 0xFF);
							++written;
						}
					}
					*outLength = written;
					return true;
				}
			} // namespace

			NkString NkEncode(const uint8 *data, usize length) {
				NkString out;
				if (!data || length == 0)
					return out;
				out.Reserve(((length + 2) / 3) * 4);
				usize i = 0;
				for (; i + 2 < length; i += 3) {
					const uint32 v = (static_cast<uint32>(data[i]) << 16) | (static_cast<uint32>(data[i + 1]) << 8) |
									 static_cast<uint32>(data[i + 2]);
					out += kAlphabet[(v >> 18) & 0x3F];
					out += kAlphabet[(v >> 12) & 0x3F];
					out += kAlphabet[(v >> 6) & 0x3F];
					out += kAlphabet[v & 0x3F];
				}
				// Reste de 1 ou 2 octets : on complete avec '=' (RFC 4648 §4).
				const usize remaining = length - i;
				if (remaining == 1) {
					const uint32 v = static_cast<uint32>(data[i]) << 16;
					out += kAlphabet[(v >> 18) & 0x3F];
					out += kAlphabet[(v >> 12) & 0x3F];
					out += '=';
					out += '=';
				} else if (remaining == 2) {
					const uint32 v = (static_cast<uint32>(data[i]) << 16) | (static_cast<uint32>(data[i + 1]) << 8);
					out += kAlphabet[(v >> 18) & 0x3F];
					out += kAlphabet[(v >> 12) & 0x3F];
					out += kAlphabet[(v >> 6) & 0x3F];
					out += '=';
				}
				return out;
			}

			bool NkDecode(NkStringView base64, uint8 *out, usize *outLength) {
				if (!outLength)
					return false;
				const int8 *t = DecodeTable();
				const char *s = base64.Data();
				const usize n = base64.Size();
				usize written = 0;
				uint32 acc = 0;
				int32 bits = 0;
				for (usize i = 0; i < n; ++i) {
					const char c = s[i];
					if (c == '=' || c == '\n' || c == '\r' || c == ' ' || c == '\t')
						continue; // remplissage et blancs : ignores
					const int8 v = t[static_cast<uint8>(c)];
					if (v < 0)
						return false; // caractere invalide : on echoue plutot que de deviner
					acc = (acc << 6) | static_cast<uint32>(v);
					bits += 6;
					if (bits >= 8) {
						bits -= 8;
						if (out)
							out[written] = static_cast<uint8>((acc >> bits) & 0xFF);
						++written;
					}
				}
				*outLength = written;
				return true;
			}

			NkString NkDecodeToString(NkStringView base64) {
				usize n = 0;
				if (!NkDecode(base64, nullptr, &n) || n == 0)
					return NkString();
				NkString out;
				out.Reserve(n);
				// Second passage avec un tampon : la premiere passe n'a servi qu'a
				// mesurer, ce qui evite d'allouer au hasard.
				NkVector<uint8> buf;
				buf.Resize(n);
				if (!NkDecode(base64, buf.Data(), &n))
					return NkString();
				for (usize i = 0; i < n; ++i)
					out += static_cast<char>(buf[i]);
				return out;
			}

			NkString NkEncodeString(NkStringView str) {
				return NkEncode(reinterpret_cast<const uint8 *>(str.Data()), str.Size());
			}

			// Les trois fonctions suivantes étaient déclarées depuis février 2026 sans définition (un appel échouait à
			// l'édition de liens). Écrites le 25/12/2026, avec leur banc.

			NkString NkEncodeURLSafe(const uint8 *data, usize length) {
				return EncodeWith(data, length, kAlphabetURL);
			}

			bool NkDecodeURLSafe(NkStringView base64, uint8 *out, usize *outLength) {
				return DecodeWith(base64, out, outLength, DecodeTableURL());
			}

			bool NkIsValid(NkStringView base64) {
				// Alphabet standard ; blancs ignorés (comme NkDecode) ; au plus deux '=', seulement à la fin ; nombre
				// de caractères utiles (données et '=') multiple de 4. Le texte vide est valide (il code zéro octet).
				const int8 *t = DecodeTable();
				const char *s = base64.Data();
				const usize n = base64.Size();
				usize data = 0;
				usize pads = 0;
				for (usize i = 0; i < n; ++i) {
					const char c = s[i];
					if (c == '\n' || c == '\r' || c == ' ' || c == '\t')
						continue;
					if (c == '=') {
						++pads;
						if (pads > 2)
							return false;
						continue;
					}
					if (pads > 0 || t[static_cast<uint8>(c)] < 0)
						return false; // donnée après le remplissage, ou caractère hors alphabet
					++data;
				}
				if ((data + pads) % 4 != 0)
					return false;
				// Un dernier groupe de 4 porte 2 ou 3 caractères utiles : 2 '=' ou 1 '='.
				return pads == 0 || (data % 4) == 4 - pads;
			}

		} // namespace base64
	} // namespace encoding
} // namespace nkentseu
