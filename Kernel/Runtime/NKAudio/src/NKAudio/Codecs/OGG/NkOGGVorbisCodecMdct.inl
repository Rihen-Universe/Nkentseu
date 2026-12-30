/**
 * @file NkOGGVorbisCodecMdct.inl
 * @brief La MDCT inverse du décodeur Vorbis : versions lentes de mise au point (désactivées), version rapide
 *        par étapes et version naïve de référence.
 * @note Morceau de NkOGGVorbisCodec.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms
 *       nkentseu::audio::vorbis, sous la garde NK_VORBIS_HEADER_ONLY ; il se sert des macros et des fonctions
 *       internes (static) du fichier ; il ne se compile pas seul et ne s'inclut nulle part ailleurs.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#if 0
			// slow way for debugging
			void NkInverseMdctSlow(float32 *buffer, int32 n) {
				int32 i, j;
				int32 n2 = n >> 1;
				float32 *x = (float32 *)malloc(sizeof(*x) * n2);
				memcpy(x, buffer, sizeof(*x) * n2);
				for (i = 0; i < n; ++i) {
					float32 acc = 0;
					for (j = 0; j < n2; ++j)
						// formula from paper:
						// acc += n/4.0f * x[j] * (float32) cos(M_PI / 2 / n * (2 * i + 1 + n/2.0)*(2*j+1));
						// formula from wikipedia
						// acc += 2.0f / n2 * x[j] * (float32) cos(M_PI/n2 * (i + 0.5 + n2/2)*(j + 0.5));
						// these are equivalent, except the formula from the paper inverts the multiplier!
						// however, what actually works is NO MULTIPLIER!?!
						// acc += 64 * 2.0f / n2 * x[j] * (float32) cos(M_PI/n2 * (i + 0.5 + n2/2)*(j + 0.5));
						acc += x[j] * (float32)cos(M_PI / 2 / n * (2 * i + 1 + n / 2.0) * (2 * j + 1));
					buffer[i] = acc;
				}
				free(x);
			}
#elif 0
			// same as above, but just barely able to run in real time on modern machines
			void NkInverseMdctSlow(float32 *buffer, int32 n, NkVorbisDecoder *f, int32 blocktype) {
				float32 mcos[16384];
				int32 i, j;
				int32 n2 = n >> 1, nmask = (n << 2) - 1;
				float32 *x = (float32 *)malloc(sizeof(*x) * n2);
				memcpy(x, buffer, sizeof(*x) * n2);
				for (i = 0; i < 4 * n; ++i)
					mcos[i] = (float32)cos(M_PI / 2 * i / n);

				for (i = 0; i < n; ++i) {
					float32 acc = 0;
					for (j = 0; j < n2; ++j)
						acc += x[j] * mcos[(2 * i + 1 + n2) * (2 * j + 1) & nmask];
					buffer[i] = acc;
				}
				free(x);
			}
#elif 0
			// transform to use a slow dct-iv; this is STILL basically trivial,
			// but only requires half as many ops
			void NkDctIvSlow(float32 *buffer, int32 n) {
				float32 mcos[16384];
				float32 x[2048];
				int32 i, j;
				int32 n2 = n >> 1, nmask = (n << 3) - 1;
				memcpy(x, buffer, sizeof(*x) * n);
				for (i = 0; i < 8 * n; ++i)
					mcos[i] = (float32)cos(M_PI / 4 * i / n);
				for (i = 0; i < n; ++i) {
					float32 acc = 0;
					for (j = 0; j < n; ++j)
						acc += x[j] * mcos[((2 * i + 1) * (2 * j + 1)) & nmask];
					buffer[i] = acc;
				}
			}

			void NkInverseMdctSlow(float32 *buffer, int32 n, NkVorbisDecoder *f, int32 blocktype) {
				int32 i, n4 = n >> 2, n2 = n >> 1, n34 = n - n4;
				float32 temp[4096];

				memcpy(temp, buffer, n2 * sizeof(float32));
				NkDctIvSlow(temp, n2); // returns -c'-d, a-b'

				for (i = 0; i < n4; ++i)
					buffer[i] = temp[i + n4]; // a-b'
				for (; i < n34; ++i)
					buffer[i] = -temp[n34 - i - 1]; // b-a', c+d'
				for (; i < n; ++i)
					buffer[i] = -temp[i - n34]; // c'+d
			}
#endif

#ifndef LIBVORBIS_MDCT
#define LIBVORBIS_MDCT 0
#endif

#if LIBVORBIS_MDCT
			// directly call the vorbis MDCT using an interface documented
			// by Jeff Roberts... useful for performance comparison
			typedef struct {
					int32 n;
					int32 log2n;

					float32 *trig;
					int32 *bitrev;

					float32 scale;
			} mdctLookup;

			extern void NkMdctInit(mdctLookup *lookup, int32 n);
			extern void NkMdctClear(mdctLookup *l);
			extern void NkMdctBackward(mdctLookup *init, float32 *in, float32 *out);

			mdctLookup M1, M2;

			void NkInverseMdct(float32 *buffer, int32 n, NkVorbisDecoder *f, int32 blocktype) {
				mdctLookup *M;
				if (M1.n == n)
					M = &M1;
				else if (M2.n == n)
					M = &M2;
				else if (M1.n == 0) {
					NkMdctInit(&M1, n);
					M = &M1;
				} else {
					// Si les deux cache slots sont pris, c'est un bug logique : abort.
					NKENTSEU_ASSERT(M2.n == 0);
					NkMdctInit(&M2, n);
					M = &M2;
				}

				NkMdctBackward(M, buffer, buffer);
			}
#endif

			// the following were split out into separate functions while optimizing;
			// they could be pushed back up but eh. NKENTSEU_FORCE_INLINE showed no change;
			// they're probably already being inlined.
			static void NkImdctStep3Iter0Loop(int32 n, float32 *e, int32 iOff, int32 kOff, float32 *A) {
				float32 *ee0 = e + iOff;
				float32 *ee2 = ee0 + kOff;
				int32 i;

				assert((n & 3) == 0);
				for (i = (n >> 2); i > 0; --i) {
					float32 k0020, k0121;
					k0020 = ee0[0] - ee2[0];
					k0121 = ee0[-1] - ee2[-1];
					ee0[0] += ee2[0];	// ee0[ 0] = ee0[ 0] + ee2[ 0];
					ee0[-1] += ee2[-1]; // ee0[-1] = ee0[-1] + ee2[-1];
					ee2[0] = k0020 * A[0] - k0121 * A[1];
					ee2[-1] = k0121 * A[0] + k0020 * A[1];
					A += 8;

					k0020 = ee0[-2] - ee2[-2];
					k0121 = ee0[-3] - ee2[-3];
					ee0[-2] += ee2[-2]; // ee0[-2] = ee0[-2] + ee2[-2];
					ee0[-3] += ee2[-3]; // ee0[-3] = ee0[-3] + ee2[-3];
					ee2[-2] = k0020 * A[0] - k0121 * A[1];
					ee2[-3] = k0121 * A[0] + k0020 * A[1];
					A += 8;

					k0020 = ee0[-4] - ee2[-4];
					k0121 = ee0[-5] - ee2[-5];
					ee0[-4] += ee2[-4]; // ee0[-4] = ee0[-4] + ee2[-4];
					ee0[-5] += ee2[-5]; // ee0[-5] = ee0[-5] + ee2[-5];
					ee2[-4] = k0020 * A[0] - k0121 * A[1];
					ee2[-5] = k0121 * A[0] + k0020 * A[1];
					A += 8;

					k0020 = ee0[-6] - ee2[-6];
					k0121 = ee0[-7] - ee2[-7];
					ee0[-6] += ee2[-6]; // ee0[-6] = ee0[-6] + ee2[-6];
					ee0[-7] += ee2[-7]; // ee0[-7] = ee0[-7] + ee2[-7];
					ee2[-6] = k0020 * A[0] - k0121 * A[1];
					ee2[-7] = k0121 * A[0] + k0020 * A[1];
					A += 8;
					ee0 -= 8;
					ee2 -= 8;
				}
			}

			static void NkImdctStep3InnerRLoop(int32 lim, float32 *e, int32 d0, int32 kOff, float32 *A, int32 k1) {
				int32 i;
				float32 k0020, k0121;

				float32 *e0 = e + d0;
				float32 *e2 = e0 + kOff;

				for (i = lim >> 2; i > 0; --i) {
					k0020 = e0[-0] - e2[-0];
					k0121 = e0[-1] - e2[-1];
					e0[-0] += e2[-0]; // e0[-0] = e0[-0] + e2[-0];
					e0[-1] += e2[-1]; // e0[-1] = e0[-1] + e2[-1];
					e2[-0] = (k0020)*A[0] - (k0121)*A[1];
					e2[-1] = (k0121)*A[0] + (k0020)*A[1];

					A += k1;

					k0020 = e0[-2] - e2[-2];
					k0121 = e0[-3] - e2[-3];
					e0[-2] += e2[-2]; // e0[-2] = e0[-2] + e2[-2];
					e0[-3] += e2[-3]; // e0[-3] = e0[-3] + e2[-3];
					e2[-2] = (k0020)*A[0] - (k0121)*A[1];
					e2[-3] = (k0121)*A[0] + (k0020)*A[1];

					A += k1;

					k0020 = e0[-4] - e2[-4];
					k0121 = e0[-5] - e2[-5];
					e0[-4] += e2[-4]; // e0[-4] = e0[-4] + e2[-4];
					e0[-5] += e2[-5]; // e0[-5] = e0[-5] + e2[-5];
					e2[-4] = (k0020)*A[0] - (k0121)*A[1];
					e2[-5] = (k0121)*A[0] + (k0020)*A[1];

					A += k1;

					k0020 = e0[-6] - e2[-6];
					k0121 = e0[-7] - e2[-7];
					e0[-6] += e2[-6]; // e0[-6] = e0[-6] + e2[-6];
					e0[-7] += e2[-7]; // e0[-7] = e0[-7] + e2[-7];
					e2[-6] = (k0020)*A[0] - (k0121)*A[1];
					e2[-7] = (k0121)*A[0] + (k0020)*A[1];

					e0 -= 8;
					e2 -= 8;

					A += k1;
				}
			}

			static void NkImdctStep3InnerSLoop(int32 n, float32 *e, int32 iOff, int32 kOff, float32 *A, int32 aOff,
											   int32 k0) {
				int32 i;
				float32 A0 = A[0];
				float32 A1 = A[0 + 1];
				float32 A2 = A[0 + aOff];
				float32 A3 = A[0 + aOff + 1];
				float32 A4 = A[0 + aOff * 2 + 0];
				float32 A5 = A[0 + aOff * 2 + 1];
				float32 A6 = A[0 + aOff * 3 + 0];
				float32 A7 = A[0 + aOff * 3 + 1];

				float32 k00, k11;

				float32 *ee0 = e + iOff;
				float32 *ee2 = ee0 + kOff;

				for (i = n; i > 0; --i) {
					k00 = ee0[0] - ee2[0];
					k11 = ee0[-1] - ee2[-1];
					ee0[0] = ee0[0] + ee2[0];
					ee0[-1] = ee0[-1] + ee2[-1];
					ee2[0] = (k00)*A0 - (k11)*A1;
					ee2[-1] = (k11)*A0 + (k00)*A1;

					k00 = ee0[-2] - ee2[-2];
					k11 = ee0[-3] - ee2[-3];
					ee0[-2] = ee0[-2] + ee2[-2];
					ee0[-3] = ee0[-3] + ee2[-3];
					ee2[-2] = (k00)*A2 - (k11)*A3;
					ee2[-3] = (k11)*A2 + (k00)*A3;

					k00 = ee0[-4] - ee2[-4];
					k11 = ee0[-5] - ee2[-5];
					ee0[-4] = ee0[-4] + ee2[-4];
					ee0[-5] = ee0[-5] + ee2[-5];
					ee2[-4] = (k00)*A4 - (k11)*A5;
					ee2[-5] = (k11)*A4 + (k00)*A5;

					k00 = ee0[-6] - ee2[-6];
					k11 = ee0[-7] - ee2[-7];
					ee0[-6] = ee0[-6] + ee2[-6];
					ee0[-7] = ee0[-7] + ee2[-7];
					ee2[-6] = (k00)*A6 - (k11)*A7;
					ee2[-7] = (k11)*A6 + (k00)*A7;

					ee0 -= k0;
					ee2 -= k0;
				}
			}

			static NKENTSEU_FORCE_INLINE void NkIter54(float32 *z) {
				float32 k00, k11, k22, k33;
				float32 y0, y1, y2, y3;

				k00 = z[0] - z[-4];
				y0 = z[0] + z[-4];
				y2 = z[-2] + z[-6];
				k22 = z[-2] - z[-6];

				z[-0] = y0 + y2; // z0 + z4 + z2 + z6
				z[-2] = y0 - y2; // z0 + z4 - z2 - z6

				// done with y0,y2

				k33 = z[-3] - z[-7];

				z[-4] = k00 + k33; // z0 - z4 + z3 - z7
				z[-6] = k00 - k33; // z0 - z4 - z3 + z7

				// done with k33

				k11 = z[-1] - z[-5];
				y1 = z[-1] + z[-5];
				y3 = z[-3] + z[-7];

				z[-1] = y1 + y3;   // z1 + z5 + z3 + z7
				z[-3] = y1 - y3;   // z1 + z5 - z3 - z7
				z[-5] = k11 - k22; // z1 - z5 + z2 - z6
				z[-7] = k11 + k22; // z1 - z5 - z2 + z6
			}

			static void NkImdctStep3InnerSLoopLd654(int32 n, float32 *e, int32 iOff, float32 *A, int32 baseN) {
				int32 aOff = baseN >> 3;
				float32 A2 = A[0 + aOff];
				float32 *z = e + iOff;
				float32 *base = z - 16 * n;

				while (z > base) {
					float32 k00, k11;
					float32 l00, l11;

					k00 = z[-0] - z[-8];
					k11 = z[-1] - z[-9];
					l00 = z[-2] - z[-10];
					l11 = z[-3] - z[-11];
					z[-0] = z[-0] + z[-8];
					z[-1] = z[-1] + z[-9];
					z[-2] = z[-2] + z[-10];
					z[-3] = z[-3] + z[-11];
					z[-8] = k00;
					z[-9] = k11;
					z[-10] = (l00 + l11) * A2;
					z[-11] = (l11 - l00) * A2;

					k00 = z[-4] - z[-12];
					k11 = z[-5] - z[-13];
					l00 = z[-6] - z[-14];
					l11 = z[-7] - z[-15];
					z[-4] = z[-4] + z[-12];
					z[-5] = z[-5] + z[-13];
					z[-6] = z[-6] + z[-14];
					z[-7] = z[-7] + z[-15];
					z[-12] = k11;
					z[-13] = -k00;
					z[-14] = (l11 - l00) * A2;
					z[-15] = (l00 + l11) * -A2;

					NkIter54(z);
					NkIter54(z - 8);
					z -= 16;
				}
			}

			static void NkInverseMdct(float32 *buffer, int32 n, NkVorbisDecoder *f, int32 blocktype) {
				int32 n2 = n >> 1, n4 = n >> 2, n8 = n >> 3, l;
				int32 ld;
				// @OPTIMIZE: reduce register pressure by using fewer variables?
				int32 savePoint = tempAllocSave(f);
				float32 *buf2 = (float32 *)tempAlloc(f, n2 * sizeof(*buf2));
				float32 *u = NULL, *v = NULL;
				// twiddle factors
				float32 *A = f->A[blocktype];

				// IMDCT algorithm from "The use of multirate filter banks for coding of high quality digital audio"
				// See notes about bugs in that paper in less-optimal implementation 'NkInverseMdct_old' after this
				// function.

				// kernel from paper

				// merged:
				//   copy and reflect spectral data
				//   step 0

				// note that it turns out that the items added together during
				// this step are, in fact, being added to themselves (as reflected
				// by step 0). inexplicable inefficiency! this became obvious
				// once I combined the passes.

				// so there's a missing 'times 2' here (for adding X to itself).
				// this propagates through linearly to the end, where the numbers
				// are 1/2 too small, and need to be compensated for.

				{
					float32 *d, *e, *AA, *eStop;
					d = &buf2[n2 - 2];
					AA = A;
					e = &buffer[0];
					eStop = &buffer[n2];
					while (e != eStop) {
						d[1] = (e[0] * AA[0] - e[2] * AA[1]);
						d[0] = (e[0] * AA[1] + e[2] * AA[0]);
						d -= 2;
						AA += 2;
						e += 4;
					}

					e = &buffer[n2 - 3];
					while (d >= buf2) {
						d[1] = (-e[2] * AA[0] - -e[0] * AA[1]);
						d[0] = (-e[2] * AA[1] + -e[0] * AA[0]);
						d -= 2;
						AA += 2;
						e -= 4;
					}
				}

				// now we use symbolic names for these, so that we can
				// possibly swap their meaning as we change which operations
				// are in place

				u = buffer;
				v = buf2;

				// step 2    (paper output is w, now u)
				// this could be in place, but the data ends up in the wrong
				// place... _somebody_'s got to swap it, so this is nominated
				{
					float32 *AA = &A[n2 - 8];
					float32 *d0, *d1, *e0, *e1;

					e0 = &v[n4];
					e1 = &v[0];

					d0 = &u[n4];
					d1 = &u[0];

					while (AA >= A) {
						float32 v4020, v4121;

						v4121 = e0[1] - e1[1];
						v4020 = e0[0] - e1[0];
						d0[1] = e0[1] + e1[1];
						d0[0] = e0[0] + e1[0];
						d1[1] = v4121 * AA[4] - v4020 * AA[5];
						d1[0] = v4020 * AA[4] + v4121 * AA[5];

						v4121 = e0[3] - e1[3];
						v4020 = e0[2] - e1[2];
						d0[3] = e0[3] + e1[3];
						d0[2] = e0[2] + e1[2];
						d1[3] = v4121 * AA[0] - v4020 * AA[1];
						d1[2] = v4020 * AA[0] + v4121 * AA[1];

						AA -= 8;

						d0 += 4;
						d1 += 4;
						e0 += 4;
						e1 += 4;
					}
				}

				// step 3
				ld = NkIlog(n) - 1; // NkIlog is off-by-one from normal definitions

				// optimized step 3:

				// the original step3 loop can be nested r inside s or s inside r;
				// it's written originally as s inside r, but this is dumb when r
				// iterates many times, and s few. So I have two copies of it and
				// switch between them halfway.

				// this is iteration 0 of step 3
				NkImdctStep3Iter0Loop(n >> 4, u, n2 - 1 - n4 * 0, -(n >> 3), A);
				NkImdctStep3Iter0Loop(n >> 4, u, n2 - 1 - n4 * 1, -(n >> 3), A);

				// this is iteration 1 of step 3
				NkImdctStep3InnerRLoop(n >> 5, u, n2 - 1 - n8 * 0, -(n >> 4), A, 16);
				NkImdctStep3InnerRLoop(n >> 5, u, n2 - 1 - n8 * 1, -(n >> 4), A, 16);
				NkImdctStep3InnerRLoop(n >> 5, u, n2 - 1 - n8 * 2, -(n >> 4), A, 16);
				NkImdctStep3InnerRLoop(n >> 5, u, n2 - 1 - n8 * 3, -(n >> 4), A, 16);

				l = 2;
				for (; l < (ld - 3) >> 1; ++l) {
					int32 k0 = n >> (l + 2), k02 = k0 >> 1;
					int32 lim = 1 << (l + 1);
					int32 i;
					for (i = 0; i < lim; ++i)
						NkImdctStep3InnerRLoop(n >> (l + 4), u, n2 - 1 - k0 * i, -k02, A, 1 << (l + 3));
				}

				for (; l < ld - 6; ++l) {
					int32 k0 = n >> (l + 2), k1 = 1 << (l + 3), k02 = k0 >> 1;
					int32 rlim = n >> (l + 6), r;
					int32 lim = 1 << (l + 1);
					int32 iOff;
					float32 *A0 = A;
					iOff = n2 - 1;
					for (r = rlim; r > 0; --r) {
						NkImdctStep3InnerSLoop(lim, u, iOff, -k02, A0, k1, k0);
						A0 += k1 * 4;
						iOff -= 8;
					}
				}

				// iterations with count:
				//   ld-6,-5,-4 all interleaved together
				//       the big win comes from getting rid of needless flops
				//         due to the constants on pass 5 & 4 being all 1 and 0;
				//       combining them to be simultaneous to improve cache made little difference
				NkImdctStep3InnerSLoopLd654(n >> 5, u, n2 - 1, A, n);

				// output is u

				// step 4, 5, and 6
				// cannot be in-place because of step 5
				{
					uint16 *bitrev = f->NkBitReverse[blocktype];
					// weirdly, I'd have thought reading sequentially and writing
					// erratically would have been better than vice-versa, but in
					// fact that's not what my testing showed. (That is, with
					// j = bitreverse(i), do you read i and write j, or read j and write i.)

					float32 *d0 = &v[n4 - 4];
					float32 *d1 = &v[n2 - 4];
					while (d0 >= v) {
						int32 k4;

						k4 = bitrev[0];
						d1[3] = u[k4 + 0];
						d1[2] = u[k4 + 1];
						d0[3] = u[k4 + 2];
						d0[2] = u[k4 + 3];

						k4 = bitrev[1];
						d1[1] = u[k4 + 0];
						d1[0] = u[k4 + 1];
						d0[1] = u[k4 + 2];
						d0[0] = u[k4 + 3];

						d0 -= 4;
						d1 -= 4;
						bitrev += 2;
					}
				}
				// (paper output is u, now v)

				// data must be in buf2
				assert(v == buf2);

				// step 7   (paper output is v, now v)
				// this is now in place
				{
					float32 *C = f->C[blocktype];
					float32 *d, *e;

					d = v;
					e = v + n2 - 4;

					while (d < e) {
						float32 a02, a11, b0, b1, b2, b3;

						a02 = d[0] - e[2];
						a11 = d[1] + e[3];

						b0 = C[1] * a02 + C[0] * a11;
						b1 = C[1] * a11 - C[0] * a02;

						b2 = d[0] + e[2];
						b3 = d[1] - e[3];

						d[0] = b2 + b0;
						d[1] = b3 + b1;
						e[2] = b2 - b0;
						e[3] = b1 - b3;

						a02 = d[2] - e[0];
						a11 = d[3] + e[1];

						b0 = C[3] * a02 + C[2] * a11;
						b1 = C[3] * a11 - C[2] * a02;

						b2 = d[2] + e[0];
						b3 = d[3] - e[1];

						d[2] = b2 + b0;
						d[3] = b3 + b1;
						e[0] = b2 - b0;
						e[1] = b1 - b3;

						C += 4;
						d += 4;
						e -= 4;
					}
				}

				// data must be in buf2

				// step 8+decode   (paper output is X, now buffer)
				// this generates pairs of data a la 8 and pushes them directly through
				// the decode kernel (pushing rather than pulling) to avoid having
				// to make another pass later

				// this cannot POSSIBLY be in place, so we refer to the buffers directly

				{
					float32 *d0, *d1, *d2, *d3;

					float32 *B = f->B[blocktype] + n2 - 8;
					float32 *e = buf2 + n2 - 8;
					d0 = &buffer[0];
					d1 = &buffer[n2 - 4];
					d2 = &buffer[n2];
					d3 = &buffer[n - 4];
					while (e >= v) {
						float32 p0, p1, p2, p3;

						p3 = e[6] * B[7] - e[7] * B[6];
						p2 = -e[6] * B[6] - e[7] * B[7];

						d0[0] = p3;
						d1[3] = -p3;
						d2[0] = p2;
						d3[3] = p2;

						p1 = e[4] * B[5] - e[5] * B[4];
						p0 = -e[4] * B[4] - e[5] * B[5];

						d0[1] = p1;
						d1[2] = -p1;
						d2[1] = p0;
						d3[2] = p0;

						p3 = e[2] * B[3] - e[3] * B[2];
						p2 = -e[2] * B[2] - e[3] * B[3];

						d0[2] = p3;
						d1[1] = -p3;
						d2[2] = p2;
						d3[1] = p2;

						p1 = e[0] * B[1] - e[1] * B[0];
						p0 = -e[0] * B[0] - e[1] * B[1];

						d0[3] = p1;
						d1[0] = -p1;
						d2[3] = p0;
						d3[0] = p0;

						B -= 8;
						e -= 8;
						d0 += 4;
						d2 += 4;
						d1 -= 4;
						d3 -= 4;
					}
				}

				tempFree(f, buf2);
				tempAllocRestore(f, savePoint);
			}

#if 0
			// this is the original version of the above code, if you want to optimize it from scratch
			void NkInverseMdctNaive(float32 *buffer, int32 n) {
				float32 s;
				float32 A[1 << 12], B[1 << 12], C[1 << 11];
				int32 i, k, k2, k4, n2 = n >> 1, n4 = n >> 2, n8 = n >> 3, l;
				int32 n34 = n - n4, ld;
				// how can they claim this only uses N words?!
				// oh, because they're only used sparsely, whoops
				float32 u[1 << 13], X[1 << 13], v[1 << 13], w[1 << 13];
				// set up twiddle factors

				for (k = k2 = 0; k < n4; ++k, k2 += 2) {
					A[k2] = (float32)cos(4 * k * M_PI / n);
					A[k2 + 1] = (float32)-sin(4 * k * M_PI / n);
					B[k2] = (float32)cos((k2 + 1) * M_PI / n / 2);
					B[k2 + 1] = (float32)sin((k2 + 1) * M_PI / n / 2);
				}
				for (k = k2 = 0; k < n8; ++k, k2 += 2) {
					C[k2] = (float32)cos(2 * (k2 + 1) * M_PI / n);
					C[k2 + 1] = (float32)-sin(2 * (k2 + 1) * M_PI / n);
				}

				// IMDCT algorithm from "The use of multirate filter banks for coding of high quality digital audio"
				// Note there are bugs in that pseudocode, presumably due to them attempting
				// to rename the arrays nicely rather than representing the way their actual
				// implementation bounces buffers back and forth. As a result, even in the
				// "some formulars corrected" version, a direct implementation fails. These
				// are noted below as "paper bug".

				// copy and reflect spectral data
				for (k = 0; k < n2; ++k)
					u[k] = buffer[k];
				for (; k < n; ++k)
					u[k] = -buffer[n - k - 1];
				// kernel from paper
				// step 1
				for (k = k2 = k4 = 0; k < n4; k += 1, k2 += 2, k4 += 4) {
					v[n - k4 - 1] = (u[k4] - u[n - k4 - 1]) * A[k2] - (u[k4 + 2] - u[n - k4 - 3]) * A[k2 + 1];
					v[n - k4 - 3] = (u[k4] - u[n - k4 - 1]) * A[k2 + 1] + (u[k4 + 2] - u[n - k4 - 3]) * A[k2];
				}
				// step 2
				for (k = k4 = 0; k < n8; k += 1, k4 += 4) {
					w[n2 + 3 + k4] = v[n2 + 3 + k4] + v[k4 + 3];
					w[n2 + 1 + k4] = v[n2 + 1 + k4] + v[k4 + 1];
					w[k4 + 3] =
						(v[n2 + 3 + k4] - v[k4 + 3]) * A[n2 - 4 - k4] - (v[n2 + 1 + k4] - v[k4 + 1]) * A[n2 - 3 - k4];
					w[k4 + 1] =
						(v[n2 + 1 + k4] - v[k4 + 1]) * A[n2 - 4 - k4] + (v[n2 + 3 + k4] - v[k4 + 3]) * A[n2 - 3 - k4];
				}
				// step 3
				ld = NkIlog(n) - 1; // NkIlog is off-by-one from normal definitions
				for (l = 0; l < ld - 3; ++l) {
					int32 k0 = n >> (l + 2), k1 = 1 << (l + 3);
					int32 rlim = n >> (l + 4), r4, r;
					int32 s2lim = 1 << (l + 2), s2;
					for (r = r4 = 0; r < rlim; r4 += 4, ++r) {
						for (s2 = 0; s2 < s2lim; s2 += 2) {
							u[n - 1 - k0 * s2 - r4] = w[n - 1 - k0 * s2 - r4] + w[n - 1 - k0 * (s2 + 1) - r4];
							u[n - 3 - k0 * s2 - r4] = w[n - 3 - k0 * s2 - r4] + w[n - 3 - k0 * (s2 + 1) - r4];
							u[n - 1 - k0 * (s2 + 1) - r4] =
								(w[n - 1 - k0 * s2 - r4] - w[n - 1 - k0 * (s2 + 1) - r4]) * A[r * k1] -
								(w[n - 3 - k0 * s2 - r4] - w[n - 3 - k0 * (s2 + 1) - r4]) * A[r * k1 + 1];
							u[n - 3 - k0 * (s2 + 1) - r4] =
								(w[n - 3 - k0 * s2 - r4] - w[n - 3 - k0 * (s2 + 1) - r4]) * A[r * k1] +
								(w[n - 1 - k0 * s2 - r4] - w[n - 1 - k0 * (s2 + 1) - r4]) * A[r * k1 + 1];
						}
					}
					if (l + 1 < ld - 3) {
						// paper bug: ping-ponging of u&w here is omitted
						memcpy(w, u, sizeof(u));
					}
				}

				// step 4
				for (i = 0; i < n8; ++i) {
					int32 j = NkBitReverse(i) >> (32 - ld + 3);
					assert(j < n8);
					if (i == j) {
						// paper bug: original code probably swapped in place; if copying,
						//            need to directly copy in this case
						int32 i8 = i << 3;
						v[i8 + 1] = u[i8 + 1];
						v[i8 + 3] = u[i8 + 3];
						v[i8 + 5] = u[i8 + 5];
						v[i8 + 7] = u[i8 + 7];
					} else if (i < j) {
						int32 i8 = i << 3, j8 = j << 3;
						v[j8 + 1] = u[i8 + 1], v[i8 + 1] = u[j8 + 1];
						v[j8 + 3] = u[i8 + 3], v[i8 + 3] = u[j8 + 3];
						v[j8 + 5] = u[i8 + 5], v[i8 + 5] = u[j8 + 5];
						v[j8 + 7] = u[i8 + 7], v[i8 + 7] = u[j8 + 7];
					}
				}
				// step 5
				for (k = 0; k < n2; ++k) {
					w[k] = v[k * 2 + 1];
				}
				// step 6
				for (k = k2 = k4 = 0; k < n8; ++k, k2 += 2, k4 += 4) {
					u[n - 1 - k2] = w[k4];
					u[n - 2 - k2] = w[k4 + 1];
					u[n34 - 1 - k2] = w[k4 + 2];
					u[n34 - 2 - k2] = w[k4 + 3];
				}
				// step 7
				for (k = k2 = 0; k < n8; ++k, k2 += 2) {
					v[n2 + k2] = (u[n2 + k2] + u[n - 2 - k2] + C[k2 + 1] * (u[n2 + k2] - u[n - 2 - k2]) +
								  C[k2] * (u[n2 + k2 + 1] + u[n - 2 - k2 + 1])) /
								 2;
					v[n - 2 - k2] = (u[n2 + k2] + u[n - 2 - k2] - C[k2 + 1] * (u[n2 + k2] - u[n - 2 - k2]) -
									 C[k2] * (u[n2 + k2 + 1] + u[n - 2 - k2 + 1])) /
									2;
					v[n2 + 1 + k2] = (u[n2 + 1 + k2] - u[n - 1 - k2] + C[k2 + 1] * (u[n2 + 1 + k2] + u[n - 1 - k2]) -
									  C[k2] * (u[n2 + k2] - u[n - 2 - k2])) /
									 2;
					v[n - 1 - k2] = (-u[n2 + 1 + k2] + u[n - 1 - k2] + C[k2 + 1] * (u[n2 + 1 + k2] + u[n - 1 - k2]) -
									 C[k2] * (u[n2 + k2] - u[n - 2 - k2])) /
									2;
				}
				// step 8
				for (k = k2 = 0; k < n4; ++k, k2 += 2) {
					X[k] = v[k2 + n2] * B[k2] + v[k2 + 1 + n2] * B[k2 + 1];
					X[n2 - 1 - k] = v[k2 + n2] * B[k2 + 1] - v[k2 + 1 + n2] * B[k2];
				}

				// decode kernel to output
				// determined the following value experimentally
				// (by first figuring out what made NkInverseMdctSlow work); then matching that here
				// (probably vorbis encoder premultiplies by n or n/2, to save it on the decoder?)
				s = 0.5; // theoretically would be n4

				// [[[ note! the s value of 0.5 is compensated for by the B[] in the current code,
				//     so it needs to use the "old" B values to behave correctly, or else
				//     set s to 1.0 ]]]
				for (i = 0; i < n4; ++i)
					buffer[i] = s * X[i + n4];
				for (; i < n34; ++i)
					buffer[i] = -s * X[n34 - i - 1];
				for (; i < n; ++i)
					buffer[i] = -s * X[i - n34];
			}
#endif
