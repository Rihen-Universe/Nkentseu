/**
 * @file NkMovWriter.cpp
 * @brief muxer QuickTime/MP4 (ISOBMFF) MJPEG.
 *        Boxes big-endian. ftyp + mdat (frames JPEG) + moov (mvhd/trak/.../stbl).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKMedia/Video/Containers/NkMovWriter.h"

namespace nkentseu {
	namespace media {

		namespace {
			// --- Assembleur d'octets big-endian (pour construire moov en mémoire). ---
			struct NkByteBuf {
					NkVector<uint8> d;

					void U8(uint8 v) {
						d.PushBack(v);
					}

					void U16(uint16 v) {
						d.PushBack((uint8)(v >> 8));
						d.PushBack((uint8)(v & 0xFF));
					}

					void U32(uint32 v) {
						d.PushBack((uint8)(v >> 24));
						d.PushBack((uint8)((v >> 16) & 0xFF));
						d.PushBack((uint8)((v >> 8) & 0xFF));
						d.PushBack((uint8)(v & 0xFF));
					}

					void Tag(char a, char b, char c, char e) {
						d.PushBack((uint8)a);
						d.PushBack((uint8)b);
						d.PushBack((uint8)c);
						d.PushBack((uint8)e);
					}

					void Bytes(const uint8 *p, usize n) {
						for (usize i = 0; i < n; ++i)
							d.PushBack(p[i]);
					}

					void Append(const NkByteBuf &o) {
						for (uint64 i = 0; i < o.d.Size(); ++i)
							d.PushBack(o.d[i]);
					}

					usize size() const {
						return (usize)d.Size();
					}
			};

			// Enveloppe `payload` dans une box [size][type] et l'ajoute à `out`.
			void Box(NkByteBuf &out, char a, char b, char c, char e, const NkByteBuf &payload) {
				out.U32((uint32)(8 + payload.size()));
				out.Tag(a, b, c, e);
				out.Append(payload);
			}
		} // namespace

		bool NkMovWriter::Open(const char *path, int32 width, int32 height, int32 fpsNum, int32 fpsDen) {
			if (width <= 0 || height <= 0 || fpsDen <= 0 || fpsNum <= 0)
				return false;
			const uint32 mode =
				(uint32)NkFileMode::NK_FileMode_Write | (uint32)NkFileMode::NK_FileMode_Binary | (uint32)NkFileMode::NK_FileMode_Truncate;
			if (!mFile.Open(path, (NkFileMode)mode))
				return false;
			mWidth = width;
			mHeight = height;
			mFpsNum = fpsNum;
			mFpsDen = fpsDen;
			mSizes.Clear();
			mOffsets.Clear();
			mAudioChunkOff.Clear();
			mAudioChunkFrames.Clear();
			mAudioFrames = 0;

			// ---- ftyp ----
			NkByteBuf ftyp;
			ftyp.Tag('q', 't', ' ', ' '); // major brand QuickTime
			ftyp.U32(0x00000200);		  // minor version
			ftyp.Tag('q', 't', ' ', ' '); // compatible brand
			NkByteBuf out;
			Box(out, 'f', 't', 'y', 'p', ftyp);
			mFile.Write(out.d.Data(), out.size());

			// ---- mdat (streaming) : on écrit l'en-tête, taille rapiécée à la fermeture. ----
			mMdatSizePos = mFile.Tell();
			uint8 hdr[8] = {0, 0, 0, 0, 'm', 'd', 'a', 't'};
			mFile.Write(hdr, 8);
			mMdatStart = mFile.Tell();
			return true;
		}

		bool NkMovWriter::WriteFrame(const uint8 *data, uint32 size, bool /*keyframe*/) {
			if (!mFile.IsOpen() || data == nullptr)
				return false;
			const nk_int64 off = mFile.Tell();
			mFile.Write(data, size);
			mOffsets.PushBack((uint32)off);
			mSizes.PushBack(size);
			return true;
		}

		void NkMovWriter::SetAudio(int32 sampleRate, int32 channels) {
			if (sampleRate > 0 && channels > 0) {
				mAudioRate = sampleRate;
				mAudioChannels = channels;
			} else {
				mAudioRate = 0;
				mAudioChannels = 0;
			}
		}

		bool NkMovWriter::WriteAudio(const int16 *interleaved, uint32 frames) {
			if (!mFile.IsOpen() || interleaved == nullptr || frames == 0)
				return false;
			if (mAudioRate <= 0 || mAudioChannels <= 0)
				return false; // SetAudio non appelé

			const nk_int64 off = mFile.Tell();
			// PCM s16 little-endian ('sowt') — sérialisation explicite, indépendante de l'hôte.
			const uint32 n = frames * (uint32)mAudioChannels;
			NkVector<uint8> bytes;
			bytes.Reserve((uint64)n * 2);
			for (uint32 i = 0; i < n; ++i) {
				const uint16 v = (uint16)interleaved[i];
				bytes.PushBack((uint8)(v & 0xFF));
				bytes.PushBack((uint8)((v >> 8) & 0xFF));
			}
			mFile.Write(bytes.Data(), (usize)bytes.Size());
			mAudioChunkOff.PushBack((uint32)off);
			mAudioChunkFrames.PushBack(frames);
			mAudioFrames += frames;
			return true;
		}

		bool NkMovWriter::Close() {
			if (!mFile.IsOpen())
				return false;

			const nk_int64 mdatEnd = mFile.Tell();
			const uint32 nSamples = (uint32)mSizes.Size();

			// Rapièce la taille de mdat.
			const uint32 mdatSize = (uint32)(mdatEnd - mMdatSizePos);
			mFile.Seek(mMdatSizePos, NkSeekOrigin::NK_SeekOrigin_Begin);
			uint8 sz[4] = {(uint8)(mdatSize >> 24), (uint8)(mdatSize >> 16), (uint8)(mdatSize >> 8), (uint8)mdatSize};
			mFile.Write(sz, 4);
			mFile.Seek(mdatEnd, NkSeekOrigin::NK_SeekOrigin_Begin);

			// Échelle de temps = fpsNum ; durée d'un échantillon = fpsDen ; durée totale = nSamples*fpsDen.
			const uint32 timescale = (uint32)mFpsNum;
			const uint32 sampleDur = (uint32)mFpsDen;
			const uint32 duration = nSamples * sampleDur;

			// ---- stbl children ----
			// stsd : une entrée 'jpeg' (VisualSampleEntry).
			NkByteBuf visual;
			for (int i = 0; i < 6; ++i)
				visual.U8(0); // reserved
			visual.U16(1);	  // data_reference_index
			visual.U16(0);	  // version
			visual.U16(0);	  // revision
			visual.U32(0);	  // vendor
			visual.U32(0);	  // temporal quality
			visual.U32(512);  // spatial quality
			visual.U16((uint16)mWidth);
			visual.U16((uint16)mHeight);
			visual.U32(0x00480000); // horiz res 72dpi
			visual.U32(0x00480000); // vert res
			visual.U32(0);			// data size
			visual.U16(1);			// frame count
			// compressor name (pascal string, 32 octets)
			const char *cname = "Motion JPEG";
			visual.U8((uint8)11);
			for (int i = 0; i < 31; ++i)
				visual.U8(i < 11 ? (uint8)cname[i] : 0);
			visual.U16(24);		// depth
			visual.U16(0xFFFF); // color table id
			NkByteBuf jpegEntry;
			Box(jpegEntry, 'j', 'p', 'e', 'g', visual);
			NkByteBuf stsd;
			stsd.U32(0); // version+flags
			stsd.U32(1); // entry count
			stsd.Append(jpegEntry);

			// stts : nSamples avec durée sampleDur.
			NkByteBuf stts;
			stts.U32(0);
			stts.U32(1); // one entry
			stts.U32(nSamples);
			stts.U32(sampleDur);

			// stsc : tout dans un seul chunk (first_chunk=1, samples_per_chunk=nSamples, desc=1).
			NkByteBuf stsc;
			stsc.U32(0);
			stsc.U32(1);
			stsc.U32(1);
			stsc.U32(nSamples ? nSamples : 1);
			stsc.U32(1);

			// stsz : taille par échantillon.
			NkByteBuf stsz;
			stsz.U32(0);
			stsz.U32(0); // sample_size=0 → tailles individuelles
			stsz.U32(nSamples);
			for (uint32 i = 0; i < nSamples; ++i)
				stsz.U32(mSizes[i]);

			// stco : offset de chaque échantillon (un chunk par échantillon → offsets = ceux enregistrés).
			NkByteBuf stco;
			stco.U32(0);
			stco.U32(nSamples);
			for (uint32 i = 0; i < nSamples; ++i)
				stco.U32(mOffsets[i]);
			// NB : stsc dit "tout en 1 chunk" mais on liste chaque offset → on met stsc à 1 sample/chunk.
			// Corrige stsc pour 1 échantillon par chunk (cohérent avec stco par-échantillon).
			stsc.d.Clear();
			stsc.U32(0);
			stsc.U32(1);
			stsc.U32(1);
			stsc.U32(1);
			stsc.U32(1);

			NkByteBuf stbl;
			Box(stbl, 's', 't', 's', 'd', stsd);
			Box(stbl, 's', 't', 't', 's', stts);
			Box(stbl, 's', 't', 's', 'c', stsc);
			Box(stbl, 's', 't', 's', 'z', stsz);
			Box(stbl, 's', 't', 'c', 'o', stco);

			// ---- minf ----
			NkByteBuf vmhd;
			vmhd.U32(0x00000001); // version+flags (1)
			vmhd.U16(0);		  // graphics mode
			vmhd.U16(0);
			vmhd.U16(0);
			vmhd.U16(0); // opcolor
			NkByteBuf drefUrl;
			drefUrl.U32(0x00000001); // 'url ' flags = self-contained
			NkByteBuf dref;
			dref.U32(0);
			dref.U32(1);
			Box(dref, 'u', 'r', 'l', ' ', drefUrl);
			NkByteBuf dinf;
			Box(dinf, 'd', 'r', 'e', 'f', dref);
			NkByteBuf minf;
			Box(minf, 'v', 'm', 'h', 'd', vmhd);
			Box(minf, 'd', 'i', 'n', 'f', dinf);
			Box(minf, 's', 't', 'b', 'l', stbl);

			// ---- mdia ----
			NkByteBuf mdhd;
			mdhd.U32(0);		 // version+flags
			mdhd.U32(0);		 // creation
			mdhd.U32(0);		 // modification
			mdhd.U32(timescale); // timescale
			mdhd.U32(duration);	 // duration
			mdhd.U16(0x55C4);	 // language (und)
			mdhd.U16(0);		 // quality
			NkByteBuf hdlr;
			hdlr.U32(0);
			hdlr.U32(0);				  // component type
			hdlr.Tag('v', 'i', 'd', 'e'); // component subtype
			hdlr.U32(0);
			hdlr.U32(0);
			hdlr.U32(0);
			hdlr.U8(0); // name (empty pascal)
			NkByteBuf mdia;
			Box(mdia, 'm', 'd', 'h', 'd', mdhd);
			Box(mdia, 'h', 'd', 'l', 'r', hdlr);
			Box(mdia, 'm', 'i', 'n', 'f', minf);

			// ---- tkhd ----
			NkByteBuf tkhd;
			tkhd.U32(0x00000007); // flags: enabled|in movie|in preview
			tkhd.U32(0);
			tkhd.U32(0);		// creation/modification
			tkhd.U32(1);		// track id
			tkhd.U32(0);		// reserved
			tkhd.U32(duration); // duration (movie timescale = same here)
			tkhd.U32(0);
			tkhd.U32(0); // reserved
			tkhd.U16(0); // layer
			tkhd.U16(0); // alternate group
			tkhd.U16(0); // volume
			tkhd.U16(0); // reserved
			// matrix (identity)
			const uint32 mtx[9] = {0x00010000, 0, 0, 0, 0x00010000, 0, 0, 0, 0x40000000};
			for (int i = 0; i < 9; ++i)
				tkhd.U32(mtx[i]);
			tkhd.U32((uint32)mWidth << 16);	 // width (16.16)
			tkhd.U32((uint32)mHeight << 16); // height (16.16)
			NkByteBuf trak;
			Box(trak, 't', 'k', 'h', 'd', tkhd);
			Box(trak, 'm', 'd', 'i', 'a', mdia);

			// ---- trak audio PCM 'sowt' (optionnel) ----
			const bool hasAudio = (mAudioRate > 0 && mAudioChannels > 0 && mAudioChunkOff.Size() > 0);
			// Durée audio dans l'échelle du FILM (timescale vidéo).
			const uint32 aDurMovie = hasAudio ? (uint32)(mAudioFrames * (uint64)timescale / (uint64)mAudioRate) : 0;
			const uint32 movieDur = (aDurMovie > duration) ? aDurMovie : duration;
			NkByteBuf atrak;
			if (hasAudio) {
				const uint32 nChunks = (uint32)mAudioChunkOff.Size();

				// stsd : AudioSampleEntry v0 'sowt' (PCM s16 LE).
				NkByteBuf aud;
				for (int i = 0; i < 6; ++i)
					aud.U8(0);					   // reserved
				aud.U16(1);						   // data_reference_index
				aud.U16(0);						   // version
				aud.U16(0);						   // revision
				aud.U32(0);						   // vendor
				aud.U16((uint16)mAudioChannels);   // channel count
				aud.U16(16);					   // sample size (bits)
				aud.U16(0);						   // compression id
				aud.U16(0);						   // packet size
				aud.U32((uint32)mAudioRate << 16); // sample rate (16.16)
				NkByteBuf sowt;
				Box(sowt, 's', 'o', 'w', 't', aud);
				NkByteBuf astsd;
				astsd.U32(0);
				astsd.U32(1);
				astsd.Append(sowt);

				// stts : mAudioFrames échantillons de durée 1 (échelle piste = sampleRate).
				NkByteBuf astts;
				astts.U32(0);
				astts.U32(1);
				astts.U32((uint32)mAudioFrames);
				astts.U32(1);

				// stsc : trames par chunk — une entrée par CHANGEMENT (runs compactés).
				NkByteBuf astscEntries;
				uint32 nStscEntries = 0;
				for (uint32 i = 0; i < nChunks; ++i) {
					if (i == 0 || mAudioChunkFrames[i] != mAudioChunkFrames[i - 1]) {
						astscEntries.U32(i + 1);				// first_chunk (1-based)
						astscEntries.U32(mAudioChunkFrames[i]); // samples_per_chunk
						astscEntries.U32(1);					// sample_description_index
						++nStscEntries;
					}
				}
				NkByteBuf astsc;
				astsc.U32(0);
				astsc.U32(nStscEntries);
				astsc.Append(astscEntries);

				// stsz : taille constante = un bloc PCM (channels*2 octets).
				NkByteBuf astsz;
				astsz.U32(0);
				astsz.U32((uint32)(mAudioChannels * 2));
				astsz.U32((uint32)mAudioFrames);

				// stco : offset de chaque chunk audio.
				NkByteBuf astco;
				astco.U32(0);
				astco.U32(nChunks);
				for (uint32 i = 0; i < nChunks; ++i)
					astco.U32(mAudioChunkOff[i]);

				NkByteBuf astbl;
				Box(astbl, 's', 't', 's', 'd', astsd);
				Box(astbl, 's', 't', 't', 's', astts);
				Box(astbl, 's', 't', 's', 'c', astsc);
				Box(astbl, 's', 't', 's', 'z', astsz);
				Box(astbl, 's', 't', 'c', 'o', astco);

				// minf audio : smhd + dinf + stbl.
				NkByteBuf smhd;
				smhd.U32(0); // version+flags
				smhd.U16(0); // balance
				smhd.U16(0); // reserved
				NkByteBuf adrefUrl;
				adrefUrl.U32(0x00000001);
				NkByteBuf adref;
				adref.U32(0);
				adref.U32(1);
				Box(adref, 'u', 'r', 'l', ' ', adrefUrl);
				NkByteBuf adinf;
				Box(adinf, 'd', 'r', 'e', 'f', adref);
				NkByteBuf aminf;
				Box(aminf, 's', 'm', 'h', 'd', smhd);
				Box(aminf, 'd', 'i', 'n', 'f', adinf);
				Box(aminf, 's', 't', 'b', 'l', astbl);

				// mdia audio : mdhd (échelle = sampleRate) + hdlr 'soun' + minf.
				NkByteBuf amdhd;
				amdhd.U32(0);
				amdhd.U32(0);
				amdhd.U32(0);
				amdhd.U32((uint32)mAudioRate);
				amdhd.U32((uint32)mAudioFrames);
				amdhd.U16(0x55C4); // language (und)
				amdhd.U16(0);
				NkByteBuf ahdlr;
				ahdlr.U32(0);
				ahdlr.U32(0);
				ahdlr.Tag('s', 'o', 'u', 'n');
				ahdlr.U32(0);
				ahdlr.U32(0);
				ahdlr.U32(0);
				ahdlr.U8(0); // name (empty pascal)
				NkByteBuf amdia;
				Box(amdia, 'm', 'd', 'h', 'd', amdhd);
				Box(amdia, 'h', 'd', 'l', 'r', ahdlr);
				Box(amdia, 'm', 'i', 'n', 'f', aminf);

				// tkhd audio (durée en échelle film, volume plein).
				NkByteBuf atkhd;
				atkhd.U32(0x00000007);
				atkhd.U32(0);
				atkhd.U32(0);
				atkhd.U32(2); // track id
				atkhd.U32(0);
				atkhd.U32(aDurMovie);
				atkhd.U32(0);
				atkhd.U32(0);
				atkhd.U16(0);	   // layer
				atkhd.U16(0);	   // alternate group
				atkhd.U16(0x0100); // volume
				atkhd.U16(0);
				for (int i = 0; i < 9; ++i)
					atkhd.U32(mtx[i]);
				atkhd.U32(0); // width
				atkhd.U32(0); // height
				Box(atrak, 't', 'k', 'h', 'd', atkhd);
				Box(atrak, 'm', 'd', 'i', 'a', amdia);
			}

			// ---- mvhd ----
			NkByteBuf mvhd;
			mvhd.U32(0);
			mvhd.U32(0);
			mvhd.U32(0);		  // creation/modification
			mvhd.U32(timescale);  // timescale
			mvhd.U32(movieDur);	  // duration (max de toutes les pistes)
			mvhd.U32(0x00010000); // preferred rate
			mvhd.U16(0x0100);	  // preferred volume
			mvhd.U16(0);
			mvhd.U32(0);
			mvhd.U32(0); // reserved
			for (int i = 0; i < 9; ++i)
				mvhd.U32(mtx[i]);
			for (int i = 0; i < 6; ++i)
				mvhd.U32(0);			  // pre-defined
			mvhd.U32(hasAudio ? 3u : 2u); // next track id

			NkByteBuf moov;
			Box(moov, 'm', 'v', 'h', 'd', mvhd);
			Box(moov, 't', 'r', 'a', 'k', trak);
			if (hasAudio)
				Box(moov, 't', 'r', 'a', 'k', atrak);

			NkByteBuf out;
			Box(out, 'm', 'o', 'o', 'v', moov);
			mFile.Write(out.d.Data(), out.size());

			mFile.Close();
			return true;
		}

	} // namespace media
} // namespace nkentseu
