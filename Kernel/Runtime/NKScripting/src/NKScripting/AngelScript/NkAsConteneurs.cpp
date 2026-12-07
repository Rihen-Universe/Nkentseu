// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkAsConteneurs : voir NkAsConteneurs.h (06/12/2026, ukblob-langages-5).
//
// LE TABLEAU. array<T> est un type GABARIT par référence. Ses éléments vivent dans un NkVector<uint8> :
//   - un primitif (bool, int8..int64, float, double, une énumération) : sa valeur, à sa taille ;
//   - un handle (Zone@) : le pointeur, compté par le moteur (AddRefScriptObject / ReleaseScriptObject) ;
//   - un objet sans @ (string, Valeur, une classe de script) : un POINTEUR vers l'objet, créé par le moteur
//     (constructeur ou fabrique par défaut), copié par affectation, rendu par ReleaseScriptObject.
// Le tampon ne porte donc que des octets et des pointeurs : il se déplace sans constructeur. Un tableau qui peut
// tenir un objet ramassé (asOBJ_GC) est déclaré au ramasse-miettes, lui énumère ses objets et les rend tous quand
// il casse un cycle (même règle que le module d'extension : le rappel du gabarit décide).
#include "NKScripting/AngelScript/NkAsConteneurs.h"

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKMemory/NkAllocator.h"
#include "NKMemory/NkUtils.h"

#include <angelscript.h>

namespace nkentseu {
	namespace scripting {
		namespace {

			void Lever(const char *message) noexcept {
				asIScriptContext *ctx = asGetActiveContext();
				if (ctx != nullptr) {
					(void)ctx->SetException(message);
				}
			}

			const char *const kHorsBornes = "Index out of range";

			// ── Le tableau ────────────────────────────────────────────────────────────────────────────────────────
			class TableauAs final {
				public:
					explicit TableauAs(asITypeInfo *type) noexcept : mType(type), mIdSousType(type->GetSubTypeId()) {
						mType->AddRef();
						asIScriptEngine *m = mType->GetEngine();
						const bool objet = (mIdSousType & asTYPEID_MASK_OBJECT) != 0;
						mSousType = objet ? m->GetTypeInfoById(mIdSousType) : nullptr;
						mTaille = objet ? static_cast<asUINT>(sizeof(void *)) : static_cast<asUINT>(m->GetSizeOfPrimitiveType(mIdSousType));
						if ((mType->GetFlags() & asOBJ_GC) != 0u) {
							m->NotifyGarbageCollectorOfNewObject(this, mType);
						}
					}

					~TableauAs() noexcept {
						Redimensionner(0u);
						mType->Release();
					}

					TableauAs(const TableauAs &) = delete;
					TableauAs &operator=(const TableauAs &) = delete;

					static TableauAs *Creer(asITypeInfo *type, asUINT n) noexcept {
						TableauAs *t = memory::NkGetDefaultAllocator().New<TableauAs>(type);
						if (t == nullptr) {
							Lever("plus de memoire pour un tableau");
							return nullptr;
						}
						t->Redimensionner(n);
						return t;
					}

					void AddRef() noexcept {
						mGc = false;
						++mRef;
					}
					void Release() noexcept {
						mGc = false;
						if (--mRef == 0) {
							memory::NkGetDefaultAllocator().Delete(this);
						}
					}
					int RefCount() const noexcept {
						return mRef;
					}
					void PoserGc() noexcept {
						mGc = true;
					}
					bool LireGc() const noexcept {
						return mGc;
					}

					asUINT Longueur() const noexcept {
						return mTaille == 0u ? 0u : static_cast<asUINT>(mDonnees.Size() / mTaille);
					}

					/// L'adresse d'un élément telle qu'AngelScript l'attend (T &) : l'objet lui-même pour un objet, la
					/// case pour un primitif ou un handle. Nul (et l'exception levée) hors du tableau.
					void *Element(asUINT i) noexcept {
						if (i >= Longueur()) {
							Lever(kHorsBornes);
							return nullptr;
						}
						return EstObjet() ? *reinterpret_cast<void **>(Case(i)) : static_cast<void *>(Case(i));
					}

					void Redimensionner(asUINT n) noexcept {
						const asUINT avant = Longueur();
						if (n < avant) {
							for (asUINT i = n; i < avant; ++i) {
								Vider(i);
							}
							mDonnees.Resize(static_cast<usize>(n) * mTaille);
							return;
						}
						if (n == avant) {
							return;
						}
						mDonnees.Resize(static_cast<usize>(n) * mTaille);
						(void)memory::NkMemSet(Case(avant), 0, static_cast<usize>(n - avant) * mTaille);
						if (EstObjet()) {
							asIScriptEngine *m = mType->GetEngine();
							for (asUINT i = avant; i < n; ++i) {
								*reinterpret_cast<void **>(Case(i)) = m->CreateScriptObject(mSousType);
							}
						}
					}

					/// Copie la valeur rangée à `valeur` (l'adresse d'un `const T &in`) dans l'élément `i` (qui existe).
					void Poser(asUINT i, const void *valeur) noexcept {
						asIScriptEngine *m = mType->GetEngine();
						if (EstHandle()) {
							void **p = reinterpret_cast<void **>(Case(i));
							void *neuf = valeur != nullptr ? *static_cast<void *const *>(valeur) : nullptr;
							if (neuf != nullptr) {
								m->AddRefScriptObject(neuf, mSousType);
							}
							if (*p != nullptr) {
								m->ReleaseScriptObject(*p, mSousType);
							}
							*p = neuf;
						} else if (EstObjet()) {
							void *o = *reinterpret_cast<void **>(Case(i));
							if (o != nullptr && valeur != nullptr) {
								(void)m->AssignScriptObject(o, const_cast<void *>(valeur), mSousType);
							}
						} else if (valeur != nullptr) {
							(void)memory::NkMemCopy(Case(i), valeur, mTaille);
						}
					}

					void Inserer(asUINT i, const void *valeur) noexcept {
						const asUINT n = Longueur();
						if (i > n) {
							Lever(kHorsBornes);
							return;
						}
						// La valeur peut vivre DANS ce tableau (t.insertLast(t[0])) : un primitif ou un handle est copié
						// avant que le tampon bouge (un objet, lui, ne bouge pas : seul son pointeur se déplace).
						uint8 copie[8] = {};
						const void *source = valeur;
						if (!EstObjet() && valeur != nullptr) {
							(void)memory::NkMemCopy(copie, valeur, mTaille);
							source = copie;
						}
						mDonnees.Resize(static_cast<usize>(n + 1u) * mTaille);
						if (i < n) {
							(void)memory::NkMemMove(Case(i + 1u), Case(i), static_cast<usize>(n - i) * mTaille);
						}
						(void)memory::NkMemSet(Case(i), 0, mTaille);
						if (EstObjet()) {
							*reinterpret_cast<void **>(Case(i)) = mType->GetEngine()->CreateScriptObject(mSousType);
						}
						Poser(i, source);
					}

					void Retirer(asUINT i) noexcept {
						const asUINT n = Longueur();
						if (i >= n) {
							Lever(kHorsBornes);
							return;
						}
						Vider(i);
						if (i + 1u < n) {
							(void)memory::NkMemMove(Case(i), Case(i + 1u), static_cast<usize>(n - i - 1u) * mTaille);
						}
						mDonnees.Resize(static_cast<usize>(n - 1u) * mTaille);
					}

					void Copier(TableauAs &autre) noexcept {
						if (&autre == this) {
							return;
						}
						const asUINT n = autre.Longueur();
						Redimensionner(n);
						for (asUINT i = 0u; i < n; ++i) {
							Poser(i, autre.Element(i));
						}
					}

					/// La liste d'initialisation { a, b, c } : le tampon du moteur, un asUINT (le nombre) puis les
					/// éléments, serrés (comme le module d'extension l'y lit). Handles et objets par référence : les
					/// pointeurs sont REPRIS et le tampon remis à zéro (le moteur n'a plus rien à rendre) ; objets valeur
					/// (string) : rangés dans le tampon, copiés par affectation.
					void Remplir(void *tampon) noexcept {
						if (tampon == nullptr) {
							return;
						}
						asUINT n = 0u;
						(void)memory::NkMemCopy(&n, tampon, sizeof(asUINT));
						uint8 *elements = static_cast<uint8 *>(tampon) + sizeof(asUINT);
						const bool parPointeur = EstHandle() || (EstObjet() && (mSousType->GetFlags() & asOBJ_REF) != 0u);
						if (!EstObjet() || parPointeur) {
							mDonnees.Resize(static_cast<usize>(n) * mTaille);
							(void)memory::NkMemCopy(mDonnees.Data(), elements, static_cast<usize>(n) * mTaille);
							if (parPointeur) {
								(void)memory::NkMemSet(elements, 0, static_cast<usize>(n) * mTaille);
							}
							return;
						}
						Redimensionner(n);
						const asUINT taille = static_cast<asUINT>(mSousType->GetSize());
						for (asUINT i = 0u; i < n; ++i) {
							Poser(i, elements + static_cast<usize>(i) * taille);
						}
					}

					void EnumererReferences(asIScriptEngine *m) noexcept {
						if (!EstObjet() && !EstHandle()) {
							return;
						}
						const asQWORD drapeaux = mSousType != nullptr ? mSousType->GetFlags() : 0u;
						const asUINT n = Longueur();
						for (asUINT i = 0u; i < n; ++i) {
							void *o = *reinterpret_cast<void **>(Case(i));
							if (o == nullptr) {
								continue;
							}
							if ((drapeaux & asOBJ_REF) != 0u) {
								m->GCEnumCallback(o);
							} else if ((drapeaux & asOBJ_VALUE) != 0u && (drapeaux & asOBJ_GC) != 0u) {
								m->ForwardGCEnumReferences(o, mSousType);
							}
						}
					}

					void RendreTout() noexcept {
						Redimensionner(0u);
					}

				private:
					bool EstHandle() const noexcept {
						return (mIdSousType & asTYPEID_OBJHANDLE) != 0;
					}
					bool EstObjet() const noexcept {
						return (mIdSousType & asTYPEID_MASK_OBJECT) != 0 && (mIdSousType & asTYPEID_OBJHANDLE) == 0;
					}
					uint8 *Case(asUINT i) noexcept {
						return mDonnees.Data() + static_cast<usize>(i) * mTaille;
					}
					void Vider(asUINT i) noexcept {
						if ((mIdSousType & asTYPEID_MASK_OBJECT) == 0) {
							return;
						}
						void **p = reinterpret_cast<void **>(Case(i));
						if (*p != nullptr) {
							void *o = *p;
							*p = nullptr;
							mType->GetEngine()->ReleaseScriptObject(o, mSousType);
						}
					}

					asITypeInfo *mType = nullptr;
					asITypeInfo *mSousType = nullptr;
					int mIdSousType = 0;
					asUINT mTaille = 0u;
					NkVector<uint8> mDonnees;
					int mRef = 1;
					bool mGc = false;
			};

			TableauAs *SoiT(asIScriptGeneric *g) noexcept {
				return static_cast<TableauAs *>(g->GetObject());
			}
			asITypeInfo *TypeDuGabarit(asIScriptGeneric *g) noexcept {
				return *static_cast<asITypeInfo **>(g->GetAddressOfArg(0));
			}

			/// Le rappel du gabarit (la règle du module d'extension) : un sous-type objet doit se construire sans
			/// argument ; un tableau de primitifs, ou d'objets qui ne se ramassent pas, ne va pas au ramasse-miettes.
			bool GabaritAccepte(asITypeInfo *ti, bool &sansGc) noexcept {
				const int id = ti->GetSubTypeId();
				if (id == asTYPEID_VOID) {
					return false;
				}
				asIScriptEngine *m = ti->GetEngine();
				if ((id & asTYPEID_MASK_OBJECT) != 0 && (id & asTYPEID_OBJHANDLE) == 0) {
					asITypeInfo *st = m->GetTypeInfoById(id);
					const asQWORD drapeaux = st->GetFlags();
					bool trouve = false;
					if ((drapeaux & asOBJ_VALUE) != 0u && (drapeaux & asOBJ_POD) == 0u) {
						for (asUINT k = 0u; k < st->GetBehaviourCount() && !trouve; ++k) {
							asEBehaviours genre = asBEHAVE_CONSTRUCT;
							asIScriptFunction *f = st->GetBehaviourByIndex(k, &genre);
							trouve = genre == asBEHAVE_CONSTRUCT && f != nullptr && f->GetParamCount() == 0u;
						}
						if (!trouve) {
							m->WriteMessage("array", 0, 0, asMSGTYPE_ERROR, "array<T> : le type T n'a pas de constructeur sans argument");
							return false;
						}
					} else if ((drapeaux & asOBJ_REF) != 0u) {
						for (asUINT k = 0u; k < st->GetFactoryCount() && !trouve; ++k) {
							asIScriptFunction *f = st->GetFactoryByIndex(k);
							trouve = f != nullptr && f->GetParamCount() == 0u;
						}
						if (!trouve) {
							m->WriteMessage("array", 0, 0, asMSGTYPE_ERROR, "array<T> : le type T n'a pas de fabrique sans argument");
							return false;
						}
					}
					if ((drapeaux & asOBJ_GC) == 0u) {
						sansGc = true;
					}
				} else if ((id & asTYPEID_OBJHANDLE) == 0) {
					sansGc = true; // des primitifs ne forment pas de cycle
				} else {
					asITypeInfo *st = m->GetTypeInfoById(id);
					const asQWORD drapeaux = st->GetFlags();
					// Un handle vers une classe de script non finale peut tenir un héritier ramassé : ramassé.
					if ((drapeaux & asOBJ_GC) == 0u &&
						((drapeaux & asOBJ_SCRIPT_OBJECT) == 0u || (drapeaux & asOBJ_NOINHERIT) != 0u)) {
						sansGc = true;
					}
				}
				return true;
			}

			void GabaritRappel(asIScriptGeneric *g) {
				asITypeInfo *ti = TypeDuGabarit(g);
				bool *sansGc = *static_cast<bool **>(g->GetAddressOfArg(1));
				*static_cast<bool *>(g->GetAddressOfReturnLocation()) = GabaritAccepte(ti, *sansGc);
			}
			void TableauFabrique(asIScriptGeneric *g) {
				*static_cast<TableauAs **>(g->GetAddressOfReturnLocation()) = TableauAs::Creer(TypeDuGabarit(g), 0u);
			}
			void TableauFabriqueN(asIScriptGeneric *g) {
				*static_cast<TableauAs **>(g->GetAddressOfReturnLocation()) =
					TableauAs::Creer(TypeDuGabarit(g), static_cast<asUINT>(g->GetArgDWord(1)));
			}
			void TableauFabriqueNValeur(asIScriptGeneric *g) {
				const asUINT n = static_cast<asUINT>(g->GetArgDWord(1));
				TableauAs *t = TableauAs::Creer(TypeDuGabarit(g), n);
				const void *valeur = g->GetArgAddress(2);
				for (asUINT i = 0u; t != nullptr && i < n; ++i) {
					t->Poser(i, valeur);
				}
				*static_cast<TableauAs **>(g->GetAddressOfReturnLocation()) = t;
			}
			void TableauFabriqueListe(asIScriptGeneric *g) {
				TableauAs *t = TableauAs::Creer(TypeDuGabarit(g), 0u);
				if (t != nullptr) {
					t->Remplir(g->GetArgAddress(1));
				}
				*static_cast<TableauAs **>(g->GetAddressOfReturnLocation()) = t;
			}
			void TableauAddRef(asIScriptGeneric *g) {
				SoiT(g)->AddRef();
			}
			void TableauRelease(asIScriptGeneric *g) {
				SoiT(g)->Release();
			}
			void TableauRefCount(asIScriptGeneric *g) {
				g->SetReturnDWord(static_cast<asDWORD>(SoiT(g)->RefCount()));
			}
			void TableauPoserGc(asIScriptGeneric *g) {
				SoiT(g)->PoserGc();
			}
			void TableauLireGc(asIScriptGeneric *g) {
				g->SetReturnByte(SoiT(g)->LireGc() ? 1u : 0u);
			}
			void TableauEnumerer(asIScriptGeneric *g) {
				SoiT(g)->EnumererReferences(*static_cast<asIScriptEngine **>(g->GetAddressOfArg(0)));
			}
			void TableauRendreTout(asIScriptGeneric *g) {
				SoiT(g)->RendreTout();
			}
			void TableauIndice(asIScriptGeneric *g) {
				g->SetReturnAddress(SoiT(g)->Element(static_cast<asUINT>(g->GetArgDWord(0))));
			}
			void TableauAffecter(asIScriptGeneric *g) {
				TableauAs *t = SoiT(g);
				TableauAs *autre = static_cast<TableauAs *>(g->GetArgObject(0));
				if (autre != nullptr) {
					t->Copier(*autre);
				}
				g->SetReturnAddress(t);
			}
			void TableauLongueur(asIScriptGeneric *g) {
				g->SetReturnDWord(static_cast<asDWORD>(SoiT(g)->Longueur()));
			}
			void TableauVide(asIScriptGeneric *g) {
				g->SetReturnByte(SoiT(g)->Longueur() == 0u ? 1u : 0u);
			}
			void TableauRedimensionner(asIScriptGeneric *g) {
				SoiT(g)->Redimensionner(static_cast<asUINT>(g->GetArgDWord(0)));
			}
			void TableauInsererFin(asIScriptGeneric *g) {
				TableauAs *t = SoiT(g);
				t->Inserer(t->Longueur(), g->GetArgAddress(0));
			}
			void TableauInsererA(asIScriptGeneric *g) {
				SoiT(g)->Inserer(static_cast<asUINT>(g->GetArgDWord(0)), g->GetArgAddress(1));
			}
			void TableauRetirerFin(asIScriptGeneric *g) {
				TableauAs *t = SoiT(g);
				if (t->Longueur() == 0u) {
					Lever(kHorsBornes);
					return;
				}
				t->Retirer(t->Longueur() - 1u);
			}
			void TableauRetirerA(asIScriptGeneric *g) {
				SoiT(g)->Retirer(static_cast<asUINT>(g->GetArgDWord(0)));
			}

			// ── Les méthodes de texte (string = NkString) ─────────────────────────────────────────────────────────
			NkString &SoiS(asIScriptGeneric *g) noexcept {
				return *static_cast<NkString *>(g->GetObject());
			}

			void ChaineIndice(asIScriptGeneric *g) {
				NkString &s = SoiS(g);
				const asUINT i = static_cast<asUINT>(g->GetArgDWord(0));
				if (static_cast<usize>(i) >= s.Length()) {
					Lever(kHorsBornes);
					g->SetReturnAddress(nullptr);
					return;
				}
				g->SetReturnAddress(&s[static_cast<NkString::SizeType>(i)]);
			}

			/// substr(début, nombre) : nombre < 0, jusqu'à la fin ; un début au-delà de la fin rend un texte vide.
			void ChaineSousTexte(asIScriptGeneric *g) {
				const NkString &s = SoiS(g);
				const usize debut = static_cast<usize>(g->GetArgDWord(0));
				const int nombre = static_cast<int>(g->GetArgDWord(1));
				NkString r;
				if (debut < s.Length()) {
					const usize reste = s.Length() - debut;
					const usize n = (nombre < 0 || static_cast<usize>(nombre) > reste) ? reste : static_cast<usize>(nombre);
					r = s.SubStr(static_cast<NkString::SizeType>(debut), static_cast<NkString::SizeType>(n));
				}
				g->SetReturnObject(&r);
			}

			/// find / findFirst(texte, début) : la première position à partir de `début`, -1 si absent.
			void ChaineChercher(asIScriptGeneric *g) {
				const NkString &s = SoiS(g);
				const NkString &quoi = *static_cast<const NkString *>(g->GetArgAddress(0));
				const usize debut = static_cast<usize>(g->GetArgDWord(1));
				int r = -1;
				if (debut <= s.Length()) {
					const NkString::SizeType p = s.Find(quoi.CStr(), static_cast<NkString::SizeType>(debut));
					r = p == NkString::npos ? -1 : static_cast<int>(p);
				}
				g->SetReturnDWord(static_cast<asDWORD>(r));
			}

			/// findLast(texte, début = -1) : la dernière position qui commence au plus à `début` (-1 : la fin), -1 si absent.
			void ChaineChercherDernier(asIScriptGeneric *g) {
				const NkString &s = SoiS(g);
				const NkString &quoi = *static_cast<const NkString *>(g->GetArgAddress(0));
				const int debut = static_cast<int>(g->GetArgDWord(1));
				const NkString::SizeType pos = debut < 0 ? NkString::npos : static_cast<NkString::SizeType>(debut);
				const NkString::SizeType p = s.RFind(quoi.CStr(), pos);
				g->SetReturnDWord(static_cast<asDWORD>(p == NkString::npos ? -1 : static_cast<int>(p)));
			}

			void ChaineEstVide(asIScriptGeneric *g) {
				g->SetReturnByte(SoiS(g).Length() == 0u ? 1u : 0u);
			}

			/// opCmp : l'ordre des octets (comme strcmp), puis le plus court d'abord.
			void ChaineComparer(asIScriptGeneric *g) {
				const NkString &a = SoiS(g);
				const NkString &b = *static_cast<const NkString *>(g->GetArgAddress(0));
				const usize n = a.Length() < b.Length() ? a.Length() : b.Length();
				int r = 0;
				for (usize i = 0u; i < n && r == 0; ++i) {
					const uint8 ca = static_cast<uint8>(a.CStr()[i]);
					const uint8 cb = static_cast<uint8>(b.CStr()[i]);
					r = ca < cb ? -1 : (ca > cb ? 1 : 0);
				}
				if (r == 0 && a.Length() != b.Length()) {
					r = a.Length() < b.Length() ? -1 : 1;
				}
				g->SetReturnDWord(static_cast<asDWORD>(r));
			}

		} // namespace

		bool NkAsEnregistrerConteneurs(asIScriptEngine *m) noexcept {
			if (m == nullptr) {
				return false;
			}
			bool ok = true;
			const auto r = [&ok](int code) {
				if (code < 0) {
					ok = false;
				}
			};
			// Le tableau
			r(m->RegisterObjectType("array<class T>", 0, asOBJ_REF | asOBJ_GC | asOBJ_TEMPLATE));
			r(m->RegisterObjectBehaviour("array<T>", asBEHAVE_TEMPLATE_CALLBACK, "bool f(int&in, bool&out)",
										 asFUNCTION(GabaritRappel), asCALL_GENERIC));
			r(m->RegisterObjectBehaviour("array<T>", asBEHAVE_FACTORY, "array<T>@ f(int&in)", asFUNCTION(TableauFabrique),
										 asCALL_GENERIC));
			r(m->RegisterObjectBehaviour("array<T>", asBEHAVE_FACTORY, "array<T>@ f(int&in, uint length) explicit",
										 asFUNCTION(TableauFabriqueN), asCALL_GENERIC));
			r(m->RegisterObjectBehaviour("array<T>", asBEHAVE_FACTORY, "array<T>@ f(int&in, uint length, const T &in value)",
										 asFUNCTION(TableauFabriqueNValeur), asCALL_GENERIC));
			r(m->RegisterObjectBehaviour("array<T>", asBEHAVE_LIST_FACTORY, "array<T>@ f(int&in, int&in) {repeat T}",
										 asFUNCTION(TableauFabriqueListe), asCALL_GENERIC));
			r(m->RegisterObjectBehaviour("array<T>", asBEHAVE_ADDREF, "void f()", asFUNCTION(TableauAddRef), asCALL_GENERIC));
			r(m->RegisterObjectBehaviour("array<T>", asBEHAVE_RELEASE, "void f()", asFUNCTION(TableauRelease), asCALL_GENERIC));
			r(m->RegisterObjectBehaviour("array<T>", asBEHAVE_GETREFCOUNT, "int f()", asFUNCTION(TableauRefCount), asCALL_GENERIC));
			r(m->RegisterObjectBehaviour("array<T>", asBEHAVE_SETGCFLAG, "void f()", asFUNCTION(TableauPoserGc), asCALL_GENERIC));
			r(m->RegisterObjectBehaviour("array<T>", asBEHAVE_GETGCFLAG, "bool f()", asFUNCTION(TableauLireGc), asCALL_GENERIC));
			r(m->RegisterObjectBehaviour("array<T>", asBEHAVE_ENUMREFS, "void f(int&in)", asFUNCTION(TableauEnumerer),
										 asCALL_GENERIC));
			r(m->RegisterObjectBehaviour("array<T>", asBEHAVE_RELEASEREFS, "void f(int&in)", asFUNCTION(TableauRendreTout),
										 asCALL_GENERIC));
			r(m->RegisterObjectMethod("array<T>", "T &opIndex(uint index)", asFUNCTION(TableauIndice), asCALL_GENERIC));
			r(m->RegisterObjectMethod("array<T>", "const T &opIndex(uint index) const", asFUNCTION(TableauIndice), asCALL_GENERIC));
			r(m->RegisterObjectMethod("array<T>", "array<T> &opAssign(const array<T>&in)", asFUNCTION(TableauAffecter),
									  asCALL_GENERIC));
			r(m->RegisterObjectMethod("array<T>", "uint length() const", asFUNCTION(TableauLongueur), asCALL_GENERIC));
			r(m->RegisterObjectMethod("array<T>", "bool isEmpty() const", asFUNCTION(TableauVide), asCALL_GENERIC));
			r(m->RegisterObjectMethod("array<T>", "void resize(uint length)", asFUNCTION(TableauRedimensionner), asCALL_GENERIC));
			r(m->RegisterObjectMethod("array<T>", "void insertLast(const T &in value)", asFUNCTION(TableauInsererFin),
									  asCALL_GENERIC));
			r(m->RegisterObjectMethod("array<T>", "void insertAt(uint index, const T &in value)", asFUNCTION(TableauInsererA),
									  asCALL_GENERIC));
			r(m->RegisterObjectMethod("array<T>", "void removeLast()", asFUNCTION(TableauRetirerFin), asCALL_GENERIC));
			r(m->RegisterObjectMethod("array<T>", "void removeAt(uint index)", asFUNCTION(TableauRetirerA), asCALL_GENERIC));
			r(m->RegisterDefaultArrayType("array<T>"));
			// Les méthodes de texte
			r(m->RegisterObjectMethod("string", "uint8 &opIndex(uint index)", asFUNCTION(ChaineIndice), asCALL_GENERIC));
			r(m->RegisterObjectMethod("string", "const uint8 &opIndex(uint index) const", asFUNCTION(ChaineIndice), asCALL_GENERIC));
			r(m->RegisterObjectMethod("string", "string substr(uint start = 0, int count = -1) const", asFUNCTION(ChaineSousTexte),
									  asCALL_GENERIC));
			r(m->RegisterObjectMethod("string", "int find(const string &in, uint start = 0) const", asFUNCTION(ChaineChercher),
									  asCALL_GENERIC));
			r(m->RegisterObjectMethod("string", "int findFirst(const string &in, uint start = 0) const",
									  asFUNCTION(ChaineChercher), asCALL_GENERIC));
			r(m->RegisterObjectMethod("string", "int findLast(const string &in, int start = -1) const",
									  asFUNCTION(ChaineChercherDernier), asCALL_GENERIC));
			r(m->RegisterObjectMethod("string", "bool isEmpty() const", asFUNCTION(ChaineEstVide), asCALL_GENERIC));
			r(m->RegisterObjectMethod("string", "int opCmp(const string &in) const", asFUNCTION(ChaineComparer), asCALL_GENERIC));
			return ok;
		}

	} // namespace scripting
} // namespace nkentseu
