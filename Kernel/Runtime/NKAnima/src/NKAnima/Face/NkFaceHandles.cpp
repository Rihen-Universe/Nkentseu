// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// @File    Kernel/Runtime/NKAnima/src/NKAnima/Face/NkFaceHandles.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
//  Les poignees du visage (voir NkFaceHandles.h). Sans bibliotheque standard.
// -----------------------------------------------------------------------------
#include "NKAnima/Face/NkFaceHandles.h"

namespace nkentseu {
	namespace anim {

		namespace {

			// LA TABLE. Les formes sont les 52 standard (ARKit), dans l'ordre ou la poignee les prefere ; une forme
			// n'apparait qu'une fois dans toute la table (glisser une poignee ne touche pas les formes d'une autre).
			// Hors table au lot 1 : le regard (eyeLook*, une cible du regard viendra), cheekPuff et mouthClose (des
			// formes de volume et de correction, sans point de peau qui les porte seul).
			// Les marges sont en metres (le glTF est en metres, y en haut).
			// (27/12/2026, lot 2) La table du lot 1, chaque ligne avec sa borne (cap, capBy), plus : mouthClose sur la
			// levre basse (borne par jawOpen), les deux moities de cheekPuff (puff_L, puff_R) et le regard (eye_L,
			// eye_R, l'os de l'oeil) : des formes « face. » qu'engendre le rig (NkFaceRig.h). Les moteurs libres «
			// face.<id>.u / .v » ne s'ecrivent pas ici : Build les ajoute s'ils existent. L'ancienne table (lot 1) a 11
			// champs par ligne et les memes 18 lignes ; elle est remplacee, pas changee.
			const NkFaceHandleDef kTable[] = {
				{"brow_center",
				 "Sourcils (milieu)",
				 {"browInnerUp"},
				 0u,
				 true,
				 nullptr,
				 0.f,
				 nullptr,
				 0.f,
				 nullptr,
				 0.f,
				 nullptr,
				 nullptr},
				{"brow_L",
				 "Sourcil gauche",
				 {"browOuterUpLeft", "browDownLeft"},
				 0u,
				 false,
				 nullptr,
				 0.f,
				 nullptr,
				 0.f,
				 nullptr,
				 0.f,
				 nullptr,
				 nullptr},
				{"brow_R",
				 "Sourcil droit",
				 {"browOuterUpRight", "browDownRight"},
				 0u,
				 false,
				 nullptr,
				 0.f,
				 nullptr,
				 0.f,
				 nullptr,
				 0.f,
				 nullptr,
				 nullptr},
				{"lid_upper_L",
				 "Paupière haute gauche",
				 {"eyeBlinkLeft", "eyeWideLeft"},
				 0u,
				 false,
				 nullptr,
				 0.f,
				 nullptr,
				 0.f,
				 nullptr,
				 0.f,
				 nullptr,
				 nullptr},
				{"lid_upper_R",
				 "Paupière haute droite",
				 {"eyeBlinkRight", "eyeWideRight"},
				 0u,
				 false,
				 nullptr,
				 0.f,
				 nullptr,
				 0.f,
				 nullptr,
				 0.f,
				 nullptr,
				 nullptr},
				{"lid_lower_L",
				 "Paupière basse gauche",
				 {"eyeSquintLeft"},
				 0u,
				 false,
				 nullptr,
				 0.f,
				 nullptr,
				 0.f,
				 nullptr,
				 0.f,
				 nullptr,
				 nullptr},
				{"lid_lower_R",
				 "Paupière basse droite",
				 {"eyeSquintRight"},
				 0u,
				 false,
				 nullptr,
				 0.f,
				 nullptr,
				 0.f,
				 nullptr,
				 0.f,
				 nullptr,
				 nullptr},
				{"cheek_L",
				 "Joue gauche",
				 {"cheekSquintLeft"},
				 0u,
				 false,
				 nullptr,
				 0.f,
				 nullptr,
				 0.f,
				 nullptr,
				 0.f,
				 nullptr,
				 nullptr},
				{"cheek_R",
				 "Joue droite",
				 {"cheekSquintRight"},
				 0u,
				 false,
				 nullptr,
				 0.f,
				 nullptr,
				 0.f,
				 nullptr,
				 0.f,
				 nullptr,
				 nullptr},
				{"mouth",
				 "Bouche",
				 {"mouthPucker", "mouthFunnel", "mouthLeft", "mouthRight"},
				 1u,
				 true,
				 nullptr,
				 0.f,
				 nullptr,
				 0.f,
				 nullptr,
				 0.f,
				 nullptr,
				 nullptr},
				{"lip_upper",
				 "Lèvre haute",
				 {"mouthUpperUpLeft", "mouthUpperUpRight", "mouthRollUpper", "mouthShrugUpper"},
				 2u,
				 true,
				 nullptr,
				 0.f,
				 "mouth",
				 0.006f,
				 nullptr,
				 0.f,
				 nullptr,
				 nullptr},
				{"lip_lower",
				 "Lèvre basse",
				 {"mouthLowerDownLeft", "mouthLowerDownRight", "mouthRollLower", "mouthShrugLower", "mouthClose"},
				 2u,
				 true,
				 "mouth",
				 0.006f,
				 nullptr,
				 0.f,
				 nullptr,
				 0.f,
				 "mouthClose",
				 "jawOpen"},
				{"nose_L",
				 "Narine gauche",
				 {"noseSneerLeft"},
				 0u,
				 false,
				 "lid_lower_L",
				 0.012f,
				 "lip_upper",
				 0.01f,
				 nullptr,
				 0.f,
				 nullptr,
				 nullptr},
				{"nose_R",
				 "Narine droite",
				 {"noseSneerRight"},
				 0u,
				 false,
				 "lid_lower_R",
				 0.012f,
				 "lip_upper",
				 0.01f,
				 nullptr,
				 0.f,
				 nullptr,
				 nullptr},
				{"corner_L",
				 "Coin des lèvres gauche",
				 {"mouthSmileLeft", "mouthFrownLeft", "mouthStretchLeft", "mouthDimpleLeft", "mouthPressLeft"},
				 0u,
				 false,
				 nullptr,
				 0.f,
				 nullptr,
				 0.f,
				 nullptr,
				 0.f,
				 nullptr,
				 nullptr},
				{"corner_R",
				 "Coin des lèvres droit",
				 {"mouthSmileRight", "mouthFrownRight", "mouthStretchRight", "mouthDimpleRight", "mouthPressRight"},
				 0u,
				 false,
				 nullptr,
				 0.f,
				 nullptr,
				 0.f,
				 nullptr,
				 0.f,
				 nullptr,
				 nullptr},
				{"jaw",
				 "Mâchoire",
				 {"jawOpen", "jawLeft", "jawRight", "jawForward"},
				 1u,
				 true,
				 "lip_lower",
				 0.02f,
				 nullptr,
				 0.f,
				 nullptr,
				 0.f,
				 nullptr,
				 nullptr},
				// La langue est DANS la bouche : elle ne se montre (et ne se prend) que la bouche ouverte.
				{"tongue",
				 "Langue",
				 {"tongueOut"},
				 0u,
				 false,
				 nullptr,
				 0.f,
				 nullptr,
				 0.f,
				 "jawOpen",
				 0.15f,
				 nullptr,
				 nullptr},
				{"puff_L",
				 "Joue gonflée gauche",
				 {"face.cheekPuff.L"},
				 0u,
				 false,
				 nullptr,
				 0.f,
				 nullptr,
				 0.f,
				 nullptr,
				 0.f,
				 nullptr,
				 nullptr},
				{"puff_R",
				 "Joue gonflée droite",
				 {"face.cheekPuff.R"},
				 0u,
				 false,
				 nullptr,
				 0.f,
				 nullptr,
				 0.f,
				 nullptr,
				 0.f,
				 nullptr,
				 nullptr},
				{"eye_L",
				 "Regard gauche",
				 {"face.eye_L.yaw", "face.eye_L.pitch"},
				 0u,
				 false,
				 nullptr,
				 0.f,
				 nullptr,
				 0.f,
				 nullptr,
				 0.f,
				 nullptr,
				 nullptr},
				{"eye_R",
				 "Regard droit",
				 {"face.eye_R.yaw", "face.eye_R.pitch"},
				 0u,
				 false,
				 nullptr,
				 0.f,
				 nullptr,
				 0.f,
				 nullptr,
				 0.f,
				 nullptr,
				 nullptr},
			};
			constexpr uint32 kTableCount = (uint32)(sizeof(kTable) / sizeof(kTable[0]));

			/// Le plan du milieu : une ancre « centrale » s'en tient a 3 mm.
			constexpr float32 kCentralTolerance = 0.003f;

			bool SameText(const char *a, const char *b) {
				if (a == nullptr || b == nullptr) {
					return false;
				}
				while (*a != 0 && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			float32 Abs(float32 v) {
				return v < 0.f ? -v : v;
			}

			math::NkVec3f Vec(float32 x, float32 y, float32 z) {
				math::NkVec3f v;
				v.x = x;
				v.y = y;
				v.z = z;
				return v;
			}

			float32 Dot3(const math::NkVec3f &a, const math::NkVec3f &b) {
				return a.x * b.x + a.y * b.y + a.z * b.z;
			}

			float32 Length(const math::NkVec3f &a) {
				const float32 d = Dot3(a, a);
				return d > 0.f ? math::NkSqrt(d) : 0.f;
			}

			/// La forme de reference d'une forme (comme NkShapeKeySet::Evaluate).
			int32 RefOf(const NkShapeKeySet &s, uint32 k) {
				const int32 r = s.keys[k].relativeTo;
				return (r >= 0 && (uint32)r < s.Count() && r != (int32)k) ? r : 0;
			}

			/// Le deplacement de la forme `k` au sommet `v` (forme a 1).
			math::NkVec3f DeltaAt(const NkShapeKeySet &s, uint32 k, uint32 v) {
				const math::NkVec3f &p = s.keys[k].positions[v];
				const math::NkVec3f &q = s.keys[(uint32)RefOf(s, k)].positions[v];
				return Vec(p.x - q.x, p.y - q.y, p.z - q.z);
			}

			/// La forme deplace-t-elle ce sommet (au bit : la base et la forme different) ?
			bool Moves(const NkShapeKeySet &s, uint32 k, uint32 v) {
				const math::NkVec3f &p = s.keys[k].positions[v];
				const math::NkVec3f &q = s.keys[(uint32)RefOf(s, k)].positions[v];
				return p.x != q.x || p.y != q.y || p.z != q.z;
			}

			int32 SideOf(const char *id) {
				const char *e = id;
				while (*e != 0) {
					++e;
				}
				if (e - id >= 2 && e[-2] == '_') {
					return e[-1] == 'L' ? 1 : (e[-1] == 'R' ? 2 : 0);
				}
				return 0;
			}

		} // namespace

		const NkFaceHandleDef *NkFaceHandleSet::Table(uint32 &n) {
			n = kTableCount;
			return kTable;
		}

		void NkFaceHandleSet::Clear() {
			mHandles.Clear();
			mZones.Clear();
			mZoneWords = 0u;
			mSignature = 0u;
		}

		uint32 NkFaceHandleSet::SignatureOf(const NkShapeKeySet &shapes) {
			// FNV-1a sur le nombre de formes, de sommets et les noms.
			uint32 h = 2166136261u;
			auto mix = [&h](uint32 v) {
				h ^= v;
				h *= 16777619u;
			};
			mix(shapes.Count());
			mix(shapes.VertexCount());
			for (uint32 k = 0; k < shapes.Count(); ++k) {
				for (const char *c = shapes.keys[k].name.CStr(); c != nullptr && *c != 0; ++c) {
					mix((uint32)(uint8)*c);
				}
				mix(0u);
			}
			return h;
		}

		bool NkFaceHandleSet::Stale(const NkShapeKeySet &shapes) const {
			if (SignatureOf(shapes) != mSignature) {
				return true;
			}
			const uint32 nv = shapes.VertexCount();
			for (uint32 h = 0; h < Count(); ++h) {
				const NkFaceHandle &f = mHandles[h];
				if (f.deltaVertex >= nv) {
					return true;
				}
				for (uint32 j = 0; j < f.shapeCount; ++j) {
					const uint32 k = (uint32)f.shapes[j];
					if (k >= shapes.Count() || (uint32)shapes.keys[k].positions.Size() != nv) {
						return true;
					}
					const math::NkVec3f d = DeltaAt(shapes, k, f.deltaVertex);
					if (d.x != f.deltas[j].x || d.y != f.deltas[j].y || d.z != f.deltas[j].z) {
						return true;
					}
				}
			}
			return false;
		}

		int32 NkFaceHandleSet::Find(const char *id) const {
			for (uint32 h = 0; h < Count(); ++h) {
				if (SameText(mHandles[h].id, id)) {
					return (int32)h;
				}
			}
			return -1;
		}

		bool NkFaceHandleSet::InZone(uint32 h, uint32 v) const {
			if (h >= Count() || mZoneWords == 0u || (v >> 5u) >= mZoneWords) {
				return false;
			}
			return (mZones[h * mZoneWords + (v >> 5u)] & (1u << (v & 31u))) != 0u;
		}

		bool NkFaceHandleSet::Shown(uint32 h, const NkShapeKeySet &shapes) const {
			if (h >= Count()) {
				return false;
			}
			const NkFaceHandle &f = mHandles[h];
			if (f.showWhen < 0 || (uint32)f.showWhen >= shapes.Count()) {
				return true;
			}
			return shapes.keys[(uint32)f.showWhen].value >= f.showAbove;
		}

		uint32 NkFaceHandleSet::Build(const NkShapeKeySet &shapes, uint32 mutation) {
			Clear();
			mSignature = SignatureOf(shapes);
			const uint32 nv = shapes.VertexCount();
			if (nv == 0u || shapes.Count() < 2u) {
				return 0u;
			}
			// Le plan du milieu : le milieu de la boite de la base (un corps est symetrique).
			const NkVector<math::NkVec3f> &base = shapes.keys[0].positions;
			float32 xmin = base[0].x, xmax = base[0].x;
			for (uint32 v = 1; v < nv; ++v) {
				xmin = base[v].x < xmin ? base[v].x : xmin;
				xmax = base[v].x > xmax ? base[v].x : xmax;
			}
			const float32 xMid = 0.5f * (xmin + xmax);
			mZoneWords = (nv + 31u) >> 5u;
			// L'ancre construite de chaque ligne (-1 : la ligne n'a pas de poignee), pour les contraintes.
			int32 anchorOfRow[kTableCount];
			for (uint32 r = 0; r < kTableCount; ++r) {
				anchorOfRow[r] = -1;
			}
			auto rowOf = [](const char *id) -> int32 {
				for (uint32 r = 0; r < kTableCount; ++r) {
					if (SameText(kTable[r].id, id)) {
						return (int32)r;
					}
				}
				return -1;
			};
			for (uint32 r = 0; r < kTableCount; ++r) {
				const NkFaceHandleDef &d = kTable[r];
				NkFaceHandle f;
				f.def = r;
				f.id = d.id;
				f.label = d.label;
				f.side = SideOf(d.id);
				for (uint32 j = 0; j < kNkFaceHandleMaxMotors && d.shapes[j] != nullptr; ++j) {
					const int32 k = shapes.Find(d.shapes[j]);
					if (k > 0 && (uint32)shapes.keys[(uint32)k].positions.Size() == nv) {
						f.shapes[f.shapeCount++] = k;
					}
				}
				if (f.shapeCount == 0u) {
					continue; // ce personnage n'a pas les formes de cette poignee
				}
				// Les formes PRIMAIRES : les `primary` premieres de la table qui existent (toutes si 0).
				const uint32 nPrim = (d.primary == 0u || d.primary > f.shapeCount) ? f.shapeCount : (uint32)d.primary;
				const int32 rowBelow = d.below != nullptr ? rowOf(d.below) : -1;
				const int32 rowAbove = d.above != nullptr ? rowOf(d.above) : -1;
				const int32 aBelow = rowBelow >= 0 ? anchorOfRow[rowBelow] : -1;
				const int32 aAbove = rowAbove >= 0 ? anchorOfRow[rowAbove] : -1;
				// Deux passes : avec les contraintes, puis sans (si aucun sommet ne les tient, l'ancre existe quand
				// meme).
				int32 best = -1;
				for (int32 pass = 0; pass < 2 && best < 0; ++pass) {
					float32 bestAmp = 0.f;
					for (uint32 v = 0; v < nv; ++v) {
						if (pass == 0) {
							if (d.central && Abs(base[v].x - xMid) > kCentralTolerance) {
								continue;
							}
							if (aBelow >= 0 && !(base[v].y < base[(uint32)aBelow].y - d.belowMargin)) {
								continue;
							}
							if (aAbove >= 0 && !(base[v].y > base[(uint32)aAbove].y + d.aboveMargin)) {
								continue;
							}
						}
						float32 a = 0.f;
						for (uint32 j = 0; j < nPrim; ++j) {
							a += Length(DeltaAt(shapes, (uint32)f.shapes[j], v));
						}
						if (a > bestAmp) {
							bestAmp = a;
							best = (int32)v;
						}
					}
				}
				if (best < 0) {
					continue; // des formes sans aucun deplacement : pas de poignee
				}
				f.anchor = (uint32)best;
				f.deltaVertex = f.anchor;
				anchorOfRow[r] = best;
				// (27/12/2026, lot 2) La borne d'un moteur (mouthClose <= jawOpen), puis les MOTEURS LIBRES du rig
				// s'ils existent (« face.<id>.u / .v », NkFaceRig) : apres le choix de l'ancre, qu'ils ne changent pas.
				for (uint32 j = 0; j < f.shapeCount; ++j) {
					f.capBy[j] = -1;
					if (d.cap != nullptr && SameText(shapes.keys[(uint32)f.shapes[j]].name.CStr(), d.cap)) {
						f.capBy[j] = shapes.Find(d.capBy);
					}
				}
				for (uint32 axe = 0; axe < 2u && f.shapeCount < kNkFaceHandleMaxMotors; ++axe) {
					const NkString name = NkString("face.") + NkString(d.id) + NkString(axe == 0u ? ".u" : ".v");
					const int32 k = shapes.Find(name.CStr());
					if (k > 0 && (uint32)shapes.keys[(uint32)k].positions.Size() == nv) {
						f.shapes[f.shapeCount] = k;
						f.freeMotor[f.shapeCount] = 1;
						f.capBy[f.shapeCount] = -1;
						++f.shapeCount;
					}
				}
				for (uint32 j = 0; j < f.shapeCount; ++j) {
					f.deltas[j] = DeltaAt(shapes, (uint32)f.shapes[j], f.anchor);
				}
				if (d.showWhen != nullptr) {
					f.showWhen = shapes.Find(d.showWhen);
					f.showAbove = d.showAbove;
				}
				// La zone : tout sommet qu'un moteur deplace.
				const uint32 base0 = (uint32)mZones.Size();
				mZones.Resize(base0 + mZoneWords, 0u);
				for (uint32 v = 0; v < nv; ++v) {
					for (uint32 j = 0; j < f.shapeCount; ++j) {
						if (Moves(shapes, (uint32)f.shapes[j], v)) {
							mZones[base0 + (v >> 5u)] |= 1u << (v & 31u);
							break;
						}
					}
				}
				mHandles.PushBack(f);
			}
			// LA CONTRE-EPREUVE (bancs) : le coin gauche des levres pilote les formes du sourcil gauche.
			if ((mutation & NK_FaceHandleMutation_WrongZone) != 0u) {
				const int32 c = Find("corner_L");
				const int32 b = Find("brow_L");
				if (c >= 0 && b >= 0) {
					NkFaceHandle &fc = mHandles[(uint32)c];
					const NkFaceHandle &fb = mHandles[(uint32)b];
					fc.shapeCount = fb.shapeCount;
					fc.deltaVertex = fb.deltaVertex;
					for (uint32 j = 0; j < fb.shapeCount; ++j) {
						fc.shapes[j] = fb.shapes[j];
						fc.deltas[j] = fb.deltas[j];
						fc.freeMotor[j] = fb.freeMotor[j]; // (lot 2) les moteurs libres du sourcil aussi
						fc.capBy[j] = fb.capBy[j];
					}
				}
			}
			return Count();
		}

		void NkFaceHandleSet::Solve(const math::NkVec3f *motors, uint32 n, const math::NkVec3f &target,
									const math::NkVec3f &viewAxis, const float32 *start, const float32 *lo,
									const float32 *hi, float32 *out) {
			if (n == 0u) {
				return;
			}
			if (n > kNkFaceHandleMaxMotors) {
				n = kNkFaceHandleMaxMotors;
			}
			// Tout se mesure dans le plan de l'ecran : la profondeur d'un moteur n'est pas une erreur.
			auto plane = [&viewAxis](const math::NkVec3f &v) {
				const float32 t = Dot3(v, viewAxis);
				return Vec(v.x - viewAxis.x * t, v.y - viewAxis.y * t, v.z - viewAxis.z * t);
			};
			math::NkVec3f A[kNkFaceHandleMaxMotors];
			float32 norm2 = 0.f;
			for (uint32 j = 0; j < n; ++j) {
				A[j] = plane(motors[j]);
				norm2 += Dot3(A[j], A[j]);
			}
			const math::NkVec3f b = plane(target);
			// Le rappel vers le debut du geste : un millieme de l'echelle des moteurs (il departage deux moteurs qui
			// font la meme chose sans retenir le point).
			const float32 lambda = 1e-3f * norm2 / (float32)n + 1e-12f;
			for (uint32 j = 0; j < n; ++j) {
				const float32 s = start[j] < lo[j] ? lo[j] : (start[j] > hi[j] ? hi[j] : start[j]);
				out[j] = s;
			}
			for (uint32 it = 0; it < 64u; ++it) {
				for (uint32 j = 0; j < n; ++j) {
					math::NkVec3f r = b;
					for (uint32 i = 0; i < n; ++i) {
						if (i != j) {
							r.x -= A[i].x * out[i];
							r.y -= A[i].y * out[i];
							r.z -= A[i].z * out[i];
						}
					}
					const float32 w = (Dot3(A[j], r) + lambda * start[j]) / (Dot3(A[j], A[j]) + lambda);
					out[j] = w < lo[j] ? lo[j] : (w > hi[j] ? hi[j] : w);
				}
			}
		}

	} // namespace anim
} // namespace nkentseu
