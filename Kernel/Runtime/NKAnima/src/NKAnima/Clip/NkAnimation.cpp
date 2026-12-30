/**
 * @file NkAnimation.cpp
 * @brief voir NkAnimation.h
 * @details Corps deplace TEL QUEL depuis NKRenderer/Tools/Animation/NkAnimationSystem.cpp
 *          le 2026-08-14. Seuls l'espace de noms et les inclusions ont change : plus rien
 *          ici ne tire le renderer, NKRHI ni un chargeur de format.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKAnima/Clip/NkAnimation.h"
#include "NKAnima/Rig/NkTwistConstraint.h" // (08/12/2026) le lecteur applique la torsion du squelette
#include "NKAnima/Skeleton/NkSkeletonDef.h" // LA conversion locale -> monde (2026-09-04)
#include "NKMemory/NkAllocator.h"
#include "NKFileSystem/NkFile.h"
#include "NKLogger/NkLog.h"
#include <cmath>
#include <cstring>
#include <cstdlib>

// Repris tel quel du fichier d origine (NkAnimationSystem.cpp l.16) : la coupe
// du 2026-08-14 l avait perdu avec le bloc d inclusions, et le build l a
// rattrape immediatement -- NK_PI n est defini NULLE PART ailleurs comme pi dans
// le depot (seulement en macro locale dans NkMeshSystem.cpp et NkRender2D.cpp).
#define NK_PI 3.14159265358979f

namespace nkentseu {
	namespace anim {

		// =========================================================================
		// NkAnimationTrack<T>::Lerp spécialisations
		// =========================================================================
		template <> float32 NkAnimationTrack<float32>::Lerp(const float32 &a, const float32 &b, float32 t) const {
			return a + (b - a) * t;
		}

		template <> NkVec2f NkAnimationTrack<NkVec2f>::Lerp(const NkVec2f &a, const NkVec2f &b, float32 t) const {
			return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t};
		}

		template <> NkVec3f NkAnimationTrack<NkVec3f>::Lerp(const NkVec3f &a, const NkVec3f &b, float32 t) const {
			return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t};
		}

		template <> NkVec4f NkAnimationTrack<NkVec4f>::Lerp(const NkVec4f &a, const NkVec4f &b, float32 t) const {
			// Slerp pour quaternions si besoin, lerp pour couleurs
			return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t};
		}

		template <> NkMat4f NkAnimationTrack<NkMat4f>::Lerp(const NkMat4f &a, const NkMat4f &b, float32 t) const {
			// Lerp matriciel composant-par-composant. NOTE : les boneTracks stockent
			// des MATRICES DE SKINNING bakées (global×inverseBind), pas des TRS d'os
			// locaux. Décomposer/SLERP une matrice de skinning (scale composite,
			// réflexions possibles) donne des poses FAUSSES -> on garde le lerp direct,
			// correct à haut fps (clés rapprochées). Le slerp TRS appartient au niveau
			// bone-LOCAL (cf RESTE M1 : stocker les tracks en TRS local + FK au sample).
			NkMat4f r;
			for (int i = 0; i < 4; i++)
				for (int j = 0; j < 4; j++)
					r[i][j] = a[i][j] + (b[i][j] - a[i][j]) * t;
			return r;
		}

		template <> int32 NkAnimationTrack<int32>::Lerp(const int32 &a, const int32 &b, float32 t) const {
			return (t < 0.5f) ? a : b; // step pour int (frame index)
		}

		// =========================================================================
		// NkAnimationClip helpers
		// =========================================================================
		void NkAnimationClip::RecalcDuration() {
			duration = 0.f;
			for (auto &t : boneTracks)
				if (!t.Empty())
					duration = fmaxf(duration, t.GetDuration());
			for (auto &t : morphTracks)
				if (!t.Empty())
					duration = fmaxf(duration, t.GetDuration());
			if (!uvOffset.Empty())
				duration = fmaxf(duration, uvOffset.GetDuration());
			if (!uvScale.Empty())
				duration = fmaxf(duration, uvScale.GetDuration());
			if (!spriteFrame.Empty())
				duration = fmaxf(duration, spriteFrame.GetDuration());
			if (!albedoColor.Empty())
				duration = fmaxf(duration, albedoColor.GetDuration());
			if (!emissiveColor.Empty())
				duration = fmaxf(duration, emissiveColor.GetDuration());
			if (!position.Empty())
				duration = fmaxf(duration, position.GetDuration());
			if (!rotation.Empty())
				duration = fmaxf(duration, rotation.GetDuration());
			if (!scale.Empty())
				duration = fmaxf(duration, scale.GetDuration());
			if (!cameraPosition.Empty())
				duration = fmaxf(duration, cameraPosition.GetDuration());
			if (!lightIntensity.Empty())
				duration = fmaxf(duration, lightIntensity.GetDuration());
			if (!ppExposure.Empty())
				duration = fmaxf(duration, ppExposure.GetDuration());
			for (auto &p : propertyTracks)
				if (!p.curve.Empty())
					duration = fmaxf(duration, p.curve.GetDuration());
			// (01/10 soir) une sequence dure au moins jusqu'a la fin de son dernier clip.
			for (auto &tr : clipTracks)
				for (auto &st : tr.strips)
					duration = fmaxf(duration, st.End());
		}

		// ── (2026-10-01 soir) Fondus, tangentes, clips poses ────────────────────
		float32 NkFadeWeight(float32 u, NkFadeCurve curve) {
			u = u < 0.f ? 0.f : (u > 1.f ? 1.f : u);
			switch (curve) {
				case NkFadeCurve::NK_FadeCurve_Smooth:
					return u * u * (3.f - 2.f * u);
				case NkFadeCurve::NK_FadeCurve_Ease_In:
					return u * u;
				case NkFadeCurve::NK_FadeCurve_Ease_Out:
					return 1.f - (1.f - u) * (1.f - u);
				default:
					return u;
			}
		}

		const char *NkFadeCurveName(NkFadeCurve curve) {
			switch (curve) {
				case NkFadeCurve::NK_FadeCurve_Smooth:
					return "Douce";
				case NkFadeCurve::NK_FadeCurve_Ease_In:
					return "Entree";
				case NkFadeCurve::NK_FadeCurve_Ease_Out:
					return "Sortie";
				case NkFadeCurve::NK_FadeCurve_Linear:
					return "Lineaire";
				default:
					return "?";
			}
		}

		float32 NkClipStrip::WeightAt(float32 t) const {
			if (muted || t < start || t > End() || length <= 0.f) {
				return 0.f;
			}
			float32 w = weight;
			if (blendIn > 1e-6f && t < start + blendIn) {
				w *= (t - start) / blendIn;
			}
			if (blendOut > 1e-6f && t > End() - blendOut) {
				w *= (End() - t) / blendOut;
			}
			return w < 0.f ? 0.f : w;
		}

		float32 NkClipStrip::LocalTime(float32 t, float32 sourceLength) const {
			float32 local = offset + (t - start) * rate;
			if (sourceLength <= 1e-6f) {
				return 0.f;
			}
			if (loop) {
				local = fmodf(local, sourceLength);
				return local < 0.f ? local + sourceLength : local;
			}
			return local < 0.f ? 0.f : (local > sourceLength ? sourceLength : local);
		}

		void NkAnimationClip::NkPropertyTrack::KeySlopes(uint32 k, uint32 c, float32 &in, float32 &out) const {
			in = out = 0.f;
			const uint32 n = curve.KeyCount();
			if (k >= n || c >= 4) {
				return;
			}
			if (k < (uint32)tangents.Size()) {
				const NkPropertyTangent &tg = tangents[k];
				if (tg.mode == NkTangentMode::NK_TangentMode_User) {
					in = out = tg.out[c];
					return;
				}
				if (tg.mode == NkTangentMode::NK_TangentMode_Break) {
					in = tg.in[c];
					out = tg.out[c];
					return;
				}
				if (tg.mode == NkTangentMode::NK_TangentMode_Flat) {
					return;
				}
			}
			// AUTO BORNEE (la meme que la frise du kit, NkTimelineModel::KeySlopes) :
			// plate aux extremites et sur un sommet ou un creux.
			if (k == 0 || k + 1 >= n) {
				return;
			}
			const NkKeyframe<NkVec4f> &p = curve.GetKey(k - 1);
			const NkKeyframe<NkVec4f> &m = curve.GetKey(k);
			const NkKeyframe<NkVec4f> &s = curve.GetKey(k + 1);
			const float32 dp = m.value[c] - p.value[c], ds = s.value[c] - m.value[c];
			if (dp * ds <= 0.f) {
				return;
			}
			const float32 dt = s.time - p.time;
			in = out = dt > 1e-6f ? (s.value[c] - p.value[c]) / dt : 0.f;
		}

		NkVec4f NkAnimationClip::NkPropertyTrack::Evaluate(float32 t) const {
			const uint32 n = curve.KeyCount();
			if (n < 2 || kind == NkPropertyKind::NK_PropertyKind_Step || t <= curve.GetKey(0).time ||
				t >= curve.GetKey(n - 1).time) {
				return curve.Evaluate(t);
			}
			uint32 hi = 1;
			while (hi < n && curve.GetKey(hi).time <= t) {
				++hi;
			}
			const NkKeyframe<NkVec4f> &a = curve.GetKey(hi - 1);
			// (24/11/2026) UNE ROTATION : slerp sur un segment lineaire (la norme glTF), sur l'arc le plus court.
			if (kind == NkPropertyKind::NK_PropertyKind_Quat && a.interp == NkInterpMode::NK_InterpMode_Linear) {
				const NkKeyframe<NkVec4f> &b = curve.GetKey(hi);
				const float32 d = b.time - a.time;
				const float32 u = d > 1e-6f ? (t - a.time) / d : 0.f;
				float32 c =
					a.value.x * b.value.x + a.value.y * b.value.y + a.value.z * b.value.z + a.value.w * b.value.w;
				const float32 sg = c < 0.f ? -1.f : 1.f;
				c *= sg;
				float32 wa = 1.f - u, wb = u;
				if (c < 0.9995f) {
					const float32 th = acosf(c), s = sinf(th);
					wa = sinf((1.f - u) * th) / s;
					wb = sinf(u * th) / s;
				}
				NkVec4f r;
				for (uint32 k = 0; k < 4; ++k)
					r[k] = wa * a.value[k] + wb * sg * b.value[k];
				const float32 l = sqrtf(r.x * r.x + r.y * r.y + r.z * r.z + r.w * r.w);
				if (l > 1e-12f)
					for (uint32 k = 0; k < 4; ++k)
						r[k] /= l;
				return r;
			}
			if (a.interp != NkInterpMode::NK_InterpMode_Cubic) {
				return curve.Evaluate(t);
			}
			// Hermite cubique : la « Courbe » des frises, sur les pentes des cles.
			const NkKeyframe<NkVec4f> &b = curve.GetKey(hi);
			const float32 d = b.time - a.time;
			const float32 u = d > 1e-6f ? (t - a.time) / d : 0.f;
			const float32 u2 = u * u, u3 = u2 * u;
			const float32 h00 = 2.f * u3 - 3.f * u2 + 1.f, h10 = u3 - 2.f * u2 + u;
			const float32 h01 = -2.f * u3 + 3.f * u2, h11 = u3 - u2;
			NkVec4f r;
			for (uint32 c = 0; c < 4; ++c) {
				float32 inA, outA, inB, outB;
				KeySlopes(hi - 1, c, inA, outA);
				KeySlopes(hi, c, inB, outB);
				r[c] = h00 * a.value[c] + h10 * d * outA + h01 * b.value[c] + h11 * d * inB;
			}
			if (kind == NkPropertyKind::NK_PropertyKind_Quat) { // (24/11/2026) la norme glTF : la sortie cubique d'une
																// rotation est normee
				const float32 l = sqrtf(r.x * r.x + r.y * r.y + r.z * r.z + r.w * r.w);
				if (l > 1e-12f)
					for (uint32 c = 0; c < 4; ++c)
						r[c] /= l;
			}
			return r;
		}

		bool NkAnimationClip::EvaluateNodeTRS(const NkString &target, float32 t, NkVec3f &T, NkVec4f &R,
											  NkVec3f &S) const {
			bool anime = false;
			for (uint32 k = 0; k < (uint32)propertyTracks.Size(); ++k) {
				const NkPropertyTrack &p = propertyTracks[k];
				if (!p.curve.enabled || p.curve.KeyCount() == 0 || !(p.target == target))
					continue;
				const NkVec4f v = p.Evaluate(t);
				if (p.property == NkString("translation")) {
					T = NkVec3f{v.x, v.y, v.z};
					anime = true;
				} else if (p.property == NkString("rotation")) {
					R = v;
					anime = true;
				} else if (p.property == NkString("echelle")) {
					S = NkVec3f{v.x, v.y, v.z};
					anime = true;
				}
			}
			return anime;
		}

		NkAnimationClip::NkPropertyTrack *NkAnimationClip::FindPropertyTrack(const NkString &target,
																			 const NkString &property) {
			for (uint32 i = 0; i < (uint32)propertyTracks.Size(); ++i) {
				if (propertyTracks[i].target == target && propertyTracks[i].property == property) {
					return &propertyTracks[i];
				}
			}
			return nullptr;
		}

		NkAnimationClip::NkPropertyTrack &
		NkAnimationClip::AddPropertyTrack(const NkString &target, const NkString &property, NkPropertyKind kind) {
			if (NkPropertyTrack *p = FindPropertyTrack(target, property)) {
				return *p;
			}
			NkPropertyTrack t;
			t.target = target;
			t.property = property;
			t.kind = kind;
			t.curve.name = property;
			propertyTracks.PushBack(t);
			return propertyTracks[propertyTracks.Size() - 1];
		}

		void NkAnimationClip::ResizeBones(uint32 count) {
			boneCount = count;
			while ((uint32)boneTracks.Size() < count)
				boneTracks.PushBack({});
		}

		void NkAnimationClip::AddBoneKey(uint32 boneIdx, float32 time, const NkMat4f &mat, NkInterpMode interp) {
			if (boneIdx >= (uint32)boneTracks.Size())
				ResizeBones(boneIdx + 1);
			boneTracks[boneIdx].AddKey(time, mat, interp);
			duration = fmaxf(duration, time);
		}

		// =====================================================================
		// Sérialisation BINAIRE .nkanim (M1) — format compact versionné
		// ---------------------------------------------------------------------
		// [magic 'NKAN'(u32)] [version(u32)] [nameLen(u32)+name] [duration(f32)]
		// [fps(f32)] [loop(u8)] [boneCount(u32)]
		//   par os : [nameLen(u32)+name] [enabled(u8)] [keyCount(u32)]
		//            par clé : [time(f32)] [mat(16*f32)] [interp(u8)]
		// (Section os uniquement en v1 — le header versionné permet d'ajouter
		//  morph/transform/material plus tard sans casser les fichiers.)
		//
		// ⚠️ Un CLIP s'écrit toujours en v2, octet pour octet comme avant : un
		// moteur d'avant le 2026-09-29 continue de lire les clips qu'on écrit.
		//
		// LA MACHINE À ÉTATS N'EST PAS UN CLIP, ET N'EST PLUS UN .nkanim
		// (décision de Rihen du 2026-09-30). Elle s'écrit dans SON format,
		// `.nkanimctl` — « contrôleur d'animation » : l'extension dit l'usage.
		// Règle de CONVENTIONS_FICHIERS.md §1 : deux fichiers qu'on dépose au même
		// endroit avec le même effet partagent leur extension, sinon ils en
		// changent. Le fichier se reconnaît à son MAGIC, 'NKAC', pas à son nom :
		//   [magic 'NKAC'(u32)] [version(u32)=1] [sectionCount(u32)]
		//     par section : [étiquette(u32)] [taille(u32)] [contenu]
		// La section 'HFSM' porte la machine (voir NkAnimStateMachine::SaveToBytes).
		//
		// Le .nkanim v3 (29/09 → 30/09) : un corps de clip VIDE puis les mêmes
		// sections. C'est ainsi que la machine s'écrivait pendant un jour ; la
		// machine le RELIT toujours, le clip le REFUSE en le nommant.
		// ⚠️ Ni .nkanim ni .nkanimctl ne passent par NkAssetFileHeader : NKAnima
		// ne tire pas NKSerialization. La correspondance type <-> extension, elle,
		// est dans NKSerialization (NkAssetType::NK_AssetType_Animation / AnimationController,
		// NkAssetExtensionFor) — et nulle part ici.
		// =====================================================================
		namespace {
			constexpr uint32 kNkAnimMagic = 0x4E414B4E; // 'NKAN' (little-endian)
			constexpr uint32 kNkAnimVersion = 2; // v2 : + section squelette (mode local) — version ÉCRITE pour un clip
			constexpr uint32 kNkAnimVersionSections =
				3; // v3 : corps v2 + sections (machine, 29/09 -> 30/09), relu par la machine
			constexpr uint32 kNkAnimCtlMagic =
				0x43414B4E; // 'NKAC' (little-endian) : .nkanimctl, contrôleur d'animation
			constexpr uint32 kNkAnimCtlVersion = 1;
			constexpr uint32 kNkAnimSectionHFSM = 0x4D534648; // 'HFSM' (little-endian)
			// (2026-10-01) Un clip a pistes de PROPRIETES : corps v2 + sections, dont
			// 'PROP'. Le numero 3 reste celui de la machine du 29/09 : un clip ne le
			// reprend pas, sinon un lecteur d'hier le prendrait pour une machine.
			constexpr uint32 kNkAnimPropertiesVersion = 4;
			constexpr uint32 kNkAnimSectionPROP = 0x504F5250; // 'PROP' (little-endian)
			// (2026-10-01 soir) Les tangentes posees a la main des pistes de propriete,
			// les pistes de CLIPS (NLA), les courbes des fondus de transition.
			constexpr uint32 kNkAnimSectionTANG = 0x474E4154; // 'TANG'
			constexpr uint32 kNkAnimSectionCLPS = 0x53504C43; // 'CLPS'
			constexpr uint32 kNkAnimSectionFADE = 0x45444146; // 'FADE'
			// (2026-10-02, rig 3D) Les pistes de FORMES (shape keys) : une par forme, par NOM.
			constexpr uint32 kNkAnimSectionMRPH = 0x4850524D; // 'MRPH'
			// La disposition de la machine dans l'editeur (.nkanimctl, page Animateur).
			constexpr uint32 kNkAnimSectionGRPH = 0x48505247; // 'GRPH' (little-endian)

			struct NkByteWriter {
					NkVector<nk_uint8> buf;

					void Raw(const void *p, usize n) {
						const nk_uint8 *b = (const nk_uint8 *)p;
						for (usize i = 0; i < n; ++i)
							buf.PushBack(b[i]);
					}

					void U8(uint8 v) {
						Raw(&v, 1);
					}

					void U32(uint32 v) {
						Raw(&v, 4);
					}

					void I32(int32 v) {
						Raw(&v, 4);
					}

					void F32(float32 v) {
						Raw(&v, 4);
					}

					void Str(const NkString &s) {
						uint32 n = (uint32)s.Size();
						U32(n);
						if (n)
							Raw(s.CStr(), n);
					}

					void Mat(const NkMat4f &m) {
						Raw(m.data, 16 * sizeof(float32));
					}
			};

			struct NkByteReader {
					const nk_uint8 *p;
					usize n, off = 0;
					bool ok = true;

					NkByteReader(const nk_uint8 *d, usize len) : p(d), n(len) {
					}

					bool Need(usize c) {
						if (off + c > n) {
							ok = false;
							return false;
						}
						return true;
					}

					uint8 U8() {
						if (!Need(1))
							return 0;
						return p[off++];
					}

					uint32 U32() {
						if (!Need(4))
							return 0;
						uint32 v;
						memcpy(&v, p + off, 4);
						off += 4;
						return v;
					}

					int32 I32() {
						if (!Need(4))
							return 0;
						int32 v;
						memcpy(&v, p + off, 4);
						off += 4;
						return v;
					}

					float32 F32() {
						if (!Need(4))
							return 0;
						float32 v;
						memcpy(&v, p + off, 4);
						off += 4;
						return v;
					}

					NkString Str() {
						uint32 c = U32();
						NkString s;
						if (c && Need(c)) {
							s = NkString((const char *)(p + off), c);
							off += c;
						}
						return s;
					}

					NkMat4f Mat() {
						NkMat4f m;
						if (Need(16 * sizeof(float32))) {
							memcpy(m.data, p + off, 16 * sizeof(float32));
							off += 16 * sizeof(float32);
						}
						return m;
					}
			};

			// Le CORPS d'un clip : tout ce qui suit [magic][version]. Extrait de
			// SaveBinary / LoadBinary le 2026-09-29, sans changer un octet. La
			// machine le SAUTE encore quand elle relit un .nkanim v3.
			void WriteClipBody(NkByteWriter &w, const NkAnimationClip &c) {
				w.Str(c.name);
				w.F32(c.duration);
				w.F32(c.fps);
				w.U8(c.loop ? 1 : 0);
				w.U32((uint32)c.boneTracks.Size());
				for (uint32 b = 0; b < (uint32)c.boneTracks.Size(); ++b) {
					const NkAnimationTrack<NkMat4f> &tr = c.boneTracks[b];
					w.Str(tr.name);
					w.U8(tr.enabled ? 1 : 0);
					w.U32(tr.KeyCount());
					for (uint32 k = 0; k < tr.KeyCount(); ++k) {
						const NkKeyframe<NkMat4f> &kf = tr.GetKey(k);
						w.F32(kf.time);
						w.Mat(kf.value);
						w.U8((uint8)kf.interp);
					}
				}
				// Section squelette (v2) : mode local + hiérarchie + inverseBind + topo.
				w.U8(c.skeletalLocal ? 1 : 0);
				w.U32((uint32)c.jointParent.Size());
				for (uint32 j = 0; j < (uint32)c.jointParent.Size(); ++j)
					w.I32(c.jointParent[j]);
				w.U32((uint32)c.jointInverseBind.Size());
				for (uint32 j = 0; j < (uint32)c.jointInverseBind.Size(); ++j)
					w.Mat(c.jointInverseBind[j]);
				w.U32((uint32)c.jointTopo.Size());
				for (uint32 j = 0; j < (uint32)c.jointTopo.Size(); ++j)
					w.U32(c.jointTopo[j]);
			}

			// Lit le corps d'un clip de version `ver` (1, 2 ou 3). Rend le nombre
			// d'os lus ; l'appelant juge `r.ok`.
			uint32 ReadClipBody(NkByteReader &r, uint32 ver, NkAnimationClip &c) {
				// ⚠️ Tout COMPTE lu du fichier est borne par ce qui reste a lire
				// (`taille` = octets minimum d'un element). Sans cette borne, un
				// fichier etranger ou abime annoncait des milliards d'os : Resize
				// geant, puis une boucle sans fin — mesure du 30/09, un .nkanimctl
				// mal etiquete lu comme clip bloquait le banc vingt minutes. Un
				// fichier valide n'est jamais touche par la borne.
				auto bound = [&r](uint32 count, usize size) -> uint32 {
					if (!r.ok || count > (r.n - r.off) / size) {
						r.ok = false;
						return 0u;
					}
					return count;
				};
				c.name = r.Str();
				c.duration = r.F32();
				c.fps = r.F32();
				c.loop = (r.U8() != 0);
				uint32 count = bound(r.U32(), 9); // nom vide (4) + drapeau (1) + nombre de cles (4)
				c.boneTracks.Clear();
				c.boneTracks.Resize(count);
				c.boneCount = count;
				for (uint32 b = 0; b < count; ++b) {
					NkAnimationTrack<NkMat4f> &tr = c.boneTracks[b];
					tr.name = r.Str();
					tr.enabled = (r.U8() != 0);
					uint32 nk = bound(r.U32(), 4 + 16 * sizeof(float32) + 1); // temps + matrice + interp
					for (uint32 k = 0; k < nk; ++k) {
						float32 t = r.F32();
						NkMat4f m = r.Mat();
						uint8 interp = r.U8();
						tr.AddKey(t, m, (NkInterpMode)interp);
					}
				}
				// Section squelette (v2+).
				c.skeletalLocal = false;
				c.jointParent.Clear();
				c.jointInverseBind.Clear();
				c.jointTopo.Clear();
				if (ver >= 2) {
					c.skeletalLocal = (r.U8() != 0);
					uint32 np = bound(r.U32(), 4);
					c.jointParent.Resize(np);
					for (uint32 j = 0; j < np; ++j)
						c.jointParent[j] = r.I32();
					uint32 ni = bound(r.U32(), 16 * sizeof(float32));
					c.jointInverseBind.Resize(ni);
					for (uint32 j = 0; j < ni; ++j)
						c.jointInverseBind[j] = r.Mat();
					uint32 nt = bound(r.U32(), 4);
					c.jointTopo.Resize(nt);
					for (uint32 j = 0; j < nt; ++j)
						c.jointTopo[j] = r.U32();
				}
				// (R30, 02/10) Le fichier n'ecrit pas jointNames, mais chaque piste d'os
				// porte le NOM de son os : les noms du squelette en reviennent (les
				// masques par os, le reciblage, la frise et le squelette 2D d'Unkeny
				// retrouvent leurs os par nom). Un clip sans noms reste sans noms.
				c.jointNames.Clear();
				bool named = false;
				for (uint32 b = 0; b < count; ++b)
					named = named || !c.boneTracks[b].name.Empty();
				if (named) {
					c.jointNames.Resize(count);
					for (uint32 b = 0; b < count; ++b)
						c.jointNames[b] = c.boneTracks[b].name;
				}
				return count;
			}
		} // namespace

		bool NkAnimationClip::SaveBinary(const NkString &path) const {
			NkByteWriter w;
			w.U32(kNkAnimMagic);
			// Sans piste de propriete : v2, OCTET POUR OCTET comme avant le 01/10 --
			// un moteur d'hier relit tout clip qu'il savait deja lire.
			const bool properties = !propertyTracks.Empty();
			// (01/10 soir) Des tangentes posees a la main, des pistes de clips :
			// deux sections de plus, seulement si elles ont quelque chose a dire.
			bool tangents = false;
			for (uint32 i = 0; i < (uint32)propertyTracks.Size() && !tangents; ++i) {
				for (uint32 k = 0; k < (uint32)propertyTracks[i].tangents.Size(); ++k) {
					tangents = tangents || propertyTracks[i].tangents[k].mode != NkTangentMode::NK_TangentMode_Auto;
				}
			}
			const bool sequence = !clipTracks.Empty();
			// (02/10, rig 3D) Les pistes de FORMES : une section de plus, seulement s'il y en a.
			const bool shapes = !morphTracks.Empty();
			const uint32 sectionCount =
				(properties ? 1u : 0u) + (tangents ? 1u : 0u) + (sequence ? 1u : 0u) + (shapes ? 1u : 0u);
			w.U32(sectionCount > 0 ? kNkAnimPropertiesVersion : kNkAnimVersion);
			WriteClipBody(w, *this);
			if (sectionCount > 0) {
				w.U32(sectionCount);
			}
			if (properties) {
				// [sectionCount] puis 'PROP' : [version(u32)=1] [nbPistes(u32)]
				//   par piste : [cible] [propriete] [genre(u8)] [active(u8)] [nbCles(u32)]
				//     par cle : [temps(f32)] [x y z w (4*f32)] [interp(u8)]
				NkByteWriter sct;
				sct.U32(1);
				sct.U32((uint32)propertyTracks.Size());
				for (uint32 i = 0; i < (uint32)propertyTracks.Size(); ++i) {
					const NkPropertyTrack &p = propertyTracks[i];
					sct.Str(p.target);
					sct.Str(p.property);
					sct.U8((uint8)p.kind);
					sct.U8(p.curve.enabled ? 1 : 0);
					sct.U32(p.curve.KeyCount());
					for (uint32 k = 0; k < p.curve.KeyCount(); ++k) {
						const NkKeyframe<NkVec4f> &kf = p.curve.GetKey(k);
						sct.F32(kf.time);
						sct.F32(kf.value.x);
						sct.F32(kf.value.y);
						sct.F32(kf.value.z);
						sct.F32(kf.value.w);
						sct.U8((uint8)kf.interp);
					}
				}
				w.U32(kNkAnimSectionPROP);
				w.U32((uint32)sct.buf.Size());
				w.Raw(sct.buf.Data(), sct.buf.Size());
			}
			if (tangents) {
				// 'TANG' : [version(u32)=1] [nbPistes(u32)] par piste : [nbCles(u32)]
				//   par cle : [mode(u8)] et, si USER ou BREAK : [entree xyzw] [sortie xyzw]
				NkByteWriter sct;
				sct.U32(1);
				sct.U32((uint32)propertyTracks.Size());
				for (uint32 i = 0; i < (uint32)propertyTracks.Size(); ++i) {
					const NkPropertyTrack &p = propertyTracks[i];
					sct.U32(p.curve.KeyCount());
					for (uint32 k = 0; k < p.curve.KeyCount(); ++k) {
						const NkPropertyTangent tg =
							k < (uint32)p.tangents.Size() ? p.tangents[k] : NkPropertyTangent();
						sct.U8((uint8)tg.mode);
						if (tg.mode == NkTangentMode::NK_TangentMode_User ||
							tg.mode == NkTangentMode::NK_TangentMode_Break) {
							for (uint32 c = 0; c < 4; ++c) {
								sct.F32(tg.in[c]);
							}
							for (uint32 c = 0; c < 4; ++c) {
								sct.F32(tg.out[c]);
							}
						}
					}
				}
				w.U32(kNkAnimSectionTANG);
				w.U32((uint32)sct.buf.Size());
				w.Raw(sct.buf.Data(), sct.buf.Size());
			}
			if (sequence) {
				// 'CLPS' : [version(u32)=1] [nbPistes(u32)] par piste : [nom] [poids(f32)]
				//   [additif(u8)] [muette(u8)] [masque] [nbClips(u32)] par clip : [clip]
				//   [debut] [duree] [decalage] [vitesse] [fondu entree] [fondu sortie]
				//   [poids] (f32) [boucle(u8)] [muet(u8)]
				NkByteWriter sct;
				sct.U32(1);
				sct.U32((uint32)clipTracks.Size());
				for (uint32 i = 0; i < (uint32)clipTracks.Size(); ++i) {
					const NkClipStripTrack &tr = clipTracks[i];
					sct.Str(tr.name);
					sct.F32(tr.weight);
					sct.U8(tr.additive ? 1 : 0);
					sct.U8(tr.muted ? 1 : 0);
					sct.Str(tr.mask);
					sct.U32((uint32)tr.strips.Size());
					for (uint32 k = 0; k < (uint32)tr.strips.Size(); ++k) {
						const NkClipStrip &st = tr.strips[k];
						sct.Str(st.clip);
						sct.F32(st.start);
						sct.F32(st.length);
						sct.F32(st.offset);
						sct.F32(st.rate);
						sct.F32(st.blendIn);
						sct.F32(st.blendOut);
						sct.F32(st.weight);
						sct.U8(st.loop ? 1 : 0);
						sct.U8(st.muted ? 1 : 0);
					}
				}
				w.U32(kNkAnimSectionCLPS);
				w.U32((uint32)sct.buf.Size());
				w.Raw(sct.buf.Data(), sct.buf.Size());
			}
			if (shapes) {
				// 'MRPH' : [version(u32)=1] [nbPistes(u32)] par piste : [nom] [active(u8)]
				//   [nbCles(u32)] par cle : [temps(f32)] [valeur(f32)] [interp(u8)]
				NkByteWriter sct;
				sct.U32(1);
				sct.U32((uint32)morphTracks.Size());
				for (uint32 i = 0; i < (uint32)morphTracks.Size(); ++i) {
					const NkAnimationTrack<float32> &tr = morphTracks[i];
					sct.Str(i < (uint32)morphNames.Size() ? morphNames[i] : tr.name);
					sct.U8(tr.enabled ? 1 : 0);
					sct.U32(tr.KeyCount());
					for (uint32 k = 0; k < tr.KeyCount(); ++k) {
						const NkKeyframe<float32> &kf = tr.GetKey(k);
						sct.F32(kf.time);
						sct.F32(kf.value);
						sct.U8((uint8)kf.interp);
					}
				}
				w.U32(kNkAnimSectionMRPH);
				w.U32((uint32)sct.buf.Size());
				w.Raw(sct.buf.Data(), sct.buf.Size());
			}
			if (!NkFile::WriteAllBytes(path.CStr(), w.buf)) {
				logger.Errorf("[NkAnimClip] SaveBinary echec : %s\n", path.CStr());
				return false;
			}
			logger.Info("[NkAnimClip] Saved '{0}' : {1} os, {2} octets\n", path.CStr(), (uint32)boneTracks.Size(),
						(uint32)w.buf.Size());
			return true;
		}

		bool NkAnimationClip::LoadBinary(const NkString &path) {
			NkVector<nk_uint8> bytes = NkFile::ReadAllBytes(path.CStr());
			if (bytes.Empty()) {
				logger.Errorf("[NkAnimClip] LoadBinary vide/absent : %s\n", path.CStr());
				return false;
			}
			NkByteReader r(bytes.Data(), bytes.Size());
			uint32 magic = r.U32(), ver = r.U32();
			// Un fichier d'une AUTRE nature se refuse en la NOMMANT : « magic
			// invalide » enverrait chercher une corruption qui n'existe pas.
			if (magic == kNkAnimCtlMagic) {
				logger.Errorf("[NkAnimClip] %s est un CONTROLEUR d'animation (.nkanimctl, machine a etats), pas un "
							  "clip : NkAnimStateMachine::LoadBinary le lit\n",
							  path.CStr());
				return false;
			}
			if (magic != kNkAnimMagic) {
				logger.Errorf("[NkAnimClip] magic invalide (0x%08X) : %s\n", magic, path.CStr());
				return false;
			}
			if (ver == kNkAnimVersionSections) {
				logger.Errorf("[NkAnimClip] %s est une machine a etats ecrite en .nkanim v3 (format du 29/09, remplace "
							  "par .nkanimctl), pas un clip : NkAnimStateMachine::LoadBinary le lit\n",
							  path.CStr());
				return false;
			}
			if (ver < 1 || (ver > kNkAnimVersion && ver != kNkAnimPropertiesVersion)) {
				logger.Errorf("[NkAnimClip] version %u non supportee : %s\n", ver, path.CStr());
				return false;
			}
			const uint32 count = ReadClipBody(r, ver, *this);
			propertyTracks.Clear();
			clipTracks.Clear();
			morphTracks.Clear();
			morphNames.Clear();
			// 'TANG' peut preceder ou suivre 'PROP' : appliquee apres la boucle.
			const nk_uint8 *tang = nullptr;
			uint32 tangSize = 0;
			if (r.ok && ver == kNkAnimPropertiesVersion) {
				// Les sections : 'PROP' lue, toute autre SAUTEE grace a sa taille.
				const uint32 sectionCount = r.U32();
				for (uint32 sc = 0; sc < sectionCount && r.ok; ++sc) {
					const uint32 tag = r.U32();
					const uint32 size = r.U32();
					if (!r.Need(size)) {
						break;
					}
					NkByteReader s(r.p + r.off, size);
					r.off += size;
					if (tag == kNkAnimSectionTANG) {
						tang = s.p;
						tangSize = size;
						continue;
					}
					if (tag == kNkAnimSectionMRPH) {
						// (02/10, rig 3D) Les pistes de formes, par nom.
						if (s.U32() != 1) {
							continue; // une version future : sautee
						}
						uint32 nt = s.U32();
						if (nt > (s.n - s.off) / 9u) {
							nt = 0;
						}
						for (uint32 i = 0; i < nt && s.ok; ++i) {
							NkAnimationTrack<float32> tr;
							tr.name = s.Str();
							tr.enabled = s.U8() != 0;
							uint32 nk = s.U32();
							if (nk > (s.n - s.off) / 9u) {
								nk = 0;
								s.ok = false;
							}
							for (uint32 k = 0; k < nk && s.ok; ++k) {
								const float32 t = s.F32();
								const float32 v = s.F32();
								const uint8 interp = s.U8();
								tr.AddKey(
									t, v,
									(NkInterpMode)(interp <= (uint8)NkInterpMode::NK_InterpMode_Back ? interp : 1u));
							}
							if (s.ok) {
								morphNames.PushBack(tr.name);
								morphTracks.PushBack(tr);
							}
						}
						continue;
					}
					if (tag == kNkAnimSectionCLPS) {
						if (s.U32() != 1) {
							continue; // une version future : sautee, le clip reste lisible
						}
						uint32 nt = s.U32();
						if (nt > (s.n - s.off) / 18u) {
							nt = 0;
						}
						for (uint32 i = 0; i < nt && s.ok; ++i) {
							NkClipStripTrack tr;
							tr.name = s.Str();
							tr.weight = s.F32();
							tr.additive = s.U8() != 0;
							tr.muted = s.U8() != 0;
							tr.mask = s.Str();
							uint32 ns = s.U32();
							if (ns > (s.n - s.off) / 34u) {
								ns = 0;
							}
							for (uint32 k = 0; k < ns && s.ok; ++k) {
								NkClipStrip st;
								st.clip = s.Str();
								st.start = s.F32();
								st.length = s.F32();
								st.offset = s.F32();
								st.rate = s.F32();
								st.blendIn = s.F32();
								st.blendOut = s.F32();
								st.weight = s.F32();
								st.loop = s.U8() != 0;
								st.muted = s.U8() != 0;
								tr.strips.PushBack(st);
							}
							if (s.ok) {
								clipTracks.PushBack(tr);
							}
						}
						continue;
					}
					if (tag != kNkAnimSectionPROP) {
						continue;
					}
					if (s.U32() != 1) {
						logger.Errorf("[NkAnimClip] section PROP d'une version inconnue : %s\n", path.CStr());
						return false;
					}
					// Meme borne que ReadClipBody : un compte ne depasse jamais ce qui
					// reste a lire (14 o = deux noms vides, genre, drapeau, nombre de cles).
					uint32 np = s.U32();
					if (np > (s.n - s.off) / 14u) {
						s.ok = false;
						np = 0;
					}
					for (uint32 i = 0; i < np && s.ok; ++i) {
						NkPropertyTrack p;
						p.target = s.Str();
						p.property = s.Str();
						const uint8 kind = s.U8();
						p.kind = kind <= (uint8)NkPropertyKind::NK_PropertyKind_Step
									 ? (NkPropertyKind)kind
									 : NkPropertyKind::NK_PropertyKind_Number;
						p.curve.enabled = s.U8() != 0;
						p.curve.name = p.property;
						uint32 nk = s.U32();
						if (nk > (s.n - s.off) / 21u) { // temps + 4 flottants + interp
							s.ok = false;
							nk = 0;
						}
						for (uint32 k = 0; k < nk && s.ok; ++k) {
							const float32 t = s.F32();
							NkVec4f v;
							v.x = s.F32();
							v.y = s.F32();
							v.z = s.F32();
							v.w = s.F32();
							const uint8 interp = s.U8();
							p.curve.AddKey(
								t, v, (NkInterpMode)(interp <= (uint8)NkInterpMode::NK_InterpMode_Back ? interp : 1u));
						}
						propertyTracks.PushBack(p);
					}
					if (!s.ok) {
						r.ok = false;
					}
				}
			}
			if (tang != nullptr) {
				NkByteReader s(tang, tangSize);
				if (s.U32() == 1u) {
					const uint32 np = s.U32();
					for (uint32 i = 0; i < np && s.ok && i < (uint32)propertyTracks.Size(); ++i) {
						NkPropertyTrack &p = propertyTracks[i];
						const uint32 nk = s.U32();
						p.tangents.Clear();
						for (uint32 k = 0; k < nk && s.ok; ++k) {
							NkPropertyTangent tg;
							const uint8 mode = s.U8();
							tg.mode = mode <= (uint8)NkTangentMode::NK_TangentMode_Flat
										  ? (NkTangentMode)mode
										  : NkTangentMode::NK_TangentMode_Auto;
							if (mode == (uint8)NkTangentMode::NK_TangentMode_User ||
								mode == (uint8)NkTangentMode::NK_TangentMode_Break) {
								for (uint32 c = 0; c < 4; ++c) {
									tg.in[c] = s.F32();
								}
								for (uint32 c = 0; c < 4; ++c) {
									tg.out[c] = s.F32();
								}
							}
							p.tangents.PushBack(tg);
						}
						if (p.tangents.Size() != p.curve.KeyCount()) {
							p.tangents.Clear(); // incoherent : toutes automatiques, sans casser le clip
						}
					}
				}
			}
			if (!r.ok) {
				logger.Errorf("[NkAnimClip] LoadBinary tronque : %s\n", path.CStr());
				return false;
			}
			logger.Info("[NkAnimClip] Loaded '{0}' : {1} os, dur={2}s fps={3}\n", path.CStr(), count, duration, fps);
			return true;
		}

		void NkAnimationClip::ApplyFKSkinning(NkVector<NkMat4f> &boneMats) const {
			const uint32 n = (uint32)jointTopo.Size();
			if (n == 0)
				return;
			NkVector<NkMat4f> global;
			global.Resize(n > (uint32)boneMats.Size() ? n : (uint32)boneMats.Size());
			// FK : global[j] = global[parent] × local[j]  (boneMats = locaux en entrée)
			// -- UNE seule conversion, dans Skeleton/ (2026-09-04). Les joints au-dela
			// de boneMats valent l'identite, comme avant.
			for (uint32 j = (uint32)boneMats.Size(); j < (uint32)global.Size(); ++j)
				global[j] = NkMat4f::Identity();
			for (uint32 j = 0; j < (uint32)boneMats.Size() && j < (uint32)global.Size(); ++j)
				global[j] = boneMats[j];
			::nkentseu::anim::NkForwardKinematics(jointParent.Data(), jointTopo.Data(), n, global.Data(),
												  global.Data());
			// skinning[j] = global[j] × inverseBind[j]  (écrit en place)
			for (uint32 j = 0; j < (uint32)boneMats.Size(); ++j) {
				NkMat4f ib = (j < (uint32)jointInverseBind.Size()) ? jointInverseBind[j] : NkMat4f::Identity();
				boneMats[j] = global[j] * ib;
			}
		}

		// Échantillonne une track de matrices BONE-LOCAL avec interp TRS-slerp (correct
		// car les locaux sont des transforms rigides — décompose, lerp T/S, SLERP rotation).
		static NkMat4f SampleBoneLocalSlerp(const NkAnimationTrack<NkMat4f> &tr, float32 t) {
			uint32 n = tr.KeyCount();
			if (n == 0)
				return NkMat4f::Identity();
			if (n == 1 || t <= tr.GetKey(0).time)
				return tr.GetKey(0).value;
			if (t >= tr.GetKey(n - 1).time)
				return tr.GetKey(n - 1).value;
			uint32 hi = 1;
			while (hi < n && tr.GetKey(hi).time <= t)
				++hi;
			uint32 lo = hi - 1;
			const NkKeyframe<NkMat4f> &ka = tr.GetKey(lo);
			const NkKeyframe<NkMat4f> &kb = tr.GetKey(hi);
			float32 dt = kb.time - ka.time;
			float32 a = (dt > 1e-6f) ? (t - ka.time) / dt : 0.f;
			// Interp TRS-NLerp : décompose A/B, lerp translation/scale, NLERP la rotation
			// (lerp de quaternions + normalize, chemin court via le signe du dot). Correct
			// sur des transforms LOCAUX rigides + visuellement propre. (NB : NkQuat::SLerp
			// pur reste buggé sur sa branche trigonométrique pour les grosses rotations ;
			// NLerp est suffisant et stable à 30fps. Cf NkAnima ROADMAP.) Debug : lerp
			// matriciel direct via NK_ANIM_LERPMAT.
			static int lerpmat = -1;
			if (lerpmat < 0) {
				const char *v = getenv("NK_ANIM_LERPMAT");
				lerpmat = (v && v[0] && v[0] != '0') ? 1 : 0;
			}
			if (lerpmat) {
				NkMat4f r;
				for (int i = 0; i < 4; i++)
					for (int j = 0; j < 4; j++)
						r[i][j] = ka.value[i][j] + (kb.value[i][j] - ka.value[i][j]) * a;
				return r;
			}
			return NkBlendLocalTRS(ka.value, kb.value, a);
		}

		// (R30, 02/10) Un os SANS CLE d'un clip local reste a son REPOS, derive des
		// inverses de repos du clip : local = inverseRepos(parent) x repos(os). Il
		// valait l'identite (l'os s'effondrait sur son parent) -- le meme repli que
		// NkSampleClip (Blend/NkAnimMix.cpp), pour que le lecteur et le melange
		// jouent la meme pose.
		static NkMat4f RestLocal(const NkAnimationClip *clip, uint32 i) {
			if (!clip->skeletalLocal || i >= (uint32)clip->jointInverseBind.Size()) {
				return NkMat4f::Identity();
			}
			const int32 p = i < (uint32)clip->jointParent.Size() ? clip->jointParent[i] : -1;
			const NkMat4f world = clip->jointInverseBind[i].Inverse();
			return (p >= 0 && (uint32)p < (uint32)clip->jointInverseBind.Size())
					   ? clip->jointInverseBind[(uint32)p] * world
					   : world;
		}

		// Blend TRS-NLerp de deux matrices BONE-LOCALES (cf. header). Extrait de
		// SampleBoneLocalSlerp pour etre partage avec NkBlendTree1D / state machine.
		NkMat4f NkBlendLocalTRS(const NkMat4f &A, const NkMat4f &B, float32 a) {
			if (a <= 0.f)
				return A;
			if (a >= 1.f)
				return B;
			NkVec3f ta, sa, tb, sb;
			NkMat4f ra, rb;
			A.DecomposeTRS(ta, ra, sa);
			B.DecomposeTRS(tb, rb, sb);
			NkQuatf qa(ra), qb(rb);
			NkVec3f tt = {ta.x + (tb.x - ta.x) * a, ta.y + (tb.y - ta.y) * a, ta.z + (tb.z - ta.z) * a};
			NkVec3f ss = {sa.x + (sb.x - sa.x) * a, sa.y + (sb.y - sa.y) * a, sa.z + (sb.z - sa.z) * a};
			float32 d = qa.x * qb.x + qa.y * qb.y + qa.z * qb.z + qa.w * qb.w;
			NkQuatf qbb = (d < 0.f) ? NkQuatf(-qb.x, -qb.y, -qb.z, -qb.w) : qb;
			NkQuatf qq(qa.x + (qbb.x - qa.x) * a, qa.y + (qbb.y - qa.y) * a, qa.z + (qbb.z - qa.z) * a,
					   qa.w + (qbb.w - qa.w) * a);
			qq = qq.Normalized();
			return NkMat4f::Translate(tt) * qq.ToMat4() * NkMat4f::Scale(ss);
		}

		void NkAnimationClip::BuildSpriteFlipBook(uint32 frameCount, float32 spriteFPS) {
			float32 frameDur = 1.f / spriteFPS;
			for (uint32 i = 0; i < frameCount; i++)
				spriteFrame.AddKey(i * frameDur, (int32)i, NkInterpMode::NK_InterpMode_Step);
			RecalcDuration();
		}

		// ── Clips prédéfinis ──────────────────────────────────────────────────────
		NkAnimationClip *NkAnimationClip::MakeSpinClip(const NkString &name, float32 rpm, NkVec3f axis) {
			auto *c = memory::NkGetDefaultAllocator().New<NkAnimationClip>();
			c->name = name;
			c->duration = 60.f / fmaxf(rpm, 0.001f);
			// Rotation complète : deux keyframes (0 → 360)
			c->rotation.AddKey(0.f, {0, 0, 0, 1}, NkInterpMode::NK_InterpMode_Linear);
			c->rotation.AddKey(c->duration, {0, sinf(NK_PI) * axis.y, 0, cosf(NK_PI) * axis.y},
							   NkInterpMode::NK_InterpMode_Linear);
			return c;
		}

		NkAnimationClip *NkAnimationClip::MakeLightPulse(const NkString &name, float32 minI, float32 maxI,
														 float32 freq) {
			auto *c = memory::NkGetDefaultAllocator().New<NkAnimationClip>();
			c->name = name;
			float32 per = 1.f / fmaxf(freq, 0.001f);
			c->lightIntensity.AddKey(0.f, minI, NkInterpMode::NK_InterpMode_Ease_In_Out);
			c->lightIntensity.AddKey(per * 0.5f, maxI, NkInterpMode::NK_InterpMode_Ease_In_Out);
			c->lightIntensity.AddKey(per, minI, NkInterpMode::NK_InterpMode_Ease_In_Out);
			c->duration = per;
			c->loop = true;
			return c;
		}

		NkAnimationClip *NkAnimationClip::MakeColorFade(const NkString &name, NkVec4f from, NkVec4f to, float32 dur,
														NkInterpMode interp) {
			auto *c = memory::NkGetDefaultAllocator().New<NkAnimationClip>();
			c->name = name;
			c->duration = dur;
			c->albedoColor.AddKey(0.f, from, interp);
			c->albedoColor.AddKey(dur, to, interp);
			return c;
		}

		NkAnimationClip *NkAnimationClip::MakeCameraShake(const NkString &name, float32 intensity, float32 dur,
														  float32 freq) {
			auto *c = memory::NkGetDefaultAllocator().New<NkAnimationClip>();
			c->name = name;
			c->duration = dur;
			uint32 steps = (uint32)(dur * freq);
			for (uint32 i = 0; i <= steps; i++) {
				float32 t = (float32)i / steps * dur;
				float32 env = 1.f - t / dur; // enveloppe d'atténuation
				float32 ox = (((i * 12345 + 7) % 100) / 100.f * 2.f - 1.f) * intensity * env;
				float32 oy = (((i * 23456 + 3) % 100) / 100.f * 2.f - 1.f) * intensity * env;
				c->cameraPosition.AddKey(t, {ox, oy, 0}, NkInterpMode::NK_InterpMode_Linear);
			}
			return c;
		}

		NkAnimationClip *NkAnimationClip::MakeProceduralWalk(uint32 boneCount, float32 dur) {
			auto *c = memory::NkGetDefaultAllocator().New<NkAnimationClip>();
			c->name = "ProceduralWalk";
			c->duration = dur;
			c->ResizeBones(boneCount);
			// Animer chaque bone avec une sinusoïde décalée
			for (uint32 b = 0; b < boneCount; b++) {
				float32 phase = (float32)b / (boneCount > 1 ? boneCount - 1 : 1) * NK_PI;
				uint32 steps = 16;
				for (uint32 s = 0; s <= steps; s++) {
					float32 t = (float32)s / steps * dur;
					float32 a = sinf(2 * NK_PI * t / dur + phase) * 0.3f;
					// Rotation Y simple
					NkMat4f mat;
					float32 ca = cosf(a), sa = sinf(a);
					mat = NkMat4f::Identity();
					mat[0][0] = ca;
					mat[2][0] = -sa;
					mat[0][2] = sa;
					mat[2][2] = ca;
					mat[3][1] = (float32)b * 0.15f;
					c->boneTracks[b].AddKey(t, mat, NkInterpMode::NK_InterpMode_Linear);
				}
			}
			return c;
		}

		// =========================================================================
		// NkAnimationPlayer
		// =========================================================================
		void NkAnimationPlayer::SetClip(const NkAnimationClip *clip, bool autoResize) {
			mClip = clip;
			mTime = 0.f;
			if (clip && autoResize) {
				mState.boneMatrices.Resize(clip->boneCount);
				for (auto &b : mState.boneMatrices)
					b = NkMat4f::Identity();
				mState.morphWeights.Resize((uint32)clip->morphTracks.Size(), 0.f);
			}
		}

		void NkAnimationPlayer::Play(NkPlayMode mode, float32 speed) {
			mMode = mode;
			mSpeed = speed;
			mPlaying = true;
			for (auto &mk : mMarkers)
				mk.fired = false;
		}

		void NkAnimationPlayer::Pause() {
			mPlaying = false;
		}

		void NkAnimationPlayer::Stop() {
			mPlaying = false;
			mTime = 0.f;
		}

		void NkAnimationPlayer::SeekTo(float32 t) {
			mTime = t;
		}

		float32 NkAnimationPlayer::GetNormTime() const {
			if (!mClip || mClip->duration <= 0.f)
				return 0.f;
			return mTime / mClip->duration;
		}

		int32 NkAnimationPlayer::GetFrame() const {
			if (!mClip)
				return 0;
			return (int32)(mTime * mClip->fps);
		}

		void NkAnimationPlayer::AddMarker(float32 t, const NkString &ev) {
			Marker mk;
			mk.time = t;
			mk.name = ev;
			mMarkers.PushBack(mk);
		}

		void NkAnimationPlayer::BlendTo(const NkAnimationClip *next, float32 blendDur) {
			mNextClip = next;
			mBlendT = blendDur;
			mBlendDur = blendDur;
		}

		void NkAnimationPlayer::WrapTime(float32 &t, float32 dur) {
			if (dur <= 0.f) {
				t = 0.f;
				return;
			}
			switch (mMode) {
				case NkPlayMode::NK_PlayMode_Loop:
					while (t >= dur)
						t -= dur;
					while (t < 0.f)
						t += dur;
					break;
				case NkPlayMode::NK_PlayMode_Ping_Pong: {
					float32 cycle = 2.f * dur;
					while (t >= cycle)
						t -= cycle;
					if (t > dur)
						t = cycle - t;
					break;
				}
				case NkPlayMode::NK_PlayMode_Clamp:
					if (t > dur)
						t = dur;
					break;
				case NkPlayMode::NK_PlayMode_Once:
					if (t >= dur) {
						t = dur;
						mPlaying = false;
					}
					break;
			}
		}

		void NkAnimationPlayer::Update(float32 dt) {
			if (!mClip)
				return;

			if (mPlaying) {
				mTime += dt * mSpeed;
				WrapTime(mTime, mClip->duration);
			}

			// Markers
			for (auto &mk : mMarkers) {
				if (!mk.fired && mTime >= mk.time) {
					mk.fired = true;
					if (mMarkerCb)
						mMarkerCb(mk.name);
				}
			}

			// Blending
			if (mBlendT > 0.f && mNextClip) {
				mBlendT = fmaxf(0.f, mBlendT - dt);
				float32 w = mBlendT / fmaxf(mBlendDur, 0.001f);
				Evaluate(mClip, mTime, mState);
				Evaluate(mNextClip, mTime, mBlendState);
				BlendStates(mState, mBlendState, w);
				if (mBlendT <= 0.f) {
					mClip = mNextClip;
					mNextClip = nullptr;
				}
			} else {
				Evaluate(mClip, mTime, mState);
			}
			// (08/12/2026) Les os de torsion suivent leur source APRES l'echantillonnage (et le
			// melange) de n'importe quel clip : la contrainte vient du squelette, pas du clip (CRITERES_12, K6).
			if (mTwist != nullptr && mClip != nullptr &&
				(uint32)mClip->jointInverseBind.Size() == (uint32)mState.boneMatrices.Size()) {
				mTwist->ApplyToSkin(mState.boneMatrices.Data(), mClip->jointInverseBind.Data(),
									(uint32)mState.boneMatrices.Size());
			}

			ComputeSpriteUV(mState, mClip);
			ComputeTransformMatrix(mState);
		}

		void NkAnimationPlayer::Evaluate(const NkAnimationClip *clip, float32 t, NkAnimationState &s) {
			if (!clip)
				return;
			// Bones
			s.boneMatrices.Resize(clip->boneCount);
			if (clip->skeletalLocal && !clip->jointTopo.Empty()) {
				// Mode LOCAL : sample bone-local (slerp) -> FK -> skinning.
				for (uint32 i = 0; i < clip->boneCount; i++) {
					if (i < (uint32)clip->boneTracks.Size() && !clip->boneTracks[i].Empty()) {
						s.boneMatrices[i] = SampleBoneLocalSlerp(clip->boneTracks[i], t);
						continue;
					}
					s.boneMatrices[i] = RestLocal(clip, i);
					// (24/11/2026, nkcraft-import-complet) UN OS ANIME PAR SES PISTES DE PROPRIETES (une action
					// importee sans perte, NKCraft) : sa locale = ces pistes, les composantes non animees venant de son
					// repos -- la MEME evaluation que NKCraft (EvaluateNodeTRS). Un clip sans telles pistes ne change
					// pas.
					if (i < (uint32)clip->jointNames.Size() && !clip->propertyTracks.Empty()) {
						NkVec3f T, S;
						NkMat4f Rm;
						s.boneMatrices[i].DecomposeTRS(T, Rm, S);
						const NkQuatf q0(Rm);
						NkVec4f R{q0.x, q0.y, q0.z, q0.w};
						if (clip->EvaluateNodeTRS(clip->jointNames[i], t, T, R, S)) {
							const NkQuatf q(R.x, R.y, R.z, R.w);
							s.boneMatrices[i] = NkMat4f::Translate(T) * q.Normalized().ToMat4() * NkMat4f::Scale(S);
						}
					}
				}
				clip->ApplyFKSkinning(s.boneMatrices);
			} else {
				// Mode legacy : boneTracks = matrices de skinning directes.
				for (uint32 i = 0; i < clip->boneCount; i++)
					s.boneMatrices[i] = (i < (uint32)clip->boneTracks.Size() && !clip->boneTracks[i].Empty())
											? clip->boneTracks[i].Evaluate(t)
											: NkMat4f::Identity();
			}
			// Morph
			s.morphWeights.Resize((uint32)clip->morphTracks.Size(), 0.f);
			for (uint32 i = 0; i < (uint32)clip->morphTracks.Size(); i++)
				s.morphWeights[i] = clip->morphTracks[i].Evaluate(t);
			// UV
			if (!clip->uvOffset.Empty())
				s.uvOffset = clip->uvOffset.Evaluate(t);
			if (!clip->uvScale.Empty())
				s.uvScale = clip->uvScale.Evaluate(t);
			if (!clip->uvRotation.Empty())
				s.uvRotation = clip->uvRotation.Evaluate(t);
			if (!clip->spriteFrame.Empty())
				s.spriteFrame = clip->spriteFrame.Evaluate(t);
			// Matériau
			if (!clip->albedoColor.Empty())
				s.albedo = clip->albedoColor.Evaluate(t);
			if (!clip->emissiveColor.Empty()) {
				auto c = clip->emissiveColor.Evaluate(t);
				s.emissive = {c.x, c.y, c.z};
			}
			if (!clip->emissiveStrength.Empty())
				s.emissiveStrength = clip->emissiveStrength.Evaluate(t);
			if (!clip->metallic.Empty())
				s.metallic = clip->metallic.Evaluate(t);
			if (!clip->roughness.Empty())
				s.roughness = clip->roughness.Evaluate(t);
			if (!clip->opacity.Empty())
				s.opacity = clip->opacity.Evaluate(t);
			// Transform
			if (!clip->position.Empty())
				s.position = clip->position.Evaluate(t);
			if (!clip->rotation.Empty())
				s.rotation = clip->rotation.Evaluate(t);
			if (!clip->scale.Empty())
				s.scale = clip->scale.Evaluate(t);
			// Caméra
			if (!clip->cameraPosition.Empty())
				s.camPos = clip->cameraPosition.Evaluate(t);
			if (!clip->cameraTarget.Empty())
				s.camTarget = clip->cameraTarget.Evaluate(t);
			if (!clip->cameraFOV.Empty())
				s.camFOV = clip->cameraFOV.Evaluate(t);
			if (!clip->cameraDOFFocus.Empty())
				s.camDOFFocus = clip->cameraDOFFocus.Evaluate(t);
			if (!clip->cameraDOFAperture.Empty())
				s.camDOFApt = clip->cameraDOFAperture.Evaluate(t);
			// Lumière
			if (!clip->lightIntensity.Empty()) {
				s.lightIntensity = clip->lightIntensity.Evaluate(t);
			}
			if (!clip->lightColor.Empty()) {
				s.lightColor = clip->lightColor.Evaluate(t);
			}
			if (!clip->lightPosition.Empty()) {
				s.lightPos = clip->lightPosition.Evaluate(t);
			}
			if (!clip->lightRange.Empty()) {
				s.lightRange = clip->lightRange.Evaluate(t);
			}
			// Post-process
			if (!clip->ppExposure.Empty())
				s.ppExposure = clip->ppExposure.Evaluate(t);
			if (!clip->ppSaturation.Empty())
				s.ppSaturation = clip->ppSaturation.Evaluate(t);
			if (!clip->ppContrast.Empty())
				s.ppContrast = clip->ppContrast.Evaluate(t);
			if (!clip->ppBloomStrength.Empty())
				s.ppBloom = clip->ppBloomStrength.Evaluate(t);
			if (!clip->ppDOFFocus.Empty())
				s.ppDOFFocus = clip->ppDOFFocus.Evaluate(t);
			if (!clip->ppVignetteIntensity.Empty())
				s.ppVignette = clip->ppVignetteIntensity.Evaluate(t);
		}

		void NkAnimationPlayer::BlendStates(NkAnimationState &a, const NkAnimationState &b, float32 w) {
			// w=1 → a, w=0 → b
			float32 iw = 1.f - w;
			for (uint32 i = 0; i < (uint32)a.boneMatrices.Size() && i < (uint32)b.boneMatrices.Size(); i++) {
				for (int r = 0; r < 4; r++)
					for (int c = 0; c < 4; c++)
						a.boneMatrices[i][r][c] = a.boneMatrices[i][r][c] * w + b.boneMatrices[i][r][c] * iw;
			}
			auto lerpf = [](float32 x, float32 y, float32 t) {
				// Interpolation linéaire.
				return x + (y - x) * t;
			};
			auto lerpv3 = [](NkVec3f x, NkVec3f y, float32 t) -> NkVec3f {
				return {x.x + (y.x - x.x) * t, x.y + (y.y - x.y) * t, x.z + (y.z - x.z) * t};
			};
			a.albedo.x = lerpf(a.albedo.x, b.albedo.x, iw);
			a.albedo.y = lerpf(a.albedo.y, b.albedo.y, iw);
			a.albedo.z = lerpf(a.albedo.z, b.albedo.z, iw);
			a.albedo.w = lerpf(a.albedo.w, b.albedo.w, iw);
			a.metallic = lerpf(a.metallic, b.metallic, iw);
			a.roughness = lerpf(a.roughness, b.roughness, iw);
			a.opacity = lerpf(a.opacity, b.opacity, iw);
			a.position = lerpv3(a.position, b.position, iw);
			a.lightIntensity = lerpf(a.lightIntensity, b.lightIntensity, iw);
			a.ppExposure = lerpf(a.ppExposure, b.ppExposure, iw);
		}

		void NkAnimationPlayer::ComputeSpriteUV(NkAnimationState &s, const NkAnimationClip *clip) {
			if (!clip || clip->spriteAtlasCols < 1 || clip->spriteAtlasRows < 1)
				return;
			uint32 f = (uint32)fmaxf(0.f, (float32)s.spriteFrame);
			uint32 total = clip->spriteAtlasCols * clip->spriteAtlasRows;
			f %= math::NkMax(1u, total);
			uint32 col = f % clip->spriteAtlasCols;
			uint32 row = f / clip->spriteAtlasCols;
			float32 cw = 1.f / clip->spriteAtlasCols;
			float32 rh = 1.f / clip->spriteAtlasRows;
			s.spriteUV = {col * cw, row * rh, (col + 1) * cw, (row + 1) * rh};
		}

		void NkAnimationPlayer::ComputeTransformMatrix(NkAnimationState &s) {
			// TRS : Translation * Rotation(quat) * Scale
			// Quaternion → matrice
			float32 qx = s.rotation.x, qy = s.rotation.y, qz = s.rotation.z, qw = s.rotation.w;
			float32 x2 = qx * qx, y2 = qy * qy, z2 = qz * qz;
			NkMat4f rot = NkMat4f::Identity();
			rot[0][0] = 1 - 2 * (y2 + z2);
			rot[1][0] = 2 * (qx * qy - qz * qw);
			rot[2][0] = 2 * (qx * qz + qy * qw);
			rot[0][1] = 2 * (qx * qy + qz * qw);
			rot[1][1] = 1 - 2 * (x2 + z2);
			rot[2][1] = 2 * (qy * qz - qx * qw);
			rot[0][2] = 2 * (qx * qz - qy * qw);
			rot[1][2] = 2 * (qy * qz + qx * qw);
			rot[2][2] = 1 - 2 * (x2 + y2);
			NkMat4f trs = NkMat4f::Translate(s.position) * rot * NkMat4f::Scale(s.scale);
			s.transform = trs;
		}

		// =========================================================================
		// NkBlendTree1D
		// =========================================================================

		// (08/12/2026) Les os de torsion des arbres de melange et de la machine d'etats : le MEME
		// chemin que NkAnimationPlayer::Update (ApplyToSkin sur les matrices de peau finales, avec la liaison inverse
		// du clip de reference). Sans contrainte, ou si les tailles ne s'accordent pas, l'etat ne change pas
		// (CRITERES_13, K8).
		static void ApplySkeletonTwist(const NkTwistConstraint *twist, const NkAnimationClip *ref,
									   NkAnimationState &s) {
			if (twist == nullptr || ref == nullptr ||
				(uint32)ref->jointInverseBind.Size() != (uint32)s.boneMatrices.Size()) {
				return;
			}
			(void)twist->ApplyToSkin(s.boneMatrices.Data(), ref->jointInverseBind.Data(),
									 (uint32)s.boneMatrices.Size());
		}

		// Evaluation SQUELETTE (+morphs) d'un clip — sous-ensemble du
		// NkAnimationPlayer::Evaluate (les tracks materiau/camera ne sont pas
		// concernees par le blend d'animations de personnage).
		static void EvalSkeletalLocal(const NkAnimationClip *clip, float32 t, NkVector<NkMat4f> &outLocal) {
			outLocal.Resize(clip->boneCount);
			for (uint32 i = 0; i < clip->boneCount; i++)
				outLocal[i] = (i < (uint32)clip->boneTracks.Size() && !clip->boneTracks[i].Empty())
								  ? SampleBoneLocalSlerp(clip->boneTracks[i], t)
								  : RestLocal(clip, i);
		}

		void NkBlendTree1D::AddClip(const NkAnimationClip *clip, float32 pos) {
			if (!clip)
				return;
			Entry e;
			e.clip = clip;
			e.pos = pos;
			// Insertion triee par pos croissante.
			usize at = 0;
			while (at < mEntries.Size() && mEntries[at].pos < pos)
				++at;
			mEntries.Insert(mEntries.Begin() + at, e);
		}

		void NkBlendTree1D::SetParameter(float32 x) {
			if (mEntries.Empty()) {
				mParam = x;
				return;
			}
			const float32 lo = mEntries[0].pos;
			const float32 hi = mEntries[mEntries.Size() - 1].pos;
			mParam = x < lo ? lo : (x > hi ? hi : x);
		}

		void NkBlendTree1D::Update(float32 dt) {
			if (mEntries.Empty())
				return;
			const uint32 n = (uint32)mEntries.Size();

			// Voisins autour de mParam + poids de blend.
			uint32 hi = 0;
			while (hi < n && mEntries[hi].pos <= mParam)
				++hi;
			uint32 lo = (hi > 0) ? hi - 1 : 0;
			if (hi >= n)
				hi = n - 1;
			float32 w = 0.f;
			if (hi != lo) {
				const float32 span = mEntries[hi].pos - mEntries[lo].pos;
				w = (span > 1e-6f) ? (mParam - mEntries[lo].pos) / span : 0.f;
			}
			const NkAnimationClip *A = mEntries[lo].clip;
			const NkAnimationClip *B = mEntries[hi].clip;

			// Duree INTERPOLEE -> avance du temps NORMALISE (phases synchro :
			// les deux clips sont echantillonnes a la meme phase 0..1).
			const float32 durA = A->duration > 1e-4f ? A->duration : 1.f;
			const float32 durB = B->duration > 1e-4f ? B->duration : 1.f;
			const float32 dur = durA + (durB - durA) * w;
			mNormTime += dt * mSpeed / dur;
			mNormTime -= floorf(mNormTime);

			// Sample bone-LOCAL des deux clips puis blend par os AVANT le FK.
			if (A->skeletalLocal && !A->jointTopo.Empty()) {
				EvalSkeletalLocal(A, mNormTime * durA, mState.boneMatrices);
				if (w > 1e-4f && B != A) {
					EvalSkeletalLocal(B, mNormTime * durB, mScratch);
					const uint32 bc = (uint32)mState.boneMatrices.Size();
					for (uint32 i = 0; i < bc && i < (uint32)mScratch.Size(); i++)
						mState.boneMatrices[i] = NkBlendLocalTRS(mState.boneMatrices[i], mScratch[i], w);
				}
				mLocalPose = mState.boneMatrices; // pose locale pre-FK (crossfade SM)
				A->ApplyFKSkinning(mState.boneMatrices);
			} else {
				mLocalPose.Clear();
				// Mode legacy (matrices de skinning directes) : lerp matriciel,
				// approximation acceptable pour de petits ecarts de pose.
				mState.boneMatrices.Resize(A->boneCount);
				for (uint32 i = 0; i < A->boneCount; i++) {
					NkMat4f ma = (i < (uint32)A->boneTracks.Size() && !A->boneTracks[i].Empty())
									 ? A->boneTracks[i].Evaluate(mNormTime * durA)
									 : NkMat4f::Identity();
					if (w > 1e-4f && B != A && i < (uint32)B->boneTracks.Size() && !B->boneTracks[i].Empty()) {
						NkMat4f mb = B->boneTracks[i].Evaluate(mNormTime * durB);
						for (int r = 0; r < 4; r++)
							for (int c = 0; c < 4; c++)
								ma[r][c] = ma[r][c] + (mb[r][c] - ma[r][c]) * w;
					}
					mState.boneMatrices[i] = ma;
				}
			}

			ApplySkeletonTwist(mTwist, A, mState); // (08/12/2026) apres le melange et la FK
			// Morph weights : blend lineaire si les deux clips en ont.
			const uint32 nmA = (uint32)A->morphTracks.Size();
			const uint32 nmB = (uint32)B->morphTracks.Size();
			const uint32 nm = nmA > nmB ? nmA : nmB;
			mState.morphWeights.Resize(nm, 0.f);
			for (uint32 i = 0; i < nm; i++) {
				const float32 wa = (i < nmA) ? A->morphTracks[i].Evaluate(mNormTime * durA) : 0.f;
				const float32 wb = (i < nmB) ? B->morphTracks[i].Evaluate(mNormTime * durB) : 0.f;
				mState.morphWeights[i] = wa + (wb - wa) * w;
			}
		}

		// =========================================================================
		// NkBlendTree2D
		// =========================================================================
		void NkBlendTree2D::AddClip(const NkAnimationClip *clip, NkVec2f pos) {
			if (!clip)
				return;
			Entry e;
			e.clip = clip;
			e.pos = pos;
			mEntries.PushBack(e);
		}

		void NkBlendTree2D::SetParameter(NkVec2f p) {
			mParam = p;
		}

		void NkBlendTree2D::Update(float32 dt) {
			if (mEntries.Empty())
				return;
			const uint32 n = (uint32)mEntries.Size();

			// ── Poids inverse-distance (Shepard, p=2), hit exact = clip pur ──────
			float32 wsum = 0.f;
			int32 exact = -1;
			for (uint32 i = 0; i < n; i++) {
				const float32 dx = mEntries[i].pos.x - mParam.x;
				const float32 dy = mEntries[i].pos.y - mParam.y;
				const float32 d2 = dx * dx + dy * dy;
				if (d2 < 1e-8f) {
					exact = (int32)i;
					break;
				}
				mEntries[i].weight = 1.f / d2;
				wsum += mEntries[i].weight;
			}
			if (exact >= 0) {
				for (uint32 i = 0; i < n; i++)
					mEntries[i].weight = (i == (uint32)exact) ? 1.f : 0.f;
			} else if (wsum > 1e-12f) {
				for (uint32 i = 0; i < n; i++)
					mEntries[i].weight /= wsum;
			}

			// ── Duree ponderee -> temps normalise (phases synchro) ──────────────
			float32 dur = 0.f;
			for (uint32 i = 0; i < n; i++) {
				const float32 di = mEntries[i].clip->duration > 1e-4f ? mEntries[i].clip->duration : 1.f;
				dur += mEntries[i].weight * di;
			}
			if (dur < 1e-4f)
				dur = 1.f;
			mNormTime += dt * mSpeed / dur;
			mNormTime -= floorf(mNormTime);

			// ── Blend bone-LOCAL CUMULATIF : result = melange progressif ────────
			// resultat := blend(resultat, pose_i, w_i / accW) — equivalent au
			// barycentre des N poses sans etendre NkBlendLocalTRS a N entrees.
			const NkAnimationClip *skel = mEntries[0].clip;
			if (skel->skeletalLocal && !skel->jointTopo.Empty()) {
				float32 accW = 0.f;
				bool first = true;
				for (uint32 i = 0; i < n; i++) {
					const float32 w = mEntries[i].weight;
					if (w < 1e-4f)
						continue;
					const NkAnimationClip *c = mEntries[i].clip;
					const float32 dc = c->duration > 1e-4f ? c->duration : 1.f;
					if (first) {
						EvalSkeletalLocal(c, mNormTime * dc, mLocalPose);
						accW = w;
						first = false;
						continue;
					}
					EvalSkeletalLocal(c, mNormTime * dc, mScratch);
					const float32 a = w / (accW + w);
					const uint32 bc = (uint32)mLocalPose.Size();
					for (uint32 b = 0; b < bc && b < (uint32)mScratch.Size(); b++)
						mLocalPose[b] = NkBlendLocalTRS(mLocalPose[b], mScratch[b], a);
					accW += w;
				}
				if (first)
					EvalSkeletalLocal(skel, mNormTime * skel->duration, mLocalPose);
				mState.boneMatrices = mLocalPose;
				skel->ApplyFKSkinning(mState.boneMatrices);
				ApplySkeletonTwist(mTwist, skel, mState); // (08/12/2026) apres le melange et la FK
			} else {
				mLocalPose.Clear();
			}

			// ── Morph weights : moyenne ponderee ─────────────────────────────────
			uint32 nm = 0;
			for (uint32 i = 0; i < n; i++)
				if ((uint32)mEntries[i].clip->morphTracks.Size() > nm)
					nm = (uint32)mEntries[i].clip->morphTracks.Size();
			mState.morphWeights.Resize(nm, 0.f);
			for (uint32 m = 0; m < nm; m++) {
				float32 acc = 0.f;
				for (uint32 i = 0; i < n; i++) {
					const NkAnimationClip *c = mEntries[i].clip;
					if (m < (uint32)c->morphTracks.Size()) {
						const float32 dc = c->duration > 1e-4f ? c->duration : 1.f;
						acc += mEntries[i].weight * c->morphTracks[m].Evaluate(mNormTime * dc);
					}
				}
				mState.morphWeights[m] = acc;
			}
		}

#include "NKAnima/Clip/NkAnimStateMachine.inl" // NkAnimStateMachine : la machine à états hiérarchique
	} // namespace anim
} // namespace nkentseu
