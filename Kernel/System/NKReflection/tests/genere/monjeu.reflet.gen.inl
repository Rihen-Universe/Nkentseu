/**
 * @file monjeu.reflet.gen.inl
 * @brief GÉNÉRÉ par jenga reflet depuis monjeu.h : ne pas modifier à la main.
 *        Réflexion SANS MACRO : la structure du créateur reste une simple structure.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#include <stddef.h> // offsetof
#include "NKReflection/NkClass.h"
#include "NKReflection/NkMethod.h"
#include "NKReflection/NkProperty.h"
#include "NKReflection/NkRegistry.h"
#include "NKReflection/NkType.h"
#include "monjeu.h"

namespace nkgen_monjeu {

	// Type de retour d'une méthode membre, déduit par le compilateur.
	template <typename C, typename R, typename... A>
	const ::nkentseu::reflection::NkType &RetourDe(R (C::*)(A...)) {
		return ::nkentseu::reflection::NkTypeOf<R>();
	}
	template <typename C, typename R, typename... A>
	const ::nkentseu::reflection::NkType &RetourDe(R (C::*)(A...) const) {
		return ::nkentseu::reflection::NkTypeOf<R>();
	}

	// monjeu::Vie : La vie d'une entité : elle remonte toute seule jusqu'au maximum.
	inline ::nkentseu::reflection::NkClass &Classe_Vie() {
		static ::nkentseu::reflection::NkClass classe("monjeu::Vie", sizeof(::monjeu::Vie),
													  ::nkentseu::reflection::NkTypeOf<::monjeu::Vie>());
		return classe;
	}

	inline void Enregistrer_Vie() {
		using T = ::monjeu::Vie;
		using namespace ::nkentseu::reflection;
		NkClass &classe = Classe_Vie();
		static NkProperty p_points("points", NkTypeOf<decltype(T::points)>(), offsetof(T, points));
		p_points.SetTooltip("points de vie actuels");
		classe.AddProperty(&p_points);
		static NkProperty p_maximum("maximum", NkTypeOf<decltype(T::maximum)>(), offsetof(T, maximum));
		p_maximum.SetTooltip("plafond des points de vie");
		classe.AddProperty(&p_maximum);
		static NkProperty p_regenParS("regenParS", NkTypeOf<decltype(T::regenParS)>(), offsetof(T, regenParS));
		p_regenParS.SetTooltip("regagne 5 points par seconde");
		classe.AddProperty(&p_regenParS);
		static NkMethod m_Soigner = NkMethod::MakeFromClassMember(static_cast<void (T::*)(float)>(&T::Soigner), "Soigner",
																 RetourDe(static_cast<void (T::*)(float)>(&T::Soigner)));
		static const ::nkentseu::nk_char *const n_Soigner[] = {"quantite"};
		m_Soigner.SetParameterNames(n_Soigner);
		classe.AddMethod(&m_Soigner);
		static NkMethod m_Manque = NkMethod::MakeFromClassMember(static_cast<float (T::*)() const>(&T::Manque), "Manque",
																 RetourDe(static_cast<float (T::*)() const>(&T::Manque)));
		classe.AddMethod(&m_Manque);
		const_cast<NkType &>(NkTypeOf<T>()).SetClass(&classe);
		NkRegistry::Get().RegisterClass(&classe);
	}

	// monjeu::Poison : Un poison : il retire des points pendant un temps donné.
	inline ::nkentseu::reflection::NkClass &Classe_Poison() {
		static ::nkentseu::reflection::NkClass classe("monjeu::Poison", sizeof(::monjeu::Poison),
													  ::nkentseu::reflection::NkTypeOf<::monjeu::Poison>());
		return classe;
	}

	inline void Enregistrer_Poison() {
		using T = ::monjeu::Poison;
		using namespace ::nkentseu::reflection;
		NkClass &classe = Classe_Poison();
		static NkProperty p_degatsParS("degatsParS", NkTypeOf<decltype(T::degatsParS)>(), offsetof(T, degatsParS));
		p_degatsParS.SetTooltip("perd 12 points par seconde");
		classe.AddProperty(&p_degatsParS);
		static NkProperty p_resteS("resteS", NkTypeOf<decltype(T::resteS)>(), offsetof(T, resteS));
		p_resteS.SetTooltip("pendant 3 secondes");
		classe.AddProperty(&p_resteS);
		const_cast<NkType &>(NkTypeOf<T>()).SetClass(&classe);
		NkRegistry::Get().RegisterClass(&classe);
	}

} // namespace nkgen_monjeu

// À appeler UNE fois à l'initialisation du module (idempotent : NkClass et NkRegistry dédoublonnent).
inline void NkEnregistrer_monjeu() {
	nkgen_monjeu::Enregistrer_Vie();
	nkgen_monjeu::Enregistrer_Poison();
}
