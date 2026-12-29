// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkAudioStream.cpp
// =============================================================================
// Description :
//   Implementations NkIAudioStream : NkWavStream, NkMemoryStream + factory.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

#include "NKAudio/Streaming/NkAudioStream.h"
#include "NKAudio/Streaming/NkContainerAudioStream.h"
#include "NKAudio/Codecs/FLAC/NkFLACCodec.h"
#include "NKAudio/Codecs/MP3/NkMP3Codec.h"
#include "NKAudio/Codecs/OGG/NkOGGVorbisCodec.h"
#include "NKMedia/NkMediaProbe.h"
#include "NKMedia/NkMediaDemux.h"
#include "NKMemory/NkAllocator.h"
#include "NKLogger/NkLog.h"
#include <cstring>
#include <cstdio>

namespace nkentseu {
	namespace audio {

		// ────────────────────────────────────────────────────────────────────
		//  Helpers little-endian (WAV est LE)
		// ────────────────────────────────────────────────────────────────────

		static NKENTSEU_INLINE uint16 RD_U16LE(const uint8 *p) noexcept {
			return uint16(p[0]) | (uint16(p[1]) << 8);
		}

		static NKENTSEU_INLINE uint32 RD_U32LE(const uint8 *p) noexcept {
			return uint32(p[0]) | (uint32(p[1]) << 8) | (uint32(p[2]) << 16) | (uint32(p[3]) << 24);
		}

		// ════════════════════════════════════════════════════════════════════
		//  NkWavStream
		// ════════════════════════════════════════════════════════════════════

		NkWavStream::~NkWavStream() {
			if (mFile.IsOpen())
				mFile.Close();
		}

		// ── Open : utilise NkFile (gere automatiquement Android AAssetManager) ──
		bool NkWavStream::Open(const char *path) noexcept {
			if (!path)
				return false;
			if (!mFile.Open(path, NkFileMode::NK_READ_BINARY)) {
				logger.Error("[WavStream] Impossible d'ouvrir : {0}", path);
				return false;
			}

			// Lire l'entete RIFF/WAVE (12 octets : "RIFF" + size + "WAVE")
			uint8 hdr[12];
			if (mFile.Read(hdr, 12) != 12)
				goto fail;
			if (hdr[0] != 'R' || hdr[1] != 'I' || hdr[2] != 'F' || hdr[3] != 'F')
				goto fail;
			if (hdr[8] != 'W' || hdr[9] != 'A' || hdr[10] != 'V' || hdr[11] != 'E')
				goto fail;

			// Parcourir les chunks (fmt , data, etc.)
			while (true) {
				uint8 chunkHdr[8];
				if (mFile.Read(chunkHdr, 8) != 8)
					break;
				uint32 chunkSize = RD_U32LE(chunkHdr + 4);

				if (chunkHdr[0] == 'f' && chunkHdr[1] == 'm' && chunkHdr[2] == 't' && chunkHdr[3] == ' ') {
					if (chunkSize < 16 || chunkSize > 64)
						goto fail;
					uint8 fmt[64];
					if (mFile.Read(fmt, chunkSize) != chunkSize)
						goto fail;
					mFormat = RD_U16LE(fmt + 0);
					mChannels = RD_U16LE(fmt + 2);
					mSampleRate = int32(RD_U32LE(fmt + 4));
					mBitsPerSamp = RD_U16LE(fmt + 14);
				} else if (chunkHdr[0] == 'd' && chunkHdr[1] == 'a' && chunkHdr[2] == 't' && chunkHdr[3] == 'a') {
					mDataStart = mFile.Tell();
					mDataSize = chunkSize;
					int32 bytesPerFrame = (mChannels * mBitsPerSamp) / 8;
					if (bytesPerFrame <= 0)
						goto fail;
					mFrameCount = mDataSize / bytesPerFrame;
					mFile.Seek(mDataStart, NkSeekOrigin::NK_BEGIN);
					mCurFrame = 0;
					mEOF = false;
					logger.Info("[WavStream] Ouvert : {0} frames, {1} Hz, {2} ch, {3} bps", mFrameCount, mSampleRate,
								mChannels, mBitsPerSamp);
					return true;
				} else {
					// Skip chunk (alignement 2 octets)
					mFile.Seek(nk_int64((chunkSize + 1) & ~1u), NkSeekOrigin::NK_CURRENT);
				}
			}

		fail:
			if (mFile.IsOpen())
				mFile.Close();
			return false;
		}

		int32 NkWavStream::ReadFrames(float32 *outBuf, int32 maxFrames) noexcept {
			if (!mFile.IsOpen() || mEOF || maxFrames <= 0)
				return 0;
			const int32 bytesPerSamp = mBitsPerSamp / 8;
			const int32 bytesPerFrame = bytesPerSamp * mChannels;
			const nk_int64 remaining = mFrameCount - mCurFrame;
			if (remaining <= 0) {
				mEOF = true;
				return 0;
			}
			const int32 framesToRead = (nk_int64(maxFrames) > remaining) ? int32(remaining) : maxFrames;

			// Buffer scratch pour la lecture brute (max 4096 frames a la fois)
			const int32 chunkFrames = 4096;
			uint8 raw[4096 * 2 * 4]; // 4096 frames * 2 channels * 4 bytes max
			int32 totalRead = 0;
			while (totalRead < framesToRead) {
				const int32 wantFrames =
					(framesToRead - totalRead > chunkFrames) ? chunkFrames : (framesToRead - totalRead);
				const usize wantBytes = usize(wantFrames) * usize(bytesPerFrame);
				if (wantBytes > sizeof(raw)) {
					// Securite (ne devrait pas arriver si chunkFrames est borne)
					break;
				}
				const usize got = mFile.Read(raw, wantBytes);
				if (got == 0) {
					mEOF = true;
					break;
				}
				const int32 frames = int32(got / usize(bytesPerFrame));
				if (frames == 0) {
					mEOF = true;
					break;
				}

				// Conversion vers float32 selon le format
				float32 *dst = outBuf + usize(totalRead) * usize(mChannels);
				if (mFormat == 3 && mBitsPerSamp == 32) {
					// Float32 natif
					::memcpy(dst, raw, usize(frames) * usize(mChannels) * sizeof(float32));
				} else if (mFormat == 1 && mBitsPerSamp == 16) {
					// PCM 16-bit signed -> float32 / 32768
					const int16 *src = reinterpret_cast<const int16 *>(raw);
					const int32 cnt = frames * mChannels;
					for (int32 i = 0; i < cnt; ++i) {
						dst[i] = float32(src[i]) * (1.0f / 32768.0f);
					}
				} else if (mFormat == 1 && mBitsPerSamp == 8) {
					// PCM 8-bit unsigned -> float32 (offset 128)
					const uint8 *src = raw;
					const int32 cnt = frames * mChannels;
					for (int32 i = 0; i < cnt; ++i) {
						dst[i] = (float32(int32(src[i]) - 128)) * (1.0f / 128.0f);
					}
				} else if (mFormat == 1 && mBitsPerSamp == 24) {
					// PCM 24-bit signed packed -> float32 / 2^23
					const uint8 *src = raw;
					const int32 cnt = frames * mChannels;
					for (int32 i = 0; i < cnt; ++i) {
						int32 v = (int32(src[0]) | (int32(src[1]) << 8) | (int32(src[2]) << 16));
						if (v & 0x00800000)
							v |= 0xFF000000; // sign-extend
						dst[i] = float32(v) * (1.0f / 8388608.0f);
						src += 3;
					}
				} else {
					// Format non supporte
					mEOF = true;
					break;
				}

				totalRead += frames;
				mCurFrame += frames;
				if (frames < wantFrames) {
					mEOF = true;
					break;
				}
			}
			return totalRead;
		}

		bool NkWavStream::Seek(nk_int64 frameIdx) noexcept {
			if (!mFile.IsOpen())
				return false;
			if (frameIdx < 0)
				frameIdx = 0;
			if (frameIdx > mFrameCount)
				frameIdx = mFrameCount;
			const int32 bytesPerFrame = (mBitsPerSamp / 8) * mChannels;
			mFile.Seek(mDataStart + frameIdx * bytesPerFrame, NkSeekOrigin::NK_BEGIN);
			mCurFrame = frameIdx;
			mEOF = (frameIdx >= mFrameCount);
			return true;
		}

		// ────────────────────────────────────────────────────────────────────
		//  Helpers big-endian (AIFF est BE, contrairement a WAV)
		// ────────────────────────────────────────────────────────────────────

		static NKENTSEU_INLINE uint16 RD_U16BE(const uint8 *p) noexcept {
			return (uint16(p[0]) << 8) | uint16(p[1]);
		}

		static NKENTSEU_INLINE uint32 RD_U32BE(const uint8 *p) noexcept {
			return (uint32(p[0]) << 24) | (uint32(p[1]) << 16) | (uint32(p[2]) << 8) | uint32(p[3]);
		}

		// Flottant etendu IEEE 754 80-bit (1 signe + 15 exposant + 64 mantisse EXPLICITE, pas
		// de bit implicite contrairement au double 64-bit) : format du sampleRate AIFF 'COMM'.
		static double ReadExtended80BE(const uint8 *p) noexcept {
			uint16 exponent = RD_U16BE(p);
			const bool negative = (exponent & 0x8000) != 0;
			exponent &= 0x7FFF;
			uint64 mantissa = 0;
			for (int32 i = 0; i < 8; ++i)
				mantissa = (mantissa << 8) | uint64(p[2 + i]);
			if (exponent == 0 && mantissa == 0)
				return 0.0;
			double v = double(mantissa);
			int32 e = int32(exponent) - 16383 - 63;
			// Mise a l'echelle par puissances de 2 (evite <math.h> pow() pour ce module).
			if (e >= 0) {
				for (int32 i = 0; i < e; ++i)
					v *= 2.0;
			} else {
				for (int32 i = 0; i < -e; ++i)
					v *= 0.5;
			}
			return negative ? -v : v;
		}

		// ════════════════════════════════════════════════════════════════════
		//  NkAiffStream
		// ════════════════════════════════════════════════════════════════════

		NkAiffStream::~NkAiffStream() {
			if (mFile.IsOpen())
				mFile.Close();
		}

		bool NkAiffStream::Open(const char *path) noexcept {
			if (!path)
				return false;
			if (!mFile.Open(path, NkFileMode::NK_READ_BINARY)) {
				logger.Error("[AiffStream] Impossible d'ouvrir : {0}", path);
				return false;
			}

			uint8 hdr[12];
			if (mFile.Read(hdr, 12) != 12)
				goto fail;
			if (hdr[0] != 'F' || hdr[1] != 'O' || hdr[2] != 'R' || hdr[3] != 'M')
				goto fail;
			if (hdr[8] != 'A' || hdr[9] != 'I' || hdr[10] != 'F' || hdr[11] != 'F')
				goto fail; // AIFC (compressé) non géré ici -> échec propre

			while (true) {
				uint8 chunkHdr[8];
				if (mFile.Read(chunkHdr, 8) != 8)
					break;
				uint32 chunkSize = RD_U32BE(chunkHdr + 4);

				if (chunkHdr[0] == 'C' && chunkHdr[1] == 'O' && chunkHdr[2] == 'M' && chunkHdr[3] == 'M') {
					if (chunkSize < 18)
						goto fail;
					uint8 comm[18];
					if (mFile.Read(comm, 18) != 18)
						goto fail;
					mChannels = int32(RD_U16BE(comm + 0));
					// numSampleFrames (comm+2, 4 octets) ignoré : mFrameCount recalculé depuis SSND
					// (plus fiable, certains encodeurs le laissent à 0).
					mBitsPerSamp = int32(RD_U16BE(comm + 6));
					mSampleRate = int32(ReadExtended80BE(comm + 8) + 0.5);
					if (chunkSize > 18) // reste (extension AIFC éventuelle) : ignoré
						mFile.Seek(nk_int64((chunkSize - 18 + 1) & ~1u), NkSeekOrigin::NK_CURRENT);
				} else if (chunkHdr[0] == 'S' && chunkHdr[1] == 'S' && chunkHdr[2] == 'N' && chunkHdr[3] == 'D') {
					uint8 ssndHdr[8]; // offset(4) + blockSize(4)
					if (mFile.Read(ssndHdr, 8) != 8)
						goto fail;
					const uint32 offset = RD_U32BE(ssndHdr);
					if (offset > 0)
						mFile.Seek(nk_int64(offset), NkSeekOrigin::NK_CURRENT);
					mDataStart = mFile.Tell();
					mDataSize = nk_int64(chunkSize) - 8 - nk_int64(offset);
					const int32 bytesPerFrame = (mChannels * mBitsPerSamp) / 8;
					if (bytesPerFrame <= 0 || mChannels <= 0 || mSampleRate <= 0)
						goto fail;
					mFrameCount = mDataSize / bytesPerFrame;
					mFile.Seek(mDataStart, NkSeekOrigin::NK_BEGIN);
					mCurFrame = 0;
					mEOF = false;
					logger.Info("[AiffStream] Ouvert : {0} frames, {1} Hz, {2} ch, {3} bps", mFrameCount, mSampleRate,
								mChannels, mBitsPerSamp);
					return true;
				} else {
					mFile.Seek(nk_int64((chunkSize + 1) & ~1u), NkSeekOrigin::NK_CURRENT);
				}
			}

		fail:
			if (mFile.IsOpen())
				mFile.Close();
			return false;
		}

		int32 NkAiffStream::ReadFrames(float32 *outBuf, int32 maxFrames) noexcept {
			if (!mFile.IsOpen() || mEOF || maxFrames <= 0)
				return 0;
			const int32 bytesPerSamp = mBitsPerSamp / 8;
			const int32 bytesPerFrame = bytesPerSamp * mChannels;
			const nk_int64 remaining = mFrameCount - mCurFrame;
			if (remaining <= 0) {
				mEOF = true;
				return 0;
			}
			const int32 framesToRead = (nk_int64(maxFrames) > remaining) ? int32(remaining) : maxFrames;

			const int32 chunkFrames = 4096;
			uint8 raw[4096 * 2 * 4]; // 4096 frames * 2 canaux * 4 octets max
			int32 totalRead = 0;
			while (totalRead < framesToRead) {
				const int32 wantFrames =
					(framesToRead - totalRead > chunkFrames) ? chunkFrames : (framesToRead - totalRead);
				const usize wantBytes = usize(wantFrames) * usize(bytesPerFrame);
				if (wantBytes > sizeof(raw))
					break;
				const usize got = mFile.Read(raw, wantBytes);
				if (got == 0) {
					mEOF = true;
					break;
				}
				const int32 frames = int32(got / usize(bytesPerFrame));
				if (frames == 0) {
					mEOF = true;
					break;
				}

				// Conversion BIG-ENDIAN vers float32. ⚠️ 8-bit AIFF = SIGNÉ (WAV 8-bit = non signé).
				float32 *dst = outBuf + usize(totalRead) * usize(mChannels);
				const uint8 *src = raw;
				const int32 cnt = frames * mChannels;
				if (mBitsPerSamp == 16) {
					for (int32 i = 0; i < cnt; ++i) {
						const int16 v = (int16)((uint16(src[0]) << 8) | uint16(src[1]));
						dst[i] = float32(v) * (1.0f / 32768.0f);
						src += 2;
					}
				} else if (mBitsPerSamp == 8) {
					for (int32 i = 0; i < cnt; ++i) {
						dst[i] = float32(int8(src[0])) * (1.0f / 128.0f);
						src += 1;
					}
				} else if (mBitsPerSamp == 24) {
					for (int32 i = 0; i < cnt; ++i) {
						int32 v = (int32(src[0]) << 16) | (int32(src[1]) << 8) | int32(src[2]);
						if (v & 0x00800000)
							v |= (int32)0xFF000000; // extension de signe
						dst[i] = float32(v) * (1.0f / 8388608.0f);
						src += 3;
					}
				} else if (mBitsPerSamp == 32) {
					for (int32 i = 0; i < cnt; ++i) {
						const int32 v =
							(int32(src[0]) << 24) | (int32(src[1]) << 16) | (int32(src[2]) << 8) | int32(src[3]);
						dst[i] = float32(v) * (1.0f / 2147483648.0f);
						src += 4;
					}
				} else {
					mEOF = true; // profondeur non gérée (ex. 20-bit non-octet-aligné)
					break;
				}

				totalRead += frames;
				mCurFrame += frames;
				if (frames < wantFrames) {
					mEOF = true;
					break;
				}
			}
			return totalRead;
		}

		bool NkAiffStream::Seek(nk_int64 frameIdx) noexcept {
			if (!mFile.IsOpen())
				return false;
			if (frameIdx < 0)
				frameIdx = 0;
			if (frameIdx > mFrameCount)
				frameIdx = mFrameCount;
			const int32 bytesPerFrame = (mBitsPerSamp / 8) * mChannels;
			mFile.Seek(mDataStart + frameIdx * bytesPerFrame, NkSeekOrigin::NK_BEGIN);
			mCurFrame = frameIdx;
			mEOF = (frameIdx >= mFrameCount);
			return true;
		}

		// ════════════════════════════════════════════════════════════════════
		//  NkMemoryStream (wrapper sur un NkAudioSample deja decode)
		// ════════════════════════════════════════════════════════════════════

		NkMemoryStream::NkMemoryStream(NkAudioSample sample) noexcept : mSample(sample), mCurFrame(0) {
		}

		NkMemoryStream::~NkMemoryStream() {
			// Libere le sample (l'allocateur stocke dans mSample.mAllocator)
			if (mSample.data) {
				NkAudioLoader::Free(mSample);
			}
		}

		int32 NkMemoryStream::ReadFrames(float32 *outBuf, int32 maxFrames) noexcept {
			if (!mSample.data || maxFrames <= 0)
				return 0;
			const nk_int64 remaining = nk_int64(mSample.frameCount) - mCurFrame;
			if (remaining <= 0)
				return 0;
			const int32 nFrames = (nk_int64(maxFrames) > remaining) ? int32(remaining) : maxFrames;
			const usize off = usize(mCurFrame) * usize(mSample.channels);
			const usize cnt = usize(nFrames) * usize(mSample.channels);
			::memcpy(outBuf, mSample.data + off, cnt * sizeof(float32));
			mCurFrame += nFrames;
			return nFrames;
		}

		bool NkMemoryStream::Seek(nk_int64 frameIdx) noexcept {
			if (!mSample.data)
				return false;
			if (frameIdx < 0)
				frameIdx = 0;
			if (frameIdx > nk_int64(mSample.frameCount))
				frameIdx = nk_int64(mSample.frameCount);
			mCurFrame = frameIdx;
			return true;
		}

		// ════════════════════════════════════════════════════════════════════
		//  Factory : detecte le format et instancie le stream approprie
		// ════════════════════════════════════════════════════════════════════

		// Compare `ext` (sous-chaine APRES le dernier '.') a `lower` (deja en minuscules),
		// insensible a la casse, exigeant la MEME longueur (pas de prefixe partiel).
		static bool ExtEquals(const char *ext, const char *lower) noexcept {
			usize i = 0;
			for (; ext[i] && lower[i]; ++i) {
				char c = ext[i];
				if (c >= 'A' && c <= 'Z')
					c = char(c - 'A' + 'a');
				if (c != lower[i])
					return false;
			}
			return ext[i] == 0 && lower[i] == 0;
		}

		// MP3 EMBARQUE dans un conteneur (MP4/MOV/WebM...) : rare (AAC est le codec standard
		// des MP4 réels), mais NkMP3Codec ne fournit PAS d'API de décodage incrémental (bit
		// reservoir géré en interne sur TOUT le buffer, cf. NkMP3Codec.h §Status) — impossible
		// de streamer paquet par paquet comme pour l'AAC/PCM (NkContainerAudioStream). On
		// concatène les paquets audio DÉMUXÉS (les octets MP3 bruts, dans l'ordre — les frames
		// MP3 successives forment un flux valide une fois mises bout à bout, même si leurs
		// offsets dans le FICHIER ne sont pas contigus à cause de l'entrelacement vidéo), puis
		// on décode EN UNE FOIS (RAM complète pour CETTE piste seulement — acceptable, cas rare).
		// Renvoie nullptr si la piste n'est pas MP3 ou si le décodage échoue.
		static NkIAudioStream *TryLoadMp3FromContainer(const char *path) noexcept {
			NkVector<nk_uint8> bytes;
			media::NkMediaInfo info;
			NkVector<media::NkMediaPacket> packets;
			if (!media::NkMediaDemux::ExtractAudioPacketsFile(path, bytes, info, packets))
				return nullptr;
			const media::NkMediaTrack *tr = info.FirstAudio();
			if (!tr || packets.Empty() || !(tr->codec == NkString("mp3")))
				return nullptr;

			usize total = 0;
			for (usize i = 0; i < packets.Size(); ++i)
				total += packets[i].size;
			uint8 *mp3Buf = static_cast<uint8 *>(memory::NkAlloc(total, nullptr, sizeof(uint8)));
			if (!mp3Buf)
				return nullptr;
			usize w = 0;
			for (usize i = 0; i < packets.Size(); ++i) {
				const media::NkMediaPacket &p = packets[i];
				if (p.offset + p.size > bytes.Size())
					continue; // paquet corrompu/tronqué -> saute (comme le chemin AAC)
				::memcpy(mp3Buf + w, bytes.Data() + p.offset, p.size);
				w += p.size;
			}
			NkAudioSample sample = NkMP3Codec::Decode(mp3Buf, w, nullptr);
			memory::NkFree(mp3Buf, nullptr);
			if (!sample.IsValid()) {
				logger.Info("[OpenAudioStream] MP3 embarque : decodage echec : {0}", path);
				return nullptr;
			}
			logger.Info("[OpenAudioStream] MP3 embarque decode (RAM complete, {0} paquets concatenes) : {1}",
						(long long)packets.Size(), path);
			return memory::NkGetDefaultAllocator().New<NkMemoryStream>(sample);
		}

		NkIAudioStream *OpenAudioStream(const char *path) noexcept {
			if (!path)
				return nullptr;

			// Detection par extension
			const char *ext = nullptr;
			for (const char *p = path; *p; ++p) {
				if (*p == '.')
					ext = p + 1;
			}
			if (!ext) {
				logger.Error("[OpenAudioStream] Extension manquante : {0}", path);
				return nullptr;
			}

			// Conteneurs VIDEO (piste audio streamee par paquets, jamais tout en RAM) :
			// couvre le cas d'usage principal (jouer le son D'UN MP4/MOV/WebM). AAC et PCM
			// (twos/sowt/lpcm) sont streames par NkContainerAudioStream ; MP3 embarque (rare) se
			// replie sur un decodage RAM complet (voir TryLoadMp3FromContainer, NkMP3Codec n'a
			// pas d'API incrementale) ; tout autre codec -> nullptr (le caller retombe ailleurs).
			if (ExtEquals(ext, "mp4") || ExtEquals(ext, "m4a") || ExtEquals(ext, "m4v") || ExtEquals(ext, "mov") ||
				ExtEquals(ext, "webm") || ExtEquals(ext, "mkv") || ExtEquals(ext, "3gp") || ExtEquals(ext, "3g2")) {
				auto *s = memory::NkGetDefaultAllocator().New<NkContainerAudioStream>();
				if (s->Open(path))
					return s;
				memory::NkGetDefaultAllocator().Delete(s);
				if (NkIAudioStream *mp3 = TryLoadMp3FromContainer(path))
					return mp3;
				return nullptr;
			}

			// WAV : streaming reel
			if ((ext[0] == 'w' || ext[0] == 'W') && (ext[1] == 'a' || ext[1] == 'A') &&
				(ext[2] == 'v' || ext[2] == 'V') && ext[3] == 0) {
				auto *s = memory::NkGetDefaultAllocator().New<NkWavStream>();
				if (!s->Open(path)) {
					memory::NkGetDefaultAllocator().Delete(s);
					return nullptr;
				}
				return s;
			}

			// AIFF/AIF (Apple) : streaming reel, miroir de WAV en big-endian (AIFC compresse
			// non gere -> NkAiffStream::Open echoue proprement, la boucle FLAC/MP3/OGG ci-dessous
			// ne le comprendrait pas non plus).
			if (ExtEquals(ext, "aiff") || ExtEquals(ext, "aif")) {
				auto *s = memory::NkGetDefaultAllocator().New<NkAiffStream>();
				if (!s->Open(path)) {
					memory::NkGetDefaultAllocator().Delete(s);
					return nullptr;
				}
				return s;
			}

			// FLAC / MP3 / OGG : decode complet puis NkMemoryStream
			// Utilise NkFile qui gere automatiquement AAssetManager Android :
			// un .flac dans androidassets() de l'APK est ouvert via AAsset.
			NkFile f;
			if (!f.Open(path, NkFileMode::NK_READ_BINARY)) {
				logger.Error("[OpenAudioStream] Impossible d'ouvrir : {0}", path);
				return nullptr;
			}
			usize size = usize(f.GetSize());
			uint8 *buf = static_cast<uint8 *>(memory::NkAlloc(size, nullptr, sizeof(uint8)));
			if (!buf) {
				f.Close();
				return nullptr;
			}
			f.Read(buf, size);
			f.Close();

			NkAudioSample sample{};
			if ((ext[0] == 'f' || ext[0] == 'F') && (ext[1] == 'l' || ext[1] == 'L') &&
				(ext[2] == 'a' || ext[2] == 'A') && (ext[3] == 'c' || ext[3] == 'C')) {
				sample = NkFLACCodec::Decode(buf, size, nullptr);
			} else if ((ext[0] == 'm' || ext[0] == 'M') && (ext[1] == 'p' || ext[1] == 'P') && ext[2] == '3' &&
					   ext[3] == 0) {
				sample = NkMP3Codec::Decode(buf, size, nullptr);
			} else if ((ext[0] == 'm' || ext[0] == 'M') && (ext[1] == 'p' || ext[1] == 'P') &&
					   (ext[2] == 'g' || ext[2] == 'G') && (ext[3] == 'a' || ext[3] == 'A')) {
				// .mpga = MPEG-1 Audio (variante extension .mp3)
				sample = NkMP3Codec::Decode(buf, size, nullptr);
			} else if ((ext[0] == 'o' || ext[0] == 'O') && (ext[1] == 'g' || ext[1] == 'G') &&
					   (ext[2] == 'g' || ext[2] == 'G') && ext[3] == 0) {
				sample = NkOGGVorbisCodec::Decode(buf, size, nullptr);
			}
			memory::NkFree(buf, nullptr);

			if (!sample.IsValid()) {
				logger.Error("[OpenAudioStream] Decode echec pour : {0}", path);
				return nullptr;
			}
			return memory::NkGetDefaultAllocator().New<NkMemoryStream>(sample);
		}

	} // namespace audio
} // namespace nkentseu
