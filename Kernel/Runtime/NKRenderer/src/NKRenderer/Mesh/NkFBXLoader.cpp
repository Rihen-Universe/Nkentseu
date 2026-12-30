/**
 * @file NkFBXLoader.cpp
 * @brief NKRenderer (Mesh/) — FBX binaire (sous-ensemble geometrie).
 *        Voir NkFBXLoader.h. Zero-STL. Inflate des arrays via NkDeflate (NKImage).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NkFBXLoader.h"
#include "NkMeshLoaderUtil.h"

#include "NKLogger/NkLog.h"
#include "NKFileSystem/NkFile.h"
#include "NKFileSystem/NkPath.h"  // GetDirectory() — resolution des textures relatives
#include "NKImage/Core/NkImage.h" // NkDeflate::Decompress (zlib)
#include "NKContainers/Sequential/NkVector.h"
#include "NKPlatform/NkEnv.h" // (24/11/2026) env::GetEnvVar : les mutations de FbxPoseStatic

namespace nkentseu {
	namespace renderer {

		namespace {
			using namespace meshutil;

			struct NkFbxProp {
					char type = 0;
					float64 scalar = 0.0;
					int64 scalarI = 0;		// Y/C/I/L en ENTIER exact (scalar en perd la precision
											// au-dela de 2^53 — critique pour les ID d'objets FBX,
											// souvent de grands entiers 64-bit non representables en double).
					NkVector<float64> arrF; // arrays f/d (en f64)
					NkVector<int64> arrI;	// arrays i/l/b
					NkString str;			// S/R
			};

			struct NkFbxNode {
					NkString name;
					NkVector<NkFbxProp> props;
					NkVector<NkFbxNode> children;

					const NkFbxNode *Find(const char *n) const {
						for (uint32 i = 0; i < (uint32)children.Size(); ++i)
							if (children[(NkVector<NkFbxNode>::SizeType)i].name == NkString(n))
								return &children[(NkVector<NkFbxNode>::SizeType)i];
						return nullptr;
					}
			};

			struct NkCur {
					const uint8 *p;
					const uint8 *end;
					bool ok = true;
			};

			uint8 RU8(NkCur &c) {
				if (c.p >= c.end) {
					c.ok = false;
					return 0;
				}
				return *c.p++;
			}

			uint32 RU32(NkCur &c) {
				if (c.p + 4 > c.end) {
					c.ok = false;
					return 0;
				}
				uint32 v = ReadU32LE(c.p);
				c.p += 4;
				return v;
			}

			uint64 RU64(NkCur &c) {
				if (c.p + 8 > c.end) {
					c.ok = false;
					return 0;
				}
				uint64 v = ReadU64LE(c.p);
				c.p += 8;
				return v;
			}

			bool ReadProp(NkCur &c, NkFbxProp &pr) {
				char t = (char)RU8(c);
				pr.type = t;
				switch (t) {
					case 'Y': {
						if (c.p + 2 > c.end) {
							c.ok = false;
							return false;
						}
						pr.scalarI = (int16)ReadU16LE(c.p);
						pr.scalar = (float64)pr.scalarI;
						c.p += 2;
					} break;
					case 'C': {
						pr.scalarI = RU8(c);
						pr.scalar = (float64)pr.scalarI;
					} break;
					case 'I': {
						pr.scalarI = (int32)RU32(c);
						pr.scalar = (float64)pr.scalarI;
					} break;
					case 'F': {
						if (c.p + 4 > c.end) {
							c.ok = false;
							return false;
						}
						pr.scalar = (float64)ReadF32LE(c.p);
						c.p += 4;
					} break;
					case 'D': {
						if (c.p + 8 > c.end) {
							c.ok = false;
							return false;
						}
						pr.scalar = ReadF64LE(c.p);
						c.p += 8;
					} break;
					case 'L': {
						pr.scalarI = (int64)RU64(c);
						pr.scalar = (float64)pr.scalarI;
					} break;
					case 'S':
					case 'R': {
						uint32 len = RU32(c);
						if (c.p + len > c.end) {
							c.ok = false;
							return false;
						}
						if (t == 'S')
							for (uint32 i = 0; i < len; ++i)
								pr.str.Append((char)c.p[i]);
						c.p += len;
					} break;
					case 'f':
					case 'd':
					case 'l':
					case 'i':
					case 'b': {
						uint32 arrLen = RU32(c);
						uint32 enc = RU32(c);
						uint32 cmpLen = RU32(c);
						if (!c.ok)
							return false;
						uint32 elemSz = (t == 'd' || t == 'l') ? 8 : (t == 'b') ? 1 : 4;
						uint64 rawSz = (uint64)arrLen * elemSz;
						const uint8 *data = nullptr;
						NkVector<uint8> tmp;
						if (enc == 1) {
							if (c.p + cmpLen > c.end) {
								c.ok = false;
								return false;
							}
							tmp.Resize((NkVector<uint8>::SizeType)rawSz);
							usize written = 0;
							if (!NkDeflate::Decompress(c.p, cmpLen, tmp.Data(), (usize)rawSz, written) ||
								written < rawSz) {
								c.ok = false;
								return false;
							}
							c.p += cmpLen;
							data = tmp.Data();
						} else {
							if (c.p + rawSz > c.end) {
								c.ok = false;
								return false;
							}
							data = c.p;
							c.p += rawSz;
						}
						const uint8 *d = data;
						for (uint32 i = 0; i < arrLen; ++i) {
							if (t == 'f') {
								pr.arrF.PushBack((float64)ReadF32LE(d));
								d += 4;
							} else if (t == 'd') {
								pr.arrF.PushBack(ReadF64LE(d));
								d += 8;
							} else if (t == 'i') {
								pr.arrI.PushBack((int64)(int32)ReadU32LE(d));
								d += 4;
							} else if (t == 'l') {
								pr.arrI.PushBack((int64)ReadU64LE(d));
								d += 8;
							} else {
								pr.arrI.PushBack((int64)d[0]);
								d += 1;
							}
						}
					} break;
					default:
						c.ok = false;
						return false;
				}
				return c.ok;
			}

			bool ParseNode(NkCur &c, const uint8 *base, bool is64, NkFbxNode &node, bool &isNull) {
				isNull = false;
				uint64 endOff = is64 ? RU64(c) : (uint64)RU32(c);
				uint64 numProps = is64 ? RU64(c) : (uint64)RU32(c);
				uint64 propLen = is64 ? RU64(c) : (uint64)RU32(c);
				(void)propLen;
				uint8 nameLen = RU8(c);
				if (!c.ok)
					return false;
				if (endOff == 0 && numProps == 0 && nameLen == 0) {
					isNull = true;
					return true;
				}
				for (uint32 i = 0; i < nameLen; ++i)
					node.name.Append((char)RU8(c));
				for (uint64 i = 0; i < numProps; ++i) {
					NkFbxProp pr;
					if (!ReadProp(c, pr))
						return false;
					node.props.PushBack(static_cast<NkFbxProp &&>(pr));
				}
				while (c.p < base + endOff && c.ok) {
					NkFbxNode child;
					bool childNull = false;
					if (!ParseNode(c, base, is64, child, childNull))
						return false;
					if (childNull)
						break;
					node.children.PushBack(static_cast<NkFbxNode &&>(child));
				}
				if (endOff > 0)
					c.p = base + endOff; // realignement
				return c.ok;
			}

			// Premier prop array f64 / i64 d'un noeud.
			const NkVector<float64> *ArrF(const NkFbxNode *n) {
				if (!n)
					return nullptr;
				for (uint32 i = 0; i < (uint32)n->props.Size(); ++i)
					if (!n->props[(NkVector<NkFbxProp>::SizeType)i].arrF.Empty())
						return &n->props[(NkVector<NkFbxProp>::SizeType)i].arrF;
				return nullptr;
			}

			const NkVector<int64> *ArrI(const NkFbxNode *n) {
				if (!n)
					return nullptr;
				for (uint32 i = 0; i < (uint32)n->props.Size(); ++i)
					if (!n->props[(NkVector<NkFbxProp>::SizeType)i].arrI.Empty())
						return &n->props[(NkVector<NkFbxProp>::SizeType)i].arrI;
				return nullptr;
			}

			NkString StrOf(const NkFbxNode *n) {
				if (n)
					for (uint32 i = 0; i < (uint32)n->props.Size(); ++i)
						if (!n->props[(NkVector<NkFbxProp>::SizeType)i].str.Empty())
							return n->props[(NkVector<NkFbxProp>::SizeType)i].str;
				return NkString("");
			}

			// NOM FBX -> NOM LISIBLE. Un nom d'objet FBX est encode
			// « Nom\0\x01Classe » (ex. « Cube\0\x01Model ») : le separateur est un
			// octet NUL suivi de 0x01. Laisse tel quel, le nom porte un NUL au
			// milieu -- et ce depot a deja paye ce qu'un octet NUL coute a un
			// outil qui le rencontre (fichier saute en silence, chaine tronquee).
			// On coupe donc au premier NUL, et on rend le nom seul.
			NkString FbxCleanName(const NkString &raw) {
				NkString outName;
				for (uint32 i = 0; i < (uint32)raw.Size(); ++i) {
					const char c = raw[(NkString::SizeType)i];
					if (c == '\0' || c == '\x01')
						break;
					outName.Append(c);
				}
				return outName;
			}

			// ════════════════════════════════════════════════════════════════
			//  Materiaux/textures FBX — graphe d'objets (Objects/Connections).
			// ════════════════════════════════════════════════════════════════

			// ID d'un objet FBX (Model/Geometry/Material/Texture...) : 1re prop
			// entiere (I/L/Y/C, stockee en scalarI EXACT — cf. NkFbxProp — un ID
			// FBX peut depasser 2^53 et perdrait sa precision en double).
			int64 FbxIdOf(const NkFbxNode &n) {
				for (uint32 i = 0; i < (uint32)n.props.Size(); ++i) {
					const char t = n.props[(NkVector<NkFbxProp>::SizeType)i].type;
					if (t == 'L' || t == 'I' || t == 'Y' || t == 'C')
						return n.props[(NkVector<NkFbxProp>::SizeType)i].scalarI;
				}
				return -1;
			}

			struct NkFbxIdEntry {
					int64 id = -1;
					const NkFbxNode *node = nullptr;
			};

			const NkFbxNode *FindById(const NkVector<NkFbxIdEntry> &list, int64 id) {
				if (id < 0)
					return nullptr;
				for (uint32 i = 0; i < (uint32)list.Size(); ++i)
					if (list[(NkVector<NkFbxIdEntry>::SizeType)i].id == id)
						return list[(NkVector<NkFbxIdEntry>::SizeType)i].node;
				return nullptr;
			}

			bool HasId(const NkVector<NkFbxIdEntry> &list, int64 id) {
				return FindById(list, id) != nullptr;
			}

			// Connexions FBX (section racine "Connections", noeuds "C") : relient
			// deux objets (OO, ex. Geometry -> Model proprietaire, Material ->
			// Model) ou un objet a une PROPRIETE nommee d'un autre objet (OP, ex.
			// Texture -> Material."DiffuseColor").
			struct NkFbxConn {
					int64 child = -1, parent = -1;
					NkString prop; // seulement pour OP
					bool isProp = false;
			};

			void ParseConnections(const NkVector<NkFbxNode> &roots, NkVector<NkFbxConn> &out) {
				for (uint32 i = 0; i < (uint32)roots.Size(); ++i) {
					if (!(roots[(NkVector<NkFbxNode>::SizeType)i].name == NkString("Connections")))
						continue;
					const NkFbxNode &conns = roots[(NkVector<NkFbxNode>::SizeType)i];
					for (uint32 j = 0; j < (uint32)conns.children.Size(); ++j) {
						const NkFbxNode &c = conns.children[(NkVector<NkFbxNode>::SizeType)j];
						if (!(c.name == NkString("C")) || c.props.Size() < 3)
							continue;
						NkFbxConn fc;
						fc.isProp = (c.props[0].str == NkString("OP"));
						fc.child = c.props[(NkVector<NkFbxProp>::SizeType)1].scalarI;
						fc.parent = c.props[(NkVector<NkFbxProp>::SizeType)2].scalarI;
						if (fc.isProp && c.props.Size() >= 4)
							fc.prop = c.props[(NkVector<NkFbxProp>::SizeType)3].str;
						out.PushBack(static_cast<NkFbxConn &&>(fc));
					}
					break;
				}
			}

			// Parent OO de `childId` (ex. Model proprietaire d'une Geometry),
			// filtre sur les objets presents dans `candidates` (pour ignorer les
			// relations vers d'autres types quand plusieurs existent).
			int64 FindOwnerOO(const NkVector<NkFbxConn> &conns, int64 childId, const NkVector<NkFbxIdEntry> &candidates) {
				for (uint32 i = 0; i < (uint32)conns.Size(); ++i) {
					const NkFbxConn &c = conns[(NkVector<NkFbxConn>::SizeType)i];
					if (c.isProp || c.child != childId)
						continue;
					if (HasId(candidates, c.parent))
						return c.parent;
				}
				return -1;
			}

			// Tous les enfants OO de `parentId`, filtres sur `candidates`.
			void FindChildrenOO(const NkVector<NkFbxConn> &conns, int64 parentId, const NkVector<NkFbxIdEntry> &candidates,
								NkVector<int64> &out) {
				for (uint32 i = 0; i < (uint32)conns.Size(); ++i) {
					const NkFbxConn &c = conns[(NkVector<NkFbxConn>::SizeType)i];
					if (c.isProp || c.parent != parentId)
						continue;
					if (HasId(candidates, c.child))
						out.PushBack(c.child);
				}
			}

			// Texture connectee a la propriete nommee `propName` du materiau
			// `materialId` (ex. "DiffuseColor", "NormalMap", "Bump").
			int64 FindTextureForProp(const NkVector<NkFbxConn> &conns, int64 materialId, const char *propName,
									 const NkVector<NkFbxIdEntry> &textures) {
				for (uint32 i = 0; i < (uint32)conns.Size(); ++i) {
					const NkFbxConn &c = conns[(NkVector<NkFbxConn>::SizeType)i];
					if (!c.isProp || c.parent != materialId || !(c.prop == NkString(propName)))
						continue;
					if (HasId(textures, c.child))
						return c.child;
				}
				return -1;
			}

			// Properties70 : noeuds "P" { nom, type, label, flags, val1 [,val2,val3] }
			// (meme disposition que la lecture UpAxis dans FinishFBX). `outVals`
			// doit pouvoir contenir `minVals` float32.
			bool GetP70(const NkFbxNode &obj, const char *propName, int32 minVals, float32 *outVals) {
				const NkFbxNode *p70 = obj.Find("Properties70");
				if (!p70)
					return false;
				for (uint32 i = 0; i < (uint32)p70->children.Size(); ++i) {
					const NkFbxNode &pn = p70->children[(NkVector<NkFbxNode>::SizeType)i];
					if (!(pn.name == NkString("P")) || (int32)pn.props.Size() < 4 + minVals)
						continue;
					if (!(pn.props[0].str == NkString(propName)))
						continue;
					for (int32 v = 0; v < minVals; ++v)
						outVals[v] = (float32)pn.props[(NkVector<NkFbxProp>::SizeType)(4 + v)].scalar;
					return true;
				}
				return false;
			}

			// ════════════════════════════════════════════════════════════════
			//  Squelette / scene-graph FBX -> out.nodes (etape (a) du chantier
			//  « FBX operationnel », 2026-08-17).
			// ════════════════════════════════════════════════════════════════

			// Nom d'un objet FBX depuis sa 1re prop chaine. La troncature au
			// separateur binaire "\0\x01" est celle de FbxCleanName (fusion
			// origin/main 332ae4f8 — meme besoin, un seul code) ; on ajoute ici
			// le cas ASCII "Classe::Nom" -> garder ce qui suit le dernier "::".
			NkString ObjNameOf(const NkFbxNode &n) {
				NkString out = FbxCleanName(StrOf(&n));
				for (nk_size p = out.Length(); p >= 2; --p) {
					if (out.CStr()[p - 1] == ':' && out.CStr()[p - 2] == ':') {
						out = NkString(out.CStr() + p);
						break;
					}
				}
				return out;
			}

			// Euler FBX (degres) -> quaternion (x,y,z,w). `order` = RotationOrder
			// FBX (0=XYZ 1=XZY 2=YZX 3=YXZ 4=ZXY 5=ZYX) : axes appliques de
			// gauche a droite, donc q = q_dernier * q_milieu * q_premier
			// (convention Hamilton, vecteurs colonne — celle de NkQuatT).
			NkVec4f EulerDegToQuat(float32 ex, float32 ey, float32 ez, int32 order) {
				const NkQuatf qx(NkAngle(ex), NkVec3f{1.f, 0.f, 0.f});
				const NkQuatf qy(NkAngle(ey), NkVec3f{0.f, 1.f, 0.f});
				const NkQuatf qz(NkAngle(ez), NkVec3f{0.f, 0.f, 1.f});
				NkQuatf q;
				switch (order) {
					case 1:
						q = qy * qz * qx;
						break; // XZY
					case 2:
						q = qx * qz * qy;
						break; // YZX
					case 3:
						q = qz * qx * qy;
						break; // YXZ
					case 4:
						q = qy * qx * qz;
						break; // ZXY
					case 5:
						q = qx * qy * qz;
						break; // ZYX
					default:
						q = qz * qy * qx;
						break; // 0=XYZ (et 6=SphericXYZ, approx)
				}
				q.Normalize();
				return {q.x, q.y, q.z, q.w};
			}

			// Rotation TOTALE d'un Model FBX depuis un euler « Lcl Rotation »
			// (degres, ordre RotationOrder du Model) : R = Rpre * Rlcl * Rpost^-1
			// — formule du SDK FBX (WorldTransform = ... * Rpre * R * Rpost^-1 * ...),
			// Pre/PostRotation toujours en ordre XYZ. Une seule fonction pour la
			// pose statique (ExtractNodes) ET les cles animees (ExtractAnimations)
			// : le consommateur (EvaluateGLTFPose) REMPLACE la rotation statique
			// par celle du canal, qui doit donc porter la meme composition.
			// Temoins : Mixamo « X Bot.fbx » (PreRotation sur 56 joints, banc
			// NkFBXParityDemo : mains/hanches == glb a 1 mm) ; PostRotation absente
			// des deux temoins — composee selon la formule, non exercee, dit ici.
			NkVec4f FbxModelRotation(const NkFbxNode &mo, float32 ex, float32 ey, float32 ez) {
				float32 orderF = 0.f, v3[3];
				GetP70(mo, "RotationOrder", 1, &orderF);
				const NkVec4f r = EulerDegToQuat(ex, ey, ez, (int32)orderF);
				NkQuatf q(r.x, r.y, r.z, r.w);
				if (GetP70(mo, "PreRotation", 3, v3)) {
					const NkVec4f pre = EulerDegToQuat(v3[0], v3[1], v3[2], 0);
					q = NkQuatf(pre.x, pre.y, pre.z, pre.w) * q;
				}
				if (GetP70(mo, "PostRotation", 3, v3)) {
					const NkVec4f post = EulerDegToQuat(v3[0], v3[1], v3[2], 0);
					q = q * NkQuatf(post.x, post.y, post.z, post.w).Inverse();
				}
				q.Normalize();
				return {q.x, q.y, q.z, q.w};
			}

			// ── (24/11/2026, nkcraft-glb-invisible) LA GEOMETRIE STATIQUE MISE EN PLACE ──────────────────
			// Avant, les sommets d'une geometrie NON skinnee restaient dans l'espace local de leur Geometry : ni
			// la transformation de son Model (Lcl Translation/Rotation/Scaling, pivots), ni l'unite du fichier,
			// ni ses axes n'etaient appliques. Mesure : la boite de Blender (Lcl Rotation -90 X, Lcl Scaling
			// 100, UnitScaleFactor 1) arrivait COUCHEE (Z en haut), le box.fbx d'assimp (UnitScaleFactor 100,
			// GeometricScaling 0,0016) a 200 unites. Formule du SDK FBX (Model local) :
			//   T * Roff * Rp * Rpre * R * Rpost^-1 * Rp^-1 * Soff * Sp * S * Sp^-1
			// puis le parent (connexions OO Model -> Model), puis la transformation GEOMETRIQUE (Geometric*,
			// propre a la geometrie, non heritee). Les geometries SKINNEES ne passent pas ici (ExtractSkin).
			NkMat4f FbxModelLocal(const NkFbxNode &mo) {
				float32 t[3] = {0.f, 0.f, 0.f}, s[3] = {1.f, 1.f, 1.f}, e[3] = {0.f, 0.f, 0.f};
				float32 roff[3] = {0.f, 0.f, 0.f}, rp[3] = {0.f, 0.f, 0.f}, soff[3] = {0.f, 0.f, 0.f},
						sp[3] = {0.f, 0.f, 0.f};
				GetP70(mo, "Lcl Translation", 3, t);
				GetP70(mo, "Lcl Scaling", 3, s);
				GetP70(mo, "Lcl Rotation", 3, e);
				// MUTATION NK_FBX_SANS_PIVOTS=1 : offsets et pivots ignores (la contre-epreuve du banc des pivots)
				const char *mP = env::GetEnvVar("NK_FBX_SANS_PIVOTS");
				if (!(mP && mP[0] == '1')) {
					GetP70(mo, "RotationOffset", 3, roff);
					GetP70(mo, "RotationPivot", 3, rp);
					GetP70(mo, "ScalingOffset", 3, soff);
					GetP70(mo, "ScalingPivot", 3, sp);
				}
				const NkVec4f q = FbxModelRotation(mo, e[0], e[1], e[2]); // Rpre * R * Rpost^-1
				const NkMat4f R = NkQuatf(q.x, q.y, q.z, q.w).ToMat4();
				return NkMat4f::Translation({t[0], t[1], t[2]}) * NkMat4f::Translation({roff[0], roff[1], roff[2]}) *
					   NkMat4f::Translation({rp[0], rp[1], rp[2]}) * R *
					   NkMat4f::Translation({-rp[0], -rp[1], -rp[2]}) *
					   NkMat4f::Translation({soff[0], soff[1], soff[2]}) * NkMat4f::Translation({sp[0], sp[1], sp[2]}) *
					   NkMat4f::Scale({s[0], s[1], s[2]}) * NkMat4f::Translation({-sp[0], -sp[1], -sp[2]});
			}

			NkMat4f FbxModelGeometric(const NkFbxNode &mo) {
				float32 t[3] = {0.f, 0.f, 0.f}, r[3] = {0.f, 0.f, 0.f}, s[3] = {1.f, 1.f, 1.f};
				GetP70(mo, "GeometricTranslation", 3, t);
				GetP70(mo, "GeometricRotation", 3, r);
				GetP70(mo, "GeometricScaling", 3, s);
				const NkVec4f q = EulerDegToQuat(r[0], r[1], r[2], 0);
				return NkMat4f::Translation({t[0], t[1], t[2]}) * NkQuatf(q.x, q.y, q.z, q.w).ToMat4() *
					   NkMat4f::Scale({s[0], s[1], s[2]});
			}

			// Le monde d'un Model : ses parents Model (connexions OO), jusqu'a la racine (garde de 64 niveaux).
			NkMat4f FbxModelWorld(const NkVector<NkFbxIdEntry> &models, const NkVector<NkFbxConn> &conns, int64 modelId) {
				NkMat4f w = NkMat4f::Identity();
				int64 id = modelId;
				for (int32 g = 0; g < 64 && id >= 0; ++g) {
					const NkFbxNode *mo = FindById(models, id);
					if (!mo)
						break;
					w = FbxModelLocal(*mo) * w;
					id = FindOwnerOO(conns, id, models);
				}
				return w;
			}

			// Construit out.nodes depuis les Model FBX : nom, TRS local
			// (Properties70 "Lcl Translation"/"Lcl Rotation"/"Lcl Scaling",
			// euler degres + RotationOrder + Pre/PostRotation composees, cf.
			// FbxModelRotation), hierarchie via les connexions OO Model -> Model.
			// `outNodeOfModel[i]` = index dans out.nodes du i-eme Model de `models`
			// (meme ordre) — sert aux etapes skinning/animations pour retrouver un
			// node par ID d'objet.
			// NON fait ici : appliquer ces transforms a la geometrie STATIQUE —
			// les sommets restent en espace local de leur Geometry, comme le header
			// l'a toujours dit. (Les geometries SKINNEES, elles, sont ramenees dans
			// l'espace du squelette par ExtractSkin — voir la-bas.)
			// Non lu (absent des temoins, dit plutot que tu) : InheritType (RSrs/
			// RrSs — sans effet tant que les echelles valent 1), pivots/offsets.
			void ExtractNodes(const NkVector<NkFbxIdEntry> &models, const NkVector<NkFbxConn> &conns, NkGLTFMeshData &out,
							  NkVector<int32> &outNodeOfModel) {
				outNodeOfModel.Clear();
				for (uint32 m = 0; m < (uint32)models.Size(); ++m) {
					const NkFbxNode &mo = *models[(NkVector<NkFbxIdEntry>::SizeType)m].node;
					NkGLTFNode gn;
					gn.name = ObjNameOf(mo);
					float32 v3[3];
					if (GetP70(mo, "Lcl Translation", 3, v3))
						gn.translation = {v3[0], v3[1], v3[2]};
					if (GetP70(mo, "Lcl Scaling", 3, v3))
						gn.scale = {v3[0], v3[1], v3[2]};
					// Sans « Lcl Rotation » (frequent chez Mixamo : la PreRotation
					// porte toute l'orientation) l'euler vaut 0 et Pre/Post
					// s'appliquent quand meme.
					float32 e3[3] = {0.f, 0.f, 0.f};
					GetP70(mo, "Lcl Rotation", 3, e3);
					gn.rotation = FbxModelRotation(mo, e3[0], e3[1], e3[2]);
					outNodeOfModel.PushBack((int32)out.nodes.Size());
					out.nodes.PushBack(static_cast<NkGLTFNode &&>(gn));
				}
				// Hierarchie : connexion OO enfant -> parent entre deux Model.
				for (uint32 i = 0; i < (uint32)conns.Size(); ++i) {
					const NkFbxConn &c = conns[(NkVector<NkFbxConn>::SizeType)i];
					if (c.isProp)
						continue;
					int32 childIdx = -1, parentIdx = -1;
					for (uint32 m = 0; m < (uint32)models.Size(); ++m) {
						const int64 id = models[(NkVector<NkFbxIdEntry>::SizeType)m].id;
						if (id == c.child)
							childIdx = (int32)m;
						if (id == c.parent)
							parentIdx = (int32)m;
					}
					if (childIdx >= 0 && parentIdx >= 0 && childIdx != parentIdx)
						out.nodes[(uint32)outNodeOfModel[(NkVector<int32>::SizeType)parentIdx]].children.PushBack(
							outNodeOfModel[(NkVector<int32>::SizeType)childIdx]);
				}
			}

			// ════════════════════════════════════════════════════════════════
			//  Skinning FBX -> skinJoints / inverseBind / skinnedVertices
			//  (etape (b) du chantier « FBX operationnel », 2026-08-17).
			// ════════════════════════════════════════════════════════════════

			// Sous-classe d'un objet FBX = sa DERNIERE prop chaine ("Skin",
			// "Cluster", "Mesh", "LimbNode"...). StrOf rend la premiere (le nom).
			NkString SubClassOf(const NkFbxNode &n) {
				for (nk_size i = n.props.Size(); i > 0; --i)
					if (!n.props[(NkVector<NkFbxProp>::SizeType)(i - 1)].str.Empty())
						return n.props[(NkVector<NkFbxProp>::SizeType)(i - 1)].str;
				return NkString("");
			}

			// Matrice FBX (16 float64, column-major, translation en [12..14] —
			// MEME stockage que glTF, verifie sur le temoin CesiumMan : zeros en
			// [3,7,11], translation en [12..14]) -> NkMat4f, copie telle quelle.
			NkMat4f MatFromFbx(const NkVector<float64> *a) {
				NkMat4f m = NkMat4f::Identity();
				if (a && a->Size() >= 16)
					for (uint32 i = 0; i < 16; ++i)
						m.data[i] = (float32)(*a)[(NkVector<float64>::SizeType)i];
				return m;
			}

			// Monde d'un node par composition T*R*S de sa chaine de parents
			// (`parentOf` : parent de chaque node, -1 = racine).
			NkMat4f NodeWorld(const NkGLTFMeshData &out, const NkVector<int32> &parentOf, int32 node) {
				NkMat4f w = NkMat4f::Identity();
				for (int32 n = node; n >= 0; n = parentOf[(NkVector<int32>::SizeType)n]) {
					const NkGLTFNode &g = out.nodes[(uint32)n];
					const NkMat4f local =
						g.hasMatrix
							? g.matrix
							: NkMat4f::TRS(g.translation,
										   NkQuatf(g.rotation.x, g.rotation.y, g.rotation.z, g.rotation.w), g.scale);
					w = local * w;
				}
				return w;
			}

			// Extrait TOUS les Deformer "Skin" rattaches a une geometrie chargee, en
			// UN squelette (une seule liste de joints, un seul inverseBind par joint).
			//   Connexions (mesurees sur les temoins CesiumMan et Mixamo X Bot) :
			//     Skin(child)    -OO-> Geometry(parent)   : quelle geometrie
			//     Cluster(child) -OO-> Skin(parent)       : les clusters du skin
			//     Model(child)   -OO-> Cluster(parent)    : le JOINT du cluster
			//   Cluster : Indexes (control points) + Weights (paralleles) +
			//   Transform / TransformLink (matrices de bind).
			//
			// SEMANTIQUE DES MATRICES (verifiee sur les DEUX temoins, 2026-08-17 soir) :
			//   TransformLink = monde du JOINT a la pose de bind ;
			//   Transform     = TransformLink^-1 * (monde du MESH au bind)
			//                   — c'est ce qu'ecrivent Blender (export_fbx_bin :
			//                   bone_world^-1 @ mesh_world) et Mixamo (mesh au monde
			//                   identite -> Transform == TransformLink^-1 exactement).
			// L'ancienne formule inverseBind = TL^-1 * Transform composait donc
			// TL^-1 DEUX fois : sur Mixamo, inverse(inverseBind) donnait Hips a 2x sa
			// hauteur et les deux pieds au meme point (mesure nkanim Q30) ; sur
			// CesiumMan elle « passait » parce que le banc comparait la meme formule a
			// elle-meme (le seul chiffre independant, glTF t=(0.0513,-0.0050,-0.6771),
			// est... la translation de Transform SEULE — la « parite impossible » de
			// Q10 etait l'artefact de la formule).
			// Ici : inverseBind[j] = TransformLink[j]^-1 (inverse(inverseBind) == monde
			// de bind du joint, ce que les consommateurs supposent — NkGLTFAnimBake
			// « bindGlobal = inverse(inverseBind) ») ; et les sommets de chaque
			// geometrie skinnee sont ramenes dans l'espace du squelette par
			// M_k = TransformLink * Transform (= monde du mesh au bind, identite chez
			// Mixamo, R(-180,-90,0)*S(100) chez CesiumMan). Skin(v) =
			// Σ w * jointWorld(t) * TL^-1 * (M_k v) == Σ w * jointWorld(t) * Transform * v :
			// meme resultat que la formule FBX, avec des joints partages entre skins.
			//
			// JOINTS SANS CLUSTER : un joint sans influence n'est pas un joint absent
			// (Mixamo n'emet pas de Cluster pour les feuilles sans poids : X Bot
			// 64 Cluster pour 65 LimbNode, Y Bot 52/65 ; le glb du meme personnage
			// garde les 65 dans skins[0].joints). Le squelette final = parcours
			// prefixe (parents avant enfants) de TOUS les LimbNode sous chaque racine
			// de squelette touchee par un Cluster ; les joints sans Cluster prennent
			// bind = bind(parent) * local(node). Les joints de Cluster qui ne sont pas
			// des LimbNode (Null, Mesh...) sont ajoutes apres, dans l'ordre des Cluster.
			//
			// `geoIds/geoStart/geoEnd` : plages de sommets emis par geometrie ;
			// `ctrlOfVertex` : control point de chaque sommet emis.
			void ExtractSkin(const NkVector<NkFbxIdEntry> &deformers, const NkVector<NkFbxIdEntry> &models,
							 const NkVector<NkFbxConn> &conns, const NkVector<int32> &nodeOfModel,
							 const NkVector<int64> &ctrlOfVertex, const NkVector<int64> &geoIds,
							 const NkVector<uint32> &geoStart, const NkVector<uint32> &geoEnd, NkGLTFMeshData &out,
							 NkVector<uint8> *skinGeometry = nullptr) {
				const uint32 nodeCount = (uint32)out.nodes.Size();
				if (nodeCount == 0)
					return;

				// 0. Parent de chaque node (l'arbre ne stocke que les enfants) et
				//    sous-classe LimbNode par node.
				NkVector<int32> parentOf;
				NkVector<bool> isLimb;
				parentOf.Resize(nodeCount);
				isLimb.Resize(nodeCount);
				for (uint32 i = 0; i < nodeCount; ++i) {
					parentOf[i] = -1;
					isLimb[i] = false;
				}
				for (uint32 i = 0; i < nodeCount; ++i)
					for (uint32 c = 0; c < (uint32)out.nodes[i].children.Size(); ++c)
						parentOf[(uint32)out.nodes[i].children[c]] = (int32)i;
				for (uint32 m = 0; m < (uint32)models.Size(); ++m)
					if (SubClassOf(*models[(NkVector<NkFbxIdEntry>::SizeType)m].node) == NkString("LimbNode"))
						isLimb[(uint32)nodeOfModel[(NkVector<int32>::SizeType)m]] = true;

				// 1. Les skins et leur geometrie (plage de sommets emis).
				struct SkinRef {
						int64 id;
						int32 range;
				};

				NkVector<SkinRef> skins;
				for (uint32 d = 0; d < (uint32)deformers.Size(); ++d) {
					const NkFbxIdEntry &de = deformers[(NkVector<NkFbxIdEntry>::SizeType)d];
					if (!(SubClassOf(*de.node) == NkString("Skin")))
						continue;
					for (uint32 i = 0; i < (uint32)conns.Size(); ++i) {
						const NkFbxConn &c = conns[(NkVector<NkFbxConn>::SizeType)i];
						if (c.isProp || c.child != de.id)
							continue;
						for (uint32 g = 0; g < (uint32)geoIds.Size(); ++g)
							if (geoIds[(NkVector<int64>::SizeType)g] == c.parent) {
								skins.PushBack(SkinRef{de.id, (int32)g});
								break;
							}
					}
				}
				if (skins.Empty())
					return; // aucun skin : fichier statique, rien a inventer

				// 2. Premiere passe sur les clusters : joint de chaque cluster, monde
				//    de bind du joint (TransformLink), monde du mesh de chaque skin.
				struct ClusterRef {
						const NkFbxNode *node;
						int32 skin;	 // index dans `skins`
						int32 joint; // node
				};

				NkVector<ClusterRef> clusters;
				NkVector<NkMat4f> bindWorld; // par node (valide si hasBind)
				NkVector<bool> hasBind;
				NkVector<NkMat4f> meshWorld; // par skin
				NkVector<bool> hasMeshWorld;
				bindWorld.Resize(nodeCount);
				hasBind.Resize(nodeCount);
				for (uint32 i = 0; i < nodeCount; ++i)
					hasBind[i] = false;
				meshWorld.Resize((NkVector<NkMat4f>::SizeType)skins.Size());
				hasMeshWorld.Resize((NkVector<bool>::SizeType)skins.Size());
				for (uint32 s = 0; s < (uint32)skins.Size(); ++s) {
					meshWorld[s] = NkMat4f::Identity();
					hasMeshWorld[s] = false;
				}
				for (uint32 s = 0; s < (uint32)skins.Size(); ++s) {
					const int64 skinId = skins[s].id;
					for (uint32 i = 0; i < (uint32)conns.Size(); ++i) {
						const NkFbxConn &c = conns[(NkVector<NkFbxConn>::SizeType)i];
						if (c.isProp || c.parent != skinId)
							continue;
						const NkFbxNode *cl = FindById(deformers, c.child);
						if (!cl || !(SubClassOf(*cl) == NkString("Cluster")))
							continue;
						int32 jointNode = -1;
						for (uint32 k = 0; k < (uint32)conns.Size() && jointNode < 0; ++k) {
							const NkFbxConn &jc = conns[(NkVector<NkFbxConn>::SizeType)k];
							if (jc.isProp || jc.parent != c.child)
								continue;
							for (uint32 m = 0; m < (uint32)models.Size(); ++m)
								if (models[(NkVector<NkFbxIdEntry>::SizeType)m].id == jc.child) {
									jointNode = nodeOfModel[(NkVector<int32>::SizeType)m];
									break;
								}
						}
						if (jointNode < 0)
							continue; // cluster sans joint : ignore, jamais invente
						clusters.PushBack(ClusterRef{cl, (int32)s, jointNode});
						const NkVector<float64> *tlA = ArrF(cl->Find("TransformLink"));
						const NkVector<float64> *trA = ArrF(cl->Find("Transform"));
						if (tlA && !hasBind[(uint32)jointNode]) {
							bindWorld[(uint32)jointNode] = MatFromFbx(tlA);
							hasBind[(uint32)jointNode] = true;
						}
						if (tlA && trA && !hasMeshWorld[s]) {
							meshWorld[s] = MatFromFbx(tlA) * MatFromFbx(trA);
							hasMeshWorld[s] = true;
						}
					}
				}
				if (clusters.Empty())
					return;

				// 3. Le squelette : racines = plus haut ancetre LimbNode de chaque
				//    joint de cluster (le joint lui-meme s'il n'est pas LimbNode) ;
				//    parcours prefixe de tous les LimbNode sous ces racines ; puis
				//    les joints de cluster restes dehors, dans l'ordre des clusters.
				NkVector<int32> ordinalOf; // node -> ordinal de joint (-1 = pas un joint)
				ordinalOf.Resize(nodeCount);
				for (uint32 i = 0; i < nodeCount; ++i)
					ordinalOf[i] = -1;
				NkVector<int32> roots;
				for (uint32 k = 0; k < (uint32)clusters.Size(); ++k) {
					int32 r = clusters[k].joint;
					if (isLimb[(uint32)r])
						for (int32 p = parentOf[(uint32)r]; p >= 0 && isLimb[(uint32)p]; p = parentOf[(uint32)p])
							r = p;
					bool seen = false;
					for (uint32 i = 0; i < (uint32)roots.Size() && !seen; ++i)
						seen = roots[i] == r;
					if (!seen)
						roots.PushBack(r);
				}
				NkVector<int32> stack;
				for (uint32 ri = 0; ri < (uint32)roots.Size(); ++ri) {
					stack.Clear();
					stack.PushBack(roots[ri]);
					while (!stack.Empty()) {
						const int32 n = stack[(NkVector<int32>::SizeType)(stack.Size() - 1)];
						stack.PopBack();
						if (ordinalOf[(uint32)n] >= 0)
							continue;
						ordinalOf[(uint32)n] = (int32)out.skinJoints.Size();
						out.skinJoints.PushBack(n);
						// enfants LimbNode, empiles a l'envers pour sortir dans l'ordre
						const NkVector<int32> &ch = out.nodes[(uint32)n].children;
						for (uint32 c = (uint32)ch.Size(); c > 0; --c)
							if (isLimb[(uint32)ch[(NkVector<int32>::SizeType)(c - 1)]])
								stack.PushBack(ch[(NkVector<int32>::SizeType)(c - 1)]);
					}
				}
				for (uint32 k = 0; k < (uint32)clusters.Size(); ++k) {
					const int32 j = clusters[k].joint;
					if (ordinalOf[(uint32)j] < 0) {
						ordinalOf[(uint32)j] = (int32)out.skinJoints.Size();
						out.skinJoints.PushBack(j);
					}
				}
				const uint32 jointCount = (uint32)out.skinJoints.Size();

				// 4. inverseBind = bind(joint)^-1 ; bind = TransformLink si un
				//    cluster le donne, sinon bind(parent) * local (parents avant
				//    enfants : c'est l'ordre du parcours ; les joints hors LimbNode
				//    ajoutes apres ont tous un cluster).
				out.inverseBind.Clear();
				uint32 noCluster = 0;
				for (uint32 k = 0; k < jointCount; ++k) {
					const int32 n = out.skinJoints[k];
					if (!hasBind[(uint32)n]) {
						++noCluster;
						const NkGLTFNode &g = out.nodes[(uint32)n];
						const NkMat4f local =
							g.hasMatrix ? g.matrix
										: NkMat4f::TRS(g.translation,
													   NkQuatf(g.rotation.x, g.rotation.y, g.rotation.z, g.rotation.w),
													   g.scale);
						const int32 p = parentOf[(uint32)n];
						const NkMat4f pw = (p >= 0 && hasBind[(uint32)p]) ? bindWorld[(uint32)p]
										   : (p >= 0)					  ? NodeWorld(out, parentOf, p)
																		  : NkMat4f::Identity();
						bindWorld[(uint32)n] = pw * local;
						hasBind[(uint32)n] = true;
					}
					out.inverseBind.PushBack(bindWorld[(uint32)n].Inverse());
				}

				// 5. Poids par control point et par geometrie skinnee : 4 slots
				//    (joint, poids), insertion en gardant les 4 plus forts. Les
				//    plages `cw/cj` sont indexees par (skin, control point).
				NkVector<int64> maxCtrl; // par skin
				NkVector<uint32> base;	 // offset des slots du skin dans cw/cj
				maxCtrl.Resize((NkVector<int64>::SizeType)skins.Size());
				base.Resize((NkVector<uint32>::SizeType)skins.Size());
				uint32 total = 0;
				for (uint32 s = 0; s < (uint32)skins.Size(); ++s) {
					const uint32 vStart = geoStart[(NkVector<uint32>::SizeType)skins[s].range];
					const uint32 vEnd = geoEnd[(NkVector<uint32>::SizeType)skins[s].range];
					int64 mc = -1;
					for (uint32 v = vStart; v < vEnd && v < (uint32)ctrlOfVertex.Size(); ++v)
						if (ctrlOfVertex[(NkVector<int64>::SizeType)v] > mc)
							mc = ctrlOfVertex[(NkVector<int64>::SizeType)v];
					maxCtrl[s] = mc;
					base[s] = total;
					total += (uint32)((mc + 1) * 4);
				}
				NkVector<float32> cw; // [base+ctrl*4+k] poids
				NkVector<int32> cj;	  // [base+ctrl*4+k] ordinal de joint (-1 = libre)
				cw.Resize(total);
				cj.Resize(total);
				for (uint32 i = 0; i < total; ++i) {
					cw[i] = 0.f;
					cj[i] = -1;
				}
				for (uint32 k = 0; k < (uint32)clusters.Size(); ++k) {
					const ClusterRef &cr = clusters[k];
					const int32 ordinal = ordinalOf[(uint32)cr.joint];
					const NkVector<int64> *idx = ArrI(cr.node->Find("Indexes"));
					const NkVector<float64> *wts = ArrF(cr.node->Find("Weights"));
					if (!idx || !wts)
						continue; // cluster sans poids (feuille) : le joint existe, sans influence
					const int64 mc = maxCtrl[(uint32)cr.skin];
					const uint32 b = base[(uint32)cr.skin];
					const uint32 n = (uint32)(idx->Size() < wts->Size() ? idx->Size() : wts->Size());
					for (uint32 e = 0; e < n; ++e) {
						const int64 ctrl = (*idx)[(NkVector<int64>::SizeType)e];
						const float32 w = (float32)(*wts)[(NkVector<float64>::SizeType)e];
						if (ctrl < 0 || ctrl > mc || w <= 0.f)
							continue;
						const uint32 slot = b + (uint32)(ctrl * 4);
						uint32 weakest = slot;
						bool placed = false;
						for (uint32 q = slot; q < slot + 4; ++q) {
							if (cj[q] < 0) {
								cj[q] = ordinal;
								cw[q] = w;
								placed = true;
								break;
							}
							if (cw[q] < cw[weakest])
								weakest = q;
						}
						if (!placed && w > cw[weakest]) {
							cj[weakest] = ordinal;
							cw[weakest] = w;
						}
					}
				}

				// 6. Sommets des geometries skinnees ramenes dans l'espace du
				//    squelette (M_k = monde du mesh au bind) — no-op quand M_k est
				//    l'identite (Mixamo). Normales par l'inverse-transposee.
				NkVector<int32> skinOfVertex; // -1 = hors skin
				skinOfVertex.Resize((NkVector<int32>::SizeType)out.vertices.Size());
				for (uint32 v = 0; v < (uint32)out.vertices.Size(); ++v)
					skinOfVertex[v] = -1;
				for (uint32 s = 0; s < (uint32)skins.Size(); ++s) {
					const uint32 vStart = geoStart[(NkVector<uint32>::SizeType)skins[s].range];
					const uint32 vEnd = geoEnd[(NkVector<uint32>::SizeType)skins[s].range];
					bool bake = false; // M_k differe de l'identite (au-dela du bruit float) ?
					if (hasMeshWorld[s])
						for (uint32 i = 0; i < 16 && !bake; ++i)
							bake = std::fabs(meshWorld[s].data[i] - ((i % 5 == 0) ? 1.f : 0.f)) > 1e-4f;
					// (24/11/2026, etape 2) cette geometrie est SKINNEE : le pivot le dira (subMeshSkinned)
					if (skinGeometry && (uint32)skins[s].range < (uint32)skinGeometry->Size())
						(*skinGeometry)[(NkVector<uint8>::SizeType)skins[s].range] = 1;
					for (uint32 v = vStart; v < vEnd && v < (uint32)out.vertices.Size(); ++v) {
						skinOfVertex[v] = (int32)s;
						if (!bake)
							continue;
						NkVertex3D &vt = out.vertices[v];
						vt.pos = meshWorld[s].TransformPoint(vt.pos);
						vt.normal = meshWorld[s].TransformNormal(vt.normal);
						// (24/11/2026) les deltas des formes cles suivent leurs sommets (direction : partie lineaire)
						for (uint32 t = 0; t < (uint32)out.morphTargets.Size(); ++t)
							if (v < (uint32)out.morphTargets[t].dPos.Size()) {
								out.morphTargets[t].dPos[v] = meshWorld[s].TransformVector(out.morphTargets[t].dPos[v]);
								out.morphTargets[t].dNormal[v] =
									meshWorld[s].TransformVector(out.morphTargets[t].dNormal[v]);
							}
					}
				}

				// 7. skinnedVertices, PARALLELE a out.vertices (meme regle que le
				//    chemin glTF : les sommets hors de toute geometrie skinnee
				//    recoivent le defaut bone 0 / poids {1,0,0,0}).
				out.skinnedVertices.Clear();
				for (uint32 v = 0; v < (uint32)out.vertices.Size(); ++v) {
					NkVertexSkinned sv{};
					static_cast<NkVertex3D &>(sv) = out.vertices[v];
					const int32 s = skinOfVertex[v];
					if (s >= 0) {
						const int64 ctrl = ctrlOfVertex[(NkVector<int64>::SizeType)v];
						if (ctrl >= 0 && ctrl <= maxCtrl[(uint32)s]) {
							const uint32 slot = base[(uint32)s] + (uint32)(ctrl * 4);
							float32 sum = 0.f;
							for (uint32 k = 0; k < 4; ++k)
								if (cj[slot + k] >= 0)
									sum += cw[slot + k];
							if (sum > 0.f) {
								for (uint32 k = 0; k < 4; ++k) {
									const bool used = cj[slot + k] >= 0;
									sv.boneIdx[k] = used ? (float32)cj[slot + k] : 0.f;
									sv.boneWeight[k] = used ? cw[slot + k] / sum : 0.f;
								}
							}
						}
					}
					out.skinnedVertices.PushBack(sv);
				}
				out.isSkinned = true;
				out.skinRootNode = roots.Empty() ? -1 : roots[0];
				NkLog::Instance().Infof(
					"[NkFBXLoader] skin : %u Skin, %u Cluster, %u joints (%u sans Cluster, completes par l'arbre)\n",
					(uint32)skins.Size(), (uint32)clusters.Size(), jointCount, noCluster);
			}

			// ════════════════════════════════════════════════════════════════
			//  Animations FBX -> out.animations (etape (c) du chantier
			//  « FBX operationnel », 2026-08-17).
			//  Structure (mesuree sur le temoin CesiumMan, inspecteur independant) :
			//    AnimationLayer(child)     -OO-> AnimationStack(parent)
			//    AnimationCurveNode(child) -OO-> AnimationLayer(parent)
			//    AnimationCurveNode(child) -OP-> Model(parent), prop =
			//        "Lcl Translation" | "Lcl Rotation" | "Lcl Scaling"
			//    AnimationCurve(child)     -OP-> CurveNode(parent), prop = "d|X/Y/Z"
			//  KeyTime en ticks KTime (1 s = 46 186 158 000), KeyValueFloat en
			//  float32 (rotations en DEGRES euler). Temps convertis TELS QUELS,
			//  sans rebasage — meme regle que le chemin glTF (duration = max).
			// ════════════════════════════════════════════════════════════════

			const int64 kKTimePerSec = 46186158000LL;

			// Echantillonne une courbe (KeyTime tries / KeyValueFloat paralleles)
			// au tick `t` : lineaire entre deux cles, clampee aux extremites,
			// `def` si la courbe est absente ou vide (defaut du CurveNode).
			float32 SampleFbxCurve(const NkVector<int64> *kt, const NkVector<float64> *kv, int64 t, float32 def) {
				if (!kt || !kv || kt->Empty() || kv->Empty())
					return def;
				const uint32 n = (uint32)(kt->Size() < kv->Size() ? kt->Size() : kv->Size());
				if (t <= (*kt)[0])
					return (float32)(*kv)[0];
				if (t >= (*kt)[(NkVector<int64>::SizeType)(n - 1)])
					return (float32)(*kv)[(NkVector<float64>::SizeType)(n - 1)];
				for (uint32 i = 1; i < n; ++i) {
					const int64 t1 = (*kt)[(NkVector<int64>::SizeType)i];
					if (t > t1)
						continue;
					const int64 t0 = (*kt)[(NkVector<int64>::SizeType)(i - 1)];
					const float64 v0 = (*kv)[(NkVector<float64>::SizeType)(i - 1)];
					const float64 v1 = (*kv)[(NkVector<float64>::SizeType)i];
					const float64 a = t1 > t0 ? (float64)(t - t0) / (float64)(t1 - t0) : 0.0;
					return (float32)(v0 + (v1 - v0) * a);
				}
				return (float32)(*kv)[(NkVector<float64>::SizeType)(n - 1)];
			}

			// Fusionne les ticks d'une courbe dans `un` (trie, unique) — les
			// KeyTime d'une courbe FBX sont deja tries.
			void MergeCurveTicks(const NkVector<int64> *kt, NkVector<int64> &un) {
				if (!kt)
					return;
				for (uint32 i = 0; i < (uint32)kt->Size(); ++i) {
					const int64 t = (*kt)[(NkVector<int64>::SizeType)i];
					uint32 p = 0;
					while (p < (uint32)un.Size() && un[(NkVector<int64>::SizeType)p] < t)
						++p;
					if (p < (uint32)un.Size() && un[(NkVector<int64>::SizeType)p] == t)
						continue;
					un.Insert(un.Begin() + (NkVector<int64>::SizeType)p, t);
				}
			}

			// Extrait UN AnimationStack en une NkGLTFAnimation : un canal par
			// CurveNode T/R/S cible d'un Model (rattache au stack par l'un de ses
			// Layers — plusieurs Layers possibles), valeurs echantillonnees sur
			// l'union des cles de ses courbes d|X/Y/Z. Rotation : euler degres ->
			// quaternion via FbxModelRotation (RotationOrder + Pre/PostRotation) —
			// meme composition que les TRS statiques d'ExtractNodes, parce que le
			// consommateur (EvaluateGLTFPose) REMPLACE la rotation statique par la
			// valeur du canal : elle doit porter le quaternion complet.
			// Rien n'est emis si le stack n'a aucun canal (stack vide).
			void ExtractStack(const NkFbxIdEntry &stack, const NkVector<NkFbxIdEntry> &layers,
							  const NkVector<NkFbxIdEntry> &curveNodes, const NkVector<NkFbxIdEntry> &curves,
							  const NkVector<NkFbxIdEntry> &models, const NkVector<NkFbxConn> &conns,
							  const NkVector<int32> &nodeOfModel, NkGLTFMeshData &out) {
				NkGLTFAnimation anim;
				anim.name = ObjNameOf(*stack.node);

				// Les layers DU stack : filtre les CurveNode des autres stacks.
				NkVector<int64> stackLayers;
				FindChildrenOO(conns, stack.id, layers, stackLayers);

				for (uint32 cn = 0; cn < (uint32)curveNodes.Size(); ++cn) {
					const NkFbxIdEntry &ce = curveNodes[(NkVector<NkFbxIdEntry>::SizeType)cn];
					// Appartenance au stack retenu (via l'un de ses layers).
					bool inStack = false;
					for (uint32 l = 0; l < (uint32)stackLayers.Size() && !inStack; ++l)
						for (uint32 i = 0; i < (uint32)conns.Size(); ++i) {
							const NkFbxConn &c = conns[(NkVector<NkFbxConn>::SizeType)i];
							if (!c.isProp && c.child == ce.id &&
								c.parent == stackLayers[(NkVector<int64>::SizeType)l]) {
								inStack = true;
								break;
							}
						}
					if (!inStack)
						continue;
					// Cible : OP CurveNode -> Model, prop Lcl T/R/S.
					int64 modelId = -1;
					NkGLTFPath path = NkGLTFPath::NK_GLTFPath_Translation;
					int32 modelIdx = -1;
					for (uint32 i = 0; i < (uint32)conns.Size() && modelId < 0; ++i) {
						const NkFbxConn &c = conns[(NkVector<NkFbxConn>::SizeType)i];
						if (!c.isProp || c.child != ce.id)
							continue;
						NkGLTFPath p;
						if (c.prop == NkString("Lcl Translation"))
							p = NkGLTFPath::NK_GLTFPath_Translation;
						else if (c.prop == NkString("Lcl Rotation"))
							p = NkGLTFPath::NK_GLTFPath_Rotation;
						else if (c.prop == NkString("Lcl Scaling"))
							p = NkGLTFPath::NK_GLTFPath_Scale;
						else
							continue; // autre propriete animee : hors contrat TRS
						for (uint32 m = 0; m < (uint32)models.Size(); ++m)
							if (models[(NkVector<NkFbxIdEntry>::SizeType)m].id == c.parent) {
								modelId = c.parent;
								modelIdx = (int32)m;
								path = p;
								break;
							}
					}
					if (modelId < 0)
						continue; // CurveNode sans cible Model : ignore
					const NkFbxNode &mo = *models[(NkVector<NkFbxIdEntry>::SizeType)modelIdx].node;

					// Les 3 courbes d|X/Y/Z (chacune peut manquer -> defaut P70
					// du CurveNode, la valeur statique du canal).
					const NkVector<int64> *ktX = nullptr, *ktY = nullptr, *ktZ = nullptr;
					const NkVector<float64> *kvX = nullptr, *kvY = nullptr, *kvZ = nullptr;
					for (uint32 i = 0; i < (uint32)conns.Size(); ++i) {
						const NkFbxConn &c = conns[(NkVector<NkFbxConn>::SizeType)i];
						if (!c.isProp || c.parent != ce.id)
							continue;
						const NkFbxNode *cv = FindById(curves, c.child);
						if (!cv)
							continue;
						const NkVector<int64> *kt = ArrI(cv->Find("KeyTime"));
						const NkVector<float64> *kv = ArrF(cv->Find("KeyValueFloat"));
						if (c.prop == NkString("d|X")) {
							ktX = kt;
							kvX = kv;
						} else if (c.prop == NkString("d|Y")) {
							ktY = kt;
							kvY = kv;
						} else if (c.prop == NkString("d|Z")) {
							ktZ = kt;
							kvZ = kv;
						}
					}
					float32 defX = 0.f, defY = 0.f, defZ = 0.f;
					GetP70(*ce.node, "d|X", 1, &defX);
					GetP70(*ce.node, "d|Y", 1, &defY);
					GetP70(*ce.node, "d|Z", 1, &defZ);

					NkVector<int64> ticks;
					MergeCurveTicks(ktX, ticks);
					MergeCurveTicks(ktY, ticks);
					MergeCurveTicks(ktZ, ticks);
					if (ticks.Empty())
						continue; // canal sans aucune cle : rien a emettre

					NkGLTFAnimChannel ch;
					ch.node = nodeOfModel[(NkVector<int32>::SizeType)modelIdx];
					ch.path = path;
					ch.interp = NkGLTFInterp::NK_GLTFInterp_Linear;
					for (uint32 k = 0; k < (uint32)ticks.Size(); ++k) {
						const int64 t = ticks[(NkVector<int64>::SizeType)k];
						const float32 x = SampleFbxCurve(ktX, kvX, t, defX);
						const float32 y = SampleFbxCurve(ktY, kvY, t, defY);
						const float32 z = SampleFbxCurve(ktZ, kvZ, t, defZ);
						NkVec4f v;
						if (path == NkGLTFPath::NK_GLTFPath_Rotation) {
							v = FbxModelRotation(mo, x, y, z); // Pre * euler(order) * Post^-1
						} else {
							v = {x, y, z, 0.f};
						}
						const float32 sec = (float32)((float64)t / (float64)kKTimePerSec);
						ch.times.PushBack(sec);
						ch.values.PushBack(v);
						if (sec > anim.duration)
							anim.duration = sec;
					}
					anim.channels.PushBack(static_cast<NkGLTFAnimChannel &&>(ch));
				}
				if (!anim.channels.Empty())
					out.animations.PushBack(static_cast<NkGLTFAnimation &&>(anim));
			}

			// TOUS les AnimationStack, dans l'ordre du fichier, un NkGLTFAnimation
			// chacun ; les stacks sans canal ne produisent rien. Avant : seul
			// stacks[0] etait lu — sur Mixamo natif c'est « Take 001 », un stack
			// VIDE (Layer sans CurveNode) ; l'animation reelle est stacks[1]
			// « mixamo.com » (mesure : 0 animation lue sur 315 courbes, Q30 nkanim).
			void ExtractAnimations(const NkVector<NkFbxIdEntry> &stacks, const NkVector<NkFbxIdEntry> &layers,
								   const NkVector<NkFbxIdEntry> &curveNodes, const NkVector<NkFbxIdEntry> &curves,
								   const NkVector<NkFbxIdEntry> &models, const NkVector<NkFbxConn> &conns,
								   const NkVector<int32> &nodeOfModel, NkGLTFMeshData &out) {
				if (stacks.Empty() || curveNodes.Empty())
					return; // fichier sans animation : rien a inventer
				for (uint32 s = 0; s < (uint32)stacks.Size(); ++s)
					ExtractStack(stacks[(NkVector<NkFbxIdEntry>::SizeType)s], layers, curveNodes, curves, models, conns,
								 nodeOfModel, out);
			}

			// Charge (avec cache par ID) la texture FBX `texId` -> index dans
			// out.images. Echec de chargement = warning + slot invalide (jamais
			// d'invention de pixels).
			//
			// RESOLUTION DU CHEMIN — DEUX ESSAIS, ET L'ORDRE COMPTE.
			// `RelativeFilename`/`FileName` peuvent contenir un chemin ABSOLU de la
			// machine d'export ("D:\Neuer Ordner\...\textures\x.jpg") : le suivre
			// tel quel ne trouve jamais rien chez nous. La version precedente s'en
			// protegeait en ne gardant QUE le nom de fichier -- protection juste,
			// mais qui detruisait le cas legitime : quand le DCC ecrit un vrai
			// chemin RELATIF ("textures\x.jpg"), le sous-dossier etait jete et la
			// texture cherchee UN DOSSIER TROP HAUT.
			//   mesure du 2026-09-02, Futuristic_Car_2.1_fbx.fbx :
			//   cherchait Resources/Models/Futuristic_Car_C.jpg
			//   alors que le fichier est a Resources/Models/textures/Futuristic_Car_C.jpg
			// On essaie donc (1) le chemin relatif normalise ('\' -> '/') sous le
			// dossier du .fbx -- ignore si `rel` est absolu -- puis (2) le repli
			// historique sur le nom de fichier seul. La protection contre les
			// chemins absolus est conservee : un chemin absolu ne passe jamais par
			// l'essai (1).
			int32 LoadFbxTexture(int64 texId, const NkVector<NkFbxIdEntry> &textures, const NkString &baseDir,
								 NkGLTFMeshData &out, NkVector<int64> &texIdCache, NkVector<int32> &texImgCache) {
				for (uint32 i = 0; i < (uint32)texIdCache.Size(); ++i)
					if (texIdCache[(NkVector<int64>::SizeType)i] == texId)
						return texImgCache[(NkVector<int32>::SizeType)i];
				const NkFbxNode *tex = FindById(textures, texId);
				NkString rel = tex ? StrOf(tex->Find("RelativeFilename")) : NkString("");
				if (rel.Empty() && tex)
					rel = StrOf(tex->Find("FileName"));
				int32 idx = -1;
				if (tex && !rel.Empty()) {
					// Dernier segment, quel que soit le separateur.
					NkString fname = rel;
					for (nk_size p = fname.Length(); p > 0; --p) {
						char ch = fname.CStr()[p - 1];
						if (ch == '/' || ch == '\\') {
							fname = NkString(fname.CStr() + p);
							break;
						}
					}

					// Chemin relatif normalise. Reste VIDE si `rel` est absolu
					// ("D:\..." ou "/..."), ce qui desactive l'essai (1).
					NkString relNorm("");
					{
						const char *r = rel.CStr();
						const nk_size n = rel.Length();
						const bool absWin = (n >= 2 && r[1] == ':');
						const bool absUnix = (n >= 1 && (r[0] == '/' || r[0] == '\\'));
						if (!absWin && !absUnix) {
							for (nk_size p = 0; p < n; ++p)
								relNorm.Append(r[p] == '\\' ? '/' : r[p]);
						}
					}

					NkString dir = baseDir;
					if (!dir.Empty() && !dir.EndsWith('/') && !dir.EndsWith('\\'))
						dir.Append('/');

					NkGLTFImage img;
					img.uri = rel;

					// (1) le chemin relatif tel que le DCC l'a ecrit.
					NkString tried = NkString("");
					if (!relNorm.Empty()) {
						tried = dir;
						tried.Append(relNorm);
						if (img.decoded.Load(tried.CStr(), 4))
							img.valid = img.decoded.IsValid();
					}

					// (2) repli historique : le nom de fichier seul, a cote du .fbx.
					if (!img.valid) {
						NkString flat = dir;
						flat.Append(fname);
						if (img.decoded.Load(flat.CStr(), 4))
							img.valid = img.decoded.IsValid();
						if (!img.valid)
							NkLog::Instance().Warnf(
								"[NkFBXLoader] texture introuvable : ni '%s' ni '%s' (relatif='%s')",
								tried.Empty() ? flat.CStr() : tried.CStr(), flat.CStr(), rel.CStr());
					}

					idx = (int32)out.images.Size();
					out.images.PushBack(static_cast<NkGLTFImage &&>(img));
				}
				texIdCache.PushBack(texId);
				texImgCache.PushBack(idx);
				return idx;
			}

			// Construit (avec cache par ID) un NkGLTFMaterial depuis un noeud
			// Material FBX (Properties70 : DiffuseColor/DiffuseFactor/
			// TransparencyFactor/EmissiveColor/EmissiveFactor/ShininessExponent) +
			// textures connectees (DiffuseColor/NormalMap ou Bump/EmissiveColor).
			// Le modele Phong FBX n'a pas de notion PBR metal/rugosite native :
			// non-metallique par defaut, rugosite approximee depuis l'exposant de
			// brillance Phong si present (heuristique grossiere assumee, PAS une
			// conversion physique — aucune meilleure donnee cote FBX classique).
			int32 LoadFbxMaterial(int64 matId, const NkVector<NkFbxIdEntry> &materials,
								  const NkVector<NkFbxIdEntry> &textures, const NkVector<NkFbxConn> &conns,
								  const NkString &baseDir, NkGLTFMeshData &out, NkVector<int64> &matIdCache,
								  NkVector<int32> &matIdxCache, NkVector<int64> &texIdCache,
								  NkVector<int32> &texImgCache) {
				for (uint32 i = 0; i < (uint32)matIdCache.Size(); ++i)
					if (matIdCache[(NkVector<int64>::SizeType)i] == matId)
						return matIdxCache[(NkVector<int32>::SizeType)i];
				const NkFbxNode *mat = FindById(materials, matId);
				int32 idx = -1;
				if (mat) {
					NkGLTFMaterial gm;
					gm.name = StrOf(mat);
					float32 rgb[3];
					float32 factor;
					if (GetP70(*mat, "DiffuseColor", 3, rgb))
						gm.baseColorFactor = {rgb[0], rgb[1], rgb[2], 1.f};
					if (GetP70(*mat, "DiffuseFactor", 1, &factor))
						gm.baseColorFactor = {gm.baseColorFactor.x * factor, gm.baseColorFactor.y * factor,
											  gm.baseColorFactor.z * factor, gm.baseColorFactor.w};
					if (GetP70(*mat, "TransparencyFactor", 1, &factor))
						gm.baseColorFactor.w = 1.f - factor;
					if (GetP70(*mat, "EmissiveColor", 3, rgb)) {
						gm.emissiveFactor = {rgb[0], rgb[1], rgb[2]};
						if (GetP70(*mat, "EmissiveFactor", 1, &factor))
							gm.emissiveFactor = {gm.emissiveFactor.x * factor, gm.emissiveFactor.y * factor,
												 gm.emissiveFactor.z * factor};
					}
					gm.metallicFactor = 0.f;
					gm.roughnessFactor = 0.5f;
					float32 shininess;
					if (GetP70(*mat, "ShininessExponent", 1, &shininess) || GetP70(*mat, "Shininess", 1, &shininess)) {
						float32 r = 1.f - shininess / 100.f;
						gm.roughnessFactor = r < 0.f ? 0.f : (r > 1.f ? 1.f : r);
					}
					int64 diffTex = FindTextureForProp(conns, matId, "DiffuseColor", textures);
					if (diffTex >= 0)
						gm.baseColorImage = LoadFbxTexture(diffTex, textures, baseDir, out, texIdCache, texImgCache);
					int64 normTex = FindTextureForProp(conns, matId, "NormalMap", textures);
					if (normTex < 0)
						normTex = FindTextureForProp(conns, matId, "Bump", textures);
					if (normTex >= 0)
						gm.normalImage = LoadFbxTexture(normTex, textures, baseDir, out, texIdCache, texImgCache);
					int64 emisTex = FindTextureForProp(conns, matId, "EmissiveColor", textures);
					if (emisTex >= 0)
						gm.emissiveImage = LoadFbxTexture(emisTex, textures, baseDir, out, texIdCache, texImgCache);
					idx = (int32)out.materials.Size();
					out.materials.PushBack(static_cast<NkGLTFMaterial &&>(gm));
				}
				matIdCache.PushBack(matId);
				matIdxCache.PushBack(idx);
				return idx;
			}

			// ── Extrait une Geometry FBX dans out (un sous-mesh). ─────────────
			// `ctrlOfVertex` (etape (b) skinning) : pour CHAQUE vertex emis, l'index
			// du control point FBX dont il vient — les poids des Cluster sont par
			// control point, les sommets emis sont par coin de polygone ; sans
			// cette correspondance les poids sont inapplicables. Maintenu
			// parallele a out.vertices (les geometries sans skin y laissent
			// aussi leurs entrees).
			void ExtractGeometry(const NkFbxNode &geo, NkGLTFMeshData &out, NkVector<int64> &ctrlOfVertex) {
				const NkVector<float64> *verts = ArrF(geo.Find("Vertices"));
				const NkVector<int64> *pvi = ArrI(geo.Find("PolygonVertexIndex"));
				if (!verts || !pvi || verts->Size() < 3)
					return;

				// Normales
				const NkFbxNode *leN = geo.Find("LayerElementNormal");
				const NkVector<float64> *norms = leN ? ArrF(leN->Find("Normals")) : nullptr;
				const NkVector<int64> *nIdx = leN ? ArrI(leN->Find("NormalsIndex")) : nullptr;
				NkString nMap = leN ? StrOf(leN->Find("MappingInformationType")) : NkString("");
				NkString nRef = leN ? StrOf(leN->Find("ReferenceInformationType")) : NkString("");
				bool nByPV = !(nMap == NkString("ByControlPoint") || nMap == NkString("ByVertice") ||
							   nMap == NkString("ByVertex"));
				bool nIdxToDir = (nRef == NkString("IndexToDirect") || nRef == NkString("Index"));

				// UV
				const NkFbxNode *leU = geo.Find("LayerElementUV");
				const NkVector<float64> *uvs = leU ? ArrF(leU->Find("UV")) : nullptr;
				const NkVector<int64> *uIdx = leU ? ArrI(leU->Find("UVIndex")) : nullptr;
				NkString uMap = leU ? StrOf(leU->Find("MappingInformationType")) : NkString("");
				NkString uRef = leU ? StrOf(leU->Find("ReferenceInformationType")) : NkString("");
				bool uByPV = !(uMap == NkString("ByControlPoint") || uMap == NkString("ByVertice") ||
							   uMap == NkString("ByVertex"));
				bool uIdxToDir = (uRef == NkString("IndexToDirect") || uRef == NkString("Index"));

				uint32 subStart = (uint32)out.indices.Size();
				uint32 baseV = (uint32)out.vertices.Size();
				bool anyNormal = false;
				uint32 white = PackRGBA(255, 255, 255);

				auto ctrlCount = (int64)(verts->Size() / 3);

				// emet un vertex pour le coin (ctrl, pvPos) et renvoie son index local (depuis baseV)
				auto emit = [&](int64 ctrl, int64 pvPos) -> uint32 {
					NkVertex3D v{};
					if (ctrl >= 0 && ctrl < ctrlCount) {
						v.pos = {(float32)(*verts)[(NkVector<float64>::SizeType)(ctrl * 3 + 0)],
								 (float32)(*verts)[(NkVector<float64>::SizeType)(ctrl * 3 + 1)],
								 (float32)(*verts)[(NkVector<float64>::SizeType)(ctrl * 3 + 2)]};
					}
					// normale
					if (norms) {
						int64 ni = nByPV ? pvPos : ctrl;
						if (nIdxToDir && nIdx && ni >= 0 && ni < (int64)nIdx->Size())
							ni = (*nIdx)[(NkVector<int64>::SizeType)ni];
						if (ni >= 0 && ni * 3 + 2 < (int64)norms->Size()) {
							v.normal = {(float32)(*norms)[(NkVector<float64>::SizeType)(ni * 3 + 0)],
										(float32)(*norms)[(NkVector<float64>::SizeType)(ni * 3 + 1)],
										(float32)(*norms)[(NkVector<float64>::SizeType)(ni * 3 + 2)]};
							anyNormal = true;
						}
					}
					// uv
					if (uvs) {
						int64 ui = uByPV ? pvPos : ctrl;
						if (uIdxToDir && uIdx && ui >= 0 && ui < (int64)uIdx->Size())
							ui = (*uIdx)[(NkVector<int64>::SizeType)ui];
						if (ui >= 0 && ui * 2 + 1 < (int64)uvs->Size()) {
							float32 uu = (float32)(*uvs)[(NkVector<float64>::SizeType)(ui * 2 + 0)];
							float32 vv = (float32)(*uvs)[(NkVector<float64>::SizeType)(ui * 2 + 1)];
							v.uv = {uu, 1.f - vv}; // FBX origine bas-gauche -> flip V
						}
					}
					v.tangent = {0.f, 0.f, 0.f};
					v.uv2 = v.uv;
					v.color = white;
					out.vertices.PushBack(v);
					ctrlOfVertex.PushBack(ctrl);
					return (uint32)out.vertices.Size() - 1;
				};

				// parcourt PolygonVertexIndex, triangulation fan par polygone
				uint32 poly[256];
				int32 polyN = 0;
				for (uint32 k = 0; k < (uint32)pvi->Size(); ++k) {
					int64 raw = (*pvi)[(NkVector<int64>::SizeType)k];
					bool last = raw < 0;
					int64 ctrl = last ? (~raw) : raw; // dernier index = ~idx
					if (polyN < 256)
						poly[polyN++] = emit(ctrl, (int64)k);
					if (last) {
						for (int32 i = 1; i + 1 < polyN; ++i) {
							out.indices.PushBack(poly[0] - baseV);
							out.indices.PushBack(poly[i] - baseV);
							out.indices.PushBack(poly[i + 1] - baseV);
						}
						polyN = 0;
					}
				}

				uint32 idxCount = (uint32)out.indices.Size() - subStart;
				if (idxCount == 0)
					return;
				if (!anyNormal) {
					// normales lissees locales a ce sous-mesh
					for (uint32 vi = baseV; vi < (uint32)out.vertices.Size(); ++vi)
						out.vertices[vi].normal = {0.f, 0.f, 0.f};
					for (uint32 ii = subStart; ii + 2 < subStart + idxCount; ii += 3) {
						uint32 a = out.indices[ii] + baseV, b = out.indices[ii + 1] + baseV,
							   cc = out.indices[ii + 2] + baseV;
						NkVec3f p0 = out.vertices[a].pos, p1 = out.vertices[b].pos, p2 = out.vertices[cc].pos;
						NkVec3f e1 = {p1.x - p0.x, p1.y - p0.y, p1.z - p0.z};
						NkVec3f e2 = {p2.x - p0.x, p2.y - p0.y, p2.z - p0.z};
						NkVec3f n = {e1.y * e2.z - e1.z * e2.y, e1.z * e2.x - e1.x * e2.z, e1.x * e2.y - e1.y * e2.x};
						out.vertices[a].normal = {out.vertices[a].normal.x + n.x, out.vertices[a].normal.y + n.y,
												  out.vertices[a].normal.z + n.z};
						out.vertices[b].normal = {out.vertices[b].normal.x + n.x, out.vertices[b].normal.y + n.y,
												  out.vertices[b].normal.z + n.z};
						out.vertices[cc].normal = {out.vertices[cc].normal.x + n.x, out.vertices[cc].normal.y + n.y,
												   out.vertices[cc].normal.z + n.z};
					}
					for (uint32 vi = baseV; vi < (uint32)out.vertices.Size(); ++vi) {
						NkVec3f &n = out.vertices[vi].normal;
						float32 len = std::sqrt(n.x * n.x + n.y * n.y + n.z * n.z);
						if (len > 1e-8f) {
							n.x /= len;
							n.y /= len;
							n.z /= len;
						} else
							n = {0.f, 1.f, 0.f};
					}
				}

				NkSubMesh sm;
				// NOM DU SOUS-MESH — replis en cascade. Le nom de la Geometry est
				// souvent vide ou technique ; l'appelant le remplacera par celui du
				// Model proprietaire, qui est le nom que l'artiste a donne. Le
				// champ existait deja dans NkSubMesh : personne ne le remplissait.
				sm.name = FbxCleanName(StrOf(&geo));
				sm.firstIndex = subStart;
				sm.indexCount = idxCount;
				sm.baseVertex = baseV;
				out.subMeshes.PushBack(sm);
				out.subMeshMaterial.PushBack(-1);
			}

			// ════════════════════════════════════════════════════════════════
			//  FBX ASCII (texte) -> meme arbre NkFbxNode que le binaire.
			//  Syntaxe : Name: prop, prop, "string" { enfants }
			//            Vertices: *N { a: 1,2,3,... }   (arrays)
			// ════════════════════════════════════════════════════════════════
			void SkipWSC(const char *&p, const char *end) { // ws + ';' comment
				for (;;) {
					while (p < end && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n'))
						++p;
					if (p < end && *p == ';') {
						while (p < end && *p != '\n')
							++p;
						continue;
					}
					break;
				}
			}

			// Lit le nom d'un noeud (jusqu'a ':'). false si pas de ':'.
			bool ReadAName(const char *&p, const char *end, NkString &name) {
				SkipWSC(p, end);
				const char *s = p;
				while (p < end && *p != ':' && *p != '{' && *p != '}' && *p != '\n')
					++p;
				if (p >= end || *p != ':')
					return false;
				const char *e = p;
				while (e > s && (e[-1] == ' ' || e[-1] == '\t'))
					--e;
				name.Clear();
				if (e > s)
					name.Append(s, (NkString::SizeType)(e - s));
				++p; // consomme ':'
				return !name.Empty();
			}

			// Corps d'array `{ a: nombres }` : detecte float/int via '.'/'e'.
			void ReadArrayBody(const char *&p, const char *end, NkFbxProp &pr) {
				bool isFloat = false;
				for (const char *q = p; q < end && *q != '}'; ++q)
					if (*q == '.' || *q == 'e' || *q == 'E') {
						isFloat = true;
						break;
					}
				pr.type = isFloat ? 'd' : 'i';
				while (p < end && *p != '}') {
					while (p < end && *p != '}' && !((*p >= '0' && *p <= '9') || *p == '-' || *p == '+' || *p == '.'))
						++p;
					if (p >= end || *p == '}')
						break;
					if (isFloat)
						pr.arrF.PushBack(ParseDouble(p, end));
					else
						pr.arrI.PushBack(ParseInt64(p, end));
				}
				// (24/11/2026) UN TABLEAU DE NOMBRES SANS POINT N'EST PAS FORCEMENT ENTIER : « Vertices: *72 { a:
				// 150,0,-50,... } » (une boite en centimetres) est un tableau de reels que le texte ecrit sans
				// decimale. Rendu seulement en arrI, ArrF ne le trouvait pas : « aucune geometrie exploitable » (mesure
				// : fbx_ascii_cm.fbx). Les deux vues sont tenues ; le binaire, type, ne passe pas ici. MUTATION
				// NK_FBX_ASCII_ENTIERS=1 : le tableau reste entier seulement (comme avant).
				const char *mE = env::GetEnvVar("NK_FBX_ASCII_ENTIERS");
				if (!isFloat && !(mE && mE[0] == '1'))
					for (uint32 k = 0; k < (uint32)pr.arrI.Size(); ++k)
						pr.arrF.PushBack((float64)pr.arrI[(NkVector<int64>::SizeType)k]);
			}

			bool ParseANode(const char *&p, const char *end, NkFbxNode &node) {
				if (!ReadAName(p, end, node.name))
					return false;
				bool hasArray = false;
				for (;;) {
					while (p < end && (*p == ' ' || *p == '\t' || *p == '\r'))
						++p;
					if (p >= end)
						break;
					char ch = *p;
					if (ch == '{' || ch == '}' || ch == '\n')
						break;
					if (ch == '"') {
						++p;
						const char *s = p;
						while (p < end && *p != '"')
							++p;
						NkFbxProp pr;
						pr.type = 'S';
						if (p > s)
							pr.str.Append(s, (NkString::SizeType)(p - s));
						if (p < end)
							++p;
						node.props.PushBack(static_cast<NkFbxProp &&>(pr));
					} else if (ch == '*') {
						++p;
						ParseInt64(p, end);
						hasArray = true; // compteur ignore
					} else if ((ch >= '0' && ch <= '9') || ch == '-' || ch == '+' || ch == '.') {
						NkFbxProp pr;
						// Entier (ID d'objet FBX potentiellement grand) vs flottant : detecte
						// AVANT de consommer, comme ReadArrayBody — un ID parse via
						// ParseDouble perdrait sa precision au-dela de 2^53.
						bool isFloat = false;
						for (const char *q = p;
							 q < end && *q != ',' && *q != '{' && *q != '\n' && *q != ' ' && *q != '\t'; ++q)
							if (*q == '.' || *q == 'e' || *q == 'E') {
								isFloat = true;
								break;
							}
						if (isFloat) {
							pr.type = 'D';
							pr.scalar = ParseDouble(p, end);
						} else {
							pr.type = 'L';
							pr.scalarI = ParseInt64(p, end);
							pr.scalar = (float64)pr.scalarI;
						}
						node.props.PushBack(static_cast<NkFbxProp &&>(pr));
					} else {
						const char *s = p;
						while (p < end && *p != ',' && *p != '{' && *p != '\n' && *p != ' ' && *p != '\t')
							++p;
						NkFbxProp pr;
						pr.type = 'S';
						if (p > s)
							pr.str.Append(s, (NkString::SizeType)(p - s));
						node.props.PushBack(static_cast<NkFbxProp &&>(pr));
					}
					while (p < end && (*p == ' ' || *p == '\t' || *p == '\r'))
						++p;
					if (p < end && *p == ',') {
						++p;
						continue;
					}
					break;
				}
				SkipWSC(p, end);
				if (p < end && *p == '{') {
					++p;
					if (hasArray) {
						NkFbxProp pr;
						ReadArrayBody(p, end, pr);
						node.props.PushBack(static_cast<NkFbxProp &&>(pr));
						SkipWSC(p, end);
						if (p < end && *p == '}')
							++p;
					} else {
						for (;;) {
							SkipWSC(p, end);
							if (p >= end)
								break;
							if (*p == '}') {
								++p;
								break;
							}
							const char *save = p;
							NkFbxNode child;
							if (!ParseANode(p, end, child)) {
								while (p < end && *p != '\n' && *p != '}')
									++p;
								if (p < end && *p == '\n')
									++p;
								if (p <= save && p < end)
									++p;
								continue;
							}
							node.children.PushBack(static_cast<NkFbxNode &&>(child));
							if (p <= save && p < end)
								++p;
						}
					}
				}
				return true;
			}

			void ParseAsciiRoots(const char *p, const char *end, NkVector<NkFbxNode> &roots) {
				for (;;) {
					SkipWSC(p, end);
					if (p >= end)
						break;
					if (*p == '}') {
						++p;
						continue;
					}
					const char *save = p;
					NkFbxNode n;
					if (!ParseANode(p, end, n)) {
						if (p < end)
							++p;
						continue;
					}
					if (!n.name.Empty())
						roots.PushBack(static_cast<NkFbxNode &&>(n));
					if (p <= save && p < end)
						++p;
				}
			}

			// ── (24/11/2026, nkcraft-glb-invisible) LA GEOMETRIE STATIQUE EN METRES, Y EN HAUT, A SA PLACE ──
			// Pour chaque geometrie : W = unite * monde de son Model (FbxModelWorld) * transformation geometrique,
			// puis les AXES du fichier ramenes a ceux du depot (Y en haut, Z vers l'avant, X a droite) :
			//   x' = CoordAxisSign * v[CoordAxis] ; y' = UpAxisSign * v[UpAxis] ; z' = FrontAxisSign * v[FrontAxis]
			// (Maya, Y en haut : identite ; 3ds Max, Z en haut, FrontAxis 1 signe -1 : (x, z, -y), l'ancienne
			// permutation). Unite : UnitScaleFactor = centimetres par unite du fichier -> metres = x * USF / 100.
			// Une transformation qui RETOURNE l'espace (determinant negatif : miroir, axes gauchers) retourne
			// aussi l'enroulement de ses triangles, sinon la face vue de dehors deviendrait celle de dedans.
			// MUTATIONS (contre-epreuves, dans le meme binaire) : NK_FBX_SANS_UNITE=1, NK_FBX_SANS_AXES=1,
			// NK_FBX_SANS_NOEUDS=1 (ni Model, ni parents, ni transformation geometrique).
			// ── (24/11/2026, nkcraft-import-complet, etape 2) LES FORMES CLES FBX (BlendShape) -> morphTargets du
			// pivot ── Deformer « BlendShape » (connecte a la Geometry du maillage) -> Deformer « BlendShapeChannel »
			// (son nom, son poids DeformPercent en %) -> Geometry « Shape » (Indexes : points de controle ; Vertices :
			// leurs deltas, x y z ; Normals : deltas de normales, optionnels). Un sommet EMIS prend le delta de son
			// point de controle (ctrlOfVertex) : les deltas sont paralleles a out.vertices, dans l'espace de la
			// Geometry, et suivent ensuite leurs sommets (la cuisson de la peau, FbxPoseStatic, l'axe Z). Une forme
			// INTERMEDIAIRE (plusieurs Shape par canal) : la derniere, la forme pleine. MUTATION NK_FBX_SANS_FORMES=1 :
			// rien n'est lu (l'etat d'avant).
			void ExtractBlendShapes(const NkVector<NkFbxIdEntry> &deformers, const NkVector<NkFbxIdEntry> &geometries,
									const NkVector<NkFbxIdEntry> &models, const NkVector<NkFbxConn> &conns,
									const NkVector<int32> &nodeOfModel, const NkVector<int64> &ctrlOfVertex,
									const NkVector<int64> &geoIds, const NkVector<uint32> &geoStart,
									const NkVector<uint32> &geoEnd, NkGLTFMeshData &out) {
				const char *mut = env::GetEnvVar("NK_FBX_SANS_FORMES");
				if (mut && mut[0] == '1')
					return;
				for (uint32 d = 0; d < (uint32)deformers.Size(); ++d) {
					const NkFbxIdEntry &bs = deformers[(NkVector<NkFbxIdEntry>::SizeType)d];
					if (!(SubClassOf(*bs.node) == NkString("BlendShape")))
						continue;
					const int64 geoId = FindOwnerOO(conns, bs.id, geometries);
					int32 g = -1;
					for (uint32 i = 0; i < (uint32)geoIds.Size() && g < 0; ++i)
						if (geoIds[(NkVector<int64>::SizeType)i] == geoId)
							g = (int32)i;
					if (g < 0)
						continue;
					NkVector<int64> channels;
					FindChildrenOO(conns, bs.id, deformers, channels);
					for (uint32 c = 0; c < (uint32)channels.Size(); ++c) {
						const NkFbxNode *ch = FindById(deformers, channels[(NkVector<int64>::SizeType)c]);
						if (!ch || !(SubClassOf(*ch) == NkString("BlendShapeChannel")))
							continue;
						NkVector<int64> shapes;
						FindChildrenOO(conns, channels[(NkVector<int64>::SizeType)c], geometries, shapes);
						const NkFbxNode *sh = shapes.Empty() ? nullptr : FindById(geometries, shapes[shapes.Size() - 1]);
						const NkVector<int64> *idx = sh ? ArrI(sh->Find("Indexes")) : nullptr;
						const NkVector<float64> *vtx = sh ? ArrF(sh->Find("Vertices")) : nullptr;
						const NkVector<float64> *nrm = sh ? ArrF(sh->Find("Normals")) : nullptr;
						if (!idx || !vtx || vtx->Size() < idx->Size() * 3)
							continue;
						int64 cpMax = 0;
						for (uint32 i = 0; i < (uint32)idx->Size(); ++i)
							cpMax = (*idx)[(NkVector<int64>::SizeType)i] > cpMax ? (*idx)[(NkVector<int64>::SizeType)i]
																				 : cpMax;
						NkVector<int32> cpRank;
						cpRank.Resize((NkVector<int32>::SizeType)(cpMax + 1), -1);
						for (uint32 i = 0; i < (uint32)idx->Size(); ++i) {
							const int64 cp = (*idx)[(NkVector<int64>::SizeType)i];
							if (cp >= 0)
								cpRank[(NkVector<int32>::SizeType)cp] = (int32)i;
						}
						NkGLTFMeshData::NkGLTFMorphTarget mt;
						mt.dPos.Resize(out.vertices.Size(), NkVec3f{0.f, 0.f, 0.f});
						mt.dNormal.Resize(out.vertices.Size(), NkVec3f{0.f, 0.f, 0.f});
						const uint32 v0 = geoStart[(NkVector<uint32>::SizeType)g],
									 v1 = geoEnd[(NkVector<uint32>::SizeType)g];
						for (uint32 v = v0; v < v1 && v < (uint32)ctrlOfVertex.Size(); ++v) {
							const int64 cp = ctrlOfVertex[(NkVector<int64>::SizeType)v];
							if (cp < 0 || cp > cpMax)
								continue;
							const int32 r = cpRank[(NkVector<int32>::SizeType)cp];
							if (r < 0)
								continue;
							mt.dPos[v] = {(float32)(*vtx)[(NkVector<float64>::SizeType)(r * 3)],
										  (float32)(*vtx)[(NkVector<float64>::SizeType)(r * 3 + 1)],
										  (float32)(*vtx)[(NkVector<float64>::SizeType)(r * 3 + 2)]};
							if (nrm && nrm->Size() >= (NkVector<float64>::SizeType)(r * 3 + 3))
								mt.dNormal[v] = {(float32)(*nrm)[(NkVector<float64>::SizeType)(r * 3)],
												 (float32)(*nrm)[(NkVector<float64>::SizeType)(r * 3 + 1)],
												 (float32)(*nrm)[(NkVector<float64>::SizeType)(r * 3 + 2)]};
						}
						float32 pc = 0.f;
						GetP70(*ch, "DeformPercent", 1, &pc);
						if (const NkFbxNode *dp = ch->Find("DeformPercent"))
							if (!dp->props.Empty())
								pc = (float32)dp->props[0].scalar;
						out.morphTargets.PushBack(static_cast<NkGLTFMeshData::NkGLTFMorphTarget &&>(mt));
						out.morphNames.PushBack(FbxCleanName(StrOf(ch)));
						out.morphDefaultWeights.PushBack(pc * 0.01f);
						out.hasMorphs = true;
						const int64 mid = FindOwnerOO(conns, geoId, models);
						for (uint32 m = 0; m < (uint32)models.Size() && mid >= 0; ++m)
							if (models[(NkVector<NkFbxIdEntry>::SizeType)m].id == mid && m < (uint32)nodeOfModel.Size())
								out.morphNode = nodeOfModel[(NkVector<int32>::SizeType)m];
					}
				}
				if (out.hasMorphs)
					NkLog::Instance().Infof("[NkFBXLoader] formes cles : %u cible(s)", (uint32)out.morphTargets.Size());
			}

			// (24/11/2026, nkcraft-import-complet) LA CONVERSION GLOBALE (unite et axes) LUE UNE FOIS : la pose des
			// geometries statiques (FbxPoseStatic) et le MONDE de chaque node donne au pivot (nodeWorld) la partagent.
			struct NkFbxConvGlobal {
					float32 k = 1.f;
					bool axes = false, usfLu = false, withoutU = false, withoutA = false, withoutN = false;
					int32 iU = 1, iF = 2, iC = 0;
					float32 sU = 1.f, sF = 1.f, sC = 1.f, detA = 1.f, up = 1.f, upS = 1.f, fr = 2.f, frS = 1.f,
							co = 0.f, coS = 1.f, usf = 100.f;

					/// La matrice de la conversion : x' = sC v[iC], y' = sU v[iU], z' = sF v[iF], fois l'unite.
					NkMat4f Matrix() const {
						NkMat4f A = NkMat4f::Identity();
						if (axes) {
							for (int32 c = 0; c < 3; ++c)
								for (int32 r = 0; r < 3; ++r)
									A.mat[c][r] = 0.f;
							A.mat[iC][0] = sC;
							A.mat[iU][1] = sU;
							A.mat[iF][2] = sF;
						}
						return A * NkMat4f::Scale({k, k, k});
					}
			};

			NkFbxConvGlobal FbxReadConversion(const NkVector<NkFbxNode> &roots, bool forceZup);

			/// (26/12/2026) La contre-epreuve de l'enroulement des geometries statiques :
			/// NK_IMPORT_FBX_SANS_ENROULEMENT=1 garde l'ancienne regle (l'ordre du fichier ; seul un miroir etait
			/// echange). Le nom est celui que lisait deja l'import de NKCraft.
			bool FbxFileOrder() {
				const char *v = env::GetEnvVar("NK_IMPORT_FBX_SANS_ENROULEMENT");
				return v != nullptr && v[0] == '1';
			}

			void FbxPoseStatic(const NkVector<NkFbxNode> &roots, const NkVector<NkFbxIdEntry> &models,
							   const NkVector<NkFbxConn> &conns, const NkVector<int64> &geoIds,
							   const NkVector<uint32> &geoStart, const NkVector<uint32> &geoEnd,
							   const NkVector<uint32> &geoIdxStart, const NkVector<uint32> &geoIdxEnd, bool forceZup,
							   NkGLTFMeshData &out, const NkString &path) {
				const NkFbxConvGlobal cg = FbxReadConversion(roots, forceZup);
				const bool usfLu = cg.usfLu, withoutU = cg.withoutU, withoutA = cg.withoutA, withoutN = cg.withoutN,
						   axes = cg.axes;
				const int32 iU = cg.iU, iF = cg.iF, iC = cg.iC;
				const float32 sU = cg.sU, sF = cg.sF, sC = cg.sC, detA = cg.detA, k = cg.k;
				auto axis = [&](const NkVec3f &v) -> NkVec3f {
					if (!axes)
						return v;
					const float32 a[3] = {v.x, v.y, v.z};
					return {sC * a[iC], sU * a[iU], sF * a[iF]};
				};
				uint32 retournees = 0;
				for (uint32 g = 0; g < (uint32)geoIds.Size(); ++g) {
					NkMat4f W = NkMat4f::Scale({k, k, k});
					if (!withoutN) {
						const int64 mid = FindOwnerOO(conns, geoIds[(NkVector<int64>::SizeType)g], models);
						const NkFbxNode *mo = mid >= 0 ? FindById(models, mid) : nullptr;
						if (mo)
							W = W * FbxModelWorld(models, conns, mid) * FbxModelGeometric(*mo);
					}
					const uint32 v0 = geoStart[(NkVector<uint32>::SizeType)g],
								 v1 = geoEnd[(NkVector<uint32>::SizeType)g];
					for (uint32 v = v0; v < v1 && v < (uint32)out.vertices.Size(); ++v) {
						NkVertex3D &vt = out.vertices[v];
						vt.pos = axis(W.TransformPoint(vt.pos));
						vt.normal = axis(W.TransformNormal(vt.normal)).Normalized();
						// (24/11/2026) les deltas des formes cles suivent leurs sommets (direction : partie lineaire)
						for (uint32 t = 0; t < (uint32)out.morphTargets.Size(); ++t)
							if (v < (uint32)out.morphTargets[t].dPos.Size()) {
								out.morphTargets[t].dPos[v] = axis(W.TransformVector(out.morphTargets[t].dPos[v]));
								out.morphTargets[t].dNormal[v] = axis(W.TransformVector(out.morphTargets[t].dNormal[v]));
							}
					}
					// (26/12/2026) L'ENROULEMENT DU DEPOT, A LA SOURCE (comme les chargeurs glTF, OBJ, STL, PLY, DAE et
					// USDA). Un FBX est CCW vu de dehors (Blender, Maya, 3ds Max) ; l'avant du depot est horaire
					// (NkCubeAtlas.cpp, NkEditMesh.cpp « CONVENTION DE WINDING »). Une pose MIROIR (determinant
					// negatif) retourne deja chaque triangle : il arrive alors horaire, dans le sens du depot. Une pose
					// DIRECTE le laisse CCW : c'est elle qu'on echange. Avant, la regle etait l'inverse (on echangeait
					// le miroir pour rendre l'ordre du fichier) et l'import de NKCraft retournait ensuite TOUT le .fbx
					// ; les autres lecteurs (Nogee, NkMeshSystem) le voyaient de dos : la boite de Blender en .fbx
					// sortait sombre dans Nogee comme l'OBJ, le STL et le PLY avant leur lot. LE CHEMIN A PEAU NE
					// CHANGE PAS (il ne passe pas ici : PV3DE, NkAnimaEditor, NkFBXParityDemo le lisent ; NKCraft
					// retourne encore un .fbx a peau lui-meme). MUTATION NK_IMPORT_FBX_SANS_ENROULEMENT=1 : l'ancienne
					// regle (l'ordre du fichier). Avant :
					//     if (W.Determinant() * detA < 0.f) {
					const bool miroir = W.Determinant() * detA < 0.f;
					if (FbxFileOrder() ? miroir : !miroir) {
						const uint32 i0 = geoIdxStart[(NkVector<uint32>::SizeType)g];
						const uint32 i1 = geoIdxEnd[(NkVector<uint32>::SizeType)g];
						for (uint32 t = i0; t + 2 < i1 && t + 2 < (uint32)out.indices.Size(); t += 3) {
							const uint32 echange = out.indices[t + 1];
							out.indices[t + 1] = out.indices[t + 2];
							out.indices[t + 2] = echange;
						}
						++retournees;
					}
				}
				NkLog::Instance().Infof(
					"[NkFBXLoader] %s : statique pose -- axes (haut %d%s, avant %d%s, droite %d%s)%s, "
					// (26/12/2026) le compte : les geometries echangees vers le sens du depot (avant :
					// celles en miroir, « a l'enroulement retourne »)
					"unite %s x%g%s, noeuds %s, %u geometrie(s) echangee(s) vers le sens du depot",
					path.CStr(), iU, sU < 0.f ? "-" : "+", iF, sF < 0.f ? "-" : "+", iC, sC < 0.f ? "-" : "+",
					axes ? "" : (withoutA ? " SAUTES (mutation)" : " invalides, ignores"), usfLu ? "lue" : "absente",
					(double)k, withoutU ? " (mutation : sautee)" : "", withoutN ? "SAUTES (mutation)" : "appliques",
					retournees);
			}

			NkFbxConvGlobal FbxReadConversion(const NkVector<NkFbxNode> &roots, bool forceZup) {
				NkFbxConvGlobal cg;
				// UnitScaleFactor ABSENT (fichier sans GlobalSettings, ecrit a la main) : l'unite est gardee telle
				// quelle (100 cm = 1 unite = 1 m), plutot que le centimetre du SDK qui le reduirait cent fois.
				float32 up = 1.f, upS = 1.f, fr = 2.f, frS = 1.f, co = 0.f, coS = 1.f, usf = 100.f;
				bool usfLu = false;
				for (uint32 i = 0; i < (uint32)roots.Size(); ++i) {
					const NkFbxNode &gs = roots[(NkVector<NkFbxNode>::SizeType)i];
					if (!(gs.name == NkString("GlobalSettings")))
						continue;
					GetP70(gs, "UpAxis", 1, &up);
					GetP70(gs, "UpAxisSign", 1, &upS);
					GetP70(gs, "FrontAxis", 1, &fr);
					GetP70(gs, "FrontAxisSign", 1, &frS);
					GetP70(gs, "CoordAxis", 1, &co);
					GetP70(gs, "CoordAxisSign", 1, &coS);
					usfLu = GetP70(gs, "UnitScaleFactor", 1, &usf);
					break;
				}
				if (forceZup) { // NK_FBX_ZUP : un fichier Z en haut mal etiquete (cf. l'en-tete)
					up = 2.f;
					upS = 1.f;
					fr = 1.f;
					frS = -1.f;
					co = 0.f;
					coS = 1.f;
				}
				const char *mU = env::GetEnvVar("NK_FBX_SANS_UNITE");
				const char *mA = env::GetEnvVar("NK_FBX_SANS_AXES");
				const char *mN = env::GetEnvVar("NK_FBX_SANS_NOEUDS");
				const bool withoutU = mU && mU[0] == '1', withoutA = mA && mA[0] == '1', withoutN = mN && mN[0] == '1';
				const int32 iU = (int32)up, iF = (int32)fr, iC = (int32)co;
				const bool axesValides =
					iU >= 0 && iU < 3 && iF >= 0 && iF < 3 && iC >= 0 && iC < 3 && iU != iF && iU != iC && iF != iC;
				const bool axes = !withoutA && axesValides;
				const float32 sU = upS < 0.f ? -1.f : 1.f, sF = frS < 0.f ? -1.f : 1.f, sC = coS < 0.f ? -1.f : 1.f;
				// le determinant de la permutation signee (x' <- C, y' <- U, z' <- F)
				float32 detA = 1.f;
				if (axes) {
					const int32 perm[3] = {iC, iU, iF};
					const int32 inv = (perm[0] > perm[1]) + (perm[0] > perm[2]) + (perm[1] > perm[2]);
					detA = ((inv % 2) ? -1.f : 1.f) * sU * sF * sC;
				}
				const float32 k = (withoutU || !(usf > 0.f)) ? 1.f : usf * 0.01f;
				cg.k = k;
				cg.axes = axes;
				cg.usfLu = usfLu;
				cg.withoutU = withoutU;
				cg.withoutA = withoutA;
				cg.withoutN = withoutN;
				cg.iU = iU;
				cg.iF = iF;
				cg.iC = iC;
				cg.sU = sU;
				cg.sF = sF;
				cg.sC = sC;
				cg.detA = detA;
				cg.up = up;
				cg.upS = upS;
				cg.fr = fr;
				cg.frS = frS;
				cg.co = co;
				cg.coS = coS;
				cg.usf = usf;
				return cg;
			}

			// ── Tronc commun (binaire ET ascii) : extrait la geometrie + UpAxis.
			bool FinishFBX(NkVector<NkFbxNode> &roots, uint32 version, bool ascii, NkGLTFMeshData &out,
						   const NkString &path) {
				uint32 geoCount = 0;
				// Passe 1 : indexe les objets par ID (Geometry/Model/Material/
				// Texture) — necessaire pour resoudre Geometry -> Model
				// proprietaire -> Material(s) via les Connections (passe 2).
				NkVector<NkFbxIdEntry> geometries, models, materials, textures, deformers;
				NkVector<NkFbxIdEntry> animStacks, animLayers, animCurveNodes, animCurves; // etape (c)
				for (uint32 i = 0; i < (uint32)roots.Size(); ++i) {
					if (!(roots[(NkVector<NkFbxNode>::SizeType)i].name == NkString("Objects")))
						continue;
					const NkFbxNode &objs = roots[(NkVector<NkFbxNode>::SizeType)i];
					for (uint32 j = 0; j < (uint32)objs.children.Size(); ++j) {
						const NkFbxNode &ch = objs.children[(NkVector<NkFbxNode>::SizeType)j];
						const int64 id = FbxIdOf(ch);
						if (ch.name == NkString("Geometry"))
							geometries.PushBack(NkFbxIdEntry{id, &ch});
						else if (ch.name == NkString("Model"))
							models.PushBack(NkFbxIdEntry{id, &ch});
						else if (ch.name == NkString("Material"))
							materials.PushBack(NkFbxIdEntry{id, &ch});
						else if (ch.name == NkString("Texture"))
							textures.PushBack(NkFbxIdEntry{id, &ch});
						else if (ch.name == NkString("Deformer"))
							deformers.PushBack(NkFbxIdEntry{id, &ch}); // Skin + Cluster (etape (b))
						else if (ch.name == NkString("AnimationStack"))
							animStacks.PushBack(NkFbxIdEntry{id, &ch}); // etape (c)
						else if (ch.name == NkString("AnimationLayer"))
							animLayers.PushBack(NkFbxIdEntry{id, &ch});
						else if (ch.name == NkString("AnimationCurveNode"))
							animCurveNodes.PushBack(NkFbxIdEntry{id, &ch});
						else if (ch.name == NkString("AnimationCurve"))
							animCurves.PushBack(NkFbxIdEntry{id, &ch});
					}
					break; // une seule section Objects
				}
				NkVector<NkFbxConn> conns;
				ParseConnections(roots, conns);
				// Squelette / scene-graph (etape (a)) : nodes nommes + TRS +
				// hierarchie. Ne touche pas a la geometrie.
				NkVector<int32> nodeOfModel;
				ExtractNodes(models, conns, out, nodeOfModel);
				NkPath fp(path);
				NkString baseDir = fp.GetDirectory();
				NkVector<int64> matIdCache, texIdCache;
				NkVector<int32> matIdxCache, texImgCache;

				// Passe 2 : geometrie + resolution materiau par sous-mesh (via le
				// Model proprietaire de la Geometry — 1er materiau connecte si
				// plusieurs, cf. note LoadFbxMaterial/limitation ci-dessus).
				// Correspondances pour le skinning (etape (b)) : control point de
				// chaque sommet emis + plage de sommets de chaque geometrie.
				NkVector<int64> ctrlOfVertex, geoIds;
				NkVector<uint32> geoStart, geoEnd;
				NkVector<uint32> geoIdxStart, geoIdxEnd; // (24/11/2026) plage d'indices de chaque geometrie
				NkVector<int32> geoSlice;				 // (24/11/2026, etape 2) la tranche emise par chaque geometrie
				NkVector<int64> modelDeGeo;				 // et le Model qui la porte
				NkVector<int64> sliceGeo;				 // et l'ID de la geometrie (pour subMeshSkinned)
				for (uint32 g = 0; g < (uint32)geometries.Size(); ++g) {
					const NkFbxIdEntry &ge = geometries[(NkVector<NkFbxIdEntry>::SizeType)g];
					const uint32 smBefore = (uint32)out.subMeshes.Size();
					const uint32 vBefore = (uint32)out.vertices.Size();
					const uint32 iBefore = (uint32)out.indices.Size(); // (24/11/2026) pour un enroulement a retourner
					ExtractGeometry(*ge.node, out, ctrlOfVertex);
					geoIds.PushBack(ge.id);
					geoStart.PushBack(vBefore);
					geoEnd.PushBack((uint32)out.vertices.Size());
					geoIdxStart.PushBack(iBefore);
					geoIdxEnd.PushBack((uint32)out.indices.Size());
					++geoCount;
					if ((uint32)out.subMeshes.Size() <= smBefore)
						continue; // geometrie vide/invalide : rien ajoute
					const int64 modelId = FindOwnerOO(conns, ge.id, models);
					// (24/11/2026, etape 2) la tranche et le Model qui la porte : la hierarchie du pivot, plus bas
					geoSlice.PushBack((int32)out.subMeshes.Size() - 1);
					modelDeGeo.PushBack(modelId);
					sliceGeo.PushBack(ge.id);
					if (modelId < 0)
						continue;
					// LE NOM DU MODEL PRIME sur celui de la Geometry : c'est celui
					// que l'artiste a donne, et c'est la frontiere de model dont la
					// decomposition d'un import a besoin. On n'ecrase jamais avec du
					// vide -- le nom de la Geometry reste alors en place.
					{
						const NkString mdlName = FbxCleanName(StrOf(FindById(models, modelId)));
						if (!mdlName.Empty())
							out.subMeshes[(NkVector<NkSubMesh>::SizeType)(out.subMeshes.Size() - 1)].name = mdlName;
					}
					NkVector<int64> matIds;
					FindChildrenOO(conns, modelId, materials, matIds);
					if (matIds.Empty())
						continue;
					const int32 matIdx = LoadFbxMaterial(matIds[0], materials, textures, conns, baseDir, out,
														 matIdCache, matIdxCache, texIdCache, texImgCache);
					if (matIdx >= 0)
						out.subMeshMaterial[(NkVector<int32>::SizeType)(out.subMeshMaterial.Size() - 1)] = matIdx;
				}
				if (out.vertices.Empty() || out.indices.Empty()) {
					NkLog::Instance().Warnf("[NkFBXLoader] aucune geometrie exploitable dans %s", path.CStr());
					return false;
				}
				// Skinning (etape (b)) : tous les Deformer Skin rattaches a une
				// geometrie chargee -> un squelette : skinJoints / inverseBind /
				// skinnedVertices.
				// (24/11/2026, etape 2) Les formes cles AVANT la peau : leurs deltas suivent la cuisson des sommets.
				ExtractBlendShapes(deformers, geometries, models, conns, nodeOfModel, ctrlOfVertex, geoIds, geoStart,
								   geoEnd, out);
				NkVector<uint8> skinGeometry; // (24/11/2026, etape 2) 1 par geometrie skinnee
				skinGeometry.Resize(geoIds.Size(), 0);
				ExtractSkin(deformers, models, conns, nodeOfModel, ctrlOfVertex, geoIds, geoStart, geoEnd, out,
							&skinGeometry);
				// Animations (etape (c)) : chaque AnimationStack -> canaux TRS.
				ExtractAnimations(animStacks, animLayers, animCurveNodes, animCurves, models, conns, nodeOfModel, out);
				// UpAxis : GlobalSettings/Properties70/P "UpAxis" (1=Y, 2=Z).
				int32 upAxis = 1;
				for (uint32 i = 0; i < (uint32)roots.Size(); ++i) {
					if (!(roots[(NkVector<NkFbxNode>::SizeType)i].name == NkString("GlobalSettings")))
						continue;
					const NkFbxNode *p70 = roots[(NkVector<NkFbxNode>::SizeType)i].Find("Properties70");
					if (!p70)
						break;
					for (uint32 j = 0; j < (uint32)p70->children.Size(); ++j) {
						const NkFbxNode &pn = p70->children[(NkVector<NkFbxNode>::SizeType)j];
						if (!(pn.name == NkString("P")) || pn.props.Size() < 5)
							continue;
						if (pn.props[0].str == NkString("UpAxis"))
							upAxis = (int32)pn.props[(NkVector<NkFbxProp>::SizeType)4].scalar;
					}
					break;
				}
				if (getenv("NK_FBX_ZUP"))
					upAxis = 2; // cf. header : geometrie Z-up mal etiquetee
				if (upAxis == 2 && out.isSkinned) {
					// La conversion ne retourne QUE les sommets : appliquee a un
					// mesh skinne elle desaccorderait sommets, nodes et
					// inverseBind (qui restent dans les axes d'origine). On la
					// saute et on le DIT, plutot que de livrer un squelette faux.
					NkLog::Instance().Warnf(
						"[NkFBXLoader] %s : UpAxis=Z ignore (mesh skinne — la conversion ne couvre pas "
						"nodes/inverseBind) ; axes d'origine conserves",
						path.CStr());
					upAxis = 1;
				}
				// (24/11/2026) UNE GEOMETRIE STATIQUE (fichier sans peau) passe par FbxPoseStatic : son Model
				// (et ses parents), sa transformation geometrique, l'unite et les axes du fichier. L'ancienne
				// permutation Z -> Y ci-dessous ne sert plus qu'aux fichiers skinnes, ou elle est deja sautee :
				// leur chemin ne change pas (PV3DE, NkAnimaEditor, NkFBXParityDemo le lisent).
				if (!out.isSkinned) {
					FbxPoseStatic(roots, models, conns, geoIds, geoStart, geoEnd, geoIdxStart, geoIdxEnd,
								  env::GetEnvVar("NK_FBX_ZUP") != nullptr, out, path);
					upAxis = 1;
				}
				if (upAxis == 2) {
					for (uint32 i = 0; i < (uint32)out.vertices.Size(); ++i) {
						NkVertex3D &v = out.vertices[i];
						v.pos = {v.pos.x, v.pos.z, -v.pos.y};
						v.normal = {v.normal.x, v.normal.z, -v.normal.y};
					}
					for (uint32 t = 0; t < (uint32)out.morphTargets.Size(); ++t) // (24/11/2026) les deltas aussi
						for (uint32 i = 0; i < (uint32)out.morphTargets[t].dPos.Size(); ++i) {
							NkVec3f &d = out.morphTargets[t].dPos[i];
							d = {d.x, d.z, -d.y};
							NkVec3f &dn = out.morphTargets[t].dNormal[i];
							dn = {dn.x, dn.z, -dn.y};
						}
				}
				// ── (24/11/2026, nkcraft-import-complet, etape 2) LA HIERARCHIE DANS LE PIVOT (membres ajoutes : ce
				// que les lecteurs d'avant lisent ne change pas) : le node de chaque tranche (le Model de sa Geometry),
				// si son monde est CUIT dans les sommets (fichier statique : FbxPoseStatic ; un fichier a peau garde
				// ses sommets : liaison pour les skinnees, espace de la Geometry pour les statiques), les racines, et
				// le MONDE de chaque node dans l'espace final : conversion globale (unite, axes) x FbxModelWorld (Lcl,
				// pivots, pre/post rotations). C'est ce monde qui pose aussi les objets STATIQUES d'un fichier a peau.
				// MUTATION NK_FBX_SANS_HIERARCHIE=1 : rien n'est rempli (l'import garde son chemin a plat).
				{
					const char *mH = env::GetEnvVar("NK_FBX_SANS_HIERARCHIE");
					if (!(mH && mH[0] == '1') && !out.nodes.Empty()) {
						const NkFbxConvGlobal cg = FbxReadConversion(roots, env::GetEnvVar("NK_FBX_ZUP") != nullptr);
						const NkMat4f C = cg.Matrix();
						out.nodeWorld.Clear();
						out.nodeWorld.Resize(out.nodes.Size(), NkMat4f::Identity());
						for (uint32 m = 0; m < (uint32)models.Size() && m < (uint32)nodeOfModel.Size(); ++m) {
							const int32 ni = nodeOfModel[(NkVector<int32>::SizeType)m];
							if (ni >= 0 && ni < (int32)out.nodes.Size())
								out.nodeWorld[(uint32)ni] =
									C * FbxModelWorld(models, conns, models[(NkVector<NkFbxIdEntry>::SizeType)m].id);
						}
						out.subMeshNode.Clear();
						out.subMeshBaked.Clear();
						out.subMeshNode.Resize(out.subMeshes.Size(), -1);
						out.subMeshBaked.Resize(out.subMeshes.Size(), (uint8)(out.isSkinned ? 0 : 1));
						out.subMeshSkinned.Clear();
						out.subMeshSkinned.Resize(out.subMeshes.Size(), 0);
						for (uint32 g = 0; g < (uint32)geoSlice.Size(); ++g) {
							const int32 s = geoSlice[(NkVector<int32>::SizeType)g];
							const int64 mid = modelDeGeo[(NkVector<int64>::SizeType)g];
							for (uint32 m = 0; m < (uint32)models.Size() && mid >= 0; ++m)
								if (models[(NkVector<NkFbxIdEntry>::SizeType)m].id == mid && s >= 0 &&
									s < (int32)out.subMeshNode.Size() && m < (uint32)nodeOfModel.Size())
									out.subMeshNode[(uint32)s] = nodeOfModel[(NkVector<int32>::SizeType)m];
							// la geometrie g de la tranche : son rang dans geoIds (geoSlice suit les geometries emises)
							for (uint32 gi = 0;
								 gi < (uint32)geoIds.Size() && s >= 0 && s < (int32)out.subMeshSkinned.Size(); ++gi)
								if (geoIds[(NkVector<int64>::SizeType)gi] == sliceGeo[(NkVector<int64>::SizeType)g])
									out.subMeshSkinned[(uint32)s] = skinGeometry[(NkVector<uint8>::SizeType)gi];
						}
						NkVector<uint8> child;
						child.Resize(out.nodes.Size(), 0);
						for (uint32 i = 0; i < (uint32)out.nodes.Size(); ++i)
							for (uint32 c = 0; c < (uint32)out.nodes[i].children.Size(); ++c) {
								const int32 ci = out.nodes[i].children[c];
								if (ci >= 0 && ci < (int32)out.nodes.Size())
									child[(uint32)ci] = 1;
							}
						out.sceneRoots.Clear();
						for (uint32 i = 0; i < (uint32)out.nodes.Size(); ++i)
							if (!child[i])
								out.sceneRoots.PushBack((int32)i);
					}
				}
				ComputeBounds(out);
				out.debugName = path;
				NkLog::Instance().Infof(
					"[NkFBXLoader] OK '%s' (%s v%u) : %u geometries, %u verts, %u indices, %u sous-meshes, "
					"%u materiaux, %u textures, %u nodes",
					path.CStr(), ascii ? "ascii" : "binaire", version, geoCount, (uint32)out.vertices.Size(),
					(uint32)out.indices.Size(), (uint32)out.subMeshes.Size(), (uint32)out.materials.Size(),
					(uint32)out.images.Size(), (uint32)out.nodes.Size());
				return true;
			}
		} // namespace

		bool LoadFBX(const NkString &path, NkGLTFMeshData &out) {
			NkVector<nk_uint8> buf = NkFile::ReadAllBytes(path.CStr());
			if (buf.Size() < 27) {
				NkLog::Instance().Warnf("[NkFBXLoader] fichier introuvable/trop court : %s", path.CStr());
				return false;
			}
			const uint8 *base = buf.Data();
			const char *magic = "Kaydara FBX Binary";
			bool isBinary = true;
			for (int32 i = 0; magic[i]; ++i) {
				if ((char)base[i] != magic[i]) {
					isBinary = false;
					break;
				}
			}

			NkVector<NkFbxNode> roots;
			uint32 version = 0;

			if (isBinary) {
				version = ReadU32LE(base + 23);
				bool is64 = (version >= 7500);
				NkCur c{base + 27, base + buf.Size(), true};
				while (c.p + (is64 ? 25 : 13) <= c.end && c.ok) {
					const uint8 *save = c.p;
					NkFbxNode n;
					bool isNull = false;
					if (!ParseNode(c, base, is64, n, isNull))
						break;
					if (isNull)
						break;
					if (n.name.Empty() && n.children.Empty() && n.props.Empty())
						break;
					roots.PushBack(static_cast<NkFbxNode &&>(n));
					if (c.p <= save)
						break; // securite anti-boucle
				}
			} else {
				// FBX ASCII : commence par un commentaire ';' ou 'FBXHeaderExtension'.
				ParseAsciiRoots((const char *)base, (const char *)base + buf.Size(), roots);
				// Version : FBXHeaderExtension/FBXVersion (optionnel, pour le log).
				for (uint32 i = 0; i < (uint32)roots.Size(); ++i) {
					const NkFbxNode &r = roots[(NkVector<NkFbxNode>::SizeType)i];
					if (!(r.name == NkString("FBXHeaderExtension")))
						continue;
					const NkFbxNode *fv = r.Find("FBXVersion");
					if (fv && !fv->props.Empty())
						version = (uint32)fv->props[0].scalar;
					break;
				}
			}

			if (roots.Empty()) {
				NkLog::Instance().Warnf("[NkFBXLoader] arbre vide (ni binaire ni ascii valide) : %s", path.CStr());
				return false;
			}
			return FinishFBX(roots, version, !isBinary, out, path);
		}

	} // namespace renderer
} // namespace nkentseu
