// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkFunction.h
// =============================================================================
// Description :
//   Le conteneur polymorphe d'objets appelables.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

/**
 * @file NkFunction.h
 * @description Conteneur polymorphe pour objets appelables — sans STL.
 *              Syntaxe identique à std::function : NkFunction<void(int, float)>.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @date 2025-06-10 / v2.0.0 2026-03-14
 * @license Propriétaire, tous droits réservés (TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech)
 *
 * ── Syntaxe d'utilisation ───────────────────────────────────────────────────
 *
 *   // Fonction libre / lambda / foncteur
 *   NkFunction<void()>          fn  = []() { puts("hello"); };
 *   NkFunction<int(int, float)> fn2 = &MyFreeFunction;
 *
 *   // Méthode membre non-const
 *   NkFunction<void(int)> fn3(&obj, &MyClass::Method);
 *
 *   // Méthode membre const
 *   NkFunction<int()> fn4(&obj, &MyClass::GetValue);
 *
 *   // Test de validité
 *   if (fn)           { fn(); }
 *   if (fn != nullptr){ fn(); }
 *   fn = nullptr;               // reset
 *
 *   // Copie / déplacement
 *   NkFunction<void()> fn5 = fn;           // copie
 *   NkFunction<void()> fn6 = NkMove(fn);   // move
 *   fn5 = fn6;                             // copy-assign (lvalue non-const: OK)
 *
 * ── Ce qui diffère de std::function ────────────────────────────────────────
 *
 *   + Binding multiple via BindMethod(obj, &Class::Method, index)
 *   + fn(index, args...) pour invoquer la méthode à l'index donné
 *   + Allocateur personnalisable (pas de small-buffer optimization intégrée)
 *   - Pas de target() / target_type() (pas de RTTI)
 *   - Pas de bad_function_call : appel sur vide retourne R() silencieusement
 *     (comportement préférable dans un moteur de jeu sans exceptions)
 *
 * ── Changements v2.0.0 ──────────────────────────────────────────────────────
 *
 *   - Syntaxe spécialisation partielle : NkFunction<R(Args...)>
 *     au lieu de l'ancienne NkFunction<R, Args...>.
 *   - Correctif operator=(F&&) : enable_if utilise NkDecay_t<F> pour exclure
 *     NkFunction lui-même quelle que soit la catégorie de valeur.
 *   - Ajout de operator=(NkFunction&) non-const pour capturer les lvalue.
 *   - Ajout de operator=(nullptr_t) et constructeur(nullptr_t) pour reset propre.
 *   - Ajout de operator==(nullptr_t) / operator!=(nullptr_t).
 *   - Ajout de NkSwap(NkFunction&, NkFunction&) non-membre (ADL).
 */
#pragma once

#ifndef NK_CONTAINERS_FUNCTIONAL_NKFUNCTION_H
#define NK_CONTAINERS_FUNCTIONAL_NKFUNCTION_H

#include "NKCore/NkTypes.h"
#include "NKCore/NkTraits.h"
#include "NKContainers/Heterogeneous/NkPair.h"
#include "NKMemory/NkAllocator.h"
// Le placement new (« new (mem) CallableImpl(...) » plus bas) : comme les autres conteneurs, NkFunction le reçoit
// de NkCompat.h. Sans cette inclusion (avant le 25/12/2026), l'en-tête ne se compilait que si une autre inclusion
// l'avait déjà apporté : NkBind.h seul échouait (« no matching 'operator new' ... include <new> »).
#include "NKContainers/NkCompat.h"

namespace nkentseu {

	// =========================================================================
	// nullptr_t sans <cstddef>
	// Tous les compilateurs C++11+ définissent nullptr_t comme builtin,
	// mais l'alias ci-dessous garantit l'accès sans dépendre de cstddef.
	// =========================================================================

	using NkNullptrT = decltype(nullptr); ///< Type de nullptr, sans dépendre de <cstddef>

	namespace detail {

		/// Résout l'allocateur : retourne le défaut si nul ou mal aligné.
		inline memory::NkAllocator *NkResolveFunctionAllocator(memory::NkAllocator *allocator) noexcept {
			memory::NkAllocator *fallback = &memory::NkGetDefaultAllocator();
			if (!allocator) {
				return fallback;
			}
			const usize addr = reinterpret_cast<usize>(allocator);
			const usize alignMask = static_cast<usize>(alignof(void *)) - 1u;
			if ((addr & alignMask) != 0u) {
				return fallback;
			}
			return allocator;
		}

	} // namespace detail

	// =========================================================================
	// Déclaration primaire — jamais instanciée directement.
	// Force l'utilisation de la syntaxe NkFunction<R(Args...)>.
	// =========================================================================

	/** @brief Déclaration primaire, jamais définie : seule la forme NkFunction<R(Args...)> existe */
	template <typename Signature> class NkFunction; // Intentionnellement non définie — voir spécialisation

	// =========================================================================
	// NkFunction<R(Args...)>
	//
	// Spécialisation partielle sur une signature de fonction.
	// Permet la syntaxe:
	//   NkFunction<void(int, float)> fn = [](int, float) {};
	// =========================================================================

	template <typename R, typename... Args> class NkFunction<R(Args...)> {
		private:
			// ── Interface interne pour l'effacement de type ────────────────────────

			struct CallableBase {
					virtual ~CallableBase() = default;

					/**
					 * @fn Invoke
					 * @brief Invocation standard
					 * @param args Les arguments de l'appel, transmis à l'appelable.
					 * @return Ce que rend l'appelable.
					 */
					virtual R Invoke(Args... args) = 0;

					/**
					 * @fn InvokeWithIndex
					 * @brief Invocation indexée — pour le binding multiple
					 * @param index L'indice de liaison (ignoré par les appelables de ce fichier).
					 * @param args Les arguments de l'appel, transmis à l'appelable.
					 * @return Ce que rend l'appelable.
					 */
					virtual R InvokeWithIndex(usize index, Args... args) = 0;

					/**
					 * @fn Clone
					 * @brief Clonage dans un allocateur donné
					 * @param allocator L'allocateur où placer la copie.
					 * @return Une copie de l'appelable, allouée dans allocator ; l'appelant la possède (à rendre par
					 * Destroy()).
					 */
					virtual CallableBase *Clone(memory::NkAllocator *allocator) const = 0;

					/**
					 * @fn Destroy
					 * @brief Destruction + désallocation
					 * @param allocator L'allocateur qui a alloué cet appelable (celui passé à Clone() ou à la
					 * création).
					 */
					virtual void Destroy(memory::NkAllocator *allocator) = 0;
			};

			// ── Callable générique (lambda, foncteur, pointeur de fonction) ────────

			template <typename T> struct CallableImpl : CallableBase {
					T callable;

					explicit CallableImpl(const T &c) noexcept(traits::NkIsTriviallyCopyable_v<T>) : callable(c) {
					}

					explicit CallableImpl(T &&c) noexcept(traits::NkIsTriviallyMoveConstructible_v<T>)
						: callable(traits::NkMove(c)) {
					}

					R Invoke(Args... args) override {
						return callable(traits::NkForward<Args>(args)...);
					}

					R InvokeWithIndex(usize, Args... args) override {
						return Invoke(traits::NkForward<Args>(args)...);
					}

					CallableBase *Clone(memory::NkAllocator *allocator) const override {
						memory::NkAllocator *alloc = detail::NkResolveFunctionAllocator(allocator);
						void *mem = alloc->Allocate(sizeof(CallableImpl), alignof(CallableImpl));
						if (!mem) {
							return nullptr;
						}
						return new (mem) CallableImpl(callable);
					}

					void Destroy(memory::NkAllocator *allocator) override {
						memory::NkAllocator *alloc = detail::NkResolveFunctionAllocator(allocator);
						this->~CallableImpl();
						alloc->Deallocate(this, sizeof(CallableImpl));
					}

			}; // struct CallableImpl

			// ── Méthode membre non-const ───────────────────────────────────────────

			template <typename T> struct MethodCallableImpl : CallableBase {
					T *object;
					R (T::*method)(Args...);

					MethodCallableImpl(T *obj, R (T::*meth)(Args...)) : object(obj), method(meth) {
					}

					R Invoke(Args... args) override {
						if (!object) {
							return DefaultReturn();
						}
						return (object->*method)(traits::NkForward<Args>(args)...);
					}

					R InvokeWithIndex(usize, Args... args) override {
						return Invoke(traits::NkForward<Args>(args)...);
					}

					CallableBase *Clone(memory::NkAllocator *allocator) const override {
						memory::NkAllocator *alloc = detail::NkResolveFunctionAllocator(allocator);
						void *mem = alloc->Allocate(sizeof(MethodCallableImpl), alignof(MethodCallableImpl));
						if (!mem) {
							return nullptr;
						}
						return new (mem) MethodCallableImpl(object, method);
					}

					void Destroy(memory::NkAllocator *allocator) override {
						memory::NkAllocator *alloc = detail::NkResolveFunctionAllocator(allocator);
						this->~MethodCallableImpl();
						alloc->Deallocate(this, sizeof(MethodCallableImpl));
					}

				private:
					static R DefaultReturn() {
						if constexpr (traits::NkIsVoid_v<R>) {
							return;
						} else {
							return R{};
						}
					}

			}; // struct MethodCallableImpl

			// ── Méthode membre const ───────────────────────────────────────────────

			template <typename T> struct MethodCallableConstImpl : CallableBase {
					T *object;
					R (T::*method)(Args...) const;

					MethodCallableConstImpl(T *obj, R (T::*meth)(Args...) const) : object(obj), method(meth) {
					}

					R Invoke(Args... args) override {
						if (!object) {
							return DefaultReturn();
						}
						return (object->*method)(traits::NkForward<Args>(args)...);
					}

					R InvokeWithIndex(usize, Args... args) override {
						return Invoke(traits::NkForward<Args>(args)...);
					}

					CallableBase *Clone(memory::NkAllocator *allocator) const override {
						memory::NkAllocator *alloc = detail::NkResolveFunctionAllocator(allocator);
						void *mem = alloc->Allocate(sizeof(MethodCallableConstImpl), alignof(MethodCallableConstImpl));
						if (!mem) {
							return nullptr;
						}
						return new (mem) MethodCallableConstImpl(object, method);
					}

					void Destroy(memory::NkAllocator *allocator) override {
						memory::NkAllocator *alloc = detail::NkResolveFunctionAllocator(allocator);
						this->~MethodCallableConstImpl();
						alloc->Deallocate(this, sizeof(MethodCallableConstImpl));
					}

				private:
					static R DefaultReturn() {
						if constexpr (traits::NkIsVoid_v<R>) {
							return;
						} else {
							return R{};
						}
					}

			}; // struct MethodCallableConstImpl

			// ── Binding multiple (plusieurs méthodes indexées sur le même objet) ───

			template <typename T> struct MultiMethodCallableImpl : CallableBase {
					/**
					 * @struct MethodEntry
					 * @brief Une méthode rangée à son index : non const (method) ou const (constMethod), selon
					 * isConst
					 */
					struct MethodEntry {
							R (T::*method)(Args...);
							R (T::*constMethod)(Args...) const;
							bool isConst;
					};

					T *object;
					MethodEntry *methods;
					usize methodCount;
					memory::NkAllocator *alloc;

					MultiMethodCallableImpl(T *obj, memory::NkAllocator *a)
						: object(obj), methods(nullptr), methodCount(0), alloc(detail::NkResolveFunctionAllocator(a)) {
					}

					/**
					 * @fn AddMethod
					 * @brief Range la méthode non const @p meth à @p index ; le tableau grandit au besoin, une méthode
					 * nulle est ignorée
					 * @param meth Méthode membre non const
					 * @param index Position dans le tableau
					 */
					void AddMethod(R (T::*meth)(Args...), usize index) {
						if (!meth) {
							return;
						}
						ResizeMethods(index + 1);
						methods[index] = {meth, nullptr, false};
					}

					/**
					 * @fn AddConstMethod
					 * @brief Range la méthode const @p meth à @p index ; le tableau grandit au besoin, une méthode
					 * nulle est ignorée
					 * @param meth Méthode membre const
					 * @param index Position dans le tableau
					 */
					void AddConstMethod(R (T::*meth)(Args...) const, usize index) {
						if (!meth) {
							return;
						}
						ResizeMethods(index + 1);
						methods[index] = {nullptr, meth, true};
					}

					/**
					 * @fn ResizeMethods
					 * @brief Agrandit le tableau à @p newSize entrées (nouvelles entrées vides) ; ne réduit jamais, et
					 * ne change rien si l'allocation échoue
					 * @param newSize Nombre d'entrées voulu
					 */
					void ResizeMethods(usize newSize) {
						if (newSize <= methodCount) {
							return;
						}
						MethodEntry *newM = static_cast<MethodEntry *>(
							alloc->Allocate(newSize * sizeof(MethodEntry), alignof(MethodEntry)));
						if (!newM) {
							return;
						}
						for (usize i = 0; i < methodCount; ++i) {
							newM[i] = methods[i];
						}
						for (usize i = methodCount; i < newSize; ++i) {
							newM[i] = {nullptr, nullptr, false};
						}
						if (methods) {
							alloc->Deallocate(methods, methodCount * sizeof(MethodEntry));
						}
						methods = newM;
						methodCount = newSize;
					}

					R Invoke(Args... args) override {
						return InvokeWithIndex(0, traits::NkForward<Args>(args)...);
					}

					R InvokeWithIndex(usize index, Args... args) override {
						if (!object || index >= methodCount ||
							(!methods[index].method && !methods[index].constMethod)) {
							if constexpr (traits::NkIsVoid_v<R>) {
								return;
							} else {
								return R{};
							}
						}
						if (methods[index].isConst) {
							return (object->*methods[index].constMethod)(traits::NkForward<Args>(args)...);
						} else {
							return (object->*methods[index].method)(traits::NkForward<Args>(args)...);
						}
					}

					CallableBase *Clone(memory::NkAllocator *allocator) const override {
						memory::NkAllocator *a = detail::NkResolveFunctionAllocator(allocator);
						void *mem = a->Allocate(sizeof(MultiMethodCallableImpl), alignof(MultiMethodCallableImpl));
						if (!mem) {
							return nullptr;
						}
						auto *clone = new (mem) MultiMethodCallableImpl(object, a);
						clone->ResizeMethods(methodCount);
						for (usize i = 0; i < methodCount; ++i) {
							clone->methods[i] = methods[i];
						}
						return clone;
					}

					void Destroy(memory::NkAllocator *allocator) override {
						memory::NkAllocator *a = detail::NkResolveFunctionAllocator(allocator);
						if (methods) {
							a->Deallocate(methods, methodCount * sizeof(MethodEntry));
						}
						this->~MultiMethodCallableImpl();
						a->Deallocate(this, sizeof(MultiMethodCallableImpl));
					}

			}; // struct MultiMethodCallableImpl

		public:
			// ── Type membre ────────────────────────────────────────────────────────

			using ResultType = R;

			// ── Constructeurs ──────────────────────────────────────────────────────

			/// Constructeur par défaut — crée une fonction vide
			explicit NkFunction(memory::NkAllocator *allocator = &memory::NkGetDefaultAllocator()) noexcept
				: mCallable(nullptr), mAllocator(detail::NkResolveFunctionAllocator(allocator)) {
			}

			/// Constructeur depuis nullptr — identique au défaut, syntaxe STL-like
			NkFunction(NkNullptrT, memory::NkAllocator *allocator = &memory::NkGetDefaultAllocator()) noexcept
				: mCallable(nullptr), mAllocator(detail::NkResolveFunctionAllocator(allocator)) {
			}

			/**
			 * Constructeur depuis un callable quelconque (lambda, foncteur, fn libre).
			 *
			 * enable_if: NkDecay_t<F> != NkFunction<R(Args...)>
			 *   NkDecay_t élimine ref + const + volatile avant la comparaison.
			 *   → Invisible pour NkFunction&, const NkFunction&, NkFunction&&.
			 *   → Les copy/move constructors ci-dessous prennent le relais dans ces cas.
			 */
			template <typename F,
					  typename = traits::NkEnableIf_t<!traits::NkIsSame_v<traits::NkDecay_t<F>, NkFunction>>>
			NkFunction(F &&f, memory::NkAllocator *allocator = &memory::NkGetDefaultAllocator())
				: mCallable(nullptr), mAllocator(detail::NkResolveFunctionAllocator(allocator)) {
				using NkCallableType = traits::NkRemoveReference_t<F>;
				void *mem =
					mAllocator->Allocate(sizeof(CallableImpl<NkCallableType>), alignof(CallableImpl<NkCallableType>));
				if (!mem) {
#ifdef NKENTSEU_LOG_ENABLED
					NKENTSEU_LOG_ERROR("NkFunction: allocation failed.");
#endif
					return;
				}
				mCallable = new (mem) CallableImpl<NkCallableType>(traits::NkForward<F>(f));
			}

			/// Constructeur depuis une méthode membre non-const
			template <typename T>
			NkFunction(T *obj, R (T::*meth)(Args...), memory::NkAllocator *allocator = &memory::NkGetDefaultAllocator())
				: mCallable(nullptr), mAllocator(detail::NkResolveFunctionAllocator(allocator)) {
				if (!obj || !meth) {
					return;
				}
				void *mem = mAllocator->Allocate(sizeof(MethodCallableImpl<T>), alignof(MethodCallableImpl<T>));
				if (!mem) {
					return;
				}
				mCallable = new (mem) MethodCallableImpl<T>(obj, meth);
			}

			/// Constructeur depuis une méthode membre const
			template <typename T>
			NkFunction(T *obj, R (T::*meth)(Args...) const,
					   memory::NkAllocator *allocator = &memory::NkGetDefaultAllocator())
				: mCallable(nullptr), mAllocator(detail::NkResolveFunctionAllocator(allocator)) {
				if (!obj || !meth) {
					return;
				}
				void *mem =
					mAllocator->Allocate(sizeof(MethodCallableConstImpl<T>), alignof(MethodCallableConstImpl<T>));
				if (!mem) {
					return;
				}
				mCallable = new (mem) MethodCallableConstImpl<T>(obj, meth);
			}

			/// Constructeur pour binding multiple
			template <typename T>
			NkFunction(T *obj, memory::NkAllocator *allocator = &memory::NkGetDefaultAllocator())
				: mCallable(nullptr), mAllocator(detail::NkResolveFunctionAllocator(allocator)) {
				if (!obj) {
					return;
				}
				void *mem =
					mAllocator->Allocate(sizeof(MultiMethodCallableImpl<T>), alignof(MultiMethodCallableImpl<T>));
				if (!mem) {
					return;
				}
				mCallable = new (mem) MultiMethodCallableImpl<T>(obj, mAllocator);
			}

			// ── Rule of Five ──────────────────────────────────────────────────────

			/// Copy constructor — clone le callable interne
			NkFunction(const NkFunction &other) noexcept
				: mCallable(nullptr), mAllocator(detail::NkResolveFunctionAllocator(other.mAllocator)) {
				if (other.mCallable) {
					mCallable = other.mCallable->Clone(mAllocator);
				}
			}

			/// Move constructor — vole le callable, aucune allocation
			NkFunction(NkFunction &&other) noexcept
				: mCallable(other.mCallable), mAllocator(detail::NkResolveFunctionAllocator(other.mAllocator)) {
				other.mCallable = nullptr;
			}

			/// Destructeur
			~NkFunction() noexcept {
				Clear();
			}

			// ── Affectation ────────────────────────────────────────────────────────

			/// Réinitialisation via nullptr — syntaxe STL-like
			NkFunction &operator=(NkNullptrT) noexcept {
				Clear();
				return *this;
			}

			/// Copy-assign (const lvalue)
			NkFunction &operator=(const NkFunction &other) noexcept {
				if (this != &other) {
					NkFunction temp(other);
					Swap(temp);
				}
				return *this;
			}

			/**
			 * Copy-assign (lvalue non-const).
			 *
			 * Sans cette surcharge, `fn1 = fn2` sélectionne l'operator= template
			 * (meilleure surcharge pour une lvalue non-const que const NkFunction&).
			 * Ce template tente alors NkFunction(fn2, alloc) dont le ctor callable
			 * est désactivé par enable_if → erreur de compilation.
			 *
			 * Cette surcharge intercepte exactement NkFunction& et délègue au
			 * copy-assign const, qui lui est correct.
			 */
			NkFunction &operator=(NkFunction &other) noexcept {
				return operator=(static_cast<const NkFunction &>(other));
			}

			/// Move-assign (rvalue)
			NkFunction &operator=(NkFunction &&other) noexcept {
				if (this != &other) {
					Clear();
					mCallable = other.mCallable;
					mAllocator = detail::NkResolveFunctionAllocator(other.mAllocator);
					other.mCallable = nullptr;
				}
				return *this;
			}

			/**
			 * Affectation depuis un callable quelconque.
			 *
			 * enable_if avec NkDecay_t<F>:
			 *   NkDecay_t élimine ref + const + volatile avant la comparaison.
			 *   → Ce template est INVISIBLE pour NkFunction, NkFunction&,
			 *     const NkFunction&, NkFunction&&.
			 *   Les surcharges dédiées ci-dessus prennent le relais.
			 *
			 * Implémentation: copy-and-swap → exception-safe.
			 */
			template <typename F,
					  typename = traits::NkEnableIf_t<!traits::NkIsSame_v<traits::NkDecay_t<F>, NkFunction>>>
			NkFunction &operator=(F &&f) {
				NkFunction temp(traits::NkForward<F>(f), mAllocator);
				Swap(temp);
				return *this;
			}

			/// Affectation depuis un binding (obj + méthode non-const)
			template <typename T> NkFunction &operator=(NkPair<T *, R (T::*)(Args...)> binding) {
				NkFunction temp(binding.first, binding.second, mAllocator);
				Swap(temp);
				return *this;
			}

			/// Affectation depuis un binding (obj + méthode const)
			template <typename T> NkFunction &operator=(NkPair<T *, R (T::*)(Args...) const> binding) {
				NkFunction temp(binding.first, binding.second, mAllocator);
				Swap(temp);
				return *this;
			}

			// ── Binding multiple ──────────────────────────────────────────────────

			/// Ajoute ou remplace la méthode non-const à l'index donné
			template <typename T> void BindMethod(T *obj, R (T::*meth)(Args...), usize index) {
				if (!obj || !meth) {
					return;
				}
				if (!mCallable) {
					void *mem =
						mAllocator->Allocate(sizeof(MultiMethodCallableImpl<T>), alignof(MultiMethodCallableImpl<T>));
					if (!mem) {
						return;
					}
					mCallable = new (mem) MultiMethodCallableImpl<T>(obj, mAllocator);
				}
				static_cast<MultiMethodCallableImpl<T> *>(mCallable)->AddMethod(meth, index);
			}

			/// Ajoute ou remplace la méthode const à l'index donné
			template <typename T> void BindMethod(T *obj, R (T::*meth)(Args...) const, usize index) {
				if (!obj || !meth) {
					return;
				}
				if (!mCallable) {
					void *mem =
						mAllocator->Allocate(sizeof(MultiMethodCallableImpl<T>), alignof(MultiMethodCallableImpl<T>));
					if (!mem) {
						return;
					}
					mCallable = new (mem) MultiMethodCallableImpl<T>(obj, mAllocator);
				}
				static_cast<MultiMethodCallableImpl<T> *>(mCallable)->AddConstMethod(meth, index);
			}

			// ── Invocation ────────────────────────────────────────────────────────

			/// Invocation standard — retourne R{} silencieusement si vide
			R operator()(Args... args) const {
				if (!mCallable) {
#ifdef NKENTSEU_LOG_ENABLED
					NKENTSEU_LOG_ERROR("NkFunction::operator(): empty function call.");
#endif
					if constexpr (traits::NkIsVoid_v<R>) {
						return;
					} else {
						return R{};
					}
				}
				return mCallable->Invoke(traits::NkForward<Args>(args)...);
			}

			/// Invocation indexée (binding multiple)
			R operator()(usize index, Args... args) const {
				if (!mCallable) {
#ifdef NKENTSEU_LOG_ENABLED
					NKENTSEU_LOG_ERROR("NkFunction::operator(): empty (index %zu).", index);
#endif
					if constexpr (traits::NkIsVoid_v<R>) {
						return;
					} else {
						return R{};
					}
				}
				return mCallable->InvokeWithIndex(index, traits::NkForward<Args>(args)...);
			}

			// ── Test de validité ──────────────────────────────────────────────────

			/// Vrai si la fonction contient un callable
			explicit operator bool() const noexcept {
				return mCallable != nullptr;
			}

			bool IsValid() const noexcept {
				return mCallable != nullptr;
			}

			/**
			 * @fn operator==
			 * @brief Comparaison avec nullptr (syntaxe STL-like)
			 * @param fn La fonction à tester.
			 * @return Vrai si fn est vide.
			 */
			friend bool operator==(const NkFunction &fn, NkNullptrT) noexcept {
				return fn.mCallable == nullptr;
			}

			/**
			 * @fn operator==
			 * @brief Vrai si @p fn est vide (nullptr à gauche)
			 * @param fn La fonction à tester.
			 * @return Vrai si fn est vide.
			 */
			friend bool operator==(NkNullptrT, const NkFunction &fn) noexcept {
				return fn.mCallable == nullptr;
			}

			/**
			 * @fn operator!=
			 * @brief Vrai si @p fn enveloppe un callable
			 * @param fn La fonction à tester.
			 * @return Vrai si fn enveloppe un appelable.
			 */
			friend bool operator!=(const NkFunction &fn, NkNullptrT) noexcept {
				return fn.mCallable != nullptr;
			}

			/**
			 * @fn operator!=
			 * @brief Vrai si @p fn enveloppe un callable (nullptr à gauche)
			 * @param fn La fonction à tester.
			 * @return Vrai si fn enveloppe un appelable.
			 */
			friend bool operator!=(NkNullptrT, const NkFunction &fn) noexcept {
				return fn.mCallable != nullptr;
			}

			// ── Utilitaires ───────────────────────────────────────────────────────

			/// Échange le contenu de deux NkFunction (no-alloc)
			void Swap(NkFunction &other) noexcept {
				traits::NkSwap(mCallable, other.mCallable);
				traits::NkSwap(mAllocator, other.mAllocator);
			}

			/// Vide la fonction (détruit et désalloue le callable)
			void Clear() noexcept {
				if (mCallable) {
					memory::NkAllocator *alloc = detail::NkResolveFunctionAllocator(mAllocator);
					mCallable->Destroy(alloc);
					mCallable = nullptr;
				}
			}

			// ── Compatibilité SBO (stub pour code qui interroge UsesSbo) ─────────

			bool UsesSbo() const noexcept {
				return false;
			}

			static constexpr usize GetSboBufferSize() noexcept {
				return 0;
			}

			usize GetAllocationCount() const noexcept {
				return 0;
			}

			usize GetTotalMemory() const noexcept {
				return 0;
			}

			static void ResetGlobalStats() noexcept {
			}

		private:
			CallableBase *mCallable;		 ///< Callable alloué (nullptr = vide)
			memory::NkAllocator *mAllocator; ///< Allocateur du callable

	}; // class NkFunction<R(Args...)>

	// =========================================================================
	// NkSwap non-membre — permet std::swap(fn1, fn2) via ADL
	// =========================================================================

	/**
	 * @fn NkSwap
	 * @brief Échange le contenu de deux NkFunction (équivaut à a.Swap(b))
	 * @param a La première fonction ; elle reçoit le contenu de b.
	 * @param b La seconde fonction ; elle reçoit le contenu de a.
	 */
	template <typename R, typename... Args> void NkSwap(NkFunction<R(Args...)> &a, NkFunction<R(Args...)> &b) noexcept {
		a.Swap(b);
	}

} // namespace nkentseu

#endif // NK_CONTAINERS_FUNCTIONAL_NKFUNCTION_H
