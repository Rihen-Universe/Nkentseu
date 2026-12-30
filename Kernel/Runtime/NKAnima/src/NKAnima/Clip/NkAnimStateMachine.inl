/**
 * @file NkAnimStateMachine.inl
 * @brief La machine à états hiérarchique NkAnimStateMachine : paramètres, états et sous-machines, transitions
 *        et leurs conditions, mise à jour et mélange, positions de l'éditeur, sauvegarde et lecture.
 * @note Morceau de NkAnimation.cpp (découpé le 30/12/2026), inclus à la fin de son espace de noms anim : il se
 *       sert des fonctions internes (static) de NkAnimation.cpp, EvalSkeletalLocal et ApplySkeletonTwist ; il ne
 *       se compile pas seul et ne s'inclut nulle part ailleurs. Les déclarations restent dans NkAnimation.h.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

		// =========================================================================
		// NkAnimStateMachine
		// -------------------------------------------------------------------------
		// HIERARCHIQUE depuis le 2026-09-29. Jusque-la, la doc disait « HFSM » et
		// le code etait PLAT : un niveau, trois conditions, aucune sous-machine.
		// Les ajouts ne touchent pas le chemin plat : un etat de la racine, une
		// transition a une condition et de priorite 0 donnent les memes choix,
		// dans le meme ordre, que l'ancien Update (voir PickTransition).
		// =========================================================================

		// ── Parametres ───────────────────────────────────────────────────────────
		NkVector<NkAnimStateMachine::Param> &NkAnimStateMachine::Params() {
			return mParamOwner ? mParamOwner->mParams : mParams;
		}

		const NkVector<NkAnimStateMachine::Param> &NkAnimStateMachine::Params() const {
			return mParamOwner ? mParamOwner->mParams : mParams;
		}

		NkAnimStateMachine::Param *NkAnimStateMachine::FindParamPtr(const NkString &name, NkParamKind kind) {
			NkVector<Param> &ps = Params();
			for (uint32 i = 0; i < (uint32)ps.Size(); ++i) {
				if (ps[i].kind == kind && ps[i].name == name) {
					return &ps[i];
				}
			}
			return nullptr;
		}

		const NkAnimStateMachine::Param *NkAnimStateMachine::FindParamPtr(const NkString &name,
																		  NkParamKind kind) const {
			const NkVector<Param> &ps = Params();
			for (uint32 i = 0; i < (uint32)ps.Size(); ++i) {
				if (ps[i].kind == kind && ps[i].name == name) {
					return &ps[i];
				}
			}
			return nullptr;
		}

		NkAnimStateMachine::Param &NkAnimStateMachine::DeclareParamRef(const NkString &name, NkParamKind kind) {
			if (Param *p = FindParamPtr(name, kind)) {
				return *p;
			}
			Param p;
			p.name = name;
			p.kind = kind;
			Params().PushBack(p);
			return Params()[Params().Size() - 1];
		}

		void NkAnimStateMachine::DeclareParam(const NkString &name, NkParamKind kind, float32 defaultValue) {
			Param &p = DeclareParamRef(name, kind);
			p.defaultValue = defaultValue;
			p.value = defaultValue;
		}

		void NkAnimStateMachine::SetBool(const NkString &name, bool v) {
			DeclareParamRef(name, NkParamKind::NK_ParamKind_Bool).value = v ? 1.f : 0.f;
		}

		void NkAnimStateMachine::SetFloat(const NkString &name, float32 v) {
			DeclareParamRef(name, NkParamKind::NK_ParamKind_Float).value = v;
		}

		float32 NkAnimStateMachine::GetFloat(const NkString &name) const {
			const Param *p = FindParamPtr(name, NkParamKind::NK_ParamKind_Float);
			return p ? p->value : 0.f;
		}

		bool NkAnimStateMachine::GetBool(const NkString &name) const {
			const Param *p = FindParamPtr(name, NkParamKind::NK_ParamKind_Bool);
			return p && p->value != 0.f;
		}

		void NkAnimStateMachine::SetTrigger(const NkString &name) {
			DeclareParamRef(name, NkParamKind::NK_ParamKind_Trigger).value = 1.f;
		}

		void NkAnimStateMachine::ResetTrigger(const NkString &name) {
			if (Param *p = FindParamPtr(name, NkParamKind::NK_ParamKind_Trigger)) {
				p->value = 0.f;
			}
		}

		bool NkAnimStateMachine::GetTrigger(const NkString &name) const {
			const Param *p = FindParamPtr(name, NkParamKind::NK_ParamKind_Trigger);
			return p && p->value != 0.f;
		}

		uint32 NkAnimStateMachine::GetParamCount() const {
			return (uint32)Params().Size();
		}

		const NkString &NkAnimStateMachine::GetParamName(uint32 i) const {
			static NkString sEmpty;
			return i < (uint32)Params().Size() ? Params()[i].name : sEmpty;
		}

		NkAnimStateMachine::NkParamKind NkAnimStateMachine::GetParamKind(uint32 i) const {
			return i < (uint32)Params().Size() ? Params()[i].kind : NkParamKind::NK_ParamKind_Float;
		}

		float32 NkAnimStateMachine::GetParamValue(uint32 i) const {
			return i < (uint32)Params().Size() ? Params()[i].value : 0.f;
		}

		void NkAnimStateMachine::SetParamValue(uint32 i, float32 v) {
			if (i < (uint32)Params().Size()) {
				Params()[i].value = v;
			}
		}

		int32 NkAnimStateMachine::FindParam(const NkString &name, NkParamKind kind) const {
			const NkVector<Param> &ps = Params();
			for (uint32 i = 0; i < (uint32)ps.Size(); ++i) {
				if (ps[i].kind == kind && ps[i].name == name) {
					return (int32)i;
				}
			}
			return -1;
		}

		void NkAnimStateMachine::ResetParams() {
			NkVector<Param> &ps = Params();
			for (uint32 i = 0; i < (uint32)ps.Size(); ++i) {
				ps[i].value = ps[i].defaultValue;
			}
		}

		bool NkAnimStateMachine::ShareParametersWith(NkAnimStateMachine *owner) {
			if (owner == nullptr) {
				mParamOwner = nullptr;
				return true;
			}
			// On remonte au VRAI proprietaire : une chaine a -> b -> c lirait
			// sinon les parametres de b, qui ne sont plus les siens.
			NkAnimStateMachine *root = owner->mParamOwner ? owner->mParamOwner : owner;
			if (root == this) {
				logger.Errorf("[NkAnimSM] ShareParametersWith refuse : cycle de partage\n");
				return false;
			}
			mParamOwner = root;
			return true;
		}

		// ── Structure ────────────────────────────────────────────────────────────
		bool NkAnimStateMachine::ValidParent(int32 parent) const {
			if (parent == NK_ROOT) {
				return true;
			}
			return parent >= 0 && parent < (int32)mStates.Size() && mStates[(uint32)parent].composite;
		}

		int32 NkAnimStateMachine::AddStateImpl(int32 parent, const NkString &name, bool composite) {
			if (!ValidParent(parent)) {
				logger.Errorf("[NkAnimSM] '%s' refuse : le parent %d n'est pas une sous-machine\n", name.CStr(),
							  parent);
				return -1;
			}
			const int32 depth = (parent == NK_ROOT) ? 0 : mStates[(uint32)parent].depth + 1;
			if (depth >= NK_MAX_DEPTH) {
				logger.Errorf("[NkAnimSM] '%s' refuse : profondeur %d > NK_MAX_DEPTH\n", name.CStr(), depth);
				return -1;
			}
			State s;
			s.name = name;
			s.parent = parent;
			s.depth = depth;
			s.composite = composite;
			mStates.PushBack(s);
			const int32 idx = (int32)mStates.Size() - 1;
			// Tant que rien n'a demarre, la feuille courante SUIT la definition :
			// c'est ce que faisait l'ancien « premier AddState = etat courant »,
			// generalise a une racine dont le premier etat est une sous-machine.
			if (!mStarted) {
				mCurrent = ResolveLeaf(NK_ROOT);
			}
			return idx;
		}

		int32 NkAnimStateMachine::AddState(const NkString &name, const NkAnimationClip *clip) {
			return AddState(NK_ROOT, name, clip);
		}

		int32 NkAnimStateMachine::AddState(const NkString &name, NkBlendTree1D *tree) {
			return AddState(NK_ROOT, name, tree);
		}

		int32 NkAnimStateMachine::AddState(const NkString &name, NkBlendTree2D *tree2d) {
			return AddState(NK_ROOT, name, tree2d);
		}

		int32 NkAnimStateMachine::AddState(int32 parent, const NkString &name, const NkAnimationClip *clip) {
			const int32 idx = AddStateImpl(parent, name, false);
			if (idx >= 0) {
				mStates[(uint32)idx].clip = clip;
				mStates[(uint32)idx].refKind = 1;
				mStates[(uint32)idx].ref = clip ? clip->name : NkString();
			}
			return idx;
		}

		int32 NkAnimStateMachine::AddState(int32 parent, const NkString &name, NkBlendTree1D *tree) {
			const int32 idx = AddStateImpl(parent, name, false);
			if (idx >= 0) {
				mStates[(uint32)idx].tree = tree;
				mStates[(uint32)idx].refKind = 2;
				mStates[(uint32)idx].ref = tree ? tree->name : NkString();
			}
			return idx;
		}

		int32 NkAnimStateMachine::AddState(int32 parent, const NkString &name, NkBlendTree2D *tree2d) {
			const int32 idx = AddStateImpl(parent, name, false);
			if (idx >= 0) {
				mStates[(uint32)idx].tree2d = tree2d;
				mStates[(uint32)idx].refKind = 3;
				mStates[(uint32)idx].ref = tree2d ? tree2d->name : NkString();
			}
			return idx;
		}

		int32 NkAnimStateMachine::AddEmptyState(const NkString &name, int32 parent) {
			return AddStateImpl(parent, name, false);
		}

		int32 NkAnimStateMachine::AddSubMachine(const NkString &name, int32 parent) {
			return AddStateImpl(parent, name, true);
		}

		bool NkAnimStateMachine::SetEntryState(int32 machine, int32 state) {
			if (!ValidParent(machine) || state < 0 || state >= (int32)mStates.Size() ||
				mStates[(uint32)state].parent != machine) {
				logger.Errorf("[NkAnimSM] SetEntryState refuse : %d n'est pas un enfant direct de %d\n", state,
							  machine);
				return false;
			}
			if (machine == NK_ROOT) {
				mRootEntry = state;
			} else {
				mStates[(uint32)machine].entry = state;
			}
			if (!mStarted) {
				mCurrent = ResolveLeaf(NK_ROOT);
			}
			return true;
		}

		int32 NkAnimStateMachine::EntryOf(int32 machine) const {
			const int32 explicitEntry =
				(machine == NK_ROOT)
					? mRootEntry
					: ((machine >= 0 && machine < (int32)mStates.Size()) ? mStates[(uint32)machine].entry : -1);
			if (explicitEntry >= 0 && explicitEntry < (int32)mStates.Size() &&
				mStates[(uint32)explicitEntry].parent == machine) {
				return explicitEntry;
			}
			for (uint32 i = 0; i < (uint32)mStates.Size(); ++i) {
				if (mStates[i].parent == machine) {
					return (int32)i;
				}
			}
			return -1;
		}

		int32 NkAnimStateMachine::GetEntryState(int32 machine) const {
			return ValidParent(machine) ? EntryOf(machine) : -1;
		}

		int32 NkAnimStateMachine::ResolveLeaf(int32 state) const {
			int32 s = (state == NK_ROOT) ? EntryOf(NK_ROOT) : state;
			// La descente est bornee par la profondeur : une definition qu'on
			// aurait corrompue (entree qui remonte) ne peut pas boucler.
			for (int32 guard = 0; guard <= NK_MAX_DEPTH; ++guard) {
				if (s < 0 || s >= (int32)mStates.Size() || !mStates[(uint32)s].composite) {
					return s;
				}
				const int32 e = EntryOf(s);
				if (e < 0) {
					return s; // sous-machine vide : elle tient lieu d'etat vide
				}
				s = e;
			}
			return s;
		}

		void NkAnimStateMachine::SetStateTag(int32 state, int32 tag) {
			if (state >= 0 && state < (int32)mStates.Size()) {
				mStates[(uint32)state].tag = tag;
			}
		}

		int32 NkAnimStateMachine::GetStateTag(int32 state) const {
			return (state >= 0 && state < (int32)mStates.Size()) ? mStates[(uint32)state].tag : 0;
		}

		const NkString &NkAnimStateMachine::GetStateName(int32 state) const {
			static NkString sEmpty;
			return (state >= 0 && state < (int32)mStates.Size()) ? mStates[(uint32)state].name : sEmpty;
		}

		int32 NkAnimStateMachine::GetStateParent(int32 state) const {
			return (state >= 0 && state < (int32)mStates.Size()) ? mStates[(uint32)state].parent : NK_ROOT;
		}

		int32 NkAnimStateMachine::GetStateDepth(int32 state) const {
			return (state >= 0 && state < (int32)mStates.Size()) ? mStates[(uint32)state].depth : -1;
		}

		// ── Lecture complete pour un editeur (2026-10-01) ────────────────────────
		uint8 NkAnimStateMachine::GetStateRefKind(int32 state) const {
			return (state >= 0 && state < (int32)mStates.Size()) ? mStates[(uint32)state].refKind : (uint8)0;
		}

		const NkString &NkAnimStateMachine::GetStateRef(int32 state) const {
			static NkString sEmpty;
			return (state >= 0 && state < (int32)mStates.Size()) ? mStates[(uint32)state].ref : sEmpty;
		}

		void NkAnimStateMachine::SetStateClipRef(int32 state, const NkString &clipName, const NkAnimationClip *clip) {
			if (state < 0 || state >= (int32)mStates.Size() || mStates[(uint32)state].composite) {
				return;
			}
			State &st = mStates[(uint32)state];
			st.refKind = clipName.Empty() && clip == nullptr ? (uint8)0 : (uint8)1;
			st.ref = clipName;
			st.clip = clip;
			st.tree = nullptr;
			st.tree2d = nullptr;
		}

		void NkAnimStateMachine::SetStateBlendRef(int32 state, const NkString &spaceName, uint8 dims) {
			if (state < 0 || state >= (int32)mStates.Size() || mStates[(uint32)state].composite) {
				return;
			}
			State &st = mStates[(uint32)state];
			st.refKind = spaceName.Empty() ? (uint8)0 : (dims >= 2 ? (uint8)3 : (uint8)2);
			st.ref = spaceName;
			st.clip = nullptr;
			st.tree = nullptr;
			st.tree2d = nullptr;
		}

		int32 NkAnimStateMachine::GetTransitionFrom(uint32 t) const {
			return t < (uint32)mTransitions.Size() ? mTransitions[t].from : -1;
		}

		int32 NkAnimStateMachine::GetTransitionTo(uint32 t) const {
			return t < (uint32)mTransitions.Size() ? mTransitions[t].to : -1;
		}

		bool NkAnimStateMachine::IsAnyStateTransition(uint32 t) const {
			return t < (uint32)mTransitions.Size() && mTransitions[t].any;
		}

		int32 NkAnimStateMachine::GetTransitionScope(uint32 t) const {
			return t < (uint32)mTransitions.Size() ? mTransitions[t].scope : NK_ROOT;
		}

		float32 NkAnimStateMachine::GetTransitionFade(uint32 t) const {
			return t < (uint32)mTransitions.Size() ? mTransitions[t].fadeDur : 0.f;
		}

		int32 NkAnimStateMachine::GetTransitionPriority(uint32 t) const {
			return t < (uint32)mTransitions.Size() ? mTransitions[t].priority : 0;
		}

		uint32 NkAnimStateMachine::GetConditionCount(uint32 t) const {
			return t < (uint32)mTransitions.Size() ? (uint32)mTransitions[t].conds.Size() : 0u;
		}

		bool NkAnimStateMachine::GetCondition(uint32 t, uint32 k, NkString &param, NkCondKind &kind,
											  float32 &threshold) const {
			if (t >= (uint32)mTransitions.Size() || k >= (uint32)mTransitions[t].conds.Size()) {
				return false;
			}
			const Condition &c = mTransitions[t].conds[k];
			param = c.param;
			kind = c.kind;
			threshold = c.threshold;
			return true;
		}

		float32 NkAnimStateMachine::GetParamDefault(uint32 i) const {
			return i < (uint32)Params().Size() ? Params()[i].defaultValue : 0.f;
		}

		// ── Disposition dans l'editeur (2026-10-01) ──────────────────────────────
		void NkAnimStateMachine::SetStatePosition(int32 state, float32 x, float32 y) {
			if (state >= 0 && state < (int32)mStates.Size()) {
				State &st = mStates[(uint32)state];
				st.edX = x;
				st.edY = y;
				st.edPlaced = true;
			}
		}

		bool NkAnimStateMachine::GetStatePosition(int32 state, float32 &x, float32 &y) const {
			if (state < 0 || state >= (int32)mStates.Size() || !mStates[(uint32)state].edPlaced) {
				return false;
			}
			x = mStates[(uint32)state].edX;
			y = mStates[(uint32)state].edY;
			return true;
		}

		void NkAnimStateMachine::SetPseudoPosition(int32 machine, int32 pseudo, float32 x, float32 y) {
			if (pseudo < 0 || pseudo > 1 || (machine != NK_ROOT && !IsSubMachine(machine))) {
				return;
			}
			Pseudo *p = nullptr;
			for (uint32 i = 0; i < (uint32)mPseudos.Size(); ++i) {
				if (mPseudos[i].machine == machine) {
					p = &mPseudos[i];
				}
			}
			if (p == nullptr) {
				Pseudo n;
				n.machine = machine;
				mPseudos.PushBack(n);
				p = &mPseudos[mPseudos.Size() - 1];
			}
			p->x[pseudo] = x;
			p->y[pseudo] = y;
			p->placed[pseudo] = true;
		}

		bool NkAnimStateMachine::GetPseudoPosition(int32 machine, int32 pseudo, float32 &x, float32 &y) const {
			for (uint32 i = 0; pseudo >= 0 && pseudo <= 1 && i < (uint32)mPseudos.Size(); ++i) {
				if (mPseudos[i].machine == machine && mPseudos[i].placed[pseudo]) {
					x = mPseudos[i].x[pseudo];
					y = mPseudos[i].y[pseudo];
					return true;
				}
			}
			return false;
		}

		bool NkAnimStateMachine::IsSubMachine(int32 state) const {
			return state >= 0 && state < (int32)mStates.Size() && mStates[(uint32)state].composite;
		}

		int32 NkAnimStateMachine::FindState(const NkString &nameOrPath) const {
			const char *p = nameOrPath.CStr();
			bool path = false;
			for (const char *q = p; *q; ++q) {
				if (*q == '/') {
					path = true;
					break;
				}
			}
			if (!path) {
				for (uint32 i = 0; i < (uint32)mStates.Size(); ++i) {
					if (mStates[i].name == nameOrPath) {
						return (int32)i;
					}
				}
				return -1;
			}
			// Un chemin : chaque segment est cherche parmi les enfants du precedent.
			int32 parent = NK_ROOT;
			int32 found = -1;
			while (*p) {
				const char *end = p;
				while (*end && *end != '/') {
					++end;
				}
				const NkString seg(p, (usize)(end - p));
				found = -1;
				for (uint32 i = 0; i < (uint32)mStates.Size(); ++i) {
					if (mStates[i].parent == parent && mStates[i].name == seg) {
						found = (int32)i;
						break;
					}
				}
				if (found < 0) {
					return -1;
				}
				parent = found;
				p = *end ? end + 1 : end;
			}
			return found;
		}

		// ── Transitions ──────────────────────────────────────────────────────────
		void NkAnimStateMachine::AddTransition(int32 from, int32 to, const NkString &paramName, NkCondKind kind,
											   float32 threshold, float32 fadeDur) {
			// L'API plate est UNE transition a UNE condition, de priorite 0. Tout
			// from < 0 etait « depuis n'importe ou » (le test etait from >= 0) :
			// on le garde tel quel, -2 compris.
			const int32 t = AddTransitionEx(from, to, fadeDur, 0);
			AddCondition(t, paramName, kind, threshold);
		}

		int32 NkAnimStateMachine::AddTransitionEx(int32 from, int32 to, float32 fadeDur, int32 priority) {
			Transition tr;
			tr.from = from;
			tr.to = to;
			tr.any = from < 0;
			tr.scope = NK_ROOT;
			tr.fadeDur = fadeDur;
			tr.priority = priority;
			mTransitions.PushBack(tr);
			return (int32)mTransitions.Size() - 1;
		}

		int32 NkAnimStateMachine::AddAnyStateTransition(int32 scope, int32 to, float32 fadeDur, int32 priority) {
			if (!ValidParent(scope)) {
				logger.Errorf("[NkAnimSM] AddAnyStateTransition refuse : %d n'est pas une sous-machine\n", scope);
				return -1;
			}
			Transition tr;
			tr.from = -1;
			tr.to = to;
			tr.any = true;
			tr.scope = scope;
			tr.fadeDur = fadeDur;
			tr.priority = priority;
			mTransitions.PushBack(tr);
			return (int32)mTransitions.Size() - 1;
		}

		bool NkAnimStateMachine::AddCondition(int32 transition, const NkString &param, NkCondKind kind,
											  float32 threshold) {
			if (transition < 0 || transition >= (int32)mTransitions.Size()) {
				return false;
			}
			Condition c;
			c.param = param;
			c.kind = kind;
			c.threshold = threshold;
			mTransitions[(uint32)transition].conds.PushBack(c);
			switch (kind) {
				case NkCondKind::NK_CondKind_Bool_True:
				case NkCondKind::NK_CondKind_Bool_False:
					DeclareParamRef(param, NkParamKind::NK_ParamKind_Bool);
					break;
				case NkCondKind::NK_CondKind_Float_Greater:
				case NkCondKind::NK_CondKind_Float_Less:
					DeclareParamRef(param, NkParamKind::NK_ParamKind_Float);
					break;
				case NkCondKind::NK_CondKind_Trigger:
					DeclareParamRef(param, NkParamKind::NK_ParamKind_Trigger);
					break;
				case NkCondKind::NK_CondKind_Time_In_State:
					break; // aucun parametre : c'est l'horloge de la machine
			}
			return true;
		}

		bool NkAnimStateMachine::CondTrue(const Condition &c, int32 source) const {
			switch (c.kind) {
				case NkCondKind::NK_CondKind_Bool_True: {
					const Param *p = FindParamPtr(c.param, NkParamKind::NK_ParamKind_Bool);
					return p && p->value != 0.f;
				}
				case NkCondKind::NK_CondKind_Bool_False: {
					const Param *p = FindParamPtr(c.param, NkParamKind::NK_ParamKind_Bool);
					return !(p && p->value != 0.f);
				}
				case NkCondKind::NK_CondKind_Trigger: {
					const Param *p = FindParamPtr(c.param, NkParamKind::NK_ParamKind_Trigger);
					return p && p->value != 0.f;
				}
				case NkCondKind::NK_CondKind_Time_In_State: {
					const float32 t = GetTimeInState(source);
					return t >= 0.f && t >= c.threshold;
				}
				default: {
					const Param *p = FindParamPtr(c.param, NkParamKind::NK_ParamKind_Float);
					const float32 v = p ? p->value : 0.f;
					return (c.kind == NkCondKind::NK_CondKind_Float_Greater) ? (v > c.threshold) : (v < c.threshold);
				}
			}
		}

		// ── Chemin actif ─────────────────────────────────────────────────────────
		int32 NkAnimStateMachine::BuildPath(int32 leaf, int32 *path) const {
			if (leaf < 0 || leaf >= (int32)mStates.Size()) {
				return 0;
			}
			const int32 n = mStates[(uint32)leaf].depth + 1;
			int32 s = leaf;
			for (int32 d = n - 1; d >= 0 && s >= 0; --d) {
				path[d] = s;
				s = mStates[(uint32)s].parent;
			}
			return n;
		}

		bool NkAnimStateMachine::IsInState(int32 state) const {
			if (state < 0 || state >= (int32)mStates.Size()) {
				return false;
			}
			int32 path[NK_MAX_DEPTH];
			const int32 n = BuildPath(mCurrent, path);
			const int32 d = mStates[(uint32)state].depth;
			return d < n && path[d] == state;
		}

		float32 NkAnimStateMachine::GetTimeInState(int32 state) const {
			if (!IsInState(state)) {
				return -1.f;
			}
			return mClock - mEnteredAt[mStates[(uint32)state].depth];
		}

		NkString NkAnimStateMachine::GetCurrentPath() const {
			int32 path[NK_MAX_DEPTH];
			const int32 n = BuildPath(mCurrent, path);
			NkString out;
			for (int32 d = 0; d < n; ++d) {
				if (d > 0) {
					out.Append("/");
				}
				out.Append(mStates[(uint32)path[d]].name.CStr());
			}
			return out;
		}

		// (10/12/2026) Les mutations de banc de la machine a etats (NkAnimStateMachineMutation).
		namespace {
			uint32 gAnimStateMachineMutations = 0u;
		} // namespace

		void NkAnimStateMachineSetMutations(uint32 bits) noexcept {
			gAnimStateMachineMutations = bits;
		}

		uint32 NkAnimStateMachineMutations() noexcept {
			return gAnimStateMachineMutations;
		}

		void NkAnimStateMachine::MarkEntered(int32 from, int32 to, float32 since) {
			int32 pa[NK_MAX_DEPTH];
			int32 pb[NK_MAX_DEPTH];
			const int32 na = BuildPath(from, pa);
			const int32 count = BuildPath(to, pb);
			// Les niveaux communs aux deux chemins n'ont pas change d'etat : leur
			// temps continue (passer de idle a marche ne remet pas « Sol » a zero).
			int32 d = 0;
			while (d < na && d < count && pa[d] == pb[d]) {
				++d;
			}
			for (; d < NK_MAX_DEPTH; ++d) {
				// mEnteredAt[d] = mClock; (avant le 10/12/2026 : l'entree datee de la fin du fondu)
				mEnteredAt[d] = mClock - since;
			}
		}

		void NkAnimStateMachine::EnsureStarted() {
			if (mStarted && mCurrent >= 0 && mCurrent < (int32)mStates.Size()) {
				return;
			}
			const int32 leaf =
				(mCurrent >= 0 && mCurrent < (int32)mStates.Size()) ? ResolveLeaf(mCurrent) : ResolveLeaf(NK_ROOT);
			mCurrent = leaf;
			if (mCurrent < 0) {
				return;
			}
			mStarted = true;
			for (int32 d = 0; d < NK_MAX_DEPTH; ++d) {
				mEnteredAt[d] = mClock;
			}
		}

		void NkAnimStateMachine::ForceState(int32 idx) {
			if (idx >= 0 && idx < (int32)mStates.Size()) {
				const int32 prev = mCurrent;
				mCurrent = ResolveLeaf(idx);
				mNext = -1;
				mFadeT = 0.f;
				if (!mStarted) {
					mStarted = true;
					for (int32 d = 0; d < NK_MAX_DEPTH; ++d) {
						mEnteredAt[d] = mClock;
					}
				} else {
					MarkEntered(prev, mCurrent);
				}
			}
		}

		void NkAnimStateMachine::Reset() {
			mNext = -1;
			mFadeT = 0.f;
			mFadeDur = 0.f;
			mCurrent = ResolveLeaf(NK_ROOT);
			mStarted = mCurrent >= 0;
			for (int32 d = 0; d < NK_MAX_DEPTH; ++d) {
				mEnteredAt[d] = mClock;
			}
			if (mCurrent >= 0) {
				mStates[(uint32)mCurrent].time = 0.f;
			}
		}

		const NkString &NkAnimStateMachine::GetCurrentStateName() const {
			static NkString sEmpty;
			return (mCurrent >= 0 && mCurrent < (int32)mStates.Size()) ? mStates[(uint32)mCurrent].name : sEmpty;
		}

		bool NkAnimStateMachine::SetTransitionCurve(int32 t, NkFadeCurve curve) {
			if (t < 0 || t >= (int32)mTransitions.Size() || (uint8)curve >= (uint8)NkFadeCurve::NK_FadeCurve_Count) {
				return false;
			}
			mTransitions[(uint32)t].curve = curve;
			return true;
		}

		NkFadeCurve NkAnimStateMachine::GetTransitionCurve(uint32 t) const {
			return t < (uint32)mTransitions.Size() ? mTransitions[t].curve : NkFadeCurve::NK_FadeCurve_Linear;
		}

		int32 NkAnimStateMachine::FindTransitionTo(int32 from, int32 to) const {
			if (from < 0 || to < 0 || from >= (int32)mStates.Size()) {
				return -1;
			}
			int32 path[NK_MAX_DEPTH];
			const int32 n = BuildPath(from, path);
			for (uint32 i = 0; i < (uint32)mTransitions.Size(); ++i) {
				const Transition &tr = mTransitions[i];
				if (ResolveLeaf(tr.to) != to) {
					continue;
				}
				for (int32 k = 0; k < n; ++k) {
					if ((!tr.any && tr.from == path[k]) || (tr.any && (tr.scope == NK_ROOT || tr.scope == path[k]))) {
						return (int32)i;
					}
				}
			}
			return -1;
		}

		float32 NkAnimStateMachine::GetFadeWeight() const {
			if (mNext < 0 || mFadeDur <= 0.f) {
				return 0.f;
			}
			return 1.f - (mFadeT > 0.f ? mFadeT / mFadeDur : 0.f);
		}

		int32 NkAnimStateMachine::PickTransition() const {
			int32 path[NK_MAX_DEPTH];
			const int32 n = BuildPath(mCurrent, path);
			auto onPath = [&](int32 s) {
				if (s < 0 || s >= (int32)mStates.Size()) {
					return false;
				}
				const int32 d = mStates[(uint32)s].depth;
				return d < n && path[d] == s;
			};
			int32 best = -1;
			int32 bestPrio = 0;
			int32 bestDepth = 0;
			for (uint32 i = 0; i < (uint32)mTransitions.Size(); i++) {
				const Transition &tr = mTransitions[i];
				// Cible hors bornes, ou deja active (l'ancien « tr.to == mCurrent »,
				// etendu aux ancetres : une any-state vers « Air » ne doit pas
				// re-entrer dans Air a chaque trame passee dedans).
				if (tr.to < 0 || tr.to >= (int32)mStates.Size() || onPath(tr.to)) {
					continue;
				}
				int32 depth = 0;
				int32 source = mCurrent;
				if (tr.any) {
					if (tr.scope != NK_ROOT && !onPath(tr.scope)) {
						continue;
					}
					depth = (tr.scope == NK_ROOT) ? 0 : mStates[(uint32)tr.scope].depth + 1;
					source = depth < n ? path[depth] : mCurrent;
				} else {
					if (!onPath(tr.from)) {
						continue;
					}
					depth = mStates[(uint32)tr.from].depth;
					source = tr.from;
				}
				// Strictement meilleure seulement : a egalite, la premiere ajoutee
				// garde la place — c'est le `break` de l'ancienne boucle.
				if (best >= 0 && !(tr.priority > bestPrio || (tr.priority == bestPrio && depth < bestDepth))) {
					continue;
				}
				bool ok = true;
				for (uint32 k = 0; k < (uint32)tr.conds.Size() && ok; ++k) {
					ok = CondTrue(tr.conds[k], source);
				}
				if (!ok) {
					continue;
				}
				best = (int32)i;
				bestPrio = tr.priority;
				bestDepth = depth;
			}
			return best;
		}

		void NkAnimStateMachine::EvalState(int32 idx, float32 dt, NkAnimationState &out, NkVector<NkMat4f> &outLocal,
										   const NkAnimationClip *&outSkel) {
			outLocal.Clear();
			outSkel = nullptr;
			State &st = mStates[(uint32)idx];
			if (st.tree) {
				st.tree->Update(dt);
				out = st.tree->GetState();
				outLocal = st.tree->GetLocalPose();
				outSkel = st.tree->GetSkeletonClip();
				return;
			}
			if (st.tree2d) {
				st.tree2d->Update(dt);
				out = st.tree2d->GetState();
				outLocal = st.tree2d->GetLocalPose();
				outSkel = st.tree2d->GetSkeletonClip();
				return;
			}
			if (!st.clip) {
				// (01/10 soir) Un etat designe par son NOM (clip ou arbre que le
				// consommateur resout lui-meme, Unkeny) : son temps AVANCE quand
				// meme, pour qu'un melangeur externe (Blend/NkAnimMix.h) sache ou en
				// est le clip. Sans clip, rien d'autre ne le lit.
				st.time += dt;
				return;
			}
			st.time += dt;
			const float32 dur = st.clip->duration > 1e-4f ? st.clip->duration : 1.f;
			st.time -= floorf(st.time / dur) * dur;
			// Pose squelette (+ morphs) — les tracks materiau/camera ne sont pas
			// evaluees par la state machine v1.
			out.boneMatrices.Resize(st.clip->boneCount);
			if (st.clip->skeletalLocal && !st.clip->jointTopo.Empty()) {
				EvalSkeletalLocal(st.clip, st.time, outLocal);
				outSkel = st.clip;
				out.boneMatrices = outLocal;
				st.clip->ApplyFKSkinning(out.boneMatrices);
			} else {
				for (uint32 i = 0; i < st.clip->boneCount; i++)
					out.boneMatrices[i] = (i < (uint32)st.clip->boneTracks.Size() && !st.clip->boneTracks[i].Empty())
											  ? st.clip->boneTracks[i].Evaluate(st.time)
											  : NkMat4f::Identity();
			}
			out.morphWeights.Resize((uint32)st.clip->morphTracks.Size(), 0.f);
			for (uint32 i = 0; i < (uint32)st.clip->morphTracks.Size(); i++)
				out.morphWeights[i] = st.clip->morphTracks[i].Evaluate(st.time);
		}

		void NkAnimStateMachine::Update(float32 dt) {
			EnsureStarted();
			if (mCurrent < 0 || mCurrent >= (int32)mStates.Size())
				return;
			mClock += dt;

			// Transitions (pas de re-trigger pendant un fondu).
			if (mNext < 0) {
				const int32 t = PickTransition();
				if (t >= 0) {
					const Transition &tr = mTransitions[(uint32)t];
					// Les declencheurs de CETTE transition sont consommes, et eux
					// seuls : un « saut » pose en meme temps qu'un « attaque » ne
					// perd pas l'attaque.
					for (uint32 k = 0; k < (uint32)tr.conds.Size(); ++k) {
						if (tr.conds[k].kind == NkCondKind::NK_CondKind_Trigger) {
							ResetTrigger(tr.conds[k].param);
						}
					}
					const int32 target = ResolveLeaf(tr.to);
					if (target >= 0 && target != mCurrent) {
						mNext = target;
						mFadeDur = tr.fadeDur > 1e-3f ? tr.fadeDur : 1e-3f;
						mFadeT = mFadeDur;
						mFadeCurve = tr.curve;
						mStates[(uint32)mNext].time = 0.f; // repart du debut
						if (mTransitionCb)
							mTransitionCb(mStates[(uint32)mCurrent].name, mStates[(uint32)mNext].name,
										  /*finished=*/false);
					}
				}
			}

			const NkAnimationClip *skelA = nullptr;
			EvalState(mCurrent, dt, mState, mLocalA, skelA);

			if (mNext >= 0) {
				const NkAnimationClip *skelB = nullptr;
				EvalState(mNext, dt, mNextState, mLocalB, skelB);
				mFadeT -= dt;
				// 0 -> 1, par la COURBE de la transition (lineaire par defaut).
				const float32 w = NkFadeWeight(1.f - (mFadeT > 0.f ? mFadeT / mFadeDur : 0.f), mFadeCurve);
				// Crossfade BONE-LOCAL si les deux etats exposent leur pose locale
				// sur le meme squelette : blend TRS par os PUIS un seul FK —
				// correct sur les rotations. Sinon fallback lerp matriciel des
				// matrices de skinning (fondus courts).
				const bool localOK = !mLocalA.Empty() && !mLocalB.Empty() && skelA && mLocalA.Size() == mLocalB.Size();
				if (localOK) {
					const uint32 bc = (uint32)mLocalA.Size();
					mState.boneMatrices.Resize(bc);
					for (uint32 i = 0; i < bc; i++)
						mState.boneMatrices[i] = NkBlendLocalTRS(mLocalA[i], mLocalB[i], w);
					skelA->ApplyFKSkinning(mState.boneMatrices);
				} else {
					const uint32 bc = (uint32)mState.boneMatrices.Size();
					const uint32 bn = (uint32)mNextState.boneMatrices.Size();
					for (uint32 i = 0; i < bc && i < bn; i++) {
						NkMat4f &a = mState.boneMatrices[i];
						const NkMat4f &b = mNextState.boneMatrices[i];
						for (int r = 0; r < 4; r++)
							for (int c = 0; c < 4; c++)
								a[r][c] = a[r][c] + (b[r][c] - a[r][c]) * w;
					}
				}
				const uint32 mc = (uint32)mState.morphWeights.Size();
				const uint32 mn = (uint32)mNextState.morphWeights.Size();
				for (uint32 i = 0; i < mc && i < mn; i++)
					mState.morphWeights[i] += (mNextState.morphWeights[i] - mState.morphWeights[i]) * w;
				if (mFadeT <= 0.f) {
					const int32 prev = mCurrent;
					mCurrent = mNext;
					mNext = -1;
					// MarkEntered(prev, mCurrent);
					// (10/12/2026) Le clip d'arrivee a deja joue tout le fondu (mFadeDur - mFadeT : le fondu, plus le
					// depassement du dernier pas) : l'entree est datee de son DEBUT, et NK_CondKind_Time_In_State
					// compte depuis le debut du clip (le temps de sortie de Unity). Mutation de banc : l'ancienne date,
					// la fin du fondu.
					const bool sinceFadeEnd =
						(gAnimStateMachineMutations & NK_AnimStateMachineMutation_Exit_From_Fade_End) != 0u;
					MarkEntered(prev, mCurrent, sinceFadeEnd ? 0.f : mFadeDur - mFadeT);
					if (mTransitionCb)
						mTransitionCb(mStates[(uint32)prev].name, mStates[(uint32)mCurrent].name,
									  /*finished=*/true);
				}
			}
			// (08/12/2026) Les os de torsion APRES l'etat, le fondu et la FK : la liaison inverse
			// est celle du squelette de l'etat courant (skelA), sinon celle du clip de l'etat (matrices de peau
			// directes).
			const NkAnimationClip *refTorsion = skelA;
			if (refTorsion == nullptr && mCurrent >= 0 && mCurrent < (int32)mStates.Size()) {
				refTorsion = mStates[(uint32)mCurrent].clip;
			}
			ApplySkeletonTwist(mTwist, refTorsion, mState);
		}

		// ── Etat d'execution ─────────────────────────────────────────────────────
		NkAnimStateMachine::NkRuntime NkAnimStateMachine::GetRuntime() const {
			NkRuntime rt;
			rt.current = mStarted ? mCurrent : -1;
			rt.next = mNext;
			rt.fadeT = mFadeT;
			rt.fadeDur = mFadeDur;
			rt.clock = mClock;
			rt.currentTime = (mCurrent >= 0 && mCurrent < (int32)mStates.Size()) ? mStates[(uint32)mCurrent].time : 0.f;
			rt.nextTime = (mNext >= 0 && mNext < (int32)mStates.Size()) ? mStates[(uint32)mNext].time : 0.f;
			for (int32 d = 0; d < NK_MAX_DEPTH; ++d) {
				rt.enteredAt[d] = mEnteredAt[d];
			}
			return rt;
		}

		void NkAnimStateMachine::SetRuntime(const NkRuntime &rt) {
			const int32 n = (int32)mStates.Size();
			const bool curOK = rt.current >= 0 && rt.current < n && !mStates[(uint32)rt.current].composite;
			const bool nextOK = rt.next < 0 || (rt.next < n && !mStates[(uint32)rt.next].composite);
			mClock = rt.clock;
			for (int32 d = 0; d < NK_MAX_DEPTH; ++d) {
				mEnteredAt[d] = rt.enteredAt[d];
			}
			if (!curOK || !nextOK) {
				// Pas demarree, ou un etat que le modele n'a plus : on repart de
				// l'entree. Lire un index perime donnerait un etat quelconque.
				mStarted = false;
				mCurrent = ResolveLeaf(NK_ROOT);
				mNext = -1;
				mFadeT = 0.f;
				mFadeDur = 0.f;
				return;
			}
			mStarted = true;
			mCurrent = rt.current;
			mNext = rt.next;
			mFadeT = rt.fadeT;
			mFadeDur = rt.fadeDur;
			mStates[(uint32)mCurrent].time = rt.currentTime;
			if (mNext >= 0) {
				mStates[(uint32)mNext].time = rt.nextTime;
			}
		}

		// ── Sauvegarde .nkanimctl ────────────────────────────────────────────────
		// [magic 'NKAC'(u32)] [version(u32)=1] [sectionCount(u32)]
		//   par section : [etiquette(u32)] [taille(u32)] [contenu]
		// (Le .nkanim v3 du 29/09 avait [magic 'NKAN'][3][corps de clip VIDE] en
		// tete, puis exactement les memes sections : c'est ce qui le rend relisible.)
		// Section 'HFSM' (contenu, version interne 1) :
		//   [version(u32)=1] [nbEtats(u32)]
		//     par etat : [nom] [parent(i32)] [genre(u8) 0 vide 1 clip 2 arbre1D
		//                3 arbre2D 4 sous-machine] [ref] [etiquette(i32)] [entree(i32)]
		//   [entreeRacine(i32)] [nbParams(u32)] par param : [nom] [genre(u8)] [defaut(f32)]
		//   [nbTransitions(u32)] par transition : [from(i32)] [to(i32)] [any(u8)]
		//     [portee(i32)] [fondu(f32)] [priorite(i32)] [nbConds(u32)]
		//     par condition : [param] [genre(u8)] [seuil(f32)]
		// Une etiquette de section inconnue est SAUTEE grace a sa taille : un
		// lecteur de 2026 lira un fichier de 2027 qui aura ajoute une section.
		void NkAnimStateMachine::SaveToBytes(NkVector<nk_uint8> &out) const {
			NkByteWriter w;
			w.U32(kNkAnimCtlMagic);
			w.U32(kNkAnimCtlVersion);
			// (2026-10-01) La disposition de l'editeur, s'il y en a une, dans une
			// SECONDE section ('GRPH') : sans elle, le fichier est octet pour octet
			// celui d'avant ; avec, un lecteur d'avant la saute.
			bool layout = !mPseudos.Empty();
			for (uint32 i = 0; i < (uint32)mStates.Size() && !layout; ++i) {
				layout = mStates[i].edPlaced;
			}
			// (01/10 soir) Les COURBES de fondu, s'il y en a une qui n'est pas lineaire
			// (section 'FADE') : sans elle, le fichier reste celui d'avant.
			bool curves = false;
			for (uint32 i = 0; i < (uint32)mTransitions.Size() && !curves; ++i) {
				curves = mTransitions[i].curve != NkFadeCurve::NK_FadeCurve_Linear;
			}
			w.U32(1u + (layout ? 1u : 0u) + (curves ? 1u : 0u));
			NkByteWriter s;
			s.U32(1); // version de la section HFSM
			s.U32((uint32)mStates.Size());
			for (uint32 i = 0; i < (uint32)mStates.Size(); ++i) {
				const State &st = mStates[i];
				s.Str(st.name);
				s.I32(st.parent);
				// Le genre est celui de la DECLARATION, pas celui du pointeur : un
				// clip non resolu au chargement reste un etat-clip a la sauvegarde.
				s.U8(st.composite ? (uint8)4 : st.refKind);
				s.Str(st.ref);
				s.I32(st.tag);
				s.I32(st.entry);
			}
			s.I32(mRootEntry);
			const NkVector<Param> &ps = Params();
			s.U32((uint32)ps.Size());
			for (uint32 i = 0; i < (uint32)ps.Size(); ++i) {
				s.Str(ps[i].name);
				s.U8((uint8)ps[i].kind);
				s.F32(ps[i].defaultValue);
			}
			s.U32((uint32)mTransitions.Size());
			for (uint32 i = 0; i < (uint32)mTransitions.Size(); ++i) {
				const Transition &tr = mTransitions[i];
				s.I32(tr.from);
				s.I32(tr.to);
				s.U8(tr.any ? 1 : 0);
				s.I32(tr.scope);
				s.F32(tr.fadeDur);
				s.I32(tr.priority);
				s.U32((uint32)tr.conds.Size());
				for (uint32 k = 0; k < (uint32)tr.conds.Size(); ++k) {
					s.Str(tr.conds[k].param);
					s.U8((uint8)tr.conds[k].kind);
					s.F32(tr.conds[k].threshold);
				}
			}
			w.U32(kNkAnimSectionHFSM);
			w.U32((uint32)s.buf.Size());
			w.Raw(s.buf.Data(), s.buf.Size());
			if (layout) {
				// 'GRPH' : [version(u32)=1] [nbEtats(u32)] par etat : [place(u8)] [x(f32)] [y(f32)]
				//   [nbNiveaux(u32)] par niveau : [machine(i32)] 2 x ([place(u8)] [x(f32)] [y(f32)])
				NkByteWriter g;
				g.U32(1);
				g.U32((uint32)mStates.Size());
				for (uint32 i = 0; i < (uint32)mStates.Size(); ++i) {
					g.U8(mStates[i].edPlaced ? 1 : 0);
					g.F32(mStates[i].edX);
					g.F32(mStates[i].edY);
				}
				g.U32((uint32)mPseudos.Size());
				for (uint32 i = 0; i < (uint32)mPseudos.Size(); ++i) {
					g.I32(mPseudos[i].machine);
					for (int32 k = 0; k < 2; ++k) {
						g.U8(mPseudos[i].placed[k] ? 1 : 0);
						g.F32(mPseudos[i].x[k]);
						g.F32(mPseudos[i].y[k]);
					}
				}
				w.U32(kNkAnimSectionGRPH);
				w.U32((uint32)g.buf.Size());
				w.Raw(g.buf.Data(), g.buf.Size());
			}
			if (curves) {
				// 'FADE' : [version(u32)=1] [nbTransitions(u32)] par transition : [courbe(u8)]
				NkByteWriter f;
				f.U32(1);
				f.U32((uint32)mTransitions.Size());
				for (uint32 i = 0; i < (uint32)mTransitions.Size(); ++i) {
					f.U8((uint8)mTransitions[i].curve);
				}
				w.U32(kNkAnimSectionFADE);
				w.U32((uint32)f.buf.Size());
				w.Raw(f.buf.Data(), f.buf.Size());
			}
			out = w.buf;
		}

		bool NkAnimStateMachine::LoadFromBytes(const nk_uint8 *data, usize size, const NkResolver &resolver) {
			if (data == nullptr || size == 0) {
				logger.Errorf("[NkAnimSM] LoadFromBytes : rien a lire\n");
				return false;
			}
			NkByteReader r(data, size);
			const uint32 magic = r.U32();
			const uint32 ver = r.U32();
			if (magic == kNkAnimCtlMagic) {
				if (ver != kNkAnimCtlVersion) {
					logger.Errorf("[NkAnimSM] .nkanimctl v%u non supporte\n", ver);
					return false;
				}
			} else if (magic == kNkAnimMagic) {
				if (ver != kNkAnimVersionSections) {
					// v1/v2 : un clip seul. Ce n'est pas un fichier casse, c'est un
					// fichier d'une autre nature — NkAnimationClip::LoadBinary le lit.
					logger.Errorf("[NkAnimSM] .nkanim v%u = clip seul, sans machine a etats\n", ver);
					return false;
				}
				// Le .nkanim v3 du 29/09 : on saute son corps de clip vide, les
				// sections qui suivent sont celles d'un .nkanimctl.
				NkAnimationClip ignored;
				ReadClipBody(r, ver, ignored);
			} else {
				logger.Errorf("[NkAnimSM] magic invalide (0x%08X) : ni .nkanimctl ni .nkanim\n", magic);
				return false;
			}
			const uint32 sectionCount = r.U32();
			bool found = false;
			NkAnimStateMachine read;
			// La disposition de l'editeur ('GRPH'), appliquee APRES la boucle : elle
			// peut venir avant ou apres la section des etats.
			const nk_uint8 *grph = nullptr;
			uint32 grphSize = 0;
			const nk_uint8 *fade = nullptr; // (01/10 soir) les courbes de fondu
			uint32 fadeSize = 0;
			for (uint32 sct = 0; sct < sectionCount && r.ok; ++sct) {
				const uint32 tag = r.U32();
				const uint32 size = r.U32();
				if (!r.Need(size)) {
					break;
				}
				if (tag == kNkAnimSectionGRPH && grph == nullptr) {
					grph = r.p + r.off;
					grphSize = size;
					r.off += size;
					continue;
				}
				if (tag == kNkAnimSectionFADE && fade == nullptr) {
					fade = r.p + r.off;
					fadeSize = size;
					r.off += size;
					continue;
				}
				if (tag != kNkAnimSectionHFSM || found) {
					r.off += size; // section inconnue : sautee, pas refusee
					continue;
				}
				NkByteReader s(r.p + r.off, size);
				r.off += size;
				const uint32 sv = s.U32();
				if (sv != 1) {
					logger.Errorf("[NkAnimSM] section HFSM v%u non supportee\n", sv);
					return false;
				}
				const uint32 ns = s.U32();
				for (uint32 i = 0; i < ns && s.ok; ++i) {
					State st;
					st.name = s.Str();
					st.parent = s.I32();
					const uint8 kind = s.U8();
					st.ref = s.Str();
					st.tag = s.I32();
					st.entry = s.I32();
					st.composite = kind == 4;
					st.refKind = kind <= 3 ? kind : (uint8)0;
					// Le parent doit PRECEDER l'enfant (c'est l'ordre d'ecriture) :
					// sinon profondeur et chemin seraient faux sans le dire.
					if (st.parent != NK_ROOT &&
						(st.parent < 0 || st.parent >= (int32)i || !read.mStates[(uint32)st.parent].composite)) {
						logger.Errorf("[NkAnimSM] etat %u : parent %d invalide\n", i, st.parent);
						return false;
					}
					st.depth = (st.parent == NK_ROOT) ? 0 : read.mStates[(uint32)st.parent].depth + 1;
					if (st.depth >= NK_MAX_DEPTH) {
						logger.Errorf("[NkAnimSM] etat %u : trop profond\n", i);
						return false;
					}
					if (kind == 1 && !st.ref.Empty()) {
						st.clip = resolver.clip ? resolver.clip(st.ref) : nullptr;
					} else if (kind == 2 && !st.ref.Empty()) {
						st.tree = resolver.tree1D ? resolver.tree1D(st.ref) : nullptr;
					} else if (kind == 3 && !st.ref.Empty()) {
						st.tree2d = resolver.tree2D ? resolver.tree2D(st.ref) : nullptr;
					}
					if (kind >= 1 && kind <= 3 && !st.ref.Empty() && !st.clip && !st.tree && !st.tree2d) {
						logger.Warn("[NkAnimSM] etat '{0}' : '{1}' non resolu, l'etat reste vide\n", st.name.CStr(),
									st.ref.CStr());
					}
					read.mStates.PushBack(st);
				}
				read.mRootEntry = s.I32();
				const uint32 np = s.U32();
				for (uint32 i = 0; i < np && s.ok; ++i) {
					Param p;
					p.name = s.Str();
					p.kind = (NkParamKind)s.U8();
					p.defaultValue = s.F32();
					p.value = p.defaultValue;
					if ((uint8)p.kind > (uint8)NkParamKind::NK_ParamKind_Trigger) {
						logger.Errorf("[NkAnimSM] parametre '%s' : genre inconnu\n", p.name.CStr());
						return false;
					}
					read.mParams.PushBack(p);
				}
				const uint32 nt = s.U32();
				for (uint32 i = 0; i < nt && s.ok; ++i) {
					Transition tr;
					tr.from = s.I32();
					tr.to = s.I32();
					tr.any = s.U8() != 0;
					tr.scope = s.I32();
					tr.fadeDur = s.F32();
					tr.priority = s.I32();
					const uint32 nc = s.U32();
					for (uint32 k = 0; k < nc && s.ok; ++k) {
						Condition c;
						c.param = s.Str();
						c.kind = (NkCondKind)s.U8();
						c.threshold = s.F32();
						if ((uint8)c.kind > (uint8)NkCondKind::NK_CondKind_Time_In_State) {
							logger.Errorf("[NkAnimSM] condition de genre inconnu\n");
							return false;
						}
						tr.conds.PushBack(c);
					}
					read.mTransitions.PushBack(tr);
				}
				if (!s.ok) {
					logger.Errorf("[NkAnimSM] section HFSM tronquee\n");
					return false;
				}
				found = true;
			}
			if (!r.ok) {
				logger.Errorf("[NkAnimSM] fichier de machine tronque\n");
				return false;
			}
			if (!found) {
				logger.Errorf("[NkAnimSM] aucune section HFSM dans ce fichier\n");
				return false;
			}
			// La definition remplace l'ancienne ; le rappel et le partage de
			// parametres, qui sont du CABLAGE et non de la definition, restent.
			if (fade != nullptr) {
				NkByteReader f(fade, fadeSize);
				if (f.U32() == 1u && f.U32() == (uint32)read.mTransitions.Size()) {
					for (uint32 i = 0; i < (uint32)read.mTransitions.Size() && f.ok; ++i) {
						const uint8 c = f.U8();
						read.mTransitions[i].curve = c < (uint8)NkFadeCurve::NK_FadeCurve_Count
														 ? (NkFadeCurve)c
														 : NkFadeCurve::NK_FadeCurve_Linear;
					}
				}
			}
			mStates = read.mStates;
			mTransitions = read.mTransitions;
			mParams = read.mParams;
			if (mParamOwner) {
				// Parametres partages : la declaration va chez le proprietaire,
				// sinon les conditions liraient des noms qu'il ne connait pas.
				for (uint32 i = 0; i < (uint32)read.mParams.Size(); ++i) {
					if (!FindParamPtr(read.mParams[i].name, read.mParams[i].kind)) {
						DeclareParam(read.mParams[i].name, read.mParams[i].kind, read.mParams[i].defaultValue);
					}
				}
			}
			mRootEntry = read.mRootEntry;
			// La disposition de l'editeur : relue si elle est la et coherente (autant
			// d'etats), ignoree sinon -- elle n'a jamais d'effet sur la machine.
			mPseudos.Clear();
			if (grph != nullptr) {
				NkByteReader g(grph, grphSize);
				if (g.U32() == 1u && g.U32() == (uint32)mStates.Size()) {
					for (uint32 i = 0; i < (uint32)mStates.Size() && g.ok; ++i) {
						mStates[i].edPlaced = g.U8() != 0;
						mStates[i].edX = g.F32();
						mStates[i].edY = g.F32();
					}
					uint32 nn = g.U32();
					if (nn > (g.n - g.off) / 22u) {
						nn = 0;
					}
					for (uint32 i = 0; i < nn && g.ok; ++i) {
						Pseudo p;
						p.machine = g.I32();
						for (int32 k = 0; k < 2; ++k) {
							p.placed[k] = g.U8() != 0;
							p.x[k] = g.F32();
							p.y[k] = g.F32();
						}
						if (g.ok) {
							mPseudos.PushBack(p);
						}
					}
				}
			}
			mNext = -1;
			mFadeT = 0.f;
			mFadeDur = 0.f;
			mClock = 0.f;
			mStarted = false;
			mCurrent = ResolveLeaf(NK_ROOT);
			return true;
		}

		bool NkAnimStateMachine::SaveBinary(const NkString &path) const {
			NkVector<nk_uint8> bytes;
			SaveToBytes(bytes);
			if (!NkFile::WriteAllBytes(path.CStr(), bytes)) {
				logger.Errorf("[NkAnimSM] SaveBinary echec : %s\n", path.CStr());
				return false;
			}
			return true;
		}

		bool NkAnimStateMachine::LoadBinary(const NkString &path, const NkResolver &resolver) {
			NkVector<nk_uint8> bytes = NkFile::ReadAllBytes(path.CStr());
			if (bytes.Empty()) {
				logger.Errorf("[NkAnimSM] LoadBinary vide/absent : %s\n", path.CStr());
				return false;
			}
			return LoadFromBytes(bytes.Data(), bytes.Size(), resolver);
		}

