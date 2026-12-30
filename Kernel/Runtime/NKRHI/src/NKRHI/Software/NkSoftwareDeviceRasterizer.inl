/**
 * @file NkSoftwareDeviceRasterizer.inl
 * @brief Le rendu logiciel bas niveau : lecture, écriture et échantillonnage des textures (NkSWTexture), puis le
 *        rastériseur (NkSWRasterizer) : découpage, interpolation, test de profondeur, mélange, points, lignes et
 *        triangles.
 * @note Morceau de NkSoftwareDevice.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms
 *       nkentseu ; il ne se compile pas seul et ne s'inclut nulle part ailleurs. Les déclarations restent dans
 *       NkSoftwareDevice.h.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

	// =============================================================================
	// NkSWTexture helpers
	// =============================================================================
	NkSWColor NkSWTexture::Read(uint32 x, uint32 y, uint32 mip) const {
		if (mips.Empty() || mip >= mips.Size())
			return {};
		uint32 w = Width(mip);
		uint32 h = Height(mip);
		uint32 bpp = Bpp();
		x = math::NkMin(x, w - 1);
		y = math::NkMin(y, h - 1);
		const uint8 *p = mips[mip].Data() + (y * w + x) * bpp;
		NkSWColor c;
		if (desc.format == NkGPUFormat::NK_GPUFormat_D32_Float) {
			float z = 1.0f;
			memcpy(&z, p, sizeof(float));
			c.r = z;
			c.g = z;
			c.b = z;
			c.a = 1.0f;
			return c;
		}
		// RT couleur HDR RGBA32F (float linéaire, ordre RGBA écrit par OutputPixelF) : lecture
		// directe, valeurs NON clampées (le tonemap fait l'ACES ensuite sur le vrai HDR).
		if (desc.format == NkGPUFormat::NK_GPUFormat_RGBA32_Float) {
			const float *fp = (const float *)p;
			c.r = fp[0];
			c.g = fp[1];
			c.b = fp[2];
			c.a = fp[3];
			return c;
		}
		// Les render targets sont écrites par le rasterizer via sw_detail::StorePixel, qui
		// respecte NK_SW_PIXEL_BGRA (ordre [B][G][R][A] sur Windows). Les textures chargées
		// (PNG) restent en RGBA. On lit donc les RT dans l'ordre natif pour éviter un swap R↔B
		// au sampling (post-process) qui se propageait jusqu'à l'écran.
		const bool bgra = isRenderTarget && (NK_SW_PIXEL_BGRA != 0);
		const uint32 ir = bgra ? 2u : 0u, ib = bgra ? 0u : 2u;
		if (bpp >= 4) {
			c.r = p[ir] / 255.f;
			c.g = p[1] / 255.f;
			c.b = p[ib] / 255.f;
			c.a = p[3] / 255.f;
		} else if (bpp == 3) {
			c.r = p[ir] / 255.f;
			c.g = p[1] / 255.f;
			c.b = p[ib] / 255.f;
			c.a = 1.f;
		} else if (bpp == 2) {
			c.r = p[0] / 255.f;
			c.g = p[1] / 255.f;
			c.a = 1.f;
		} else {
			c.r = c.g = c.b = p[0] / 255.f;
			c.a = 1.f;
		}
		return c;
	}

	void NkSWTexture::Write(uint32 x, uint32 y, const NkSWColor &c, uint32 mip) {
		if (mips.Empty() || mip >= mips.Size())
			return;
		uint32 w = Width(mip);
		uint32 h = Height(mip);
		uint32 bpp = Bpp();
		if (x >= w || y >= h)
			return;
		uint8 *p = mips[mip].Data() + (y * w + x) * bpp;
		// Clamp
		float32 r = math::NkMax(0.f, math::NkMin(1.f, c.r));
		float32 g = math::NkMax(0.f, math::NkMin(1.f, c.g));
		float32 b = math::NkMax(0.f, math::NkMin(1.f, c.b));
		float32 a = math::NkMax(0.f, math::NkMin(1.f, c.a));
		// Cas spécial float32 pour depth
		if (desc.format == NkGPUFormat::NK_GPUFormat_D32_Float) {
			memcpy(p, &c.r, 4);
			return;
		}
		// RT couleur HDR RGBA32F : écriture directe NON clampée (ordre RGBA).
		if (desc.format == NkGPUFormat::NK_GPUFormat_RGBA32_Float) {
			float *fp = (float *)p;
			fp[0] = c.r;
			fp[1] = c.g;
			fp[2] = c.b;
			fp[3] = c.a;
			return;
		}
		const bool bgra = isRenderTarget && (NK_SW_PIXEL_BGRA != 0);
		const uint32 ir = bgra ? 2u : 0u, ib = bgra ? 0u : 2u;
		if (bpp >= 4) {
			p[ir] = (uint8)(r * 255);
			p[1] = (uint8)(g * 255);
			p[ib] = (uint8)(b * 255);
			p[3] = (uint8)(a * 255);
		} else if (bpp == 3) {
			p[ir] = (uint8)(r * 255);
			p[1] = (uint8)(g * 255);
			p[ib] = (uint8)(b * 255);
		} else if (bpp == 2) {
			p[0] = (uint8)(r * 255);
			p[1] = (uint8)(g * 255);
		} else {
			p[0] = (uint8)(r * 255);
		}
	}

	NkSWColor NkSWTexture::Sample(float u, float32 v, uint32 mip) const {
		if (mips.Empty())
			return {0, 0, 0, 1};
		mip = math::NkMin(mip, (uint32)mips.Size() - 1);
		uint32 w = Width(mip);
		uint32 h = Height(mip);
		// Wrap
		u = u - math::NkFloor(u);
		v = v - math::NkFloor(v);
		float32 px = u * w - 0.5f;
		float32 py = v * h - 0.5f;
		// Bilinéaire
		int x0 = (int)math::NkFloor(px), y0 = (int)math::NkFloor(py);
		int x1 = x0 + 1, y1 = y0 + 1;
		float32 fx = px - x0, fy = py - y0;
		auto wrap = [](int v, int sz) {
			// Repli d'une coordonnée qui déborde.
			return ((v % sz) + sz) % sz;
		};
		NkSWColor c00 = Read((uint32)wrap(x0, w), (uint32)wrap(y0, h), mip);
		NkSWColor c10 = Read((uint32)wrap(x1, w), (uint32)wrap(y0, h), mip);
		NkSWColor c01 = Read((uint32)wrap(x0, w), (uint32)wrap(y1, h), mip);
		NkSWColor c11 = Read((uint32)wrap(x1, w), (uint32)wrap(y1, h), mip);
		auto lerp4 = [&](NkSWColor a, NkSWColor b, float32 t) -> NkSWColor {
			return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, a.a + (b.a - a.a) * t};
		};
		return lerp4(lerp4(c00, c10, fx), lerp4(c01, c11, fx), fy);
	}

	// =============================================================================
	// NkSWRasterizer
	// =============================================================================
	NkVertexSoftware NkSWRasterizer::ClipToNDC(const NkVertexSoftware &v) const {
		NkVertexSoftware r = v;
		r.clipZ = v.position.z;
		r.clipW = v.position.w;
		float32 invW = v.position.w != 0.f ? 1.f / v.position.w : 0.f;
		r.position.x *= invW;
		r.position.y *= invW;
		r.position.z *= invW;
		r.position.w = invW; // stocker 1/w pour interpolation perspective
		return r;
	}

	NkVertexSoftware NkSWRasterizer::NDCToScreen(const NkVertexSoftware &v, float32 w, float32 h) const {
		NkVertexSoftware r = v;
		r.position.x = (v.position.x + 1.f) * 0.5f * w;
		r.position.y = (1.f - v.position.y) * 0.5f * h; // Y-flip
		r.position.z = v.position.z * 0.5f + 0.5f;		// [-1,1] → [0,1]
		return r;
	}

	NkVertexSoftware NkSWRasterizer::Interpolate(const NkVertexSoftware &a, const NkVertexSoftware &b,
												 float32 t) const {
		NkVertexSoftware r;
		r.position.x = a.position.x + (b.position.x - a.position.x) * t;
		r.position.y = a.position.y + (b.position.y - a.position.y) * t;
		r.position.z = a.position.z + (b.position.z - a.position.z) * t;
		r.position.w = a.position.w + (b.position.w - a.position.w) * t;
		r.clipZ = a.clipZ + (b.clipZ - a.clipZ) * t;
		r.clipW = a.clipW + (b.clipW - a.clipW) * t;
		r.uv.x = a.uv.x + (b.uv.x - a.uv.x) * t;
		r.uv.y = a.uv.y + (b.uv.y - a.uv.y) * t;
		r.color.r = a.color.r + (b.color.r - a.color.r) * t;
		r.color.g = a.color.g + (b.color.g - a.color.g) * t;
		r.color.b = a.color.b + (b.color.b - a.color.b) * t;
		r.color.a = a.color.a + (b.color.a - a.color.a) * t;
		for (int i = 0; i < 16; i++)
			r.attrs[i] = a.attrs[i] + (b.attrs[i] - a.attrs[i]) * t;
		return r;
	}

	NkVertexSoftware NkSWRasterizer::BaryInterp(const NkVertexSoftware &v0, const NkVertexSoftware &v1,
												const NkVertexSoftware &v2, float32 l0, float32 l1, float32 l2) const {
		// Interpolation perspective-correcte avec 1/w stocké dans position.w
		float32 w = l0 * v0.position.w + l1 * v1.position.w + l2 * v2.position.w;
		float32 invW = w != 0.f ? 1.f / w : 0.f;
		NkVertexSoftware r;
		auto lerp3 = [&](float a, float32 b, float32 c) {
			return (l0 * a * v0.position.w + l1 * b * v1.position.w + l2 * c * v2.position.w) * invW;
		};
		r.uv.x = lerp3(v0.uv.x, v1.uv.x, v2.uv.x);
		r.uv.y = lerp3(v0.uv.y, v1.uv.y, v2.uv.y);
		r.normal.x = lerp3(v0.normal.x, v1.normal.x, v2.normal.x);
		r.normal.y = lerp3(v0.normal.y, v1.normal.y, v2.normal.y);
		r.normal.z = lerp3(v0.normal.z, v1.normal.z, v2.normal.z);
		r.color.r = lerp3(v0.color.r, v1.color.r, v2.color.r);
		r.color.g = lerp3(v0.color.g, v1.color.g, v2.color.g);
		r.color.b = lerp3(v0.color.b, v1.color.b, v2.color.b);
		r.color.a = lerp3(v0.color.a, v1.color.a, v2.color.a);
		for (int i = 0; i < 16; i++)
			r.attrs[i] = lerp3(v0.attrs[i], v1.attrs[i], v2.attrs[i]);
		return r;
	}

	bool NkSWRasterizer::DepthTest(uint32 x, uint32 y, float32 z) {
		if (!mState.depthTarget || !mState.pipeline)
			return true;
		if (!mState.pipeline->depthTest)
			return true;

		NkSWColor d = mState.depthTarget->Read(x, y);
		float32 dz = d.r; // depth stocke dans le canal rouge
		constexpr float32 kDepthEpsilon = 1e-5f;
		bool pass = false;
		switch (mState.pipeline->depthOp) {
			case NkCompareOp::NK_CompareOp_Less:
				pass = z < (dz + kDepthEpsilon);
				break;
			case NkCompareOp::NK_CompareOp_Less_Equal:
				pass = z <= (dz + kDepthEpsilon);
				break;
			case NkCompareOp::NK_CompareOp_Greater:
				pass = z > (dz - kDepthEpsilon);
				break;
			case NkCompareOp::NK_CompareOp_Greater_Equal:
				pass = z >= (dz - kDepthEpsilon);
				break;
			case NkCompareOp::NK_CompareOp_Equal:
				pass = z == dz;
				break;
			case NkCompareOp::NK_CompareOp_Not_Equal:
				pass = z != dz;
				break;
			case NkCompareOp::NK_CompareOp_Always:
				pass = true;
				break;
			case NkCompareOp::NK_CompareOp_Never:
				pass = false;
				break;
			default:
				pass = z < (dz + kDepthEpsilon);
				break;
		}
		if (pass && mState.pipeline->depthWrite) {
			NkSWColor dc{z, z, z, 1.f};
			mState.depthTarget->Write(x, y, dc);
		}
		return pass;
	}

	float32 NkSWRasterizer::ApplyBlendFactor(NkBlendFactor f, float32 src, float32 dst, float32 srcA,
											 float32 dstA) const {
		switch (f) {
			case NkBlendFactor::NK_BlendFactor_Zero:
				return 0.f;
			case NkBlendFactor::NK_BlendFactor_One:
				return 1.f;
			case NkBlendFactor::NK_BlendFactor_Src_Color:
				return src;
			case NkBlendFactor::NK_BlendFactor_One_Minus_Src_Color:
				return 1.f - src;
			case NkBlendFactor::NK_BlendFactor_Src_Alpha:
				return srcA;
			case NkBlendFactor::NK_BlendFactor_One_Minus_Src_Alpha:
				return 1.f - srcA;
			case NkBlendFactor::NK_BlendFactor_Dst_Alpha:
				return dstA;
			case NkBlendFactor::NK_BlendFactor_One_Minus_Dst_Alpha:
				return 1.f - dstA;
			default:
				return 1.f;
		}
	}

	NkSWColor NkSWRasterizer::BlendColor(const NkSWColor &src, const NkSWColor &dst) const {
		if (!mState.pipeline || !mState.pipeline->blendEnable)
			return src;
		NkSWColor r;
		r.r = src.r * ApplyBlendFactor(mState.pipeline->srcColor, src.r, dst.r, src.a, dst.a) +
			  dst.r * ApplyBlendFactor(mState.pipeline->dstColor, src.r, dst.r, src.a, dst.a);
		r.g = src.g * ApplyBlendFactor(mState.pipeline->srcColor, src.g, dst.g, src.a, dst.a) +
			  dst.g * ApplyBlendFactor(mState.pipeline->dstColor, src.g, dst.g, src.a, dst.a);
		r.b = src.b * ApplyBlendFactor(mState.pipeline->srcColor, src.b, dst.b, src.a, dst.a) +
			  dst.b * ApplyBlendFactor(mState.pipeline->dstColor, src.b, dst.b, src.a, dst.a);
		r.a = src.a; // simplification alpha
		return r;
	}

	void NkSWRasterizer::DrawPoint(const NkVertexSoftware &v0) {
		if (!mState.colorTarget && !mState.depthTarget)
			return;
		NkSWTexture *dimTarget = mState.colorTarget ? mState.colorTarget : mState.depthTarget;
		auto ndc = ClipToNDC(v0);
		auto scr = NDCToScreen(ndc, (float)dimTarget->Width(), (float)dimTarget->Height());
		uint32 x = (uint32)scr.position.x;
		uint32 y = (uint32)scr.position.y;
		if (x >= dimTarget->Width() || y >= dimTarget->Height())
			return;
		const uint32 clipMinXVal = (this->clipMaxX > this->clipMinX) ? this->clipMinX : 0u;
		const uint32 clipMinYVal = (this->clipMaxY > this->clipMinY) ? this->clipMinY : 0u;
		const uint32 clipMaxXSafe = (this->clipMaxX > this->clipMinX) ? this->clipMaxX : dimTarget->Width();
		const uint32 clipMaxYSafe = (this->clipMaxY > this->clipMinY) ? this->clipMaxY : dimTarget->Height();
		if (x < clipMinXVal || y < clipMinYVal || x >= clipMaxXSafe || y >= clipMaxYSafe)
			return;
		if (!DepthTest(x, y, scr.position.z))
			return;
		if (mState.colorTarget) {
			NkSWColor c = scr.color;
			if (mState.shader && mState.shader->fragFn) {
				c = mState.shader->fragFn(scr, mState.uniformData, mState.texSampler);
			} else if (mState.texSampler && scr.uv.x >= 0.f && scr.uv.y >= 0.f) {
				const NkSWTexture *tex = static_cast<const NkSWTexture *>(mState.texSampler);
				const float32 su = math::NkClamp(scr.uv.x, 0.f, 1.f);
				const float32 sv = math::NkClamp(scr.uv.y, 0.f, 1.f);
				const NkSWColor tc = tex->Sample(su, sv);
				c = {c.r * tc.r, c.g * tc.g, c.b * tc.b, c.a * tc.a};
			}
			mState.colorTarget->Write(x, y, c);
		}
	}

	void NkSWRasterizer::DrawLine(const NkVertexSoftware &v0, const NkVertexSoftware &v1) {
		if (!mState.colorTarget && !mState.depthTarget)
			return;
		NkSWTexture *dimTarget = mState.colorTarget ? mState.colorTarget : mState.depthTarget;
		float32 W = (float)dimTarget->Width();
		float32 H = (float)dimTarget->Height();
		auto ndc0 = NDCToScreen(ClipToNDC(v0), W, H);
		auto ndc1 = NDCToScreen(ClipToNDC(v1), W, H);

		float32 dx = ndc1.position.x - ndc0.position.x;
		float32 dy = ndc1.position.y - ndc0.position.y;
		float32 steps = math::NkMax(math::NkFabs(dx), math::NkFabs(dy));
		if (steps < 1.f) {
			DrawPoint(v0);
			return;
		}
		float32 inv = 1.f / steps;
		for (float s = 0; s <= steps; s++) {
			float32 t = s * inv;
			NkVertexSoftware p = Interpolate(ndc0, ndc1, t);
			uint32 x = (uint32)p.position.x, y = (uint32)p.position.y;
			if (x >= (uint32)W || y >= (uint32)H)
				continue;
			const uint32 clipMinXVal = (this->clipMaxX > this->clipMinX) ? this->clipMinX : 0u;
			const uint32 clipMinYVal = (this->clipMaxY > this->clipMinY) ? this->clipMinY : 0u;
			const uint32 clipMaxXSafe = (this->clipMaxX > this->clipMinX) ? this->clipMaxX : static_cast<uint32>(W);
			const uint32 clipMaxYSafe = (this->clipMaxY > this->clipMinY) ? this->clipMaxY : static_cast<uint32>(H);
			if (x < clipMinXVal || y < clipMinYVal || x >= clipMaxXSafe || y >= clipMaxYSafe)
				continue;
			if (!DepthTest(x, y, p.position.z))
				continue;
			if (mState.colorTarget) {
				NkSWColor c = p.color;
				if (mState.shader && mState.shader->fragFn) {
					c = mState.shader->fragFn(p, mState.uniformData, mState.texSampler);
				} else if (mState.texSampler && p.uv.x >= 0.f && p.uv.y >= 0.f) {
					const NkSWTexture *tex = static_cast<const NkSWTexture *>(mState.texSampler);
					const float32 su = math::NkClamp(p.uv.x, 0.f, 1.f);
					const float32 sv = math::NkClamp(p.uv.y, 0.f, 1.f);
					const NkSWColor tc = tex->Sample(su, sv);
					c = {c.r * tc.r, c.g * tc.g, c.b * tc.b, c.a * tc.a};
				}
				mState.colorTarget->Write(x, y, c);
			}
		}
	}

	void NkSWRasterizer::DrawTriangle(const NkVertexSoftware &v0, const NkVertexSoftware &v1,
									  const NkVertexSoftware &v2) {
		if (!mState.colorTarget && !mState.depthTarget)
			return;
		NkSWTexture *target = mState.colorTarget ? mState.colorTarget : mState.depthTarget;

		const float32 W = (float32)target->Width();
		const float32 H = (float32)target->Height();

		// Transformer vers l'espace écran
		auto s0 = NDCToScreen(ClipToNDC(v0), W, H);
		auto s1 = NDCToScreen(ClipToNDC(v1), W, H);
		auto s2 = NDCToScreen(ClipToNDC(v2), W, H);

		if (mState.wireframe) {
			DrawLine(s0, s1);
			DrawLine(s1, s2);
			DrawLine(s2, s0);
			return;
		}

		// Aire signée (cross product 2D)
		float32 area2 = (s1.position.x - s0.position.x) * (s2.position.y - s0.position.y) -
						(s2.position.x - s0.position.x) * (s1.position.y - s0.position.y);

		if (fabsf(area2) < 0.1f)
			return; // triangle dégénéré

		// Culling
		if (mState.pipeline && mState.pipeline->cullMode != NkCullMode::NK_CullMode_None) {
			bool ccw = mState.pipeline->frontFace == NkFrontFace::NK_FrontFace_CCW;
			bool isFront = ccw ? (area2 > 0) : (area2 < 0);
			if ((mState.pipeline->cullMode == NkCullMode::NK_CullMode_Back && !isFront) ||
				(mState.pipeline->cullMode == NkCullMode::NK_CullMode_Front && isFront))
				return;
		}

		// ── Trier par Y croissant ─────────────────────────────────────────────────
		// On a besoin de 3 pointeurs pour le tri stable sans copie
		const NkVertexSoftware *pa = &s0;
		const NkVertexSoftware *pb = &s1;
		const NkVertexSoftware *pc = &s2;
		if (pa->position.y > pb->position.y)
			std::swap(pa, pb);
		if (pb->position.y > pc->position.y)
			std::swap(pb, pc);
		if (pa->position.y > pb->position.y)
			std::swap(pa, pb);

		// Bornes viewport
		const int32 clipX0 = (clipMaxX > clipMinX) ? (int32)clipMinX : 0;
		const int32 clipY0 = (clipMaxY > clipMinY) ? (int32)clipMinY : 0;
		const int32 clipX1 = (clipMaxX > clipMinX) ? (int32)clipMaxX : (int32)W;
		const int32 clipY1 = (clipMaxY > clipMinY) ? (int32)clipMaxY : (int32)H;

		const int32 yMin = math::NkClamp((int32)ceilf(pa->position.y), clipY0, clipY1 - 1);
		const int32 yMax = math::NkClamp((int32)floorf(pc->position.y), clipY0, clipY1 - 1);
		if (yMin > yMax)
			return;

		// Helper : interpoler attributs d'une arête à hauteur targetY
		// Retourne x + couleur + uv interpolés
		struct EdgePoint {
				float32 x;
				float32 r, g, b, a;
				float32 u, v_coord;
				float32 z;
		};

		auto EdgeStep = [](const NkVertexSoftware &va, const NkVertexSoftware &vb, float32 ty, EdgePoint &out) {
			const float32 dy = vb.position.y - va.position.y;
			if (fabsf(dy) < 1e-6f) {
				out.x = va.position.x;
				out.r = va.color.r;
				out.g = va.color.g;
				out.b = va.color.b;
				out.a = va.color.a;
				out.u = va.uv.x;
				out.v_coord = va.uv.y;
				out.z = va.position.z;
				return;
			}
			const float32 t = (ty - va.position.y) / dy;
			out.x = va.position.x + (vb.position.x - va.position.x) * t;
			out.r = va.color.r + (vb.color.r - va.color.r) * t;
			out.g = va.color.g + (vb.color.g - va.color.g) * t;
			out.b = va.color.b + (vb.color.b - va.color.b) * t;
			out.a = va.color.a + (vb.color.a - va.color.a) * t;
			out.u = va.uv.x + (vb.uv.x - va.uv.x) * t;
			out.v_coord = va.uv.y + (vb.uv.y - va.uv.y) * t;
			out.z = va.position.z + (vb.position.z - va.position.z) * t;
		};

		// Pixel/fragment shader
		const bool hasShader = mState.shader && mState.shader->fragFn;
		const bool hasTex = !hasShader && mState.texSampler;
		const NkSWTexture *tex = hasTex ? static_cast<const NkSWTexture *>(mState.texSampler) : nullptr;
		const int32 texW = tex ? (int32)tex->Width() : 0;
		const int32 texH = tex ? (int32)tex->Height() : 0;

		const bool useBlend = mState.pipeline && mState.pipeline->blendEnable;
		const bool hasDepth =
			mState.depthTarget && mState.pipeline && (mState.pipeline->depthTest || mState.pipeline->depthWrite);

		// ── Scan-line loop ────────────────────────────────────────────────────────
		for (int32 y = yMin; y <= yMax; ++y) {
			const float32 fy = (float32)y + 0.5f;

			// Côté long pa→pc
			EdgePoint eL, eR;
			EdgeStep(*pa, *pc, fy, eL);

			// Côté court : pa→pb ou pb→pc
			if (fy <= pb->position.y)
				EdgeStep(*pa, *pb, fy, eR);
			else
				EdgeStep(*pb, *pc, fy, eR);

			// Assurer L ≤ R
			if (eL.x > eR.x) {
				EdgePoint tmp = eL;
				eL = eR;
				eR = tmp;
			}

			const int32 xStart = math::NkClamp((int32)ceilf(eL.x - 0.5f), clipX0, clipX1 - 1);
			const int32 xEnd = math::NkClamp((int32)floorf(eR.x + 0.5f), clipX0, clipX1 - 1);
			if (xStart > xEnd)
				continue;

			// Deltas par pixel
			const float32 spanW = eR.x - eL.x;
			const float32 inv = (spanW > 1e-6f) ? 1.f / spanW : 0.f;
			const float32 off = (float32)xStart - eL.x + 0.5f;

			const float32 drDx = (eR.r - eL.r) * inv;
			const float32 dgDx = (eR.g - eL.g) * inv;
			const float32 dbDx = (eR.b - eL.b) * inv;
			const float32 daDx = (eR.a - eL.a) * inv;
			const float32 duDx = (eR.u - eL.u) * inv;
			const float32 dvDx = (eR.v_coord - eL.v_coord) * inv;
			const float32 dzDx = (eR.z - eL.z) * inv;

			float32 cr = eL.r + drDx * off;
			float32 cg = eL.g + dgDx * off;
			float32 cb = eL.b + dbDx * off;
			float32 ca = eL.a + daDx * off;
			float32 cu = eL.u + duDx * off;
			float32 cv = eL.v_coord + dvDx * off;
			float32 cz = eL.z + dzDx * off;

			const int32 count = xEnd - xStart + 1;

			// Couleur uniforme + opaque sur le span → SIMD fill
			const bool uniformColor =
				(fabsf(drDx) < 1e-4f && fabsf(dgDx) < 1e-4f && fabsf(dbDx) < 1e-4f && fabsf(daDx) < 1e-4f);
			const uint8 ca8 = (uint8)math::NkClamp((int32)(ca * 255.f + 0.5f), 0, 255);

			uint8 *colorRow = mState.colorTarget ? mState.colorTarget->mips[0].Data() + y * (int32)W * 4 : nullptr;

			if (colorRow && !hasShader && !hasTex && uniformColor && !hasDepth) {
				const uint8 sr = (uint8)math::NkClamp((int32)(cr * 255.f + 0.5f), 0, 255);
				const uint8 sg = (uint8)math::NkClamp((int32)(cg * 255.f + 0.5f), 0, 255);
				const uint8 sb = (uint8)math::NkClamp((int32)(cb * 255.f + 0.5f), 0, 255);

				if (ca8 == 255u) {
					nkentseu::sw_detail::FillSpanOpaque(colorRow, xStart, xEnd + 1, sr, sg, sb);
				} else if (ca8 > 0u && useBlend) {
					nkentseu::sw_detail::BlendSpanAlpha(colorRow, xStart, xEnd + 1, sr, sg, sb, ca8);
				}
				continue;
			}

			// ── Chemin général pixel par pixel ────────────────────────────────────
			for (int32 x = xStart; x <= xEnd; ++x) {
				// Depth test
				if (hasDepth) {
					if (!DepthTest((uint32)x, (uint32)y, cz)) {
						cr += drDx;
						cg += dgDx;
						cb += dbDx;
						ca += daDx;
						cu += duDx;
						cv += dvDx;
						cz += dzDx;
						continue;
					}
				}

				// Couleur du fragment
				uint8 sr, sg, sb, sa;

				if (hasShader) {
					// Appeler le pixel shader
					NkVertexSoftware frag;
					frag.position = {(float32)x + 0.5f, (float32)y + 0.5f, cz, 1.f};
					frag.color = {cr, cg, cb, ca};
					frag.uv = {cu, cv};
					auto c = mState.shader->fragFn(frag, mState.uniformData, mState.texSampler);
					sr = (uint8)math::NkClamp((int32)(c.r * 255.f + 0.5f), 0, 255);
					sg = (uint8)math::NkClamp((int32)(c.g * 255.f + 0.5f), 0, 255);
					sb = (uint8)math::NkClamp((int32)(c.b * 255.f + 0.5f), 0, 255);
					sa = (uint8)math::NkClamp((int32)(c.a * 255.f + 0.5f), 0, 255);
				} else if (hasTex && tex) {
					// Sample texture (nearest-neighbor)
					const int32 tx = math::NkClamp((int32)(cu * texW), 0, texW - 1);
					const int32 ty = math::NkClamp((int32)(cv * texH), 0, texH - 1);
					NkSWColor tc = tex->Read((uint32)tx, (uint32)ty, 0);
					sr = (uint8)math::NkClamp((int32)((tc.r * cr) * 255.f + 0.5f), 0, 255);
					sg = (uint8)math::NkClamp((int32)((tc.g * cg) * 255.f + 0.5f), 0, 255);
					sb = (uint8)math::NkClamp((int32)((tc.b * cb) * 255.f + 0.5f), 0, 255);
					sa = (uint8)math::NkClamp((int32)((tc.a * ca) * 255.f + 0.5f), 0, 255);
				} else {
					sr = (uint8)math::NkClamp((int32)(cr * 255.f + 0.5f), 0, 255);
					sg = (uint8)math::NkClamp((int32)(cg * 255.f + 0.5f), 0, 255);
					sb = (uint8)math::NkClamp((int32)(cb * 255.f + 0.5f), 0, 255);
					sa = (uint8)math::NkClamp((int32)(ca * 255.f + 0.5f), 0, 255);
				}

				// Écrire dans la texture couleur
				if (colorRow && sa > 0u) {
					uint8 *p = colorRow + x * 4;
					if (!useBlend || sa == 255u) {
						nkentseu::sw_detail::StorePixel(p, sr, sg, sb, sa);
					} else {
						nkentseu::sw_detail::BlendPixel(p, sr, sg, sb, sa);
					}
				}

				cr += drDx;
				cg += dgDx;
				cb += dbDx;
				ca += daDx;
				cu += duDx;
				cv += dvDx;
				cz += dzDx;
			}
		}
	}

	void NkSWRasterizer::DrawTriangles(const NkVertexSoftware *verts, uint32 count) {
		if (!verts || count == 0)
			return;
		NkPrimitiveTopology topology = NkPrimitiveTopology::NK_PrimitiveTopology_Triangle_List;
		if (mState.pipeline)
			topology = mState.pipeline->topology;

		switch (topology) {
			case NkPrimitiveTopology::NK_PrimitiveTopology_Point_List:
				for (uint32 i = 0; i < count; ++i)
					DrawPoint(verts[i]);
				break;
			case NkPrimitiveTopology::NK_PrimitiveTopology_Line_List:
				for (uint32 i = 0; i + 1 < count; i += 2)
					DrawLine(verts[i], verts[i + 1]);
				break;
			case NkPrimitiveTopology::NK_PrimitiveTopology_Line_Strip:
				for (uint32 i = 1; i < count; ++i)
					DrawLine(verts[i - 1], verts[i]);
				break;
			case NkPrimitiveTopology::NK_PrimitiveTopology_Triangle_Strip:
				for (uint32 i = 2; i < count; ++i)
					DrawTriangle(verts[i - 2], verts[i - 1], verts[i]);
				break;
			case NkPrimitiveTopology::NK_PrimitiveTopology_Triangle_Fan:
				for (uint32 i = 2; i < count; ++i)
					DrawTriangle(verts[0], verts[i - 1], verts[i]);
				break;
			case NkPrimitiveTopology::NK_PrimitiveTopology_Patch_List:
				// Software backend does not evaluate patches yet.
				break;
			case NkPrimitiveTopology::NK_PrimitiveTopology_Triangle_List:
			default:
				for (uint32 i = 0; i + 2 < count; i += 3)
					DrawTriangle(verts[i], verts[i + 1], verts[i + 2]);
				break;
		}
	}

