// =============================================================================
// FICHIER  : Modules/System/NKReflection/src/NKReflection/NkMethod.h
// MODULE   : NKReflection
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// DATE     : 2026-02-07
// VERSION  : 1.1.0
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================
// Description :
//   Meta-donnees runtime d'une methode (nom, type de retour, flags, liste des
//   parametres) et point d'invocation indirecte via NkFunction pour une gestion
//   type-safe avec Small Buffer Optimization.
//
// AMELIORATIONS (v1.1.0) :
//   - Remplacement de InvokeFn raw pointer par NkFunction<void*(void*, void**)>
//   - Ajout de MakeFromCallable() pour lier automatiquement via NkBind
//   - Support des callables noexcept via specialization NkFunction
//   - Exemples d'utilisation de NkBind/NkPartial en fin de fichier
// =============================================================================

#pragma once

#ifndef NK_REFLECTION_NKMETHOD_H
#define NK_REFLECTION_NKMETHOD_H

/**
 * @file NkMethod.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief NkMethod, les métadonnées d'une méthode (nom, type de retour, drapeaux, paramètres) et son appel indirect,
 *        liée à un objet ou à sa classe ; NkMethodFlags et l'aide MakeThreadEntry.
 * @ingroup ReflectionModule
 */

// -------------------------------------------------------------------------
// SECTION 1 : DEPENDANCES INTERNES
// -------------------------------------------------------------------------
// Inclusion des meta-donnees de types pour la description des signatures.
// Inclusion du systeme d'assertion pour la validation des parametres runtime.
// Inclusion de NkFunction pour le stockage type-safe des invokeurs.

#include "NKReflection/NkType.h"
#include "NKReflection/NkReflectVariant.h"
#include "NKCore/Assert/NkAssert.h"
#include "NKCore/NkTraits.h"
#include "NKContainers/Functional/NkFunction.h"
#include "NKContainers/Functional/NkBind.h"

// -------------------------------------------------------------------------
// SECTION 2 : ESPACE DE NOMS PRINCIPAL
// -------------------------------------------------------------------------
// Declaration du namespace principal nkentseu et de son sous-namespace
// reflection qui encapsule toutes les fonctionnalites du systeme de reflexion.

namespace nkentseu {

	namespace reflection {

		// =================================================================
		// ENUMERATION : NkMethodFlags
		// =================================================================
		/**
		 * @enum NkMethodFlags
		 * @brief Drapeaux de qualification pour les methodes reflechies
		 *
		 * Cette enumeration utilise un codage bit-a-bit pour permettre la
		 * combinaison de plusieurs qualificatifs sur une meme methode.
		 * Chaque drapeau correspond a un attribut C++ standard.
		 *
		 * @note Les valeurs sont des puissances de 2 pour permettre le masquage
		 *       via l'operateur AND bit-a-bit (&).
		 * @ingroup ReflectionModule
		 */
		enum class NkMethodFlags : nk_uint32 {
			// Aucun drapeau positionne : methode standard
			NK_MethodFlags_None = 0,

			// Methode de classe statique (sans instance 'this')
			NK_MethodFlags_Static = 1 << 0,

			// Methode constante (ne modifie pas l'etat de l'objet)
			NK_MethodFlags_Const = 1 << 1,

			// Methode virtuelle (peut etre surchargee dans les derives)
			NK_MethodFlags_Virtual = 1 << 2,

			// Methode purement virtuelle (doit etre implementee dans les derives)
			NK_MethodFlags_Abstract = 1 << 3,

			// Methode finale (ne peut pas etre surchargee davantage)
			NK_MethodFlags_Final = 1 << 4,

			// Methode marquee comme obsolete (depreciation)
			NK_MethodFlags_Deprecated = 1 << 5,

			// (25/11/2026, scripts) Liaison de CLASSE : l'instance n'est pas capturee,
			// c'est celle que recoit Invoke/InvokeVariant (MakeFromClassMember). Une
			// seule NkMethod sert alors tous les objets de la classe (scripts, Blueprint).
			NK_MethodFlags_Class_Bound = 1 << 6
		};

		// =================================================================
		// CLASSE : NkMethod
		// =================================================================
		/**
		 * @class NkMethod
		 * @brief Representation runtime des meta-donnees d'une methode
		 *
		 * Cette classe encapsule toutes les informations necessaires pour
		 * decrire et invoquer une methode via le systeme de reflexion :
		 * son identifiant, sa signature, ses qualificatifs et son pointeur
		 * de fonction pour l'invocation indirecte.
		 *
		 * @note Le mecanisme d'invocation utilise NkFunction<void*(void*, void**)>
		 *       pour beneficier du Small Buffer Optimization et de la gestion
		 *       automatique de la memoire, eliminant les risques de fuites.
		 * @ingroup ReflectionModule
		 */
		class NKENTSEU_REFLECTION_API NkMethod {
			public:
				// ---------------------------------------------------------
				// ALIASES ET TYPES INTERNES
				// ---------------------------------------------------------

				/**
				 * @typedef InvokeFn
				 * @brief Signature du callable pour l'invocation indirecte
				 *
				 * @param instance Pointeur vers l'instance de l'objet (nullptr pour static)
				 * @param args Tableau de pointeurs vers les arguments de la methode
				 * @return Pointeur vers la valeur de retour (ou nullptr pour void)
				 *
				 * @note Cette signature est encapsulee dans un NkFunction pour
				 *       beneficier du type-erasure et de la gestion memoire automatique.
				 */
				using InvokeFn = nkentseu::NkFunction<void *(void *, void **)>;

				// ---------------------------------------------------------
				// CONSTRUCTEURS
				// ---------------------------------------------------------

				/**
				 * @brief Constructeur principal de NkMethod
				 * @param name Nom de la methode (chaine statique ou en duree de vie etendue)
				 * @param returnType Reference vers le NkType du type de retour
				 * @param flags Combinaison de drapeaux NkMethodFlags (defaut : NK_MethodFlags_None)
				 *
				 * @note Les parametres de la methode doivent etre definis separatement
				 *       via SetParameters() apres la construction.
				 */
				NkMethod(const nk_char *name, const NkType &returnType, nk_uint32 flags = 0)
					: mName(name), mReturnType(&returnType), mFlags(flags), mInvoke(), mParameterTypes(nullptr),
					  mParameterCount(0) {
				}

				// ---------------------------------------------------------
				// ACCESSEURS PUBLICS : IDENTIFIANTS ET SIGNATURE
				// ---------------------------------------------------------

				/**
				 * @brief Retourne le nom de la methode
				 * @return Pointeur vers une chaine de caracteres constante
				 */
				const nk_char *GetName() const {
					return mName;
				}

				/**
				 * @brief Retourne le type de retour de la methode
				 * @return Reference constante vers le NkType du retour
				 */
				const NkType &GetReturnType() const {
					return *mReturnType;
				}

				/**
				 * @brief Retourne les drapeaux de qualification de la methode
				 * @return Valeur nk_uint32 contenant la combinaison de NkMethodFlags
				 */
				nk_uint32 GetFlags() const {
					return mFlags;
				}

				// ---------------------------------------------------------
				// ACCESSEURS PUBLICS : QUALIFICATIFS DE METHODE
				// ---------------------------------------------------------

				/**
				 * @brief Verifie si la methode est statique
				 * @return nk_bool vrai si le drapeau NK_MethodFlags_Static est positionne
				 */
				nk_bool IsStatic() const {
					return (mFlags & static_cast<nk_uint32>(NkMethodFlags::NK_MethodFlags_Static)) != 0;
				}

				/**
				 * @brief Verifie si la methode est constante
				 * @return nk_bool vrai si le drapeau NK_MethodFlags_Const est positionne
				 */
				nk_bool IsConst() const {
					return (mFlags & static_cast<nk_uint32>(NkMethodFlags::NK_MethodFlags_Const)) != 0;
				}

				/**
				 * @brief Verifie si la methode est virtuelle
				 * @return nk_bool vrai si le drapeau NK_MethodFlags_Virtual est positionne
				 */
				nk_bool IsVirtual() const {
					return (mFlags & static_cast<nk_uint32>(NkMethodFlags::NK_MethodFlags_Virtual)) != 0;
				}

				/**
				 * @brief Verifie si la methode est finale (non surchargeable)
				 * @return nk_bool vrai si le drapeau NK_MethodFlags_Final est positionne
				 */
				nk_bool IsFinal() const {
					return (mFlags & static_cast<nk_uint32>(NkMethodFlags::NK_MethodFlags_Final)) != 0;
				}

				/**
				 * @brief Verifie si la methode est abstraite (purement virtuelle)
				 * @return nk_bool vrai si le drapeau NK_MethodFlags_Abstract est positionne
				 * @note L'invocation d'une methode abstraite sans implementation
				 *       provoquera un comportement indefini.
				 */
				nk_bool IsAbstract() const {
					return (mFlags & static_cast<nk_uint32>(NkMethodFlags::NK_MethodFlags_Abstract)) != 0;
				}

				/**
				 * @brief Verifie si la methode est marquee comme depreciee
				 * @return nk_bool vrai si le drapeau NK_MethodFlags_Deprecated est positionne
				 */
				nk_bool IsDeprecated() const {
					return (mFlags & static_cast<nk_uint32>(NkMethodFlags::NK_MethodFlags_Deprecated)) != 0;
				}

				/**
				 * @brief Verifie si la methode est liee a sa CLASSE (instance non capturee)
				 * @return nk_bool vrai si le drapeau NK_MethodFlags_Class_Bound est positionne
				 * @note Seule une methode liee a sa classe peut etre exposee aux langages de
				 *       script : l'objet vise est alors celui passe a Invoke/InvokeVariant.
				 */
				nk_bool IsClassBound() const {
					return (mFlags & static_cast<nk_uint32>(NkMethodFlags::NK_MethodFlags_Class_Bound)) != 0;
				}

				// ---------------------------------------------------------
				// GESTION DES PARAMETRES
				// ---------------------------------------------------------

				/**
				 * @brief Definit la liste des types de parametres de la methode
				 * @param types Tableau de pointeurs vers les NkType des parametres
				 * @param count Nombre de parametres dans le tableau
				 * @note Le tableau doit rester valide pendant toute la duree de vie
				 *       de l'instance NkMethod (pas de copie interne).
				 */
				void SetParameters(const NkType **types, nk_usize count) {
					mParameterTypes = types;
					mParameterCount = count;
				}

				/**
				 * @brief Retourne le nombre de parametres de la methode
				 * @return Valeur nk_usize representant le nombre de parametres
				 */
				nk_usize GetParameterCount() const {
					return mParameterCount;
				}

				/**
				 * @brief Retourne le type d'un parametre par son index
				 * @param index Index zero-base du parametre a interroger
				 * @return Reference constante vers le NkType du parametre
				 * @note Une assertion est levee si l'index est hors limites
				 */
				const NkType &GetParameterType(nk_usize index) const {
					NKENTSEU_ASSERT(index < mParameterCount);
					return *mParameterTypes[index];
				}

				/**
				 * @brief (25/11/2026, scripts) Donne les NOMS des parametres
				 * @param names Tableau de GetParameterCount() chaines (ou nullptr pour les oublier)
				 * @note Pas de copie : le tableau et ses chaines doivent vivre aussi longtemps
				 *       que la NkMethod (le generateur de liaisons emet des tableaux statiques).
				 * @note Sert a l'appel par nom (Python, Lua), a la documentation et aux noeuds
				 *       du Blueprint.
				 */
				void SetParameterNames(const nk_char *const *names) {
					mParameterNames = names;
				}

				/**
				 * @brief Retourne le nom d'un parametre par son index
				 * @param index Index zero-base du parametre a interroger
				 * @return Le nom donne par SetParameterNames, ou "" s'il n'a pas ete donne
				 *         (jamais nullptr ; "" aussi pour un index hors limites)
				 */
				const nk_char *GetParameterName(nk_usize index) const {
					if (mParameterNames == nullptr || index >= mParameterCount || mParameterNames[index] == nullptr) {
						return "";
					}
					return mParameterNames[index];
				}

				// ---------------------------------------------------------
				// INVOCATION INDIRECTE VIA NkFunction
				// ---------------------------------------------------------

				/**
				 * @brief Definit le callable pour l'invocation indirecte
				 * @param invoke NkFunction encapsulant la logique d'invocation
				 * @note Le callable doit respecter la signature void*(void*, void**)
				 *       et gerer le cast des arguments et du retour vers les types reels.
				 * @note NkFunction gere automatiquement SBO ou allocation heap.
				 */
				void SetInvoke(InvokeFn invoke) {
					mInvoke = traits::NkMove(invoke);
				}

				/**
				 * @brief Invoque la methode via le callable encapsule
				 * @param instance Pointeur vers l'instance de l'objet (nullptr pour static)
				 * @param args Tableau de pointeurs vers les arguments de la methode
				 * @return Pointeur vers la valeur de retour (ou nullptr pour void)
				 * @note Retourne nullptr si aucun callable n'est defini
				 * @note La responsabilite du cast du retour vers le type attendu
				 *       incombe a l'appelant.
				 */
				void *Invoke(void *instance, void **args) const {
					if (!mInvoke.IsValid()) {
						return nullptr;
					}
					return mInvoke(instance, args);
				}

				/**
				 * @brief Verifie si un callable d'invocation est defini
				 * @return nk_bool vrai si mInvoke contient un callable valide
				 */
				nk_bool HasInvoke() const {
					return mInvoke.IsValid();
				}

				/**
				 * @brief Retourne une reference au callable d'invocation
				 * @return Reference constante vers le NkFunction interne
				 * @note Permet l'inspection ou la copie du callable si necessaire
				 */
				const InvokeFn &GetInvoke() const {
					return mInvoke;
				}

				// ---------------------------------------------------------
				// METHODES STATIQUES D'AIDE A LA CREATION
				// ---------------------------------------------------------

				/**
				 * @brief Cree un NkMethod avec un callable generique via NkBind
				 * @tparam Callable Type du callable a encapsuler
				 * @param name Nom de la methode
				 * @param returnType Type de retour de la methode
				 * @param callable Callable respectant la signature void*(void*, void**)
				 * @param flags Drapeaux optionnels de qualification
				 * @return Instance de NkMethod configuree et prete a l'emploi
				 *
				 * @note Cette methode utilise le constructeur de NkFunction pour
				 *       encapsuler le callable avec gestion automatique SBO/heap.
				 *
				 * @example
				 * @code
				 * auto wrapper = [](void* obj, void** args) -> void* {
				 *     // Logique d'invocation...
				 *     return nullptr;
				 * };
				 * auto method = NkMethod::MakeFromCallable(
				 *     "MyMethod", voidType, wrapper);
				 * @endcode
				 */
				template <typename Callable>
				static NkMethod MakeFromCallable(const nk_char *name, const NkType &returnType, Callable &&callable,
												 nk_uint32 flags = 0) {
					NkMethod method(name, returnType, flags);
					method.SetInvoke(InvokeFn(traits::NkForward<Callable>(callable)));
					return method;
				}

				/**
				 * @brief Cree un NkMethod pour une methode membre via NkBind
				 * @tparam ClassType Type de la classe contenant la methode
				 * @tparam ReturnType Type de retour de la methode
				 * @tparam Args Types des parametres de la methode
				 * @param instance Pointeur vers l'instance cible
				 * @param methodPtr Pointeur vers la methode membre
				 * @param name Nom de la methode pour la reflexion
				 * @param returnTypeMeta Meta-donnees du type de retour
				 * @param flags Drapeaux optionnels de qualification
				 * @return Instance de NkMethod configuree pour l'invocation indirecte
				 *
				 * @note Cette methode genere automatiquement un wrapper compatible
				 *       avec la signature void*(void*, void**) en utilisant NkBind.
				 *
				 * @example
				 * @code
				 * MyClass obj;
				 * auto method = NkMethod::MakeFromMember(
				 *     &obj,
				 *     &MyClass::DoWork,
				 *     "DoWork",
				 *     NkTypeOf<int>(),
				 *     static_cast<nk_uint32>(NkMethodFlags::NK_MethodFlags_Const)
				 * );
				 * @endcode
				 */
				template <typename ClassType, typename ReturnType, typename... Args>
				static NkMethod MakeFromMember(ClassType *instance, ReturnType (ClassType::*methodPtr)(Args...),
											   const nk_char *name, const NkType &returnTypeMeta, nk_uint32 flags = 0) {
					NkMethod method(name, returnTypeMeta, flags);
					method.BindMember<ClassType, ReturnType, Args...>(instance, methodPtr);
					method.PopulateParameters<Args...>();
					return method;
				}

				/**
				 * @brief Surcharge pour methode membre CONST.
				 * @param instance Objet capture : la NkMethod n'agira que sur lui.
				 * @param methodPtr Pointeur vers la methode membre const a lier.
				 * @param name Nom de la methode (chaine statique, non copiee).
				 * @param returnTypeMeta Metadonnees du type de retour.
				 * @param flags Drapeaux NkMethodFlags ; NK_MethodFlags_Const est ajoute d'office.
				 * @return La NkMethod liee, parametres deja renseignes.
				 */
				template <typename ClassType, typename ReturnType, typename... Args>
				static NkMethod MakeFromMember(ClassType *instance, ReturnType (ClassType::*methodPtr)(Args...) const,
											   const nk_char *name, const NkType &returnTypeMeta, nk_uint32 flags = 0) {
					NkMethod method(name, returnTypeMeta,
									flags | static_cast<nk_uint32>(NkMethodFlags::NK_MethodFlags_Const));
					method.BindMemberConst<ClassType, ReturnType, Args...>(instance, methodPtr);
					method.PopulateParameters<Args...>();
					return method;
				}

				// ---------------------------------------------------------
				// (25/11/2026, scripts) LIAISON DE CLASSE : SANS INSTANCE CAPTUREE
				// ---------------------------------------------------------
				// MakeFromMember capture UNE instance : la NkMethod n'agit que sur cet
				// objet, et Invoke/InvokeVariant ignorent l'objet qu'on leur passe. Une
				// classe ne peut donc pas etre liee une fois pour tous ses objets.
				// MakeFromClassMember ne capture que le pointeur de methode : l'objet vise
				// est celui que recoit Invoke(instance, args) / InvokeVariant(instance, ...).
				// Une instance nulle ne fait rien et rend nullptr (variant invalide).

				/**
				 * @brief Cree une NkMethod liee a sa CLASSE (methode membre non const).
				 * @code
				 * static NkMethod soigner = NkMethod::MakeFromClassMember(&Vie::Soigner, "Soigner",
				 *                                                         NkTypeOf<void>());
				 * soigner.Invoke(&vieDuHeros, args);   // agit sur vieDuHeros
				 * soigner.Invoke(&vieDuRocher, args);  // la meme NkMethod, un autre objet
				 * @endcode
				 * @param methodPtr Pointeur vers la methode membre a lier.
				 * @param name Nom de la methode (chaine statique, non copiee).
				 * @param returnTypeMeta Metadonnees du type de retour.
				 * @param flags Drapeaux NkMethodFlags ; NK_MethodFlags_Class_Bound est ajoute d'office.
				 * @return La NkMethod liee a la classe ; l'objet vise est celui passe a Invoke.
				 */
				template <typename ClassType, typename ReturnType, typename... Args>
				static NkMethod MakeFromClassMember(ReturnType (ClassType::*methodPtr)(Args...), const nk_char *name,
													const NkType &returnTypeMeta, nk_uint32 flags = 0) {
					NkMethod method(name, returnTypeMeta,
									flags | static_cast<nk_uint32>(NkMethodFlags::NK_MethodFlags_Class_Bound));
					method.BindClassMember<ClassType, ReturnType, Args...>(methodPtr);
					method.PopulateParameters<Args...>();
					return method;
				}

				/**
				 * @brief Surcharge pour methode membre CONST, liee a sa CLASSE.
				 * @param methodPtr Pointeur vers la methode membre const a lier.
				 * @param name Nom de la methode (chaine statique, non copiee).
				 * @param returnTypeMeta Metadonnees du type de retour.
				 * @param flags Drapeaux NkMethodFlags ; NK_MethodFlags_Const et
				 *              NK_MethodFlags_Class_Bound sont ajoutes d'office.
				 * @return La NkMethod liee a la classe ; l'objet vise est celui passe a Invoke.
				 */
				template <typename ClassType, typename ReturnType, typename... Args>
				static NkMethod MakeFromClassMember(ReturnType (ClassType::*methodPtr)(Args...) const,
													const nk_char *name, const NkType &returnTypeMeta,
													nk_uint32 flags = 0) {
					NkMethod method(name, returnTypeMeta,
									flags | static_cast<nk_uint32>(NkMethodFlags::NK_MethodFlags_Const) |
										static_cast<nk_uint32>(NkMethodFlags::NK_MethodFlags_Class_Bound));
					method.BindClassMemberConst<ClassType, ReturnType, Args...>(methodPtr);
					method.PopulateParameters<Args...>();
					return method;
				}

				// ---------------------------------------------------------
				// INVOCATION GENERIQUE TYPE-ERASED (base Blueprint)
				// ---------------------------------------------------------

				/**
				 * @brief Invoque la methode a partir de variants type-erased.
				 * @param instance Instance cible. (25/11/2026) Elle est TRANSMISE a
				 *                 l'invocateur, comme le fait Invoke : une liaison de
				 *                 classe (MakeFromClassMember) agit sur elle ; une
				 *                 liaison capturee (MakeFromMember) l'ignore, comme avant.
				 * @param args     Tableau de NkReflectVariant (un par parametre).
				 * @param argCount Nombre d'arguments fournis.
				 * @return Variant portant le retour (invalide pour void / echec).
				 *
				 * @note Pont generique pour le scripting/Blueprint : convertit
				 *       chaque variant en pointeur typé via DataPtr(), construit le
				 *       tableau void** attendu par Invoke(), puis re-emballe le
				 *       retour brut dans un variant du type de retour declare.
				 * @note Les variants d'arguments doivent etre du bon type/taille
				 *       (DataPtr() pointe directement leurs octets).
				 */
				NkReflectVariant InvokeVariant(void *instance, const NkReflectVariant *args, nk_int32 argCount) const {
					// (25/11/2026, scripts) L'instance n'est plus ignoree (ancienne ligne :
					// « NKENTSEU_UNUSED(instance); », puis mInvoke(nullptr, rawArgs) plus bas) :
					// sans elle, une liaison de classe ne saurait pas quel objet viser.
					if (!mInvoke.IsValid()) {
						return NkReflectVariant();
					}
					// Construit le tableau void** a partir des octets des variants.
					// Capacite fixe (16) suffisante pour toute signature reflechie.
					void *rawArgs[16] = {nullptr};
					const nk_int32 n = argCount < 16 ? argCount : 16;
					for (nk_int32 i = 0; i < n; ++i) {
						// const_cast : Invoke ne modifie pas les arguments.
						rawArgs[i] = const_cast<void *>(args[i].DataPtr());
					}

					void *rawResult = mInvoke(instance, rawArgs);

					// void : retour invalide. Sinon emballe les octets du retour.
					if (mReturnType == nullptr || mReturnType->GetCategory() == NkTypeCategory::NK_TypeCategory_Void ||
						rawResult == nullptr) {
						return NkReflectVariant();
					}
					return NkReflectVariant::FromRaw(mReturnType, rawResult);
				}

			private:
				// ---------------------------------------------------------
				// BINDING N-ARGS (unpack via index_sequence)
				// ---------------------------------------------------------

				// Liaison d'une methode membre NON const avec N arguments.
				template <typename ClassType, typename ReturnType, typename... Args>
				void BindMember(ClassType *instance, ReturnType (ClassType::*methodPtr)(Args...)) {
					auto wrapper = [instance, methodPtr](void *obj, void **args) -> void * {
						NKENTSEU_UNUSED(obj);
						using Seq = nkentseu::NkMakeIndexSequence<sizeof...(Args)>;
						return CallMember<ClassType, ReturnType, Args...>(instance, methodPtr, args, Seq{});
					};
					SetInvoke(InvokeFn(traits::NkMove(wrapper)));
				}

				// Liaison d'une methode membre CONST avec N arguments.
				template <typename ClassType, typename ReturnType, typename... Args>
				void BindMemberConst(ClassType *instance, ReturnType (ClassType::*methodPtr)(Args...) const) {
					auto wrapper = [instance, methodPtr](void *obj, void **args) -> void * {
						NKENTSEU_UNUSED(obj);
						using Seq = nkentseu::NkMakeIndexSequence<sizeof...(Args)>;
						return CallMemberConst<ClassType, ReturnType, Args...>(instance, methodPtr, args, Seq{});
					};
					SetInvoke(InvokeFn(traits::NkMove(wrapper)));
				}

				// (25/11/2026, scripts) Liaison de CLASSE d'une methode NON const : seul le
				// pointeur de methode est capture ; l'objet est celui recu par l'invocateur.
				template <typename ClassType, typename ReturnType, typename... Args>
				void BindClassMember(ReturnType (ClassType::*methodPtr)(Args...)) {
					auto wrapper = [methodPtr](void *obj, void **args) -> void * {
						if (obj == nullptr) {
							return nullptr;
						}
						using Seq = nkentseu::NkMakeIndexSequence<sizeof...(Args)>;
						return CallMember<ClassType, ReturnType, Args...>(static_cast<ClassType *>(obj), methodPtr,
																		  args, Seq{});
					};
					SetInvoke(InvokeFn(traits::NkMove(wrapper)));
				}

				// (25/11/2026, scripts) Liaison de CLASSE d'une methode CONST.
				template <typename ClassType, typename ReturnType, typename... Args>
				void BindClassMemberConst(ReturnType (ClassType::*methodPtr)(Args...) const) {
					auto wrapper = [methodPtr](void *obj, void **args) -> void * {
						if (obj == nullptr) {
							return nullptr;
						}
						using Seq = nkentseu::NkMakeIndexSequence<sizeof...(Args)>;
						return CallMemberConst<ClassType, ReturnType, Args...>(static_cast<ClassType *>(obj), methodPtr,
																			   args, Seq{});
					};
					SetInvoke(InvokeFn(traits::NkMove(wrapper)));
				}

				// Caste args[Ix] vers le type du Ix-eme parametre (sans reference)
				// puis appelle la methode. Branche void vs valeur via if constexpr.
				template <typename ClassType, typename ReturnType, typename... Args, nk_usize... Ix>
				static void *CallMember(ClassType *instance, ReturnType (ClassType::*methodPtr)(Args...), void **args,
										nkentseu::NkIndexSequence<Ix...>) {
					if constexpr (traits::NkIsSame<ReturnType, void>::value) {
						(instance->*methodPtr)((*static_cast<traits::NkRemoveReference_t<Args> *>(args[Ix]))...);
						return nullptr;
					} else {
						static ReturnType resultStorage;
						resultStorage =
							(instance->*methodPtr)((*static_cast<traits::NkRemoveReference_t<Args> *>(args[Ix]))...);
						return &resultStorage;
					}
				}

				template <typename ClassType, typename ReturnType, typename... Args, nk_usize... Ix>
				static void *CallMemberConst(ClassType *instance, ReturnType (ClassType::*methodPtr)(Args...) const,
											 void **args, nkentseu::NkIndexSequence<Ix...>) {
					if constexpr (traits::NkIsSame<ReturnType, void>::value) {
						(instance->*methodPtr)((*static_cast<traits::NkRemoveReference_t<Args> *>(args[Ix]))...);
						return nullptr;
					} else {
						static ReturnType resultStorage;
						resultStorage =
							(instance->*methodPtr)((*static_cast<traits::NkRemoveReference_t<Args> *>(args[Ix]))...);
						return &resultStorage;
					}
				}

				// Renseigne mParameterTypes/mParameterCount via un tableau static
				// local (duree de vie statique : reste valide tant que le programme
				// tourne, conforme au contrat de SetParameters).
				template <typename... Args> void PopulateParameters() {
					if constexpr (sizeof...(Args) > 0) {
						static const NkType *s_params[] = {&NkTypeOf<traits::NkRemoveReference_t<Args>>()...};
						SetParameters(s_params, sizeof...(Args));
					}
				}

				// ---------------------------------------------------------
				// MEMBRES PRIVES
				// ---------------------------------------------------------
				// Stockage des meta-donnees fondamentales de la methode.
				// Ces membres sont initialises dans le constructeur ou via
				// les setters dedies et ne sont jamais modifies ensuite.

				const nk_char *mName;
				const NkType *mReturnType;
				nk_uint32 mFlags;
				InvokeFn mInvoke;
				const NkType **mParameterTypes;
				nk_usize mParameterCount;
				// (25/11/2026, scripts) Noms des parametres (SetParameterNames), sans copie.
				const nk_char *const *mParameterNames = nullptr;
		};

		// -----------------------------------------------------------------
		// UTILITAIRE : NkBindThreadFunc pour l'integration avec NkThread
		// -----------------------------------------------------------------
		/**
		 * @brief Helper pour lier une methode membre comme entry point de thread
		 *
		 * Cette fonction facilite l'integration de NkMethod avec le systeme
		 * de threads NKThread en adaptant une methode membre vers la signature
		 * requise ThreadFunc = NkFunction<void(void*)>.
		 *
		 * @tparam ClassType Type de la classe contenant la methode worker
		 * @param instance Pointeur vers l'instance de la classe
		 * @param method Pointeur vers la methode membre de signature void (ClassType::*)(void*)
		 * @return NkFunction<void(void*)> pret a etre passe a NkThread::Start()
		 *
		 * @note Utilise nkentseu::NkBindThreadFunc() pour l'adaptation automatique
		 *
		 * @example
		 * @code
		 * class Worker {
		 * public:
		 *     void ThreadEntry(void* userData) {
		 *         // Boucle de traitement...
		 *     }
		 * };
		 *
		 * Worker w;
		 * auto threadFunc = reflection::MakeThreadEntry(&w, &Worker::ThreadEntry);
		 * nkentseu::NkThread thread;
		 * thread.Start(traits::NkMove(threadFunc));
		 * @endcode
		 */
		template <typename ClassType>
		nkentseu::NkFunction<void(void *)> MakeThreadEntry(ClassType *instance, void (ClassType::*method)(void *)) {
			return nkentseu::NkBindThreadFunc(instance, method);
		}

		// Surcharge pour les methodes const (rare pour les thread entry)

		/**
		 * @brief Comme la surcharge precedente pour une methode const ; `instance` doit survivre au fil qui execute
		 * l'entree.
		 * @param instance Objet sur lequel la methode sera appelee (non possede).
		 * @param method Methode membre const de signature void(void*).
		 * @return Fonction void(void*) prete a passer a NkThread::Start.
		 */
		template <typename ClassType>
		nkentseu::NkFunction<void(void *)> MakeThreadEntry(ClassType *instance,
														   void (ClassType::*method)(void *) const) {
			return nkentseu::NkBindThreadFunc(instance, method);
		}

	} // namespace reflection

} // namespace nkentseu

#endif // NK_REFLECTION_NKMETHOD_H

// =============================================================================
// EXEMPLES D'UTILISATION - NkMethod.h (avec NkBind/NkFunction)
// =============================================================================
//
// -----------------------------------------------------------------------------
// Exemple 1 : Creation via MakeFromCallable avec lambda
// -----------------------------------------------------------------------------
/*
	#include "NKReflection/NkMethod.h"
	#include "NKReflection/NkType.h"
	#include "NKContainers/Functional/NkFunction.h"

	namespace nkentseu {
	namespace example {

		void CreateMethodWithLambda() {
			const reflection::NkType& intType = reflection::NkTypeOf<nk_int32>();

			// Lambda respectant la signature void*(void*, void**)
			auto addWrapper = [](void* instance, void** args) -> void* {
				static nk_int32 result;
				nk_int32 a = *static_cast<nk_int32*>(args[0]);
				nk_int32 b = *static_cast<nk_int32*>(args[1]);
				result = a + b;
				return &result;
			};

			// Creation via la methode statique d'aide
			reflection::NkMethod addMethod = reflection::NkMethod::MakeFromCallable(
				"Add",
				intType,
				addWrapper,
				static_cast<nk_uint32>(reflection::NkMethodFlags::NK_MethodFlags_Static)
			);

			// Preparation et invocation
			nk_int32 arg1 = 10;
			nk_int32 arg2 = 32;
			void* args[] = { &arg1, &arg2 };

			if (addMethod.HasInvoke()) {
				void* rawResult = addMethod.Invoke(nullptr, args);
				if (rawResult != nullptr) {
					nk_int32 result = *static_cast<nk_int32*>(rawResult);
					printf("Add(10, 32) = %d\n", result);
				}
			}
		}

	}
	}
*/

// -----------------------------------------------------------------------------
// Exemple 2 : Utilisation de NkBind pour lier une methode membre
// -----------------------------------------------------------------------------
/*
	#include "NKReflection/NkMethod.h"
	#include "NKReflection/NkType.h"
	#include "NKContainers/Functional/NkBind.h"

	namespace nkentseu {
	namespace example {

		class Calculator {
		public:
			nk_int32 Multiply(nk_int32 a, nk_int32 b) {
				return a * b;
			}
		};

		void BindMemberMethodExample() {
			Calculator calc;
			const reflection::NkType& intType = reflection::NkTypeOf<nk_int32>();

			// Creation d'un callable lie via NkBind
			// NkBind adapte automatiquement la signature membre
			auto boundMethod = nkentseu::NkBind(&calc, &Calculator::Multiply);

			// Wrapper d'adaptation vers la signature void*(void*, void**)
			auto invokeWrapper = [boundMethod](void* instance, void** args) -> void* {
				NKENTSEU_UNUSED(instance);
				static nk_int32 result;
				nk_int32 a = *static_cast<nk_int32*>(args[0]);
				nk_int32 b = *static_cast<nk_int32*>(args[1]);
				result = boundMethod(a, b);
				return &result;
			};

			// Creation de la meta-donnee de methode
			reflection::NkMethod multiplyMethod("Multiply", intType, 0);
			multiplyMethod.SetInvoke(reflection::NkMethod::InvokeFn(traits::NkMove(invokeWrapper)));

			// Definition des parametres pour la reflexion
			static const reflection::NkType* params[] = { &intType, &intType };
			multiplyMethod.SetParameters(params, 2);

			// Invocation via le systeme de reflexion
			nk_int32 arg1 = 6;
			nk_int32 arg2 = 7;
			void* args[] = { &arg1, &arg2 };

			void* rawResult = multiplyMethod.Invoke(nullptr, args);
			if (rawResult != nullptr) {
				printf("Multiply(6, 7) = %d\n", *static_cast<nk_int32*>(rawResult));
			}
		}

	}
	}
*/

// -----------------------------------------------------------------------------
// Exemple 3 : Curryfication progressive avec NkPartial
// -----------------------------------------------------------------------------
/*
	#include "NKReflection/NkMethod.h"
	#include "NKContainers/Functional/NkBind.h"

	namespace nkentseu {
	namespace example {

		void PartialApplicationExample() {
			// Callable a curryfier : addition de 3 entiers
			auto addThree = [](nk_int32 a, nk_int32 b, nk_int32 c) -> nk_int32 {
				return a + b + c;
			};

			// Application partielle via NkPartial
			auto curried = nkentseu::NkPartial(addThree);
			auto add10 = curried(10);      // Fixe a=10
			auto add10_20 = add10(20);     // Fixe b=20
			nk_int32 result = add10_20(30); // Appelle addThree(10, 20, 30)

			printf("Partial add: 10 + 20 + 30 = %d\n", result);

			// Integration avec NkMethod (conceptuel)
			// On pourrait creer un NkMethod dont l'invokeur utilise ce callable curryfie
		}

	}
	}
*/

// -----------------------------------------------------------------------------
// Exemple 4 : Gestion des methodes noexcept via NkFunction specialization
// -----------------------------------------------------------------------------
/*
	#include "NKReflection/NkMethod.h"
	#include "NKContainers/Functional/NkFunction.h"

	namespace nkentseu {
	namespace example {

		// Methode noexcept a reflechir
		static nk_bool SafeCheck(nk_int32 value) noexcept {
			return value >= 0;
		}

		void NoExceptMethodExample() {
			const reflection::NkType& boolType = reflection::NkTypeOf<nk_bool>();

			// NkFunction deduit automatiquement la specialisation noexcept
			// si le callable est marque noexcept
			auto safeWrapper = [](void* instance, void** args) noexcept -> void* {
				NKENTSEU_UNUSED(instance);
				static nk_bool result;
				nk_int32 value = *static_cast<nk_int32*>(args[0]);
				result = SafeCheck(value);
				return &result;
			};

			// Le type de mInvoke sera NkFunction<void*(void*, void**) noexcept>
			// grace a la deduction de template de NkFunction
			reflection::NkMethod safeMethod("SafeCheck", boolType, 0);
			safeMethod.SetInvoke(reflection::NkMethod::InvokeFn(traits::NkMove(safeWrapper)));

			// L'invocation herite de la garantie noexcept si presente
			nk_int32 testValue = 42;
			void* args[] = { &testValue };

			if (safeMethod.HasInvoke()) {
				void* rawResult = safeMethod.Invoke(nullptr, args);
				if (rawResult != nullptr) {
					printf("SafeCheck(42) = %s\n",
						*static_cast<nk_bool*>(rawResult) ? "true" : "false");
				}
			}
		}

	}
	}
*/

// -----------------------------------------------------------------------------
// Exemple 5 : Verification de l'utilisation SBO avec GetAllocationCount
// -----------------------------------------------------------------------------
/*
	#include "NKReflection/NkMethod.h"
	#include "NKContainers/Functional/NkFunction.h"

	namespace nkentseu {
	namespace example {

		void SboVerificationExample() {
			const reflection::NkType& voidType = reflection::NkTypeOf<void>();

			// Petit lambda : devrait tenir dans le buffer SBO (64 bytes par defaut)
			auto smallLambda = [](void* instance, void** args) -> void* {
				NKENTSEU_UNUSED(instance);
				NKENTSEU_UNUSED(args);
				return nullptr;
			};

			reflection::NkMethod smallMethod("SmallOp", voidType, 0);
			smallMethod.SetInvoke(reflection::NkMethod::InvokeFn(smallLambda));

			// Verification de l'utilisation du Small Buffer Optimization
			const auto& invokeFn = smallMethod.GetInvoke();
			if (invokeFn.UsesSbo()) {
				printf("Small lambda uses SBO (no heap allocation)\n");
			}

			#if NK_FUNCTION_ENABLE_STATS
			// Statistiques memoire (uniquement en mode debug)
			printf("Allocations for this instance: %zu\n",
				invokeFn.GetAllocationCount());
			printf("Global heap usage: %zu bytes\n",
				reflection::NkMethod::InvokeFn::GetGlobalStats().totalMemoryBytes);
			#endif
		}

	}
	}
*/

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================