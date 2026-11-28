// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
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
		namespace pontoidn {
			namespace {

				void Copier(char *dst, usize cap, const char *src) {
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
				constexpr int32 kTypeDefaut = 0, kTypeCpu = 1, kTypeSycl = 2, kTypeCuda = 3, kTypeHip = 4, kTypeMetal = 5;
				constexpr int32 kFormatFloat3 = 3; // OIDN_FORMAT_FLOAT3
				constexpr int32 kErreurAucune = 0; // OIDN_ERROR_NONE

				typedef OidnDevice (*FnNewDevice)(int32 type);
				typedef void (*FnDevice)(OidnDevice d);
				typedef int32 (*FnGetDeviceError)(OidnDevice d, const char **message);
				typedef int32 (*FnGetDeviceInt)(OidnDevice d, const char *nom);
				typedef OidnBuffer (*FnNewBuffer)(OidnDevice d, usize octets);
				typedef void (*FnWriteBuffer)(OidnBuffer b, usize decalage, usize octets, const void *src);
				typedef void (*FnReadBuffer)(OidnBuffer b, usize decalage, usize octets, void *dst);
				typedef void (*FnReleaseBuffer)(OidnBuffer b);
				typedef OidnFilter (*FnNewFilter)(OidnDevice d, const char *type);
				typedef void (*FnSetFilterImage)(OidnFilter f, const char *nom, OidnBuffer b, int32 format, usize largeur, usize hauteur,
												 usize decalage, usize pasPixel, usize pasLigne);
				typedef void (*FnSetFilterBool)(OidnFilter f, const char *nom, bool v);
				typedef void (*FnSetFilterInt)(OidnFilter f, const char *nom, int32 v);
				typedef void (*FnSetFilterFloat)(OidnFilter f, const char *nom, float32 v);
				typedef void (*FnFilter)(OidnFilter f);

				struct Etat {
						bool essaye = false, charge = false;
						char raison[300] = {0};
						char chemin[700] = {0};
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
						int32 typeDemande = -1, typeObtenu = -1, version = 0;
						char remarque[256] = {0};
						OidnBuffer bCoul = nullptr, bAlb = nullptr, bNrm = nullptr, bSort = nullptr;
						usize octets = 0;
						OidnFilter fil = nullptr, filAlb = nullptr, filNrm = nullptr;
						// la cle des filtres
						int32 L = 0, H = 0, cQual = -1;
						bool cAlb = false, cNrm = false, cPre = false, cPropres = false, cHdr = false;
						float32 cEch = -1.f;
				};

				Etat &E() {
					static Etat e;
					return e;
				}

				threading::NkMutex &Verrou() {
					static threading::NkMutex m;
					return m;
				}

				usize Longueur(const char *s) {
					usize n = 0;
					while (s && s[n])
						++n;
					return n;
				}

				bool Egal(const char *a, const char *b) {
					if (!a || !b)
						return false;
					while (*a && *a == *b) {
						++a;
						++b;
					}
					return *a == *b;
				}

				const char *NomType(int32 t) {
					return t == kTypeCpu ? "cpu" : t == kTypeCuda ? "cuda" : t == kTypeSycl ? "sycl" : t == kTypeHip ? "hip"
												   : t == kTypeMetal ? "metal"
																	 : "auto";
				}

				int32 TypeVoulu() {
					const char *p = env::GetEnvVar("NK_OIDN_PERIPH");
					if (!p || !p[0])
						return kTypeCpu;
					return Egal(p, "cuda") ? kTypeCuda : Egal(p, "sycl") ? kTypeSycl : Egal(p, "hip") ? kTypeHip
													   : Egal(p, "metal") ? kTypeMetal
													   : Egal(p, "auto")  ? kTypeDefaut
																		  : kTypeCpu;
				}

				template <typename T> bool Symbole(Etat &e, const char *nom, T &f) {
					f = (T)GetProcAddress(e.module, nom);
					if (!f)
						NkSnprintf(e.raison, sizeof(e.raison), "OIDN : symbole %s absent de %s", nom, e.chemin);
					return f != nullptr;
				}

				bool ChargerSansVerrou(Etat &e) {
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
					const char *dossier = env::GetEnvVar("NK_OIDN_DOSSIER");
					if (dossier && dossier[0])
						NkSnprintf(cand[nc++], sizeof(cand[0]), "%s\\OpenImageDenoise.dll", dossier);
					if (exe[0]) {
						NkSnprintf(cand[nc++], sizeof(cand[0]), "%s\\oidn\\OpenImageDenoise.dll", exe);
						NkSnprintf(cand[nc++], sizeof(cand[0]), "%s\\OpenImageDenoise.dll", exe);
					}
					// LOAD_WITH_ALTERED_SEARCH_PATH : les bibliotheques dont OIDN depend (son coeur, ses peripheriques,
					// tbb12) sont cherchees dans SON dossier
					for (int32 i = 0; i < nc && !e.module; ++i) {
						e.module = LoadLibraryExA(cand[i], nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
						if (e.module)
							Copier(e.chemin, sizeof(e.chemin), cand[i]);
					}
					if (!e.module) {
						NkSnprintf(e.raison, sizeof(e.raison), "OIDN absent : OpenImageDenoise.dll introuvable (NK_OIDN_DOSSIER=%s ; %s\\oidn ; %s)",
								   dossier ? dossier : "-", exe, exe);
						return false;
					}
					const bool ok = Symbole(e, "oidnNewDevice", e.newDevice) && Symbole(e, "oidnCommitDevice", e.commitDevice) &&
									Symbole(e, "oidnReleaseDevice", e.releaseDevice) && Symbole(e, "oidnGetDeviceError", e.getDeviceError) &&
									Symbole(e, "oidnGetDeviceInt", e.getDeviceInt) && Symbole(e, "oidnNewBuffer", e.newBuffer) &&
									Symbole(e, "oidnWriteBuffer", e.writeBuffer) && Symbole(e, "oidnReadBuffer", e.readBuffer) &&
									Symbole(e, "oidnReleaseBuffer", e.releaseBuffer) && Symbole(e, "oidnNewFilter", e.newFilter) &&
									Symbole(e, "oidnSetFilterImage", e.setFilterImage) && Symbole(e, "oidnSetFilterBool", e.setFilterBool) &&
									Symbole(e, "oidnSetFilterInt", e.setFilterInt) && Symbole(e, "oidnSetFilterFloat", e.setFilterFloat) &&
									Symbole(e, "oidnCommitFilter", e.commitFilter) && Symbole(e, "oidnExecuteFilter", e.executeFilter) &&
									Symbole(e, "oidnReleaseFilter", e.releaseFilter);
					// la bibliotheque n'est jamais dechargee (ses fils TBB vivent jusqu'a la fin du processus)
					e.charge = ok;
					return ok;
				}

				// vrai s'il y a une erreur (et la raison dans le bilan)
				bool Erreur(Etat &e, OidnDevice d, const char *etape, NkDenoiseBilan *b) {
					const char *msg = nullptr;
					const int32 c = e.getDeviceError(d, &msg);
					if (c == kErreurAucune)
						return false;
					NkSnprintf(b->raison, sizeof(b->raison), "OIDN %s : erreur %d (%s)", etape, (int)c, msg ? msg : "-");
					return true;
				}

				void LibererFiltres(Etat &e) {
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

				void LibererTampons(Etat &e) {
					LibererFiltres(e); // un filtre tient ses tampons
					OidnBuffer *bs[4] = {&e.bCoul, &e.bAlb, &e.bNrm, &e.bSort};
					for (int32 i = 0; i < 4; ++i) {
						if (*bs[i])
							e.releaseBuffer(*bs[i]);
						*bs[i] = nullptr;
					}
					e.octets = 0;
				}

				void LibererTout(Etat &e) {
					if (!e.charge)
						return;
					LibererTampons(e);
					if (e.dev)
						e.releaseDevice(e.dev);
					e.dev = nullptr;
					e.typeDemande = e.typeObtenu = -1;
					e.version = 0;
				}

				bool Peripherique(Etat &e, NkDenoiseBilan *b) {
					const int32 voulu = TypeVoulu();
					if (e.dev && e.typeDemande == voulu)
						return true;
					LibererTout(e);
					e.remarque[0] = 0;
					OidnDevice d = e.newDevice(voulu);
					const char *msg = nullptr;
					if (d) {
						e.commitDevice(d);
						if (e.getDeviceError(d, &msg) != kErreurAucune) {
							NkSnprintf(e.remarque, sizeof(e.remarque), "peripherique %s refuse (%s)", NomType(voulu), msg ? msg : "-");
							e.releaseDevice(d);
							d = nullptr;
						}
					} else {
						(void)e.getDeviceError(nullptr, &msg);
						NkSnprintf(e.remarque, sizeof(e.remarque), "peripherique %s non cree (%s)", NomType(voulu), msg ? msg : "-");
					}
					// une carte refusee retombe sur le processeur, en le disant (bilan.raison)
					if (!d && voulu != kTypeCpu) {
						d = e.newDevice(kTypeCpu);
						if (d) {
							e.commitDevice(d);
							if (Erreur(e, d, "peripherique cpu", b)) {
								e.releaseDevice(d);
								return false;
							}
							const usize lr = Longueur(e.remarque);
							if (lr + 32 < sizeof(e.remarque))
								NkSnprintf(e.remarque + lr, sizeof(e.remarque) - lr, " : repli sur le processeur");
						}
					}
					if (!d) {
						NkSnprintf(b->raison, sizeof(b->raison), "OIDN : aucun peripherique (%s)", e.remarque);
						return false;
					}
					e.dev = d;
					e.typeDemande = voulu;
					e.typeObtenu = e.getDeviceInt(d, "type");
					e.version = e.getDeviceInt(d, "version");
					return true;
				}

				bool Tampons(Etat &e, usize octets, bool alb, bool nrm, NkDenoiseBilan *b) {
					if (e.octets == octets && e.bCoul && e.bSort && (!alb || e.bAlb) && (!nrm || e.bNrm))
						return true;
					LibererTampons(e);
					e.bCoul = e.newBuffer(e.dev, octets);
					e.bSort = e.newBuffer(e.dev, octets);
					if (alb)
						e.bAlb = e.newBuffer(e.dev, octets);
					if (nrm)
						e.bNrm = e.newBuffer(e.dev, octets);
					if (Erreur(e, e.dev, "tampons", b) || !e.bCoul || !e.bSort || (alb && !e.bAlb) || (nrm && !e.bNrm)) {
						if (!b->raison[0])
							NkSnprintf(b->raison, sizeof(b->raison), "OIDN tampons : allocation refusee (%llu octets)", (unsigned long long)octets);
						LibererTampons(e);
						return false;
					}
					e.octets = octets;
					return true;
				}

				OidnFilter FiltreAux(Etat &e, const char *nom, OidnBuffer buf, usize L, usize H, int32 qualite) {
					OidnFilter f = e.newFilter(e.dev, "RT");
					if (!f)
						return nullptr;
					e.setFilterImage(f, nom, buf, kFormatFloat3, L, H, 0, 0, 0);
					e.setFilterImage(f, "output", buf, kFormatFloat3, L, H, 0, 0, 0);
					if (qualite > 0)
						e.setFilterInt(f, "quality", qualite);
					e.commitFilter(f);
					return f;
				}

				bool Filtres(Etat &e, const NkDenoiseImage &img, bool alb, bool nrm, NkDenoiseBilan *b) {
					const float32 ech = img.echelle > 0.f ? img.echelle : 0.f;
					if (e.fil && e.L == img.largeur && e.H == img.hauteur && e.cAlb == alb && e.cNrm == nrm && e.cPre == img.prefiltrerAux &&
						e.cPropres == img.auxPropres && e.cHdr == img.hdr && e.cQual == img.qualite && e.cEch == ech)
						return true;
					LibererFiltres(e);
					const usize L = (usize)img.largeur, H = (usize)img.hauteur;
					e.fil = e.newFilter(e.dev, "RT");
					if (!e.fil) {
						if (!Erreur(e, e.dev, "filtre RT", b))
							NkSnprintf(b->raison, sizeof(b->raison), "OIDN : filtre RT non cree");
						return false;
					}
					e.setFilterImage(e.fil, "color", e.bCoul, kFormatFloat3, L, H, 0, 0, 0);
					if (alb)
						e.setFilterImage(e.fil, "albedo", e.bAlb, kFormatFloat3, L, H, 0, 0, 0);
					// NK_OIDN_MUTATION=1 : la CONTRE-EPREUVE du banc de parite (la normale liee au tampon de l'albedo : une
					// erreur de branchement que la parite avec l'outil d'Intel doit voir)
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
						e.filAlb = FiltreAux(e, "albedo", e.bAlb, L, H, img.qualite);
					if (nrm && img.prefiltrerAux)
						e.filNrm = FiltreAux(e, "normal", e.bNrm, L, H, img.qualite);
					if (Erreur(e, e.dev, "filtres", b) || (alb && img.prefiltrerAux && !e.filAlb) || (nrm && img.prefiltrerAux && !e.filNrm)) {
						if (!b->raison[0])
							NkSnprintf(b->raison, sizeof(b->raison), "OIDN : filtre des auxiliaires non cree");
						LibererFiltres(e);
						return false;
					}
					e.L = img.largeur;
					e.H = img.hauteur;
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

			bool Charger(const char **raison) {
				threading::NkScopedLock<threading::NkMutex> verrou(Verrou());
				Etat &e = E();
				const bool ok = ChargerSansVerrou(e);
				if (raison)
					*raison = ok ? nullptr : e.raison;
				return ok;
			}

			bool Debruiter(const NkDenoiseImage &img, NkDenoiseBilan *bilan) {
				NkDenoiseBilan local;
				NkDenoiseBilan *b = bilan ? bilan : &local;
				*b = NkDenoiseBilan();
				if (!img.couleur || !img.sortie || img.largeur <= 0 || img.hauteur <= 0) {
					Copier(b->raison, sizeof(b->raison), "OIDN : demande invalide (image ou taille manquante)");
					return false;
				}
				if (img.normale && !img.albedo) {
					Copier(b->raison, sizeof(b->raison), "OIDN : la normale exige l'albedo (regle d'OIDN)");
					return false;
				}
				threading::NkScopedLock<threading::NkMutex> verrou(Verrou());
				Etat &e = E();
				if (!ChargerSansVerrou(e)) {
					Copier(b->raison, sizeof(b->raison), e.raison);
					return false;
				}
				const bool alb = img.albedo != nullptr, nrm = img.normale != nullptr;
				const usize octets = (usize)img.largeur * (usize)img.hauteur * 3u * sizeof(float32);
				const NkElapsedTime t0 = NkChrono::Now();
				if (!Peripherique(e, b) || !Tampons(e, octets, alb, nrm, b) || !Filtres(e, img, alb, nrm, b)) {
					LibererTout(e); // l'appel suivant repart de zero
					return false;
				}
				const NkElapsedTime t1 = NkChrono::Now();
				e.writeBuffer(e.bCoul, 0, octets, img.couleur);
				if (alb)
					e.writeBuffer(e.bAlb, 0, octets, img.albedo);
				if (nrm)
					e.writeBuffer(e.bNrm, 0, octets, img.normale);
				if (e.filAlb)
					e.executeFilter(e.filAlb);
				if (e.filNrm)
					e.executeFilter(e.filNrm);
				e.executeFilter(e.fil);
				if (Erreur(e, e.dev, "execution", b)) {
					LibererTout(e);
					return false;
				}
				e.readBuffer(e.bSort, 0, octets, img.sortie);
				if (Erreur(e, e.dev, "lecture", b)) {
					LibererTout(e);
					return false;
				}
				const NkElapsedTime t2 = NkChrono::Now();
				b->fait = true;
				b->version = e.version;
				Copier(b->peripherique, sizeof(b->peripherique), NomType(e.typeObtenu));
				Copier(b->raison, sizeof(b->raison), e.remarque);
				b->msPreparation = (t1 - t0).ToMilliseconds();
				b->msFiltre = (t2 - t1).ToMilliseconds();
				return true;
			}

			void Liberer() {
				threading::NkScopedLock<threading::NkMutex> verrou(Verrou());
				LibererTout(E());
			}

#else // plateformes sans le pont

			namespace {
				const char *const kNonBranche = "OIDN : pont pas encore branche sur cette plateforme (Windows d'abord, 24/11/2026)";
			}

			bool Charger(const char **raison) {
				if (raison)
					*raison = kNonBranche;
				return false;
			}

			bool Debruiter(const NkDenoiseImage & /*img*/, NkDenoiseBilan *bilan) {
				if (bilan) {
					*bilan = NkDenoiseBilan();
					Copier(bilan->raison, sizeof(bilan->raison), kNonBranche);
				}
				return false;
			}

			void Liberer() {
			}

#endif

		} // namespace pontoidn
	} // namespace renderer
} // namespace nkentseu
