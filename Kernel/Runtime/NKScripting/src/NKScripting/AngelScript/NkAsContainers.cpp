// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// NkAsConteneurs : voir NkAsContainers.h (06/12/2026).
//
// LE TABLEAU. array<T> est un type GABARIT par référence. Ses éléments vivent dans un NkVector<uint8> :
//   - un primitif (bool, int8..int64, float, double, une énumération) : sa valeur, à sa taille ;
//   - un handle (Zone@) : le pointeur, compté par le moteur (AddRefScriptObject / ReleaseScriptObject) ;
//   - un objet sans @ (string, Valeur, une classe de script) : un POINTEUR vers l'objet, créé par le moteur
//     (constructeur ou fabrique par défaut), copié par affectation, rendu par ReleaseScriptObject.
// Le tampon ne porte donc que des octets et des pointeurs : il se déplace sans constructeur. Un tableau qui peut
// tenir un objet ramassé (asOBJ_GC) est déclaré au ramasse-miettes, lui énumère ses objets et les rend tous quand
// il casse un cycle (même règle que le module d'extension : le rappel du gabarit décide).
#include "NKScripting/AngelScript/NkAsContainers.h"

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKMemory/NkAllocator.h"
#include "NKMemory/NkUtils.h"

#include <angelscript.h>

namespace nkentseu {
	namespace scripting {
		namespace {

			void Raise(const char *message) noexcept {
				asIScriptContext *ctx = asGetActiveContext();
				if (ctx != nullptr) {
					(void)ctx->SetException(message);
				}
			}

			const char *const kOutOfBounds = "Index out of range";

			// ── Le tableau ────────────────────────────────────────────────────────────────────────────────────────
			class NkAsArray final {
				public:
					explicit NkAsArray(asITypeInfo *type) noexcept : mType(type), mSubTypeId(type->GetSubTypeId()) {
						mType->AddRef();
						asIScriptEngine *m = mType->GetEngine();
						const bool object = (mSubTypeId & asTYPEID_MASK_OBJECT) != 0;
						mSubType = object ? m->GetTypeInfoById(mSubTypeId) : nullptr;
						mSize = object ? static_cast<asUINT>(sizeof(void *))
									   : static_cast<asUINT>(m->GetSizeOfPrimitiveType(mSubTypeId));
						if ((mType->GetFlags() & asOBJ_GC) != 0u) {
							m->NotifyGarbageCollectorOfNewObject(this, mType);
						}
					}

					~NkAsArray() noexcept {
						Resize(0u);
						mType->Release();
					}

					NkAsArray(const NkAsArray &) = delete;
					NkAsArray &operator=(const NkAsArray &) = delete;

					static NkAsArray *Create(asITypeInfo *type, asUINT n) noexcept {
						NkAsArray *t = memory::NkGetDefaultAllocator().New<NkAsArray>(type);
						if (t == nullptr) {
							Raise("plus de memoire pour un tableau");
							return nullptr;
						}
						t->Resize(n);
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

					void SetGc() noexcept {
						mGc = true;
					}

					bool ReadGc() const noexcept {
						return mGc;
					}

					asUINT Length() const noexcept {
						return mSize == 0u ? 0u : static_cast<asUINT>(mData.Size() / mSize);
					}

					/// L'adresse d'un élément telle qu'AngelScript l'attend (T &) : l'objet lui-même pour un objet, la
					/// case pour un primitif ou un handle. Nul (et l'exception levée) hors du tableau.
					void *Element(asUINT i) noexcept {
						if (i >= Length()) {
							Raise(kOutOfBounds);
							return nullptr;
						}
						return IsObject() ? *reinterpret_cast<void **>(Slot(i)) : static_cast<void *>(Slot(i));
					}

					void Resize(asUINT n) noexcept {
						const asUINT before = Length();
						if (n < before) {
							for (asUINT i = n; i < before; ++i) {
								Clear(i);
							}
							mData.Resize(static_cast<usize>(n) * mSize);
							return;
						}
						if (n == before) {
							return;
						}
						mData.Resize(static_cast<usize>(n) * mSize);
						(void)memory::NkMemSet(Slot(before), 0, static_cast<usize>(n - before) * mSize);
						if (IsObject()) {
							asIScriptEngine *m = mType->GetEngine();
							for (asUINT i = before; i < n; ++i) {
								*reinterpret_cast<void **>(Slot(i)) = m->CreateScriptObject(mSubType);
							}
						}
					}

					/// Copie la valeur rangée à `valeur` (l'adresse d'un `const T &in`) dans l'élément `i` (qui
					/// existe).
					void Set(asUINT i, const void *value) noexcept {
						asIScriptEngine *m = mType->GetEngine();
						if (IsHandle()) {
							void **p = reinterpret_cast<void **>(Slot(i));
							void *fresh = value != nullptr ? *static_cast<void *const *>(value) : nullptr;
							if (fresh != nullptr) {
								m->AddRefScriptObject(fresh, mSubType);
							}
							if (*p != nullptr) {
								m->ReleaseScriptObject(*p, mSubType);
							}
							*p = fresh;
						} else if (IsObject()) {
							void *o = *reinterpret_cast<void **>(Slot(i));
							if (o != nullptr && value != nullptr) {
								(void)m->AssignScriptObject(o, const_cast<void *>(value), mSubType);
							}
						} else if (value != nullptr) {
							(void)memory::NkMemCopy(Slot(i), value, mSize);
						}
					}

					void Insert(asUINT i, const void *value) noexcept {
						const asUINT n = Length();
						if (i > n) {
							Raise(kOutOfBounds);
							return;
						}
						// La valeur peut vivre DANS ce tableau (t.insertLast(t[0])) : un primitif ou un handle est
						// copié avant que le tampon bouge (un objet, lui, ne bouge pas : seul son pointeur se déplace).
						uint8 copy[8] = {};
						const void *source = value;
						if (!IsObject() && value != nullptr) {
							(void)memory::NkMemCopy(copy, value, mSize);
							source = copy;
						}
						mData.Resize(static_cast<usize>(n + 1u) * mSize);
						if (i < n) {
							(void)memory::NkMemMove(Slot(i + 1u), Slot(i), static_cast<usize>(n - i) * mSize);
						}
						(void)memory::NkMemSet(Slot(i), 0, mSize);
						if (IsObject()) {
							*reinterpret_cast<void **>(Slot(i)) = mType->GetEngine()->CreateScriptObject(mSubType);
						}
						Set(i, source);
					}

					void Remove(asUINT i) noexcept {
						const asUINT n = Length();
						if (i >= n) {
							Raise(kOutOfBounds);
							return;
						}
						Clear(i);
						if (i + 1u < n) {
							(void)memory::NkMemMove(Slot(i), Slot(i + 1u), static_cast<usize>(n - i - 1u) * mSize);
						}
						mData.Resize(static_cast<usize>(n - 1u) * mSize);
					}

					void Copy(NkAsArray &other) noexcept {
						if (&other == this) {
							return;
						}
						const asUINT n = other.Length();
						Resize(n);
						for (asUINT i = 0u; i < n; ++i) {
							Set(i, other.Element(i));
						}
					}

					/// La liste d'initialisation { a, b, c } : le tampon du moteur, un asUINT (le nombre) puis les
					/// éléments, serrés (comme le module d'extension l'y lit). Handles et objets par référence : les
					/// pointeurs sont REPRIS et le tampon remis à zéro (le moteur n'a plus rien à rendre) ; objets
					/// valeur (string) : rangés dans le tampon, copiés par affectation.
					void Fill(void *buffer) noexcept {
						if (buffer == nullptr) {
							return;
						}
						asUINT n = 0u;
						(void)memory::NkMemCopy(&n, buffer, sizeof(asUINT));
						uint8 *elements = static_cast<uint8 *>(buffer) + sizeof(asUINT);
						const bool byPointer = IsHandle() || (IsObject() && (mSubType->GetFlags() & asOBJ_REF) != 0u);
						if (!IsObject() || byPointer) {
							mData.Resize(static_cast<usize>(n) * mSize);
							(void)memory::NkMemCopy(mData.Data(), elements, static_cast<usize>(n) * mSize);
							if (byPointer) {
								(void)memory::NkMemSet(elements, 0, static_cast<usize>(n) * mSize);
							}
							return;
						}
						Resize(n);
						const asUINT size = static_cast<asUINT>(mSubType->GetSize());
						for (asUINT i = 0u; i < n; ++i) {
							Set(i, elements + static_cast<usize>(i) * size);
						}
					}

					void EnumerateReferences(asIScriptEngine *m) noexcept {
						if (!IsObject() && !IsHandle()) {
							return;
						}
						const asQWORD flags = mSubType != nullptr ? mSubType->GetFlags() : 0u;
						const asUINT n = Length();
						for (asUINT i = 0u; i < n; ++i) {
							void *o = *reinterpret_cast<void **>(Slot(i));
							if (o == nullptr) {
								continue;
							}
							if ((flags & asOBJ_REF) != 0u) {
								m->GCEnumCallback(o);
							} else if ((flags & asOBJ_VALUE) != 0u && (flags & asOBJ_GC) != 0u) {
								m->ForwardGCEnumReferences(o, mSubType);
							}
						}
					}

					void ReleaseAll() noexcept {
						Resize(0u);
					}

				private:
					bool IsHandle() const noexcept {
						return (mSubTypeId & asTYPEID_OBJHANDLE) != 0;
					}

					bool IsObject() const noexcept {
						return (mSubTypeId & asTYPEID_MASK_OBJECT) != 0 && (mSubTypeId & asTYPEID_OBJHANDLE) == 0;
					}

					uint8 *Slot(asUINT i) noexcept {
						return mData.Data() + static_cast<usize>(i) * mSize;
					}

					void Clear(asUINT i) noexcept {
						if ((mSubTypeId & asTYPEID_MASK_OBJECT) == 0) {
							return;
						}
						void **p = reinterpret_cast<void **>(Slot(i));
						if (*p != nullptr) {
							void *o = *p;
							*p = nullptr;
							mType->GetEngine()->ReleaseScriptObject(o, mSubType);
						}
					}

					asITypeInfo *mType = nullptr;
					asITypeInfo *mSubType = nullptr;
					int mSubTypeId = 0;
					asUINT mSize = 0u;
					NkVector<uint8> mData;
					int mRef = 1;
					bool mGc = false;
			};

			NkAsArray *SelfT(asIScriptGeneric *g) noexcept {
				return static_cast<NkAsArray *>(g->GetObject());
			}

			asITypeInfo *TemplateType(asIScriptGeneric *g) noexcept {
				return *static_cast<asITypeInfo **>(g->GetAddressOfArg(0));
			}

			/// Le rappel du gabarit (la règle du module d'extension) : un sous-type objet doit se construire sans
			/// argument ; un tableau de primitifs, ou d'objets qui ne se ramassent pas, ne va pas au ramasse-miettes.
			bool TemplateAccepted(asITypeInfo *ti, bool &withoutGc) noexcept {
				const int id = ti->GetSubTypeId();
				if (id == asTYPEID_VOID) {
					return false;
				}
				asIScriptEngine *m = ti->GetEngine();
				if ((id & asTYPEID_MASK_OBJECT) != 0 && (id & asTYPEID_OBJHANDLE) == 0) {
					asITypeInfo *st = m->GetTypeInfoById(id);
					const asQWORD flags = st->GetFlags();
					bool found = false;
					if ((flags & asOBJ_VALUE) != 0u && (flags & asOBJ_POD) == 0u) {
						for (asUINT k = 0u; k < st->GetBehaviourCount() && !found; ++k) {
							asEBehaviours kind = asBEHAVE_CONSTRUCT;
							asIScriptFunction *f = st->GetBehaviourByIndex(k, &kind);
							found = kind == asBEHAVE_CONSTRUCT && f != nullptr && f->GetParamCount() == 0u;
						}
						if (!found) {
							m->WriteMessage("array", 0, 0, asMSGTYPE_ERROR,
											"array<T> : le type T n'a pas de constructeur sans argument");
							return false;
						}
					} else if ((flags & asOBJ_REF) != 0u) {
						for (asUINT k = 0u; k < st->GetFactoryCount() && !found; ++k) {
							asIScriptFunction *f = st->GetFactoryByIndex(k);
							found = f != nullptr && f->GetParamCount() == 0u;
						}
						if (!found) {
							m->WriteMessage("array", 0, 0, asMSGTYPE_ERROR,
											"array<T> : le type T n'a pas de fabrique sans argument");
							return false;
						}
					}
					if ((flags & asOBJ_GC) == 0u) {
						withoutGc = true;
					}
				} else if ((id & asTYPEID_OBJHANDLE) == 0) {
					withoutGc = true; // des primitifs ne forment pas de cycle
				} else {
					asITypeInfo *st = m->GetTypeInfoById(id);
					const asQWORD flags = st->GetFlags();
					// Un handle vers une classe de script non finale peut tenir un héritier ramassé : ramassé.
					if ((flags & asOBJ_GC) == 0u &&
						((flags & asOBJ_SCRIPT_OBJECT) == 0u || (flags & asOBJ_NOINHERIT) != 0u)) {
						withoutGc = true;
					}
				}
				return true;
			}

			void TemplateCallback(asIScriptGeneric *g) {
				asITypeInfo *ti = TemplateType(g);
				bool *withoutGc = *static_cast<bool **>(g->GetAddressOfArg(1));
				*static_cast<bool *>(g->GetAddressOfReturnLocation()) = TemplateAccepted(ti, *withoutGc);
			}

			void ArrayFactory(asIScriptGeneric *g) {
				*static_cast<NkAsArray **>(g->GetAddressOfReturnLocation()) = NkAsArray::Create(TemplateType(g), 0u);
			}

			void ArrayFactoryN(asIScriptGeneric *g) {
				*static_cast<NkAsArray **>(g->GetAddressOfReturnLocation()) =
					NkAsArray::Create(TemplateType(g), static_cast<asUINT>(g->GetArgDWord(1)));
			}

			void ArrayFactoryNValue(asIScriptGeneric *g) {
				const asUINT n = static_cast<asUINT>(g->GetArgDWord(1));
				NkAsArray *t = NkAsArray::Create(TemplateType(g), n);
				const void *value = g->GetArgAddress(2);
				for (asUINT i = 0u; t != nullptr && i < n; ++i) {
					t->Set(i, value);
				}
				*static_cast<NkAsArray **>(g->GetAddressOfReturnLocation()) = t;
			}

			void ArrayFactoryList(asIScriptGeneric *g) {
				NkAsArray *t = NkAsArray::Create(TemplateType(g), 0u);
				if (t != nullptr) {
					t->Fill(g->GetArgAddress(1));
				}
				*static_cast<NkAsArray **>(g->GetAddressOfReturnLocation()) = t;
			}

			void ArrayAddRef(asIScriptGeneric *g) {
				SelfT(g)->AddRef();
			}

			void ArrayRelease(asIScriptGeneric *g) {
				SelfT(g)->Release();
			}

			void ArrayRefCount(asIScriptGeneric *g) {
				g->SetReturnDWord(static_cast<asDWORD>(SelfT(g)->RefCount()));
			}

			void ArraySetGc(asIScriptGeneric *g) {
				SelfT(g)->SetGc();
			}

			void ArrayReadGc(asIScriptGeneric *g) {
				g->SetReturnByte(SelfT(g)->ReadGc() ? 1u : 0u);
			}

			void ArrayEnumerate(asIScriptGeneric *g) {
				SelfT(g)->EnumerateReferences(*static_cast<asIScriptEngine **>(g->GetAddressOfArg(0)));
			}

			void ArrayReleaseAll(asIScriptGeneric *g) {
				SelfT(g)->ReleaseAll();
			}

			void ArrayIndex(asIScriptGeneric *g) {
				g->SetReturnAddress(SelfT(g)->Element(static_cast<asUINT>(g->GetArgDWord(0))));
			}

			void ArrayAssign(asIScriptGeneric *g) {
				NkAsArray *t = SelfT(g);
				NkAsArray *other = static_cast<NkAsArray *>(g->GetArgObject(0));
				if (other != nullptr) {
					t->Copy(*other);
				}
				g->SetReturnAddress(t);
			}

			void ArrayLength(asIScriptGeneric *g) {
				g->SetReturnDWord(static_cast<asDWORD>(SelfT(g)->Length()));
			}

			void ArrayEmpty(asIScriptGeneric *g) {
				g->SetReturnByte(SelfT(g)->Length() == 0u ? 1u : 0u);
			}

			void ArrayResize(asIScriptGeneric *g) {
				SelfT(g)->Resize(static_cast<asUINT>(g->GetArgDWord(0)));
			}

			void ArrayInsertEnd(asIScriptGeneric *g) {
				NkAsArray *t = SelfT(g);
				t->Insert(t->Length(), g->GetArgAddress(0));
			}

			void ArrayInsertA(asIScriptGeneric *g) {
				SelfT(g)->Insert(static_cast<asUINT>(g->GetArgDWord(0)), g->GetArgAddress(1));
			}

			void ArrayRemoveEnd(asIScriptGeneric *g) {
				NkAsArray *t = SelfT(g);
				if (t->Length() == 0u) {
					Raise(kOutOfBounds);
					return;
				}
				t->Remove(t->Length() - 1u);
			}

			void ArrayRemoveA(asIScriptGeneric *g) {
				SelfT(g)->Remove(static_cast<asUINT>(g->GetArgDWord(0)));
			}

			// ── Les méthodes de texte (string = NkString) ─────────────────────────────────────────────────────────
			NkString &SelfS(asIScriptGeneric *g) noexcept {
				return *static_cast<NkString *>(g->GetObject());
			}

			void StringIndex(asIScriptGeneric *g) {
				NkString &s = SelfS(g);
				const asUINT i = static_cast<asUINT>(g->GetArgDWord(0));
				if (static_cast<usize>(i) >= s.Length()) {
					Raise(kOutOfBounds);
					g->SetReturnAddress(nullptr);
					return;
				}
				g->SetReturnAddress(&s[static_cast<NkString::SizeType>(i)]);
			}

			/// substr(début, nombre) : nombre < 0, jusqu'à la fin ; un début au-delà de la fin rend un texte vide.
			void StringSubstring(asIScriptGeneric *g) {
				const NkString &s = SelfS(g);
				const usize start = static_cast<usize>(g->GetArgDWord(0));
				const int count = static_cast<int>(g->GetArgDWord(1));
				NkString r;
				if (start < s.Length()) {
					const usize rest = s.Length() - start;
					const usize n = (count < 0 || static_cast<usize>(count) > rest) ? rest : static_cast<usize>(count);
					r = s.SubStr(static_cast<NkString::SizeType>(start), static_cast<NkString::SizeType>(n));
				}
				g->SetReturnObject(&r);
			}

			/// find / findFirst(texte, début) : la première position à partir de `début`, -1 si absent.
			void StringFind(asIScriptGeneric *g) {
				const NkString &s = SelfS(g);
				const NkString &what = *static_cast<const NkString *>(g->GetArgAddress(0));
				const usize start = static_cast<usize>(g->GetArgDWord(1));
				int r = -1;
				if (start <= s.Length()) {
					const NkString::SizeType p = s.Find(what.CStr(), static_cast<NkString::SizeType>(start));
					r = p == NkString::npos ? -1 : static_cast<int>(p);
				}
				g->SetReturnDWord(static_cast<asDWORD>(r));
			}

			/// findLast(texte, début = -1) : la dernière position qui commence au plus à `début` (-1 : la fin), -1 si
			/// absent.
			void StringFindLast(asIScriptGeneric *g) {
				const NkString &s = SelfS(g);
				const NkString &what = *static_cast<const NkString *>(g->GetArgAddress(0));
				const int start = static_cast<int>(g->GetArgDWord(1));
				const NkString::SizeType pos = start < 0 ? NkString::npos : static_cast<NkString::SizeType>(start);
				const NkString::SizeType p = s.RFind(what.CStr(), pos);
				g->SetReturnDWord(static_cast<asDWORD>(p == NkString::npos ? -1 : static_cast<int>(p)));
			}

			void StringIsEmpty(asIScriptGeneric *g) {
				g->SetReturnByte(SelfS(g).Length() == 0u ? 1u : 0u);
			}

			/// opCmp : l'ordre des octets (comme strcmp), puis le plus court d'abord.
			void StringCompare(asIScriptGeneric *g) {
				const NkString &a = SelfS(g);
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

		bool NkAsRegisterContainers(asIScriptEngine *m) noexcept {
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
										 asFUNCTION(TemplateCallback), asCALL_GENERIC));
			r(m->RegisterObjectBehaviour("array<T>", asBEHAVE_FACTORY, "array<T>@ f(int&in)", asFUNCTION(ArrayFactory),
										 asCALL_GENERIC));
			r(m->RegisterObjectBehaviour("array<T>", asBEHAVE_FACTORY, "array<T>@ f(int&in, uint length) explicit",
										 asFUNCTION(ArrayFactoryN), asCALL_GENERIC));
			r(m->RegisterObjectBehaviour("array<T>", asBEHAVE_FACTORY,
										 "array<T>@ f(int&in, uint length, const T &in value)",
										 asFUNCTION(ArrayFactoryNValue), asCALL_GENERIC));
			r(m->RegisterObjectBehaviour("array<T>", asBEHAVE_LIST_FACTORY, "array<T>@ f(int&in, int&in) {repeat T}",
										 asFUNCTION(ArrayFactoryList), asCALL_GENERIC));
			r(m->RegisterObjectBehaviour("array<T>", asBEHAVE_ADDREF, "void f()", asFUNCTION(ArrayAddRef),
										 asCALL_GENERIC));
			r(m->RegisterObjectBehaviour("array<T>", asBEHAVE_RELEASE, "void f()", asFUNCTION(ArrayRelease),
										 asCALL_GENERIC));
			r(m->RegisterObjectBehaviour("array<T>", asBEHAVE_GETREFCOUNT, "int f()", asFUNCTION(ArrayRefCount),
										 asCALL_GENERIC));
			r(m->RegisterObjectBehaviour("array<T>", asBEHAVE_SETGCFLAG, "void f()", asFUNCTION(ArraySetGc),
										 asCALL_GENERIC));
			r(m->RegisterObjectBehaviour("array<T>", asBEHAVE_GETGCFLAG, "bool f()", asFUNCTION(ArrayReadGc),
										 asCALL_GENERIC));
			r(m->RegisterObjectBehaviour("array<T>", asBEHAVE_ENUMREFS, "void f(int&in)", asFUNCTION(ArrayEnumerate),
										 asCALL_GENERIC));
			r(m->RegisterObjectBehaviour("array<T>", asBEHAVE_RELEASEREFS, "void f(int&in)",
										 asFUNCTION(ArrayReleaseAll), asCALL_GENERIC));
			r(m->RegisterObjectMethod("array<T>", "T &opIndex(uint index)", asFUNCTION(ArrayIndex), asCALL_GENERIC));
			r(m->RegisterObjectMethod("array<T>", "const T &opIndex(uint index) const", asFUNCTION(ArrayIndex),
									  asCALL_GENERIC));
			r(m->RegisterObjectMethod("array<T>", "array<T> &opAssign(const array<T>&in)", asFUNCTION(ArrayAssign),
									  asCALL_GENERIC));
			r(m->RegisterObjectMethod("array<T>", "uint length() const", asFUNCTION(ArrayLength), asCALL_GENERIC));
			r(m->RegisterObjectMethod("array<T>", "bool isEmpty() const", asFUNCTION(ArrayEmpty), asCALL_GENERIC));
			r(m->RegisterObjectMethod("array<T>", "void resize(uint length)", asFUNCTION(ArrayResize), asCALL_GENERIC));
			r(m->RegisterObjectMethod("array<T>", "void insertLast(const T &in value)", asFUNCTION(ArrayInsertEnd),
									  asCALL_GENERIC));
			r(m->RegisterObjectMethod("array<T>", "void insertAt(uint index, const T &in value)",
									  asFUNCTION(ArrayInsertA), asCALL_GENERIC));
			r(m->RegisterObjectMethod("array<T>", "void removeLast()", asFUNCTION(ArrayRemoveEnd), asCALL_GENERIC));
			r(m->RegisterObjectMethod("array<T>", "void removeAt(uint index)", asFUNCTION(ArrayRemoveA),
									  asCALL_GENERIC));
			r(m->RegisterDefaultArrayType("array<T>"));
			// Les méthodes de texte
			r(m->RegisterObjectMethod("string", "uint8 &opIndex(uint index)", asFUNCTION(StringIndex), asCALL_GENERIC));
			r(m->RegisterObjectMethod("string", "const uint8 &opIndex(uint index) const", asFUNCTION(StringIndex),
									  asCALL_GENERIC));
			r(m->RegisterObjectMethod("string", "string substr(uint start = 0, int count = -1) const",
									  asFUNCTION(StringSubstring), asCALL_GENERIC));
			r(m->RegisterObjectMethod("string", "int find(const string &in, uint start = 0) const",
									  asFUNCTION(StringFind), asCALL_GENERIC));
			r(m->RegisterObjectMethod("string", "int findFirst(const string &in, uint start = 0) const",
									  asFUNCTION(StringFind), asCALL_GENERIC));
			r(m->RegisterObjectMethod("string", "int findLast(const string &in, int start = -1) const",
									  asFUNCTION(StringFindLast), asCALL_GENERIC));
			r(m->RegisterObjectMethod("string", "bool isEmpty() const", asFUNCTION(StringIsEmpty), asCALL_GENERIC));
			r(m->RegisterObjectMethod("string", "int opCmp(const string &in) const", asFUNCTION(StringCompare),
									  asCALL_GENERIC));
			return ok;
		}

	} // namespace scripting
} // namespace nkentseu
