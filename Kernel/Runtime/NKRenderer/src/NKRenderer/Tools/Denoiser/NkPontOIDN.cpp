// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Denoiser/NkPontOIDN.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// Le pont vers Intel Open Image Denoise (voir l'en-tete). Aucune bibliotheque standard : l'API C d'OIDN 2.x est
// redeclaree ici (valeurs relues dans oidn.h 2.5.1) et la bibliotheque chargee a l'execution. Windows d'abord ;
// ailleurs, le pont dit qu'il n'est pas branche (jamais de faux signal).
// Tampons OIDN (oidnNewBuffer + copies) plutot que la memoire de l'appelant : la meme voie vaut pour le processeur
// et pour une carte (CUDA, SYCL, HIP), qui ne lit pas toujours la memoire du systeme.

#include "NKPlatform/NkPlatformDetect.h"
#include "NKRenderer/Tools/Denoiser/NkPontOIDN.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKPlatform/NkEnv.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkScopedLock.h"
#include "NKTime/NkChrono.h"

#if defined(NKENTSEU_PLATFORM_WINDOWS) && !defined(NKENTSEU_PLATFORM_UWP)
#define NK_PONT_OIDN_WINDOWS 1
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace nkentseu {
	namespace renderer {
		namespace oidnbridge {
			namespace {

				void Copy(char *dst, usize cap, const char *src) {
					if (!dst || cap == 0)
						return;
					usize i = 0;
					if (src)
						for (; src[i] && i + 1 < cap; ++i)
							dst[i] = src[i];
					dst[i] = 0;
				}

			} // namespace

#if defined(NK_PONT_OIDN_WINDOWS)
			namespace {

				// ---- L'API C d'OIDN 2.x (oidn.h 2.5.1) ; les enumerations C ont la taille d'un int ----
				typedef void *OidnDevice;
				typedef void *OidnBuffer;
				typedef void *OidnFilter;
				constexpr int32 kDefaultType = 0, kTypeCpu = 1, kTypeSycl = 2, kTypeCuda = 3, kTypeHip = 4,
								kTypeMetal = 5;
				constexpr int32 kFormatFloat3 = 3; // OIDN_FORMAT_FLOAT3
				constexpr int32 kNoError = 0;	   // OIDN_ERROR_NONE

				typedef OidnDevice (*FnNewDevice)(int32 type);
				typedef void (*FnDevice)(OidnDevice d);
				typedef int32 (*FnGetDeviceError)(OidnDevice d, const char **message);
				typedef int32 (*FnGetDeviceInt)(OidnDevice d, const char *name);
				typedef OidnBuffer (*FnNewBuffer)(OidnDevice d, usize bytes);
				typedef void (*FnWriteBuffer)(OidnBuffer b, usize offset, usize bytes, const void *src);
				typedef void (*FnReadBuffer)(OidnBuffer b, usize offset, usize bytes, void *dst);
				typedef void (*FnReleaseBuffer)(OidnBuffer b);
				typedef OidnFilter (*FnNewFilter)(OidnDevice d, const char *type);
				typedef void (*FnSetFilterImage)(OidnFilter f, const char *name, OidnBuffer b, int32 format,
												 usize width, usize height, usize offset, usize pasPixel,
												 usize lineStep);
				typedef void (*FnSetFilterBool)(OidnFilter f, const char *name, bool v);
				typedef void (*FnSetFilterInt)(OidnFilter f, const char *name, int32 v);
				typedef void (*FnSetFilterFloat)(OidnFilter f, const char *name, float32 v);
				typedef void (*FnFilter)(OidnFilter f);

				struct State {
						bool essaye = false, charge = false;
						char reason[300] = {0};
						char path[700] = {0};
						HMODULE module = nullptr;
						FnNewDevice newDevice = nullptr;
						FnDevice commitDevice = nullptr, releaseDevice = nullptr;
						FnGetDeviceError getDeviceError = nullptr;
						FnGetDeviceInt getDeviceInt = nullptr;
						FnNewBuffer newBuffer = nullptr;
						FnWriteBuffer writeBuffer = nullptr;
						FnReadBuffer readBuffer = nullptr;
						FnReleaseBuffer releaseBuffer = nullptr;
						FnNewFilter newFilter = nullptr;
						FnSetFilterImage setFilterImage = nullptr;
						FnSetFilterBool setFilterBool = nullptr;
						FnSetFilterInt setFilterInt = nullptr;
						FnSetFilterFloat setFilterFloat = nullptr;
						FnFilter commitFilter = nullptr, executeFilter = nullptr, releaseFilter = nullptr;
						// ce qui est GARDE d'un appel a l'autre
						OidnDevice dev = nullptr;
						int32 requestedType = -1, obtainedType = -1, version = 0;
						char remarque[256] = {0};
						OidnBuffer bCoul = nullptr, bAlb = nullptr, bNrm = nullptr, bSort = nullptr;
						usize bytes = 0;
						OidnFilter fil = nullptr, filAlb = nullptr, filNrm = nullptr;
						// la cle des filtres
						int32 L = 0, H = 0, cQual = -1;
						bool cAlb = false, cNrm = false, cPre = false, cPropres = false, cHdr = false;
						float32 cEch = -1.f;
				};

				State &E() {
					static State e;
					return e;
				}

				threading::NkMutex &Lock() {
					static threading::NkMutex m;
					return m;
				}

				usize Length(const char *s) {
					usize n = 0;
					while (s && s[n])
						++n;
					return n;
				}

				bool Equal(const char *a, const char *b) {
					if (!a || !b)
						return false;
					while (*a && *a == *b) {
						++a;
						++b;
					}
					return *a == *b;
				}

				const char *TypeName(int32 t) {
					return t == kTypeCpu	 ? "cpu"
						   : t == kTypeCuda	 ? "cuda"
						   : t == kTypeSycl	 ? "sycl"
						   : t == kTypeHip	 ? "hip"
						   : t == kTypeMetal ? "metal"
											 : "auto";
				}

				int32 WantedType() {
					const char *p = env::GetEnvVar("NK_OIDN_PERIPH");
					if (!p || !p[0])
						return kTypeCpu;
					return Equal(p, "cuda")	   ? kTypeCuda
						   : Equal(p, "sycl")  ? kTypeSycl
						   : Equal(p, "hip")   ? kTypeHip
						   : Equal(p, "metal") ? kTypeMetal
						   : Equal(p, "auto")  ? kDefaultType
											   : kTypeCpu;
				}

				template <typename T> bool Symbol(State &e, const char *name, T &f) {
					f = (T)GetProcAddress(e.module, name);
					if (!f)
						NkSnprintf(e.reason, sizeof(e.reason), "OIDN : symbole %s absent de %s", name, e.path);
					return f != nullptr;
				}

				bool LoadUnlocked(State &e) {
					if (e.essaye)
						return e.charge;
					e.essaye = true;
					char exe[600];
					exe[0] = 0;
					const DWORD n = GetModuleFileNameA(nullptr, exe, (DWORD)sizeof(exe));
					if (n == 0 || n >= (DWORD)sizeof(exe))
						exe[0] = 0;
					else {
						int32 k = (int32)n - 1;
						while (k >= 0 && exe[k] != '\\' && exe[k] != '/')
							--k;
						exe[k > 0 ? k : 0] = 0;
					}
					char cand[3][700];
					int32 nc = 0;
					const char *folder = env::GetEnvVar("NK_OIDN_DOSSIER");
					if (folder && folder[0])
						NkSnprintf(cand[nc++], sizeof(cand[0]), "%s\\OpenImageDenoise.dll", folder);
					if (exe[0]) {
						NkSnprintf(cand[nc++], sizeof(cand[0]), "%s\\oidn\\OpenImageDenoise.dll", exe);
						NkSnprintf(cand[nc++], sizeof(cand[0]), "%s\\OpenImageDenoise.dll", exe);
					}
					// LOAD_WITH_ALTERED_SEARCH_PATH : les bibliotheques dont OIDN depend (son coeur, ses peripheriques,
					// tbb12) sont cherchees dans SON dossier
					for (int32 i = 0; i < nc && !e.module; ++i) {
						e.module = LoadLibraryExA(cand[i], nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
						if (e.module)
							Copy(e.path, sizeof(e.path), cand[i]);
					}
					if (!e.module) {
						NkSnprintf(
							e.reason, sizeof(e.reason),
							"OIDN absent : OpenImageDenoise.dll introuvable (NK_OIDN_DOSSIER=%s ; %s\\oidn ; %s)",
							folder ? folder : "-", exe, exe);
						return false;
					}
					const bool ok =
						Symbol(e, "oidnNewDevice", e.newDevice) && Symbol(e, "oidnCommitDevice", e.commitDevice) &&
						Symbol(e, "oidnReleaseDevice", e.releaseDevice) &&
						Symbol(e, "oidnGetDeviceError", e.getDeviceError) &&
						Symbol(e, "oidnGetDeviceInt", e.getDeviceInt) && Symbol(e, "oidnNewBuffer", e.newBuffer) &&
						Symbol(e, "oidnWriteBuffer", e.writeBuffer) && Symbol(e, "oidnReadBuffer", e.readBuffer) &&
						Symbol(e, "oidnReleaseBuffer", e.releaseBuffer) && Symbol(e, "oidnNewFilter", e.newFilter) &&
						Symbol(e, "oidnSetFilterImage", e.setFilterImage) &&
						Symbol(e, "oidnSetFilterBool", e.setFilterBool) &&
						Symbol(e, "oidnSetFilterInt", e.setFilterInt) &&
						Symbol(e, "oidnSetFilterFloat", e.setFilterFloat) &&
						Symbol(e, "oidnCommitFilter", e.commitFilter) &&
						Symbol(e, "oidnExecuteFilter", e.executeFilter) &&
						Symbol(e, "oidnReleaseFilter", e.releaseFilter);
					// la bibliotheque n'est jamais dechargee (ses fils TBB vivent jusqu'a la fin du processus)
					e.charge = ok;
					return ok;
				}

				// vrai s'il y a une erreur (et la raison dans le bilan)
				bool Error(State &e, OidnDevice d, const char *etape, NkDenoiseSummary *b) {
					const char *msg = nullptr;
					const int32 c = e.getDeviceError(d, &msg);
					if (c == kNoError)
						return false;
					NkSnprintf(b->reason, sizeof(b->reason), "OIDN %s : erreur %d (%s)", etape, (int)c,
							   msg ? msg : "-");
					return true;
				}

				void ReleaseFilters(State &e) {
					if (e.fil)
						e.releaseFilter(e.fil);
					if (e.filAlb)
						e.releaseFilter(e.filAlb);
					if (e.filNrm)
						e.releaseFilter(e.filNrm);
					e.fil = e.filAlb = e.filNrm = nullptr;
					e.L = e.H = 0;
					e.cQual = -1;
				}

				void ReleaseBuffers(State &e) {
					ReleaseFilters(e); // un filtre tient ses tampons
					OidnBuffer *bs[4] = {&e.bCoul, &e.bAlb, &e.bNrm, &e.bSort};
					for (int32 i = 0; i < 4; ++i) {
						if (*bs[i])
							e.releaseBuffer(*bs[i]);
						*bs[i] = nullptr;
					}
					e.bytes = 0;
				}

				void ReleaseAll(State &e) {
					if (!e.charge)
						return;
					ReleaseBuffers(e);
					if (e.dev)
						e.releaseDevice(e.dev);
					e.dev = nullptr;
					e.requestedType = e.obtainedType = -1;
					e.version = 0;
				}

				bool Device(State &e, NkDenoiseSummary *b) {
					const int32 wanted = WantedType();
					if (e.dev && e.requestedType == wanted)
						return true;
					ReleaseAll(e);
					e.remarque[0] = 0;
					OidnDevice d = e.newDevice(wanted);
					const char *msg = nullptr;
					if (d) {
						e.commitDevice(d);
						if (e.getDeviceError(d, &msg) != kNoError) {
							NkSnprintf(e.remarque, sizeof(e.remarque), "peripherique %s refuse (%s)", TypeName(wanted),
									   msg ? msg : "-");
							e.releaseDevice(d);
							d = nullptr;
						}
					} else {
						(void)e.getDeviceError(nullptr, &msg);
						NkSnprintf(e.remarque, sizeof(e.remarque), "peripherique %s non cree (%s)", TypeName(wanted),
								   msg ? msg : "-");
					}
					// une carte refusee retombe sur le processeur, en le disant (bilan.raison)
					if (!d && wanted != kTypeCpu) {
						d = e.newDevice(kTypeCpu);
						if (d) {
							e.commitDevice(d);
							if (Error(e, d, "peripherique cpu", b)) {
								e.releaseDevice(d);
								return false;
							}
							const usize lr = Length(e.remarque);
							if (lr + 32 < sizeof(e.remarque))
								NkSnprintf(e.remarque + lr, sizeof(e.remarque) - lr, " : repli sur le processeur");
						}
					}
					if (!d) {
						NkSnprintf(b->reason, sizeof(b->reason), "OIDN : aucun peripherique (%s)", e.remarque);
						return false;
					}
					e.dev = d;
					e.requestedType = wanted;
					e.obtainedType = e.getDeviceInt(d, "type");
					e.version = e.getDeviceInt(d, "version");
					return true;
				}

				bool Tampons(State &e, usize bytes, bool alb, bool nrm, NkDenoiseSummary *b) {
					if (e.bytes == bytes && e.bCoul && e.bSort && (!alb || e.bAlb) && (!nrm || e.bNrm))
						return true;
					ReleaseBuffers(e);
					e.bCoul = e.newBuffer(e.dev, bytes);
					e.bSort = e.newBuffer(e.dev, bytes);
					if (alb)
						e.bAlb = e.newBuffer(e.dev, bytes);
					if (nrm)
						e.bNrm = e.newBuffer(e.dev, bytes);
					if (Error(e, e.dev, "tampons", b) || !e.bCoul || !e.bSort || (alb && !e.bAlb) || (nrm && !e.bNrm)) {
						if (!b->reason[0])
							NkSnprintf(b->reason, sizeof(b->reason), "OIDN tampons : allocation refusee (%llu octets)",
									   (unsigned long long)bytes);
						ReleaseBuffers(e);
						return false;
					}
					e.bytes = bytes;
					return true;
				}

				OidnFilter AuxFilter(State &e, const char *name, OidnBuffer buf, usize L, usize H, int32 qualite) {
					OidnFilter f = e.newFilter(e.dev, "RT");
					if (!f)
						return nullptr;
					e.setFilterImage(f, name, buf, kFormatFloat3, L, H, 0, 0, 0);
					e.setFilterImage(f, "output", buf, kFormatFloat3, L, H, 0, 0, 0);
					if (qualite > 0)
						e.setFilterInt(f, "quality", qualite);
					e.commitFilter(f);
					return f;
				}

				bool Filters(State &e, const NkDenoiseImage &img, bool alb, bool nrm, NkDenoiseSummary *b) {
					const float32 ech = img.scale > 0.f ? img.scale : 0.f;
					if (e.fil && e.L == img.width && e.H == img.height && e.cAlb == alb && e.cNrm == nrm &&
						e.cPre == img.prefiltrerAux && e.cPropres == img.auxPropres && e.cHdr == img.hdr &&
						e.cQual == img.qualite && e.cEch == ech)
						return true;
					ReleaseFilters(e);
					const usize L = (usize)img.width, H = (usize)img.height;
					e.fil = e.newFilter(e.dev, "RT");
					if (!e.fil) {
						if (!Error(e, e.dev, "filtre RT", b))
							NkSnprintf(b->reason, sizeof(b->reason), "OIDN : filtre RT non cree");
						return false;
					}
					e.setFilterImage(e.fil, "color", e.bCoul, kFormatFloat3, L, H, 0, 0, 0);
					if (alb)
						e.setFilterImage(e.fil, "albedo", e.bAlb, kFormatFloat3, L, H, 0, 0, 0);
					// NK_OIDN_MUTATION=1 : la CONTRE-EPREUVE du banc de parite (la normale liee au tampon de l'albedo :
					// une erreur de branchement que la parite avec l'outil d'Intel doit voir)
					const char *mu = env::GetEnvVar("NK_OIDN_MUTATION");
					const bool mutation = mu && mu[0] == '1' && alb;
					if (nrm)
						e.setFilterImage(e.fil, "normal", mutation ? e.bAlb : e.bNrm, kFormatFloat3, L, H, 0, 0, 0);
					e.setFilterImage(e.fil, "output", e.bSort, kFormatFloat3, L, H, 0, 0, 0);
					e.setFilterBool(e.fil, "hdr", img.hdr);
					e.setFilterBool(e.fil, "cleanAux", alb && (img.prefiltrerAux || img.auxPropres));
					if (ech > 0.f)
						e.setFilterFloat(e.fil, "inputScale", ech);
					if (img.qualite > 0)
						e.setFilterInt(e.fil, "quality", img.qualite);
					e.commitFilter(e.fil);
					if (alb && img.prefiltrerAux)
						e.filAlb = AuxFilter(e, "albedo", e.bAlb, L, H, img.qualite);
					if (nrm && img.prefiltrerAux)
						e.filNrm = AuxFilter(e, "normal", e.bNrm, L, H, img.qualite);
					if (Error(e, e.dev, "filtres", b) || (alb && img.prefiltrerAux && !e.filAlb) ||
						(nrm && img.prefiltrerAux && !e.filNrm)) {
						if (!b->reason[0])
							NkSnprintf(b->reason, sizeof(b->reason), "OIDN : filtre des auxiliaires non cree");
						ReleaseFilters(e);
						return false;
					}
					e.L = img.width;
					e.H = img.height;
					e.cAlb = alb;
					e.cNrm = nrm;
					e.cPre = img.prefiltrerAux;
					e.cPropres = img.auxPropres;
					e.cHdr = img.hdr;
					e.cQual = img.qualite;
					e.cEch = ech;
					return true;
				}

			} // namespace

			bool Charger(const char **reason) {
				threading::NkScopedLock<threading::NkMutex> lock(Lock());
				State &e = E();
				const bool ok = LoadUnlocked(e);
				if (reason)
					*reason = ok ? nullptr : e.reason;
				return ok;
			}

			bool Debruiter(const NkDenoiseImage &img, NkDenoiseSummary *summary) {
				NkDenoiseSummary local;
				NkDenoiseSummary *b = summary ? summary : &local;
				*b = NkDenoiseSummary();
				if (!img.color || !img.output || img.width <= 0 || img.height <= 0) {
					Copy(b->reason, sizeof(b->reason), "OIDN : demande invalide (image ou taille manquante)");
					return false;
				}
				if (img.normal && !img.albedo) {
					Copy(b->reason, sizeof(b->reason), "OIDN : la normale exige l'albedo (regle d'OIDN)");
					return false;
				}
				threading::NkScopedLock<threading::NkMutex> lock(Lock());
				State &e = E();
				if (!LoadUnlocked(e)) {
					Copy(b->reason, sizeof(b->reason), e.reason);
					return false;
				}
				const bool alb = img.albedo != nullptr, nrm = img.normal != nullptr;
				const usize bytes = (usize)img.width * (usize)img.height * 3u * sizeof(float32);
				const NkElapsedTime t0 = NkChrono::Now();
				if (!Device(e, b) || !Tampons(e, bytes, alb, nrm, b) || !Filters(e, img, alb, nrm, b)) {
					ReleaseAll(e); // l'appel suivant repart de zero
					return false;
				}
				const NkElapsedTime t1 = NkChrono::Now();
				e.writeBuffer(e.bCoul, 0, bytes, img.color);
				if (alb)
					e.writeBuffer(e.bAlb, 0, bytes, img.albedo);
				if (nrm)
					e.writeBuffer(e.bNrm, 0, bytes, img.normal);
				if (e.filAlb)
					e.executeFilter(e.filAlb);
				if (e.filNrm)
					e.executeFilter(e.filNrm);
				e.executeFilter(e.fil);
				if (Error(e, e.dev, "execution", b)) {
					ReleaseAll(e);
					return false;
				}
				e.readBuffer(e.bSort, 0, bytes, img.output);
				if (Error(e, e.dev, "lecture", b)) {
					ReleaseAll(e);
					return false;
				}
				const NkElapsedTime t2 = NkChrono::Now();
				b->done = true;
				b->version = e.version;
				Copy(b->device, sizeof(b->device), TypeName(e.obtainedType));
				Copy(b->reason, sizeof(b->reason), e.remarque);
				b->msPreparation = (t1 - t0).ToMilliseconds();
				b->msFilter = (t2 - t1).ToMilliseconds();
				return true;
			}

			void Release() {
				threading::NkScopedLock<threading::NkMutex> lock(Lock());
				ReleaseAll(E());
			}

#else // plateformes sans le pont

			namespace {
				const char *const kNonBranche =
					"OIDN : pont pas encore branche sur cette plateforme (Windows d'abord, 24/11/2026)";
			}

			bool Charger(const char **reason) {
				if (reason)
					*reason = kNonBranche;
				return false;
			}

			bool Debruiter(const NkDenoiseImage & /*img*/, NkDenoiseSummary *summary) {
				if (summary) {
					*summary = NkDenoiseSummary();
					Copy(summary->reason, sizeof(summary->reason), kNonBranche);
				}
				return false;
			}

			void Release() {
			}

#endif

		} // namespace oidnbridge
	} // namespace renderer
} // namespace nkentseu
