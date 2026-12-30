/**
 * @file NkMp4H264Writer.cpp
 * @brief muxer MP4 (ISOBMFF) H.264 (avc1).
 *        ftyp (isom) + mdat (NAL longueur-préfixées) + moov (avc1/avcC + stbl + stss).
 *        Boxes big-endian. Réutilise le motif NkByteBuf/Box de NkMovWriter.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKMedia/Video/Containers/NkMp4H264Writer.h"

namespace nkentseu {
	namespace media {

		namespace {
			struct NkByteBuf {
					NkVector<uint8> d;

					void U8v(uint8 v) {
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

			void Box(NkByteBuf &out, char a, char b, char c, char e, const NkByteBuf &payload) {
				out.U32((uint32)(8 + payload.size()));
				out.Tag(a, b, c, e);
				out.Append(payload);
			}
		} // namespace

		bool NkMp4H264Writer::Open(const char *path, int32 width, int32 height, int32 fpsNum, int32 fpsDen) {
			if (width <= 0 || height <= 0 || fpsDen <= 0 || fpsNum <= 0)
				return false;
			const uint32 mode = (uint32)NkFileMode::NK_FileMode_Write | (uint32)NkFileMode::NK_FileMode_Binary |
								(uint32)NkFileMode::NK_FileMode_Truncate;
			if (!mFile.Open(path, (NkFileMode)mode))
				return false;
			mWidth = width;
			mHeight = height;
			mFpsNum = fpsNum;
			mFpsDen = fpsDen;
			mSizes.Clear();
			mOffsets.Clear();
			mSync.Clear();

			// ---- ftyp (isom + marques compatibles avc1) ----
			NkByteBuf ftyp;
			ftyp.Tag('i', 's', 'o', 'm');
			ftyp.U32(0x00000200);
			ftyp.Tag('i', 's', 'o', 'm');
			ftyp.Tag('i', 's', 'o', '2');
			ftyp.Tag('a', 'v', 'c', '1');
			ftyp.Tag('m', 'p', '4', '1');
			NkByteBuf out;
			Box(out, 'f', 't', 'y', 'p', ftyp);
			mFile.Write(out.d.Data(), out.size());

			// ---- mdat (streaming) : taille rapiécée à la fermeture ----
			mMdatSizePos = mFile.Tell();
			uint8 hdr[8] = {0, 0, 0, 0, 'm', 'd', 'a', 't'};
			mFile.Write(hdr, 8);
			mMdatStart = mFile.Tell();
			return true;
		}

		void NkMp4H264Writer::SetSps(const uint8 *data, uint32 size) {
			mSps.Clear();
			for (uint32 i = 0; i < size; ++i)
				mSps.PushBack(data[i]);
		}

		void NkMp4H264Writer::SetPps(const uint8 *data, uint32 size) {
			mPps.Clear();
			for (uint32 i = 0; i < size; ++i)
				mPps.PushBack(data[i]);
		}

		bool NkMp4H264Writer::WriteSample(const uint8 *data, uint32 size, bool sync) {
			if (!mFile.IsOpen() || data == nullptr)
				return false;
			const nk_int64 off = mFile.Tell();
			mFile.Write(data, size);
			mOffsets.PushBack((uint32)off);
			mSizes.PushBack(size);
			mSync.PushBack(sync ? 1 : 0);
			return true;
		}

		namespace {
			// Code compact mdhd : ISO-639-2 (3 lettres minuscules) → 15 bits ; sinon 'und'.
			uint16 PackLang(const char *l) {
				if (!l)
					return 0x55C4;
				const char c0 = l[0], c1 = l[0] ? l[1] : 0, c2 = (l[0] && l[1]) ? l[2] : 0;
				if (c0 < 'a' || c0 > 'z' || c1 < 'a' || c1 > 'z' || c2 < 'a' || c2 > 'z')
					return 0x55C4; // 'und' (le tag complet part dans la box elng)
				return (uint16)((((int32)c0 - 0x60) << 10) | (((int32)c1 - 0x60) << 5) | ((int32)c2 - 0x60));
			}

			void CopyLang(char *dst, const char *src) {
				int32 i = 0;
				if (src)
					for (; i < 23 && src[i]; ++i)
						dst[i] = src[i];
				dst[i] = 0;
			}
		} // namespace

		int32 NkMp4H264Writer::AddAudioTrack(int32 sampleRate, int32 channels, const char *lang3) {
			if (sampleRate <= 0 || channels <= 0)
				return -1;
			AudioTrk a;
			a.rate = sampleRate;
			a.channels = channels;
			a.lang = PackLang(lang3);
			CopyLang(a.langStr, lang3);
			mAudio.PushBack(a);
			return (int32)mAudio.Size() - 1;
		}

		void NkMp4H264Writer::AppendAudioPcm(int32 trackIdx, const int16 *interleaved, uint32 frames) {
			if (trackIdx < 0 || trackIdx >= (int32)mAudio.Size())
				return;
			AudioTrk &a = mAudio[trackIdx];
			const uint32 n = frames * (uint32)a.channels;
			for (uint32 i = 0; i < n; ++i) {
				const uint16 v = (uint16)interleaved[i];
				a.pcm.PushBack((uint8)(v & 0xFF)); // little-endian (sowt)
				a.pcm.PushBack((uint8)((v >> 8) & 0xFF));
			}
		}

		int32 NkMp4H264Writer::AddSubtitleTrack(const char *lang3) {
			SubTrk s;
			s.lang = PackLang(lang3);
			CopyLang(s.langStr, lang3);
			mSubs.PushBack(s);
			return (int32)mSubs.Size() - 1;
		}

		void NkMp4H264Writer::AddSubtitle(int32 trackIdx, const char *utf8, uint32 startMs, uint32 durMs) {
			if (trackIdx < 0 || trackIdx >= (int32)mSubs.Size() || !utf8)
				return;
			SubTrk &s = mSubs[trackIdx];
			// trou avant le sous-titre → échantillon vide (texte de longueur 0).
			if (startMs > s.lastEndMs) {
				s.data.PushBack(0);
				s.data.PushBack(0);
				s.sizes.PushBack(2);
				s.durs.PushBack(startMs - s.lastEndMs);
			}
			uint32 len = 0;
			while (utf8[len])
				++len;
			s.data.PushBack((uint8)((len >> 8) & 0xFF)); // u16 longueur texte (big-endian)
			s.data.PushBack((uint8)(len & 0xFF));
			for (uint32 i = 0; i < len; ++i)
				s.data.PushBack((uint8)utf8[i]);
			s.sizes.PushBack(2 + len);
			s.durs.PushBack(durMs);
			s.lastEndMs = startMs + durMs;
		}

		bool NkMp4H264Writer::Close() {
			if (!mFile.IsOpen())
				return false;
			if (mSps.Size() < 4 || mPps.Size() == 0)
				return false; // avcC exige SPS (≥4 octets) + PPS

			const uint32 nSamples = (uint32)mSizes.Size();
			const uint32 movieTs = 1000; // échelle de temps du film (ms)

			// ---- écrit dans mdat (après la vidéo) : blocs PCM audio puis blocs sous-titres ----
			for (int32 t = 0; t < (int32)mAudio.Size(); ++t) {
				AudioTrk &a = mAudio[t];
				a.offset = (uint32)mFile.Tell();
				if (a.pcm.Size() > 0)
					mFile.Write(a.pcm.Data(), (usize)a.pcm.Size());
				a.frames = (uint32)(a.pcm.Size() / (2 * (uint64)a.channels));
			}
			for (int32 t = 0; t < (int32)mSubs.Size(); ++t) {
				SubTrk &s = mSubs[t];
				s.offset = (uint32)mFile.Tell();
				if (s.data.Size() > 0)
					mFile.Write(s.data.Data(), (usize)s.data.Size());
			}

			const nk_int64 mdatEnd = mFile.Tell();
			// Rapièce la taille de mdat (couvre vidéo + audio + sous-titres).
			const uint32 mdatSize = (uint32)(mdatEnd - mMdatSizePos);
			mFile.Seek(mMdatSizePos, NkSeekOrigin::NK_SeekOrigin_Begin);
			uint8 sz[4] = {(uint8)(mdatSize >> 24), (uint8)(mdatSize >> 16), (uint8)(mdatSize >> 8), (uint8)mdatSize};
			mFile.Write(sz, 4);
			mFile.Seek(mdatEnd, NkSeekOrigin::NK_SeekOrigin_Begin);

			// Durées de piste → échelle film ; durée du film = max de toutes les pistes.
			const uint32 vTrackTs = (uint32)mFpsNum;
			const uint32 vDurTrack = nSamples * (uint32)mFpsDen; // en échelle piste vidéo
			const uint32 vDurMovie = (uint32)((uint64)nSamples * (uint64)mFpsDen * movieTs / (uint64)mFpsNum);
			uint32 movieDur = vDurMovie;
			for (int32 t = 0; t < (int32)mAudio.Size(); ++t) {
				const uint32 d = (uint32)((uint64)mAudio[t].frames * movieTs / (uint64)mAudio[t].rate);
				if (d > movieDur)
					movieDur = d;
			}
			for (int32 t = 0; t < (int32)mSubs.Size(); ++t) {
				if (mSubs[t].lastEndMs > movieDur)
					movieDur = mSubs[t].lastEndMs;
			}

			// ---- avcC (AVCDecoderConfigurationRecord) ----
			NkByteBuf avcc;
			avcc.U8v(1);	   // configurationVersion
			avcc.U8v(mSps[1]); // AVCProfileIndication (profile_idc)
			avcc.U8v(mSps[2]); // profile_compatibility (constraints)
			avcc.U8v(mSps[3]); // AVCLevelIndication (level_idc)
			avcc.U8v(0xFF);	   // 6 bits réservés + lengthSizeMinusOne = 3 (NAL sur 4 octets)
			avcc.U8v(0xE1);	   // 3 bits réservés + numOfSequenceParameterSets = 1
			avcc.U16((uint16)mSps.Size());
			avcc.Bytes(mSps.Data(), (usize)mSps.Size());
			avcc.U8v(1); // numOfPictureParameterSets
			avcc.U16((uint16)mPps.Size());
			avcc.Bytes(mPps.Data(), (usize)mPps.Size());

			// ---- stsd → avc1 (VisualSampleEntry) + avcC ----
			NkByteBuf visual;
			for (int i = 0; i < 6; ++i)
				visual.U8v(0); // reserved
			visual.U16(1);	   // data_reference_index
			visual.U16(0);	   // pre_defined
			visual.U16(0);	   // reserved
			visual.U32(0);	   // pre_defined[3]
			visual.U32(0);
			visual.U32(0);
			visual.U16((uint16)mWidth);
			visual.U16((uint16)mHeight);
			visual.U32(0x00480000); // horizresolution 72dpi
			visual.U32(0x00480000); // vertresolution
			visual.U32(0);			// reserved
			visual.U16(1);			// frame_count
			const char *cname = "Nkentseu H264";
			visual.U8v((uint8)13);
			for (int i = 0; i < 31; ++i)
				visual.U8v(i < 13 ? (uint8)cname[i] : 0);
			visual.U16(0x0018); // depth
			visual.U16(0xFFFF); // pre_defined = -1
			Box(visual, 'a', 'v', 'c', 'C', avcc);
			NkByteBuf avc1;
			Box(avc1, 'a', 'v', 'c', '1', visual);
			NkByteBuf stsd;
			stsd.U32(0); // version+flags
			stsd.U32(1); // entry count
			stsd.Append(avc1);

			// stts : nSamples de durée mFpsDen (échelle piste vidéo = mFpsNum).
			NkByteBuf stts;
			stts.U32(0);
			stts.U32(1);
			stts.U32(nSamples);
			stts.U32((uint32)mFpsDen);

			// stsc : un échantillon par chunk.
			NkByteBuf stsc;
			stsc.U32(0);
			stsc.U32(1);
			stsc.U32(1);
			stsc.U32(1);
			stsc.U32(1);

			// stsz : taille par échantillon.
			NkByteBuf stsz;
			stsz.U32(0);
			stsz.U32(0);
			stsz.U32(nSamples);
			for (uint32 i = 0; i < nSamples; ++i)
				stsz.U32(mSizes[i]);

			// stco : offsets.
			NkByteBuf stco;
			stco.U32(0);
			stco.U32(nSamples);
			for (uint32 i = 0; i < nSamples; ++i)
				stco.U32(mOffsets[i]);

			// stss : échantillons synchro (IDR), numéros 1-based.
			NkByteBuf syncList;
			uint32 nSync = 0;
			for (uint32 i = 0; i < nSamples; ++i)
				if (mSync[i]) {
					syncList.U32(i + 1);
					++nSync;
				}
			NkByteBuf stss;
			stss.U32(0);
			stss.U32(nSync);
			stss.Append(syncList);

			NkByteBuf stbl;
			Box(stbl, 's', 't', 's', 'd', stsd);
			Box(stbl, 's', 't', 't', 's', stts);
			Box(stbl, 's', 't', 's', 'c', stsc);
			Box(stbl, 's', 't', 's', 'z', stsz);
			Box(stbl, 's', 't', 'c', 'o', stco);
			if (nSync > 0 && nSync < nSamples)
				Box(stbl, 's', 't', 's', 's', stss); // sinon toutes synchro → box omise

			// ---- minf ----
			NkByteBuf vmhd;
			vmhd.U32(0x00000001);
			vmhd.U16(0);
			vmhd.U16(0);
			vmhd.U16(0);
			vmhd.U16(0);
			NkByteBuf drefUrl;
			drefUrl.U32(0x00000001);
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
			mdhd.U32(0);
			mdhd.U32(0);
			mdhd.U32(0);
			mdhd.U32(vTrackTs);
			mdhd.U32(vDurTrack);
			mdhd.U16(0x55C4); // langue (und)
			mdhd.U16(0);
			NkByteBuf hdlr;
			hdlr.U32(0);
			hdlr.U32(0);
			hdlr.Tag('v', 'i', 'd', 'e');
			hdlr.U32(0);
			hdlr.U32(0);
			hdlr.U32(0);
			const char *hn = "VideoHandler";
			for (int i = 0; i < 12; ++i)
				hdlr.U8v((uint8)hn[i]);
			hdlr.U8v(0);
			NkByteBuf mdia;
			Box(mdia, 'm', 'd', 'h', 'd', mdhd);
			Box(mdia, 'h', 'd', 'l', 'r', hdlr);
			Box(mdia, 'm', 'i', 'n', 'f', minf);

			// ---- tkhd ----
			const uint32 mtx[9] = {0x00010000, 0, 0, 0, 0x00010000, 0, 0, 0, 0x40000000};
			NkByteBuf tkhd;
			tkhd.U32(0x00000007);
			tkhd.U32(0);
			tkhd.U32(0);
			tkhd.U32(1); // track_id = 1 (vidéo)
			tkhd.U32(0);
			tkhd.U32(vDurMovie);
			tkhd.U32(0);
			tkhd.U32(0);
			tkhd.U16(0);
			tkhd.U16(0);
			tkhd.U16(0);
			tkhd.U16(0);
			for (int i = 0; i < 9; ++i)
				tkhd.U32(mtx[i]);
			tkhd.U32((uint32)mWidth << 16);
			tkhd.U32((uint32)mHeight << 16);
			NkByteBuf trak;
			Box(trak, 't', 'k', 'h', 'd', tkhd);
			Box(trak, 'm', 'd', 'i', 'a', mdia);

			// ---- pistes supplémentaires : audio (langues) puis sous-titres (tx3g) ----
			NkByteBuf extraTraks;
			int32 trackId = 2;

			for (int32 t = 0; t < (int32)mAudio.Size(); ++t) {
				const AudioTrk &a = mAudio[t];
				const uint32 aDurMovie = (uint32)((uint64)a.frames * movieTs / (uint64)a.rate);
				NkByteBuf aud; // sample entry 'sowt' (AudioSampleEntry v0)
				for (int i = 0; i < 6; ++i)
					aud.U8v(0);
				aud.U16(1);
				aud.U32(0);
				aud.U32(0);
				aud.U16((uint16)a.channels);
				aud.U16(16);
				aud.U16(0);
				aud.U16(0);
				aud.U32((uint32)a.rate << 16);
				NkByteBuf sowt;
				Box(sowt, 's', 'o', 'w', 't', aud);
				NkByteBuf astsd;
				astsd.U32(0);
				astsd.U32(1);
				astsd.Append(sowt);
				NkByteBuf astts;
				astts.U32(0);
				astts.U32(1);
				astts.U32(a.frames);
				astts.U32(1);
				NkByteBuf astsc;
				astsc.U32(0);
				astsc.U32(1);
				astsc.U32(1);
				astsc.U32(a.frames);
				astsc.U32(1);
				NkByteBuf astsz;
				astsz.U32(0);
				astsz.U32((uint32)(a.channels * 2));
				astsz.U32(a.frames);
				NkByteBuf astco;
				astco.U32(0);
				astco.U32(1);
				astco.U32(a.offset);
				NkByteBuf astbl;
				Box(astbl, 's', 't', 's', 'd', astsd);
				Box(astbl, 's', 't', 't', 's', astts);
				Box(astbl, 's', 't', 's', 'c', astsc);
				Box(astbl, 's', 't', 's', 'z', astsz);
				Box(astbl, 's', 't', 'c', 'o', astco);
				NkByteBuf smhd;
				smhd.U32(0);
				smhd.U16(0);
				smhd.U16(0);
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
				NkByteBuf amdhd;
				amdhd.U32(0);
				amdhd.U32(0);
				amdhd.U32(0);
				amdhd.U32((uint32)a.rate);
				amdhd.U32(a.frames);
				amdhd.U16(a.lang); // langue ISO-639-2
				amdhd.U16(0);
				NkByteBuf ahdlr;
				ahdlr.U32(0);
				ahdlr.U32(0);
				ahdlr.Tag('s', 'o', 'u', 'n');
				ahdlr.U32(0);
				ahdlr.U32(0);
				ahdlr.U32(0);
				const char *ahn = "SoundHandler";
				for (int i = 0; i < 12; ++i)
					ahdlr.U8v((uint8)ahn[i]);
				ahdlr.U8v(0);
				NkByteBuf amdia;
				Box(amdia, 'm', 'd', 'h', 'd', amdhd);
				if (a.langStr[0]) { // elng : tag de langue complet (BCP-47) — sans restriction
					NkByteBuf elng;
					elng.U32(0);
					for (int32 i = 0; a.langStr[i]; ++i)
						elng.U8v((uint8)a.langStr[i]);
					elng.U8v(0);
					Box(amdia, 'e', 'l', 'n', 'g', elng);
				}
				Box(amdia, 'h', 'd', 'l', 'r', ahdlr);
				Box(amdia, 'm', 'i', 'n', 'f', aminf);
				NkByteBuf atkhd;
				atkhd.U32(0x00000007);
				atkhd.U32(0);
				atkhd.U32(0);
				atkhd.U32((uint32)trackId++);
				atkhd.U32(0);
				atkhd.U32(aDurMovie);
				atkhd.U32(0);
				atkhd.U32(0);
				atkhd.U16(0);	   // layer
				atkhd.U16(1);	   // alternate_group = 1 (les pistes audio sont des alternatives = langues)
				atkhd.U16(0x0100); // volume
				atkhd.U16(0);
				for (int i = 0; i < 9; ++i)
					atkhd.U32(mtx[i]);
				atkhd.U32(0);
				atkhd.U32(0);
				NkByteBuf atrak;
				Box(atrak, 't', 'k', 'h', 'd', atkhd);
				Box(atrak, 'm', 'd', 'i', 'a', amdia);
				Box(extraTraks, 't', 'r', 'a', 'k', atrak);
			}

			for (int32 t = 0; t < (int32)mSubs.Size(); ++t) {
				const SubTrk &s = mSubs[t];
				const uint32 nSub = (uint32)s.sizes.Size();
				// sample entry 'tx3g' (TextSampleEntry) minimal + ftab.
				NkByteBuf tx;
				for (int i = 0; i < 6; ++i)
					tx.U8v(0);
				tx.U16(1);	  // data_reference_index
				tx.U32(0);	  // displayFlags
				tx.U8v(1);	  // horizontal-justification (centre)
				tx.U8v(0xFF); // vertical-justification (bas)
				tx.U8v(0);	  // background RGBA
				tx.U8v(0);
				tx.U8v(0);
				tx.U8v(0);
				tx.U16(0); // BoxRecord top/left/bottom/right
				tx.U16(0);
				tx.U16(0);
				tx.U16(0);
				tx.U16(0);	 // StyleRecord startChar
				tx.U16(0);	 // endChar
				tx.U16(1);	 // fontID
				tx.U8v(0);	 // faceStyleFlags
				tx.U8v(18);	 // fontSize
				tx.U8v(255); // texte RGBA (blanc opaque)
				tx.U8v(255);
				tx.U8v(255);
				tx.U8v(255);
				NkByteBuf ftab; // FontTableBox
				ftab.U16(1);	// entry count
				ftab.U16(1);	// fontID
				ftab.U8v(5);	// longueur nom
				ftab.U8v('S');
				ftab.U8v('e');
				ftab.U8v('r');
				ftab.U8v('i');
				ftab.U8v('f');
				Box(tx, 'f', 't', 'a', 'b', ftab);
				NkByteBuf tx3g;
				Box(tx3g, 't', 'x', '3', 'g', tx);
				NkByteBuf ststd;
				ststd.U32(0);
				ststd.U32(1);
				ststd.Append(tx3g);
				// stts : une entrée par échantillon (durée en ms).
				NkByteBuf ststts;
				ststts.U32(0);
				ststts.U32(nSub);
				for (uint32 i = 0; i < nSub; ++i) {
					ststts.U32(1);
					ststts.U32(s.durs[i]);
				}
				NkByteBuf ststsc;
				ststsc.U32(0);
				ststsc.U32(1);
				ststsc.U32(1);
				ststsc.U32(nSub);
				ststsc.U32(1);
				NkByteBuf ststsz;
				ststsz.U32(0);
				ststsz.U32(0); // tailles variables
				ststsz.U32(nSub);
				for (uint32 i = 0; i < nSub; ++i)
					ststsz.U32(s.sizes[i]);
				NkByteBuf ststco;
				ststco.U32(0);
				ststco.U32(1);
				ststco.U32(s.offset);
				NkByteBuf ststbl;
				Box(ststbl, 's', 't', 's', 'd', ststd);
				Box(ststbl, 's', 't', 't', 's', ststts);
				Box(ststbl, 's', 't', 's', 'c', ststsc);
				Box(ststbl, 's', 't', 's', 'z', ststsz);
				Box(ststbl, 's', 't', 'c', 'o', ststco);
				NkByteBuf nmhd;
				nmhd.U32(0); // Null Media Header
				NkByteBuf sdrefUrl;
				sdrefUrl.U32(0x00000001);
				NkByteBuf sdref;
				sdref.U32(0);
				sdref.U32(1);
				Box(sdref, 'u', 'r', 'l', ' ', sdrefUrl);
				NkByteBuf sdinf;
				Box(sdinf, 'd', 'r', 'e', 'f', sdref);
				NkByteBuf sminf;
				Box(sminf, 'n', 'm', 'h', 'd', nmhd);
				Box(sminf, 'd', 'i', 'n', 'f', sdinf);
				Box(sminf, 's', 't', 'b', 'l', ststbl);
				NkByteBuf smdhd;
				smdhd.U32(0);
				smdhd.U32(0);
				smdhd.U32(0);
				smdhd.U32(movieTs); // échelle = ms
				smdhd.U32(s.lastEndMs);
				smdhd.U16(s.lang);
				smdhd.U16(0);
				NkByteBuf shdlr;
				shdlr.U32(0);
				shdlr.U32(0);
				shdlr.Tag('t', 'e', 'x', 't');
				shdlr.U32(0);
				shdlr.U32(0);
				shdlr.U32(0);
				const char *shn = "SubtitleHandler";
				for (int i = 0; i < 15; ++i)
					shdlr.U8v((uint8)shn[i]);
				shdlr.U8v(0);
				NkByteBuf smdia;
				Box(smdia, 'm', 'd', 'h', 'd', smdhd);
				if (s.langStr[0]) { // elng : tag de langue complet (BCP-47) — sans restriction
					NkByteBuf elng;
					elng.U32(0);
					for (int32 i = 0; s.langStr[i]; ++i)
						elng.U8v((uint8)s.langStr[i]);
					elng.U8v(0);
					Box(smdia, 'e', 'l', 'n', 'g', elng);
				}
				Box(smdia, 'h', 'd', 'l', 'r', shdlr);
				Box(smdia, 'm', 'i', 'n', 'f', sminf);
				NkByteBuf stkhd;
				stkhd.U32(0x00000007);
				stkhd.U32(0);
				stkhd.U32(0);
				stkhd.U32((uint32)trackId++);
				stkhd.U32(0);
				stkhd.U32(s.lastEndMs);
				stkhd.U32(0);
				stkhd.U32(0);
				stkhd.U16(0); // layer
				stkhd.U16(2); // alternate_group = 2 (sous-titres alternatifs = langues)
				stkhd.U16(0); // volume
				stkhd.U16(0);
				for (int i = 0; i < 9; ++i)
					stkhd.U32(mtx[i]);
				stkhd.U32((uint32)mWidth << 16);
				stkhd.U32((uint32)mHeight << 16);
				NkByteBuf strak;
				Box(strak, 't', 'k', 'h', 'd', stkhd);
				Box(strak, 'm', 'd', 'i', 'a', smdia);
				Box(extraTraks, 't', 'r', 'a', 'k', strak);
			}

			// ---- mvhd ----
			NkByteBuf mvhd;
			mvhd.U32(0);
			mvhd.U32(0);
			mvhd.U32(0);
			mvhd.U32(movieTs);
			mvhd.U32(movieDur);
			mvhd.U32(0x00010000);
			mvhd.U16(0x0100);
			mvhd.U16(0);
			mvhd.U32(0);
			mvhd.U32(0);
			for (int i = 0; i < 9; ++i)
				mvhd.U32(mtx[i]);
			for (int i = 0; i < 6; ++i)
				mvhd.U32(0);
			mvhd.U32((uint32)trackId); // next_track_id

			NkByteBuf moov;
			Box(moov, 'm', 'v', 'h', 'd', mvhd);
			Box(moov, 't', 'r', 'a', 'k', trak);
			moov.Append(extraTraks);

			NkByteBuf out;
			Box(out, 'm', 'o', 'o', 'v', moov);
			mFile.Write(out.d.Data(), out.size());

			mFile.Close();
			return true;
		}

	} // namespace media
} // namespace nkentseu
