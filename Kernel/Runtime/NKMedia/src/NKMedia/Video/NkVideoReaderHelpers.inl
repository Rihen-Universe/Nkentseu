/**
 * @file NkVideoReaderHelpers.inl
 * @brief Les aides internes du lecteur vidéo : exécution parallèle locale, cadence MPEG-2, pages Ogg, repérage
 *        de l'Annex B HEVC, entiers variables EBML et pistes WebM, paquets et tables du flux de transport MPEG.
 * @note Morceau de NkVideoReader.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms
 *       nkentseu::media ; il ne se compile pas seul et ne s'inclut nulle part ailleurs.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

		namespace {

			// =================================================================
			// Parallel-for local (même pattern que NkHevcCtu) : conversion
			// YUV→RGBA par BANDES de lignes : chaque bande écrit des lignes de
			// sortie DISJOINTES à partir d'une entrée en lecture seule → le
			// résultat est identique quel que soit l'ordonnancement (bit-exact,
			// déterministe). Pool dédié au lecteur vidéo.
			// =================================================================
			threading::NkThreadPool &ReaderPool() {
				static threading::NkThreadPool pool(0u); // 0 = auto (cœurs logiques)
				return pool;
			}

			inline void ReaderCpuRelax() {
#ifdef NK_VIDEOREADER_X86_PAUSE
				_mm_pause();
#endif
			}

			template <typename F> void ReaderParallelRun(int32 count, int32 threadsTotal, F &&fn) {
				if (count <= 0)
					return;
				const int32 maxT = (int32)ReaderPool().GetNumWorkers() + 1;
				if (threadsTotal > maxT)
					threadsTotal = maxT;
				const int32 helpers = (threadsTotal < count ? threadsTotal : count) - 1;
				if (helpers <= 0) {
					for (int32 i = 0; i < count; ++i)
						fn(i);
					return;
				}
				NkAtomic<int32> next(0);
				NkAtomic<int32> done(0);
				NkAtomic<int32> exited(0);
				auto work = [&]() {
					for (;;) {
						const int32 i = next.FetchAdd(1);
						if (i >= count)
							break;
						fn(i);
						done.FetchAdd(1);
					}
				};
				for (int32 h = 0; h < helpers; ++h) {
					ReaderPool().Enqueue([&work, &exited]() {
						work();
						exited.FetchAdd(1);
					});
				}
				work();
				// Les helpers référencent la pile de cet appel : attendre leur SORTIE.
				while (done.Load() < count || exited.Load() < helpers)
					ReaderCpuRelax();
			}

			// =================================================================
			// (14/12/2026, unkeny-video, V1) LA MATRICE ET LA PLAGE DU FLUX
			// Avant, tout flux était converti en BT.601 : une vidéo HD (BT.709, la norme de tout
			// ce qui dépasse 576 lignes : la vidéo de Rihen, les VP9 du navigateur, les VFX de
			// NKORA) sortait aux couleurs décalées, jusqu'à 30 niveaux mesurés sur une mire (le
			// vert trop saturé). La matrice vient maintenant du flux : H.264 VUI
			// matrix_coefficients, VP9 color_space ; la plage aussi (VUI video_full_range_flag,
			// VP9 color_range). Un flux qui ne dit rien reste en BT.601, comme ffmpeg.
			// Coefficients en virgule fixe 8.8, tirés de Kr et Kb (R = Y + 2(1-Kr) Cr ;
			// B = Y + 2(1-Kb) Cb ; G = Y - 2Kb(1-Kb)/Kg Cb - 2Kr(1-Kr)/Kg Cr), mis à l'échelle
			// 255/219 (Y) et 255/224 (Cb, Cr) en plage limitée. Les deux lignes BT.601 sont
			// EXACTEMENT les entiers d'avant (298, 409, 100, 208, 516 et 359, 88, 183, 454) : un
			// flux BT.601 sort au bit près comme avant.
			// =================================================================
			enum class NkYuvMatrix : int32 {
				NK_YuvMatrix_BT601 = 0,
				NK_YuvMatrix_BT709,
				NK_YuvMatrix_BT2020,
				NK_YuvMatrix_SMPTE240,
				NK_YuvMatrix_Count
			};

			struct NkCoefsYuv {
					int32 kY;	///< gain de Y (8.8)
					int32 decY; ///< 16 en plage limitée, 0 en pleine plage
					int32 kRV, kGU, kGV, kBU;
			};

			const NkCoefsYuv &CoefsDe(NkYuvMatrix m, bool fullRange) {
				static const NkCoefsYuv kTable[static_cast<int32>(NkYuvMatrix::NK_YuvMatrix_Count)][2] = {
					{{298, 16, 409, 100, 208, 516}, {256, 0, 359, 88, 183, 454}}, // BT.601 (Kr 0,299 ; Kb 0,114)
					{{298, 16, 459, 55, 136, 541}, {256, 0, 403, 48, 120, 475}},  // BT.709 (Kr 0,2126 ; Kb 0,0722)
					{{298, 16, 430, 48, 167, 548},
					 {256, 0, 377, 42, 146, 482}}, // BT.2020 non constant (Kr 0,2627 ; Kb 0,0593)
					{{298, 16, 459, 66, 139, 532}, {256, 0, 403, 58, 122, 467}}, // SMPTE 240M (Kr 0,212 ; Kb 0,087)
				};
				int32 i = static_cast<int32>(m);
				if (i < 0 || i >= static_cast<int32>(NkYuvMatrix::NK_YuvMatrix_Count))
					i = 0;
				return kTable[i][fullRange ? 1 : 0];
			}

			/// H.264 / HEVC (ISO 23091-2, matrix_coefficients) : 1 BT.709 ; 7 SMPTE 240M ; 9 et 10 BT.2020
			/// (10, la luminance constante, approchée par la non constante) ; 5, 6, 2 (non précisé) et le
			/// reste : BT.601.
			NkYuvMatrix MatrixFromH264(int32 matrixCoeffs) {
				switch (matrixCoeffs) {
					case 1:
						return NkYuvMatrix::NK_YuvMatrix_BT709;
					case 7:
						return NkYuvMatrix::NK_YuvMatrix_SMPTE240;
					case 9:
					case 10:
						return NkYuvMatrix::NK_YuvMatrix_BT2020;
					default:
						return NkYuvMatrix::NK_YuvMatrix_BT601;
				}
			}

			/// VP9 (spec 7.2, color_space) : 2 CS_BT_709 ; 4 CS_SMPTE_240 ; 5 CS_BT_2020 ; 0 (inconnu),
			/// 1 CS_BT_601, 3 CS_SMPTE_170 et le reste : BT.601. (7, CS_RGB, n'existe qu'en 4:4:4, profils
			/// 1 et 3, que ce lecteur ne sort pas.)
			NkYuvMatrix MatrixFromVp9(int32 colorSpace) {
				switch (colorSpace) {
					case 2:
						return NkYuvMatrix::NK_YuvMatrix_BT709;
					case 4:
						return NkYuvMatrix::NK_YuvMatrix_SMPTE240;
					case 5:
						return NkYuvMatrix::NK_YuvMatrix_BT2020;
					default:
						return NkYuvMatrix::NK_YuvMatrix_BT601;
				}
			}

			const char *MatrixName(NkYuvMatrix m) {
				switch (m) {
					case NkYuvMatrix::NK_YuvMatrix_BT709:
						return "bt709";
					case NkYuvMatrix::NK_YuvMatrix_BT2020:
						return "bt2020";
					case NkYuvMatrix::NK_YuvMatrix_SMPTE240:
						return "smpte240";
					default:
						return "bt601";
				}
			}

			inline uint8 ClampByte(int32 v) {
				return static_cast<uint8>(v < 0 ? 0 : (v > 255 ? 255 : v));
			}

			/// Un pixel YUV (8 bits) en RGBA opaque, dans `o` (4 octets).
			inline void YuvToRgba(const NkCoefsYuv &k, int32 Y, int32 U, int32 V, uint8 *o) {
				const int32 C = (Y - k.decY) * k.kY, D = U - 128, E = V - 128;
				o[0] = ClampByte((C + k.kRV * E + 128) >> 8);
				o[1] = ClampByte((C - k.kGU * D - k.kGV * E + 128) >> 8);
				o[2] = ClampByte((C + k.kBU * D + 128) >> 8);
				o[3] = 255;
			}

			inline uint32 RdU32LE(const uint8 *p) {
				return (uint32)p[0] | ((uint32)p[1] << 8) | ((uint32)p[2] << 16) | ((uint32)p[3] << 24);
			}

			inline int32 RdI32LE(const uint8 *p) {
				return (int32)RdU32LE(p);
			}

			inline bool Tag(const uint8 *p, char a, char b, char c, char d) {
				return p[0] == (uint8)a && p[1] == (uint8)b && p[2] == (uint8)c && p[3] == (uint8)d;
			}

			// ISOBMFF (MP4/MOV) = big-endian.
			inline uint32 RdU32BE(const uint8 *p) {
				return ((uint32)p[0] << 24) | ((uint32)p[1] << 16) | ((uint32)p[2] << 8) | (uint32)p[3];
			}

			inline uint16 RdU16BE(const uint8 *p) {
				return (uint16)(((uint16)p[0] << 8) | (uint16)p[1]);
			}

			inline uint64 RdU64BE(const uint8 *p) {
				return ((uint64)RdU32BE(p) << 32) | (uint64)RdU32BE(p + 4);
			}

			enum class NkBackend {
				NK_Backend_None,
				NK_Backend_AVI,
				NK_Backend_MOV,
				NK_Backend_WebM,
				NK_Backend_TS,
				NK_Backend_FLV,
				NK_Backend_IVF,
				NK_Backend_HEVC_Annex_B,
				NK_Backend_MPEG2_ES,
				NK_Backend_OGV,
				NK_Backend_Sequence
			};
			enum class NkCodec {
				NK_Codec_None,
				NK_Codec_MJPEG,
				NK_Codec_Raw_RGB,
				NK_Codec_H264,
				NK_Codec_VP8,
				NK_Codec_VP9,
				NK_Codec_HEVC,
				NK_Codec_MPEG2,
				NK_Codec_Theora,
				NK_Codec_AV1
			};

			// Table 6-4 ISO/IEC 13818-2 : frame_rate_code (sequence header) -> cadence.
			double Mpeg2FrameRateFromCode(int32 code) {
				switch (code) {
					case 1:
						return 24000.0 / 1001.0;
					case 2:
						return 24.0;
					case 3:
						return 25.0;
					case 4:
						return 30000.0 / 1001.0;
					case 5:
						return 30.0;
					case 6:
						return 50.0;
					case 7:
						return 60000.0 / 1001.0;
					case 8:
						return 60.0;
				}
				return 0.0;
			}

			// ── Ogg : parse minimal d'une page (pour compter les paquets Theora + lire le
			// fps de l'en-tête d'identification ; le DÉCODAGE passe par NkTheoraDecoder qui
			// a son propre parseur Ogg complet). En-tête fixe 27 octets + table de lacing.
			struct NkOggPageView {
					uint32 serial = 0;
					uint8 headerType = 0;
					int32 nsegs = 0;
					const uint8 *segTable = nullptr;
					usize payloadOffset = 0;
					usize next = 0;
			};

			bool OggReadPage(const uint8 *d, usize n, usize pos, NkOggPageView &pg) {
				if (pos + 27 > n || d[pos] != 'O' || d[pos + 1] != 'g' || d[pos + 2] != 'g' || d[pos + 3] != 'S')
					return false;
				pg.headerType = d[pos + 5];
				pg.serial = RdU32LE(d + pos + 14);
				pg.nsegs = (int32)d[pos + 26];
				if (pos + 27 + (usize)pg.nsegs > n)
					return false;
				pg.segTable = d + pos + 27;
				usize payload = 0;
				for (int32 i = 0; i < pg.nsegs; ++i)
					payload += pg.segTable[i];
				pg.payloadOffset = pos + 27 + (usize)pg.nsegs;
				if (pg.payloadOffset + payload > n)
					return false;
				pg.next = pg.payloadOffset + payload;
				return true;
			}

			// Détecte un flux élémentaire HEVC Annex-B brut (.265/.hevc) : start code
			// (00 00 01 / 00 00 00 01) suivi d'un en-tête NAL HEVC (2 octets) : on exige la
			// présence d'un VPS (type 32) ou d'un SPS (type 33) en couche de base pour
			// distinguer d'un ES H.264 (dont les octets d'en-tête NAL, 1 seul, ne donnent
			// jamais ces types HEVC), et de tout autre format. nal_unit_type = (byte0>>1)&0x3F,
			// nuh_layer_id = ((byte0&1)<<5)|(byte1>>3) : on n'accepte que la couche 0.
			bool LooksLikeHevcAnnexB(const uint8 *d, usize n) {
				usize p = 0;
				int32 checked = 0;
				while (p + 5 < n && checked < 256) {
					const bool sc3 = (d[p] == 0 && d[p + 1] == 0 && d[p + 2] == 1);
					const bool sc4 = (d[p] == 0 && d[p + 1] == 0 && d[p + 2] == 0 && d[p + 3] == 1);
					if (!sc3 && !sc4) {
						++p;
						continue;
					}
					const usize ns = sc4 ? p + 4 : p + 3;
					if (ns + 1 >= n)
						break;
					const uint8 b0 = d[ns], b1 = d[ns + 1];
					const int32 forbidden = b0 >> 7;
					const int32 type = (b0 >> 1) & 0x3F;
					const int32 layer = ((b0 & 1) << 5) | (b1 >> 3);
					if (forbidden == 0 && layer == 0 && (type == 32 || type == 33))
						return true;
					p = ns;
					++checked;
				}
				return false;
			}

			// Référence d'une image encodée dans le buffer fichier (offset+taille).
			struct NkFrameRef {
					usize offset = 0;
					usize size = 0;
			};

			// ── EBML (Matroska/WebM) : primitives et parseurs de PISTE VIDÉO ──────────────
			// Dupliquées ici (pas partagées avec NkMediaProbe/NkMediaDemux qui ont les leurs) par
			// cohérence avec le reste du fichier : NkVideoReader ne dépend d'aucun autre parseur.
			int32 EbmlReadVint(const uint8 *p, usize avail, uint64 &value, bool keepMarker) {
				if (avail == 0)
					return 0;
				uint8 b = p[0];
				int32 len = 0;
				uint8 mask = 0x80;
				for (int32 i = 0; i < 8; ++i) {
					if (b & mask) {
						len = i + 1;
						break;
					}
					mask >>= 1;
				}
				if (len == 0 || (usize)len > avail)
					return 0;
				uint64 v = keepMarker ? b : (uint64)(b & (0xFF >> len));
				for (int32 i = 1; i < len; ++i)
					v = (v << 8) | p[i];
				value = v;
				return len;
			}

			uint64 EbmlReadUint(const uint8 *p, usize len) {
				uint64 v = 0;
				for (usize i = 0; i < len && i < 8; ++i)
					v = (v << 8) | p[i];
				return v;
			}

			struct NkWebmVideoTrackInfo {
					int64 num = -1;
					int32 type = 0;
					NkString codecId;
					NkVector<nk_uint8> codecPriv;
					int32 width = 0, height = 0;
			};

			// Cherche la 1re piste VIDÉO (TrackType==1) dans Segment/Tracks/TrackEntry : numéro,
			// CodecID, CodecPrivate (= AVCDecoderConfigurationRecord pour V_MPEG4/ISO/AVC, MÊMES
			// octets que la boîte avcC ISOBMFF, sans le wrapper de boîte), dimensions.
			void WalkWebmTracks(const uint8 *base, usize start, usize end, NkWebmVideoTrackInfo *found,
								NkWebmVideoTrackInfo *cur, int32 depth) {
				if (depth > 10 || (found && found->num >= 0))
					return;
				usize pos = start;
				while (pos < end) {
					uint64 id = 0, sz = 0;
					int32 il = EbmlReadVint(base + pos, end - pos, id, true);
					if (il <= 0)
						break;
					int32 sl = EbmlReadVint(base + pos + il, end - pos - il, sz, false);
					if (sl <= 0)
						break;
					const usize ds = pos + il + sl;
					const uint64 allOnes = (1ULL << (7 * sl)) - 1;
					const usize de = (sz == allOnes || ds + (usize)sz > end) ? end : ds + (usize)sz;
					if (id == 0x18538067ULL || id == 0x1654AE6BULL) { // Segment, Tracks
						WalkWebmTracks(base, ds, de, found, nullptr, depth + 1);
					} else if (id == 0xAEULL) { // TrackEntry
						NkWebmVideoTrackInfo t;
						WalkWebmTracks(base, ds, de, found, &t, depth + 1);
						if (t.type == 1 && t.num >= 0 && found && found->num < 0)
							*found = t;
					} else if (id == 0xE0ULL || id == 0xE1ULL) { // Video / Audio (sous TrackEntry)
						WalkWebmTracks(base, ds, de, found, cur, depth + 1);
					} else if (cur != nullptr) {
						if (id == 0x83ULL) { // TrackType
							cur->type = (int32)EbmlReadUint(base + ds, de - ds);
						} else if (id == 0xD7ULL) { // TrackNumber
							cur->num = (int64)EbmlReadUint(base + ds, de - ds);
						} else if (id == 0x86ULL) { // CodecID
							usize l = de - ds;
							if (l > 63)
								l = 63;
							char buf[64];
							for (usize i = 0; i < l; ++i)
								buf[i] = (char)base[ds + i];
							buf[l] = 0;
							cur->codecId = NkString(buf);
						} else if (id == 0x63A2ULL) { // CodecPrivate
							for (usize i = ds; i < de; ++i)
								cur->codecPriv.PushBack(base[i]);
						} else if (id == 0xB0ULL) { // PixelWidth
							cur->width = (int32)EbmlReadUint(base + ds, de - ds);
						} else if (id == 0xBAULL) { // PixelHeight
							cur->height = (int32)EbmlReadUint(base + ds, de - ds);
						}
					}
					pos = de;
				}
			}

			// Parcourt les Clusters et sort les SimpleBlock/Block de la piste vidéo (offset+taille
			// dans `outFrames`, horodatage réel en ms dans `outTs`, requis pour dériver `info.fps`
			// puisqu'EBML ne fournit pas d'équivalent direct à `stts` de l'ISOBMFF). Miroir de
			// `NkMediaDemux::WalkClusters` (audio) : pas de lacing géré (quasi jamais utilisé pour
			// la vidéo, c'est une optimisation de petits paquets audio).
			void WalkWebmVideoClusters(const uint8 *base, usize start, usize end, int64 videoNum, uint64 clusterTs,
									   NkVector<NkFrameRef> &outFrames, NkVector<int64> &outTs, int32 depth) {
				if (depth > 10)
					return;
				usize pos = start;
				uint64 curClusterTs = clusterTs;
				while (pos < end) {
					uint64 id = 0, sz = 0;
					int32 il = EbmlReadVint(base + pos, end - pos, id, true);
					if (il <= 0)
						break;
					int32 sl = EbmlReadVint(base + pos + il, end - pos - il, sz, false);
					if (sl <= 0)
						break;
					const usize ds = pos + il + sl;
					const uint64 allOnes = (1ULL << (7 * sl)) - 1;
					const usize de = (sz == allOnes || ds + (usize)sz > end) ? end : ds + (usize)sz;
					if (id == 0x18538067ULL) { // Segment
						WalkWebmVideoClusters(base, ds, de, videoNum, curClusterTs, outFrames, outTs, depth + 1);
					} else if (id == 0x1F43B675ULL) { // Cluster
						WalkWebmVideoClusters(base, ds, de, videoNum, 0, outFrames, outTs, depth + 1);
					} else if (id == 0xE7ULL) { // Timestamp (du cluster)
						curClusterTs = EbmlReadUint(base + ds, de - ds);
					} else if (id == 0xA0ULL) { // BlockGroup
						WalkWebmVideoClusters(base, ds, de, videoNum, curClusterTs, outFrames, outTs, depth + 1);
					} else if (id == 0xA3ULL || id == 0xA1ULL) { // SimpleBlock / Block
						uint64 trackNum = 0;
						int32 tl = EbmlReadVint(base + ds, de - ds, trackNum, false);
						if (tl > 0 && ds + (usize)tl + 3 <= de && (int64)trackNum == videoNum) {
							const usize hp = ds + (usize)tl;
							const int16 rel = (int16)(((uint16)base[hp] << 8) | (uint16)base[hp + 1]);
							const usize frameStart = hp + 3;
							if (frameStart <= de && de > frameStart) {
								NkFrameRef fr;
								fr.offset = frameStart;
								fr.size = de - frameStart;
								outFrames.PushBack(fr);
								outTs.PushBack((int64)curClusterTs + (int64)rel);
							}
						}
					}
					pos = de;
				}
			}

			// ── MPEG Transport Stream (TS/M2TS) : découverte des PID ──────────────────────
			// Paquets fixes 188 octets (sync byte 0x47). M2TS/BDAV ajoute un préfixe de 4 octets
			// avant chaque paquet (192 octets de foulée) : détecté en cherchant le plus petit
			// stride pour lequel le sync byte retombe pile sur plusieurs paquets consécutifs.
			int32 DetectTsPacketSize(const uint8 *d, usize n) {
				const int32 strides[2] = {188, 192};
				for (int32 si = 0; si < 2; ++si) {
					const int32 stride = strides[si];
					const int32 syncOff = (stride == 192) ? 4 : 0;
					if ((usize)(syncOff + 188) > n)
						continue;
					const usize maxPkts = n / (usize)stride;
					const int32 need = maxPkts < 8 ? (int32)maxPkts : 8;
					if (need < 1)
						continue;
					bool good = true;
					for (int32 i = 0; i < need; ++i) {
						const usize p = (usize)i * (usize)stride + (usize)syncOff;
						if (p >= n || d[p] != 0x47) {
							good = false;
							break;
						}
					}
					if (good)
						return stride;
				}
				return 0;
			}

			// Cherche le PID du PMT en parsant le PAT (PID 0, table_id 0x00). Ne gère qu'un PAT
			// tenant dans UN SEUL paquet TS (cas quasi universel en pratique).
			int32 FindPmtPid(const uint8 *d, usize n, int32 pktSize, int32 syncOff) {
				for (usize p = (usize)syncOff; p + 188 <= n; p += (usize)pktSize) {
					if (d[p] != 0x47)
						continue;
					const int32 pid = (((int32)(d[p + 1] & 0x1F)) << 8) | d[p + 2];
					if (pid != 0)
						continue;
					if ((d[p + 1] & 0x40) == 0) // payload_unit_start_indicator
						continue;
					const int32 afc = (d[p + 3] >> 4) & 0x3;
					usize payload = p + 4;
					if (afc == 2)
						continue; // adaptation seule, pas de payload
					if (afc == 3) {
						const int32 al = d[payload];
						payload += 1 + (usize)al;
					}
					if (payload >= p + 188)
						continue;
					const usize sec = payload + 1 + (usize)d[payload]; // + pointer_field
					if (sec + 8 > p + 188 || d[sec] != 0x00)		   // table_id PAT
						continue;
					const int32 sectionLen = (((int32)(d[sec + 1] & 0x0F)) << 8) | d[sec + 2];
					const usize secEnd = sec + 3 + (usize)sectionLen;
					usize q = sec + 8; // après table_id..last_section_number
					while (secEnd >= 4 && q + 4 <= secEnd - 4 && q + 4 <= p + 188) {
						const int32 progNum = ((int32)d[q] << 8) | d[q + 1];
						const int32 progPid = (((int32)(d[q + 2] & 0x1F)) << 8) | d[q + 3];
						if (progNum != 0)
							return progPid; // 1er programme (pas le NIT, program_number 0)
						q += 4;
					}
					break; // PAT trouvé mais aucun programme -> échec
				}
				return -1;
			}

			// Cherche le PID vidéo en parsant le PMT du programme trouvé ci-dessus :
			// stream_type 0x1B (H.264/AVC) ou 0x02 (MPEG-2 Video) : le type trouvé est rendu
			// via `outStreamType` pour router vers le bon décodeur. Autres stream_types
			// (HEVC 0x24…) ignorés (pas branchés en TS).
			int32 FindVideoPid(const uint8 *d, usize n, int32 pktSize, int32 syncOff, int32 pmtPid,
							   int32 *outStreamType) {
				for (usize p = (usize)syncOff; p + 188 <= n; p += (usize)pktSize) {
					if (d[p] != 0x47)
						continue;
					const int32 pid = (((int32)(d[p + 1] & 0x1F)) << 8) | d[p + 2];
					if (pid != pmtPid)
						continue;
					if ((d[p + 1] & 0x40) == 0)
						continue;
					const int32 afc = (d[p + 3] >> 4) & 0x3;
					usize payload = p + 4;
					if (afc == 2)
						continue;
					if (afc == 3) {
						const int32 al = d[payload];
						payload += 1 + (usize)al;
					}
					if (payload >= p + 188)
						continue;
					const usize sec = payload + 1 + (usize)d[payload];
					if (sec + 12 > p + 188 || d[sec] != 0x02) // table_id PMT
						continue;
					const int32 sectionLen = (((int32)(d[sec + 1] & 0x0F)) << 8) | d[sec + 2];
					const usize secEnd = sec + 3 + (usize)sectionLen;
					const int32 programInfoLen = (((int32)(d[sec + 10] & 0x0F)) << 8) | d[sec + 11];
					usize q = sec + 12 + (usize)programInfoLen;
					while (secEnd >= 4 && q + 5 <= secEnd - 4 && q + 5 <= p + 188) {
						const int32 streamType = d[q];
						const int32 elemPid = (((int32)(d[q + 1] & 0x1F)) << 8) | d[q + 2];
						const int32 esInfoLen = (((int32)(d[q + 3] & 0x0F)) << 8) | d[q + 4];
						if (streamType == 0x1B || streamType == 0x02) { // H.264/AVC ou MPEG-2 Video
							if (outStreamType)
								*outStreamType = streamType;
							return elemPid;
						}
						q += 5 + (usize)esInfoLen;
					}
					break;
				}
				return -1;
			}

		} // namespace
