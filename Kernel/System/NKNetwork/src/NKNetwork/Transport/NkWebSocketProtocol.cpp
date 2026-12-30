// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkWebSocketProtocol.cpp
// =============================================================================
// Description :
//   La RFC 6455, commune au serveur et au client (voir l'en-tête).
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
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
			using ReadResult = NkWebSocketReadResult;
			using End = NkWebSocketCloseCode;

			/// La charge la plus longue d'une trame de contrôle, RFC 6455 § 5.5.
			constexpr usize kControlMax = 125u;

			bool IsControl(uint8 code) {
				return (code & 0x08u) != 0u;
			}

			bool KnownCode(uint8 code) {
				return code <= static_cast<uint8>(Code::NK_WebSocketOpcode_Binary) ||
					   (code >= static_cast<uint8>(Code::NK_WebSocketOpcode_Close) &&
						code <= static_cast<uint8>(Code::NK_WebSocketOpcode_Pong));
			}

			/// Les codes qu'un pair a le droit d'écrire dans une trame (1005, 1006 et 1015 ne circulent jamais).
			bool IsCloseCodeAllowed(uint16 code) {
				return (code >= 1000u && code <= 1003u) || (code >= 1007u && code <= 1011u) ||
					   (code >= 3000u && code <= 4999u);
			}

			bool IsSpace(char c) {
				return c == ' ' || c == '\t';
			}
		} // namespace

		void NkWebSocketAppendFrame(NkVector<uint8> &output, NkWebSocketOpcode code, const void *data, usize size,
									const uint8 *mask) {
			uint8 header[14];
			usize n = 0u;
			header[n++] = static_cast<uint8>(0x80u | static_cast<uint8>(code));
			const uint8 bitMask = mask != nullptr ? 0x80u : 0x00u;
			if (size < 126u) {
				header[n++] = static_cast<uint8>(bitMask | size);
			} else if (size <= 0xFFFFu) {
				header[n++] = static_cast<uint8>(bitMask | 126u);
				header[n++] = static_cast<uint8>(size >> 8);
				header[n++] = static_cast<uint8>(size & 0xFFu);
			} else {
				header[n++] = static_cast<uint8>(bitMask | 127u);
				for (int32 i = 7; i >= 0; --i) {
					header[n++] = static_cast<uint8>((static_cast<uint64>(size) >> (i * 8)) & 0xFFu);
				}
			}
			for (usize i = 0u; mask != nullptr && i < 4u; ++i) {
				header[n++] = mask[i];
			}
			const usize start = output.Size();
			const usize total = start + n + size;
			if (total > output.Capacity()) {
				// Reserve prend la taille exacte : sans doubler, une longue file se recopierait à chaque trame.
				const usize doubled = output.Capacity() * 2u;
				output.Reserve(total > doubled ? total : doubled);
			}
			output.Resize(total);
			uint8 *out = output.Data() + start;
			memory::NkCopy(out, header, n);
			if (size == 0u) {
				return;
			}
			out += n;
			const uint8 *bytes = static_cast<const uint8 *>(data);
			if (mask == nullptr) {
				memory::NkCopy(out, bytes, size);
				return;
			}
			for (usize i = 0u; i < size; ++i) {
				out[i] = static_cast<uint8>(bytes[i] ^ mask[i & 3u]);
			}
		}

		void NkWebSocketClosePayload(uint16 code, const NkString &phrase, NkVector<uint8> &output) {
			output.Clear();
			output.PushBack(static_cast<uint8>(code >> 8));
			output.PushBack(static_cast<uint8>(code & 0xFFu));
			usize n = phrase.Length();
			if (n > kControlMax - 2u) {
				n = kControlMax - 2u;
				// Un octet 10xxxxxx continue un caractère : on recule jusqu'à son début.
				while (n > 0u && (static_cast<uint8>(phrase[n]) & 0xC0u) == 0x80u) {
					--n;
				}
			}
			for (usize i = 0u; i < n; ++i) {
				output.PushBack(static_cast<uint8>(phrase[i]));
			}
		}

		bool NkWebSocketTextIsValid(const NkString &text) {
			// NkIsValid lit jusqu'à trois octets après le dernier caractère : le zéro final de NkString l'arrête avant.
			// Ne pas lui donner un tampon qui n'en a pas.
			return encoding::utf8::NkIsValid(text.CStr(), text.Length());
		}

		NkString NkWebSocketAcceptKey(const NkString &key) {
			const NkString gathered = key + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11";
			uint8 fingerprint[20] = {};
			string::NkHashSHA1(NkStringView(gathered.CStr(), gathered.Length()), fingerprint);
			return encoding::base64::NkEncode(fingerprint, sizeof(fingerprint));
		}

		NkString NkHttpHeaderValue(const NkString &request, const char *name, uint32 *howMany) {
			NkString value;
			uint32 found = 0u;
			const NkStringView search(name != nullptr ? name : "");
			usize start = 0u;
			while (start < request.Length() && !search.Empty()) {
				usize end = start;
				while (end < request.Length() && request[end] != '\n') {
					++end;
				}
				usize trimmedEnd = end;
				while (trimmedEnd > start && (request[trimmedEnd - 1u] == '\r' || IsSpace(request[trimmedEnd - 1u]))) {
					--trimmedEnd;
				}
				const usize after = start + search.Length();
				if (after < trimmedEnd && request[after] == ':' &&
					NkStringView(request.CStr() + start, search.Length()).EqualsIgnoreCase(search)) {
					++found;
					if (found == 1u) {
						usize i = after + 1u;
						while (i < trimmedEnd && IsSpace(request[i])) {
							++i;
						}
						value = NkString(request.CStr() + i, trimmedEnd - i);
					}
				}
				start = end + 1u;
			}
			if (howMany != nullptr) {
				*howMany = found;
			}
			return value;
		}

		bool NkHttpListContains(const NkString &list, const char *word) {
			const NkStringView search(word != nullptr ? word : "");
			usize i = 0u;
			while (i < list.Length()) {
				while (i < list.Length() && (list[i] == ',' || IsSpace(list[i]))) {
					++i;
				}
				usize end = i;
				while (end < list.Length() && list[end] != ',') {
					++end;
				}
				usize trimmedEnd = end;
				while (trimmedEnd > i && IsSpace(list[trimmedEnd - 1u])) {
					--trimmedEnd;
				}
				if (trimmedEnd > i && NkStringView(list.CStr() + i, trimmedEnd - i).EqualsIgnoreCase(search)) {
					return true;
				}
				i = end;
			}
			return false;
		}

		// ── NkWebSocketReader ──

		void NkWebSocketReader::Reset(bool maskedFrames, uint32 bytesMax) {
			mMasked = maskedFrames;
			mMaxBytes = bytesMax;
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
			const uint8 shortLength = static_cast<uint8>(b1 & 0x7Fu);
			if (mHeaderSize == 2u) {
				mFinal = (b0 & 0x80u) != 0u;
				mCode = static_cast<uint8>(b0 & 0x0Fu);
				const bool masked = (b1 & 0x80u) != 0u;
				if ((b0 & 0x70u) != 0u) {
					return Refuse(End::NK_WebSocketCloseCode_Protocol_Error, "trame mal formée : bits réservés");
				}
				if (!KnownCode(mCode)) {
					return Refuse(End::NK_WebSocketCloseCode_Protocol_Error, "trame mal formée : code inconnu");
				}
				if (masked != mMasked) {
					return Refuse(End::NK_WebSocketCloseCode_Protocol_Error,
								  mMasked ? "trame non masquée" : "trame masquée par un serveur");
				}
				if (IsControl(mCode) && (!mFinal || shortLength > kControlMax)) {
					return Refuse(End::NK_WebSocketCloseCode_Protocol_Error,
								  "trame de contrôle coupée en morceaux ou trop longue");
				}
				if (!IsControl(mCode) && (mCode == 0u) != mMessageOpen) {
					return Refuse(End::NK_WebSocketCloseCode_Protocol_Error,
								  mMessageOpen ? "nouveau message avant la fin du précédent"
											   : "suite de message sans début");
				}
				const uint32 length = shortLength == 126u ? 2u : (shortLength == 127u ? 8u : 0u);
				mHeaderNeeded = 2u + length + (masked ? 4u : 0u);
				if (mHeaderNeeded > 2u) {
					return true;
				}
			}
			uint64 size = shortLength;
			uint32 i = 2u;
			if (shortLength >= 126u) {
				const uint32 end = shortLength == 126u ? 4u : 10u;
				for (size = 0u; i < end; ++i) {
					size = (size << 8) | mHeader[i];
				}
				// RFC 6455 § 5.2 : la forme la plus courte est obligatoire.
				if (size < (shortLength == 126u ? 126u : 0x10000u)) {
					return Refuse(End::NK_WebSocketCloseCode_Protocol_Error,
								  "trame mal formée : longueur écrite trop long");
				}
			}
			if (mMasked) {
				memory::NkCopy(mMask, mHeader + i, 4u);
			}
			if (!IsControl(mCode)) {
				if (mCode != 0u) {
					mMessage.Clear();
				}
				// Refusé ICI, à la lecture de la longueur annoncée : la charge n'entre jamais en mémoire.
				if (size > mMaxBytes || mMessage.Length() + size > mMaxBytes) {
					return Refuse(End::NK_WebSocketCloseCode_Too_Big, "message trop long");
				}
				if (mCode != 0u) {
					mMessageCode = mCode;
					mMessageOpen = true;
				}
			} else {
				mControlSize = 0u;
			}
			mPayloadSize = size;
			mPayloadRead = 0u;
			mInPayload = true;
			return true;
		}

		NkWebSocketReadResult NkWebSocketReader::FinishClose() {
			mCloseText.Clear();
			if (mControlSize == 0u) {
				mCloseCode = static_cast<uint16>(End::NK_WebSocketCloseCode_No_Status);
				return ReadResult::NK_WebSocketReadResult_Close;
			}
			mCloseCode = mControlSize >= 2u ? static_cast<uint16>((mControl[0] << 8) | mControl[1]) : 0u;
			if (!IsCloseCodeAllowed(mCloseCode)) {
				(void)Refuse(End::NK_WebSocketCloseCode_Protocol_Error, "fermeture mal formée");
				return ReadResult::NK_WebSocketReadResult_Refused;
			}
			mCloseText = NkString(reinterpret_cast<const char *>(mControl) + 2, mControlSize - 2u);
			if (!NkWebSocketTextIsValid(mCloseText)) {
				(void)Refuse(End::NK_WebSocketCloseCode_Invalid_Text, "texte invalide dans une fermeture");
				return ReadResult::NK_WebSocketReadResult_Refused;
			}
			return ReadResult::NK_WebSocketReadResult_Close;
		}

		NkWebSocketReadResult NkWebSocketReader::FinishFrame() {
			mInPayload = false;
			mHeaderSize = 0u;
			mHeaderNeeded = 2u;
			switch (static_cast<Code>(mCode)) {
				case Code::NK_WebSocketOpcode_Ping:
					return ReadResult::NK_WebSocketReadResult_Ping;
				case Code::NK_WebSocketOpcode_Pong:
					return ReadResult::NK_WebSocketReadResult_Pong;
				case Code::NK_WebSocketOpcode_Close:
					return FinishClose();
				default:
					break;
			}
			if (!mFinal) {
				return ReadResult::NK_WebSocketReadResult_Need_More;
			}
			mMessageOpen = false;
			if (!Binary() && !NkWebSocketTextIsValid(mMessage)) {
				(void)Refuse(End::NK_WebSocketCloseCode_Invalid_Text, "texte invalide (pas de l'UTF-8)");
				return ReadResult::NK_WebSocketReadResult_Refused;
			}
			return ReadResult::NK_WebSocketReadResult_Message;
		}

		usize NkWebSocketReader::Read(const uint8 *bytes, usize size, NkWebSocketReadResult &result) {
			result = ReadResult::NK_WebSocketReadResult_Need_More;
			usize i = 0u;
			while (i < size && result == ReadResult::NK_WebSocketReadResult_Need_More) {
				if (mRefusalCode != 0u) {
					result = ReadResult::NK_WebSocketReadResult_Refused;
					return size;
				}
				if (!mInPayload) {
					mHeader[mHeaderSize++] = bytes[i++];
					if (mHeaderSize < mHeaderNeeded) {
						continue;
					}
					if (!ReadHeader()) {
						result = ReadResult::NK_WebSocketReadResult_Refused;
					} else if (mInPayload && mPayloadSize == 0u) {
						result = FinishFrame();
					}
					continue;
				}
				uint8 clear[512];
				const uint64 rest = mPayloadSize - mPayloadRead;
				usize n = size - i < sizeof(clear) ? size - i : sizeof(clear);
				n = static_cast<uint64>(n) < rest ? n : static_cast<usize>(rest);
				for (usize k = 0u; k < n; ++k) {
					clear[k] =
						mMasked ? static_cast<uint8>(bytes[i + k] ^ mMask[(mPayloadRead + k) & 3u]) : bytes[i + k];
				}
				if (IsControl(mCode)) {
					memory::NkCopy(mControl + mControlSize, clear, n);
					mControlSize += static_cast<uint32>(n);
				} else {
					mMessage.Append(reinterpret_cast<const char *>(clear), n);
				}
				mPayloadRead += n;
				i += n;
				if (mPayloadRead == mPayloadSize) {
					result = FinishFrame();
				}
			}
			return i;
		}

	} // namespace net
} // namespace nkentseu
