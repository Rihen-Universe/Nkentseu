// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkMeshSystem.cpp  — NKRenderer v4.0
// =============================================================================
#include "NkMeshSystem.h"
#include "NkCubeAtlas.h"	 // (25/12/2026) le cube, une seule source (NkBuildCubeData)
#include "NkPrimitiveData.h" // (25/12/2026) les autres primitives, une seule source (NkBuildSphereData...)
#include "NkGLTFLoader.h"
#include "NkOBJLoader.h"
#include "NkSTLLoader.h"
#include "NkPLYLoader.h"
#include "NkFBXLoader.h"
#include "NkDAELoader.h"
#include "NkUSDALoader.h"
#include "NKLogger/NkLog.h"
#include <cmath>
#include <cstring>

#ifndef NK_PI
#define NK_PI 3.14159265358979323846f
#endif

namespace nkentseu {
	namespace renderer {

		// ── Vertex Layouts ────────────────────────────────────────────────────────
		NkVertexLayout NkVertexLayout::Default3D() {
			NkVertexLayout l;
			l.elements.PushBack({NkVertexAttr::NK_VertexAttr_Position, NkVertexFmt::NK_VertexFmt_F3, 0});
			l.elements.PushBack({NkVertexAttr::NK_VertexAttr_Normal, NkVertexFmt::NK_VertexFmt_F3, 1});
			l.elements.PushBack({NkVertexAttr::NK_VertexAttr_Tangent, NkVertexFmt::NK_VertexFmt_F3, 2});
			l.elements.PushBack({NkVertexAttr::NK_VertexAttr_Texcoord_0, NkVertexFmt::NK_VertexFmt_F2, 3});
			l.elements.PushBack({NkVertexAttr::NK_VertexAttr_Texcoord_1, NkVertexFmt::NK_VertexFmt_F2, 4});
			l.elements.PushBack({NkVertexAttr::NK_VertexAttr_Color, NkVertexFmt::NK_VertexFmt_U8_X4_Norm, 5});
			l.stride = sizeof(NkVertex3D);
			return l;
		}

		NkVertexLayout NkVertexLayout::Default2D() {
			NkVertexLayout l;
			l.elements.PushBack({NkVertexAttr::NK_VertexAttr_Position, NkVertexFmt::NK_VertexFmt_F2, 0});
			l.elements.PushBack({NkVertexAttr::NK_VertexAttr_Texcoord_0, NkVertexFmt::NK_VertexFmt_F2, 1});
			l.elements.PushBack({NkVertexAttr::NK_VertexAttr_Color, NkVertexFmt::NK_VertexFmt_U8_X4_Norm, 2});
			l.stride = sizeof(NkVertex2D);
			return l;
		}

		NkVertexLayout NkVertexLayout::Skinned() {
			NkVertexLayout l;
			l.elements.PushBack({NkVertexAttr::NK_VertexAttr_Position, NkVertexFmt::NK_VertexFmt_F3, 0});
			l.elements.PushBack({NkVertexAttr::NK_VertexAttr_Normal, NkVertexFmt::NK_VertexFmt_F3, 1});
			l.elements.PushBack({NkVertexAttr::NK_VertexAttr_Tangent, NkVertexFmt::NK_VertexFmt_F3, 2});
			l.elements.PushBack({NkVertexAttr::NK_VertexAttr_Texcoord_0, NkVertexFmt::NK_VertexFmt_F2, 3});
			l.elements.PushBack({NkVertexAttr::NK_VertexAttr_Color, NkVertexFmt::NK_VertexFmt_U8_X4_Norm, 4});
			l.elements.PushBack({NkVertexAttr::NK_VertexAttr_Joints, NkVertexFmt::NK_VertexFmt_U16_X4, 5});
			l.elements.PushBack({NkVertexAttr::NK_VertexAttr_Weights, NkVertexFmt::NK_VertexFmt_F4, 6});
			l.stride = sizeof(NkVertexSkinned);
			return l;
		}

		NkVertexLayout NkVertexLayout::Debug() {
			NkVertexLayout l;
			l.elements.PushBack({NkVertexAttr::NK_VertexAttr_Position, NkVertexFmt::NK_VertexFmt_F3, 0});
			l.elements.PushBack({NkVertexAttr::NK_VertexAttr_Color, NkVertexFmt::NK_VertexFmt_U8_X4_Norm, 1});
			l.stride = sizeof(NkVertexDebug);
			return l;
		}

		NkVertexLayout NkVertexLayout::Particle() {
			NkVertexLayout l;
			l.elements.PushBack({NkVertexAttr::NK_VertexAttr_Position, NkVertexFmt::NK_VertexFmt_F3, 0});
			l.elements.PushBack({NkVertexAttr::NK_VertexAttr_Texcoord_0, NkVertexFmt::NK_VertexFmt_F2, 1});
			l.elements.PushBack({NkVertexAttr::NK_VertexAttr_Color, NkVertexFmt::NK_VertexFmt_U8_X4_Norm, 2});
			l.stride = sizeof(NkVertexParticle);
			return l;
		}

		// ── MeshSystem ────────────────────────────────────────────────────────────
		NkMeshSystem::~NkMeshSystem() {
			Shutdown();
		}

		bool NkMeshSystem::Init(NkIDevice *device) {
			mDevice = device;
			BuildPrimitives();
			return true;
		}

		void NkMeshSystem::Shutdown() {
			ReleaseAll();
		}

		NkMeshHandle NkMeshSystem::Alloc(const MeshEntry &e) {
			NkMeshHandle h{mNextId++};
			mMeshes.Insert(h.id, e);
			return h;
		}

		NkMeshHandle NkMeshSystem::Create(const NkMeshDesc &desc) {
			MeshEntry e;
			e.layout = desc.layout;
			e.vertexCount = desc.vertexCount;
			e.indexCount = desc.indexCount;
			e.subMeshes = desc.subMeshes;
			e.bounds = desc.bounds;
			e.dynamic = desc.dynamic;
			e.debugName = desc.debugName;

			NkBufferDesc vbd;
			vbd.sizeBytes = desc.vertexCount * desc.layout.stride;
			vbd.usage =
				desc.dynamic ? NkResourceUsage::NK_ResourceUsage_Upload : NkResourceUsage::NK_ResourceUsage_Immutable;
			vbd.type = NkBufferType::NK_BufferType_Vertex;
			vbd.initialData = desc.vertices;
			e.vbo = mDevice->CreateBuffer(vbd);

			if (desc.indices && desc.indexCount > 0) {
				NkBufferDesc ibd;
				ibd.sizeBytes = desc.indexCount * sizeof(uint32);
				ibd.usage = desc.dynamic ? NkResourceUsage::NK_ResourceUsage_Upload
										 : NkResourceUsage::NK_ResourceUsage_Immutable;
				ibd.type = NkBufferType::NK_BufferType_Index;
				ibd.initialData = desc.indices;
				e.ibo = mDevice->CreateBuffer(ibd);
			}

			// Copie CPU (modele Blender : le CPU reste l'autorite du mesh).
			if (desc.keepCPU && desc.vertices && desc.vertexCount > 0) {
				const uint32 vbytes = desc.vertexCount * desc.layout.stride;
				e.cpuVerts.Resize(vbytes);
				std::memcpy(e.cpuVerts.Data(), desc.vertices, vbytes);
				e.cpuRevision = ++mRevisionCpu; //
				if (desc.indices && desc.indexCount > 0) {
					e.cpuIdx.Resize(desc.indexCount);
					std::memcpy(e.cpuIdx.Data(), desc.indices, desc.indexCount * sizeof(uint32));
				}
			}

			// Si pas de sous-meshes, créer un sous-mesh qui couvre tout
			if (e.subMeshes.Empty()) {
				NkSubMesh sm;
				sm.name = desc.debugName;
				sm.firstIndex = 0;
				sm.indexCount = desc.indexCount;
				sm.bounds = desc.bounds;
				e.subMeshes.PushBack(sm);
			}
			return Alloc(e);
		}

		NkMeshHandle NkMeshSystem::Import(const NkString &path, bool importMat) {
			// importMat est ignore pour le MVP : les materiaux glTF sont differes
			// (NkMaterialSystem est en cours de reecriture). Les sous-meshes sont
			// crees avec material invalide ; l'appelant assigne ses materiaux.
			(void)importMat;

			// Detection de format par extension (insensible a la casse).
			NkString lower = path;
			for (uint32 i = 0; i < (uint32)lower.Size(); ++i) {
				char c = lower[i];
				if (c >= 'A' && c <= 'Z')
					lower[i] = (char)(c + 32);
			}

			// Tous les loaders produisent le meme format CPU (NkGLTFMeshData) ;
			// on factorise la creation du mesh GPU.
			NkGLTFMeshData data;
			bool ok = false;
			if (lower.EndsWith(".gltf") || lower.EndsWith(".glb"))
				ok = LoadGLTF(path, data);
			else if (lower.EndsWith(".obj"))
				ok = LoadOBJ(path, data);
			else if (lower.EndsWith(".stl"))
				ok = LoadSTL(path, data);
			else if (lower.EndsWith(".ply"))
				ok = LoadPLY(path, data);
			else if (lower.EndsWith(".fbx"))
				ok = LoadFBX(path, data);
			else if (lower.EndsWith(".dae"))
				ok = LoadDAE(path, data);
			else if (lower.EndsWith(".usda") || lower.EndsWith(".usd"))
				ok = LoadUSDA(path, data);
			else {
				logger.Warnf("[NkMeshSystem] Import : format non gere '%s' (fallback cube)\n", path.CStr());
				return GetCube();
			}

			if (ok) {
				NkMeshDesc d;
				d.layout = NkVertexLayout::Default3D();
				d.vertices = data.vertices.Data();
				d.vertexCount = (uint32)data.vertices.Size();
				d.indices = data.indices.Data();
				d.indexCount = (uint32)data.indices.Size();
				d.subMeshes = data.subMeshes;
				d.bounds = data.bounds;
				d.debugName = data.debugName;
				// data reste vivant jusqu'a la fin du scope -> Create copie
				// les buffers CPU dans le GPU (CreateBuffer initialData).
				return Create(d);
			}
			logger.Warnf("[NkMeshSystem] Import echoue (fallback cube) : %s\n", path.CStr());
			return GetCube();
		}

		bool NkMeshSystem::UpdateVertices(NkMeshHandle h, const void *data, uint32 count) {
			auto *e = mMeshes.Find(h.id);
			if (!e || !e->dynamic)
				return false;
			// Garder la copie CPU synchro (autorite).
			if (!e->cpuVerts.Empty()) {
				const uint32 bytes = count * e->layout.stride;
				if (bytes == (uint32)e->cpuVerts.Size())
					std::memcpy(e->cpuVerts.Data(), data, bytes);
				e->cpuRevision = ++mRevisionCpu; //
			}
			return mDevice->WriteBuffer(e->vbo, data, count * e->layout.stride);
		}

		bool NkMeshSystem::UpdateVerticesRange(NkMeshHandle h, const void *data, uint32 firstVertex, uint32 count) {
			auto *e = mMeshes.Find(h.id);
			if (!e || !e->dynamic)
				return false;
			if (firstVertex + count > e->vertexCount)
				return false;
			const uint32 stride = e->layout.stride;
			const uint64 offset = (uint64)firstVertex * (uint64)stride;
			const uint64 bytes = (uint64)count * (uint64)stride;
			if (!e->cpuVerts.Empty() && offset + bytes <= (uint64)e->cpuVerts.Size()) {
				std::memcpy(e->cpuVerts.Data() + offset, data, (size_t)bytes);
				e->cpuRevision = ++mRevisionCpu; //
			}
			return mDevice->WriteBuffer(e->vbo, data, bytes, offset);
		}

		bool NkMeshSystem::UpdateIndices(NkMeshHandle h, const uint32 *data, uint32 count) {
			auto *e = mMeshes.Find(h.id);
			if (!e || !e->dynamic)
				return false;
			return mDevice->WriteBuffer(e->ibo, data, count * sizeof(uint32));
		}

		void NkMeshSystem::Release(NkMeshHandle &h) {
			auto *e = mMeshes.Find(h.id);
			if (!e)
				return;
			if (e->vbo.IsValid())
				mDevice->DestroyBuffer(e->vbo);
			if (e->ibo.IsValid())
				mDevice->DestroyBuffer(e->ibo);
			mMeshes.Remove(h.id);
			h = NkMeshHandle::Null();
		}

		void NkMeshSystem::ReleaseAll() {
			for (auto &[id, e] : mMeshes) {
				if (e.vbo.IsValid())
					mDevice->DestroyBuffer(e.vbo);
				if (e.ibo.IsValid())
					mDevice->DestroyBuffer(e.ibo);
			}
			mMeshes.Clear();
		}

		uint32 NkMeshSystem::GetSubMeshCount(NkMeshHandle h) const {
			auto *e = mMeshes.Find(h.id);
			return e ? (uint32)e->subMeshes.Size() : 0;
		}

		const NkSubMesh &NkMeshSystem::GetSubMesh(NkMeshHandle h, uint32 idx) const {
			static NkSubMesh sNull;
			auto *e = mMeshes.Find(h.id);
			if (!e || idx >= (uint32)e->subMeshes.Size())
				return sNull;
			return e->subMeshes[idx];
		}

		bool NkMeshSystem::SetSubMeshMaterial(NkMeshHandle h, uint32 idx, NkMatHandle m) {
			auto *e = mMeshes.Find(h.id);
			if (!e || idx >= (uint32)e->subMeshes.Size())
				return false;
			e->subMeshes[idx].material = m;
			return true;
		}

		const NkAABB &NkMeshSystem::GetBounds(NkMeshHandle h) const {
			static NkAABB sNull;
			auto *e = mMeshes.Find(h.id);
			return e ? e->bounds : sNull;
		}

		NkBufferHandle NkMeshSystem::GetVBO(NkMeshHandle h) const {
			auto *e = mMeshes.Find(h.id);
			return e ? e->vbo : NkBufferHandle{};
		}

		NkBufferHandle NkMeshSystem::GetIBO(NkMeshHandle h) const {
			auto *e = mMeshes.Find(h.id);
			return e ? e->ibo : NkBufferHandle{};
		}

		const void *NkMeshSystem::GetVertices(NkMeshHandle h) const {
			auto *e = mMeshes.Find(h.id);
			return (e && !e->cpuVerts.Empty()) ? (const void *)e->cpuVerts.Data() : nullptr;
		}

		uint32 NkMeshSystem::GetVertexCount(NkMeshHandle h) const {
			auto *e = mMeshes.Find(h.id);
			return e ? e->vertexCount : 0;
		}

		uint32 NkMeshSystem::GetVertexStride(NkMeshHandle h) const {
			auto *e = mMeshes.Find(h.id);
			return e ? e->layout.stride : 0;
		}

		const uint32 *NkMeshSystem::GetIndices(NkMeshHandle h) const {
			auto *e = mMeshes.Find(h.id);
			return (e && !e->cpuIdx.Empty()) ? e->cpuIdx.Data() : nullptr;
		}

		uint32 NkMeshSystem::GetIndexCount(NkMeshHandle h) const {
			auto *e = mMeshes.Find(h.id);
			return e ? e->indexCount : 0;
		}

		bool NkMeshSystem::HasCPUData(NkMeshHandle h) const {
			auto *e = mMeshes.Find(h.id);
			return e && !e->cpuVerts.Empty();
		}

		uint32 NkMeshSystem::GetCPURevision(NkMeshHandle h) const {
			auto *e = mMeshes.Find(h.id);
			return (e && !e->cpuVerts.Empty()) ? e->cpuRevision : 0u;
		}

		// ── Draw ──────────────────────────────────────────────────────────────────
		void NkMeshSystem::BindMesh(NkICommandBuffer *cmd, NkMeshHandle h) {
			auto *e = mMeshes.Find(h.id);
			if (!e)
				return;
			cmd->BindVertexBuffer(0, e->vbo, 0);
			if (e->ibo.IsValid())
				cmd->BindIndexBuffer(e->ibo, NkIndexFormat::NK_IndexFormat_Uint32, 0);
		}

		void NkMeshSystem::DrawSubMesh(NkICommandBuffer *cmd, NkMeshHandle h, uint32 subIdx, uint32 instances) {
			auto *e = mMeshes.Find(h.id);
			if (!e || subIdx >= (uint32)e->subMeshes.Size())
				return;
			const auto &sm = e->subMeshes[subIdx];
			if (!sm.visible)
				return;
			if (e->ibo.IsValid())
				cmd->DrawIndexed(sm.indexCount, instances, sm.firstIndex, sm.baseVertex, 0);
			else
				cmd->Draw(sm.indexCount, instances, sm.firstIndex, 0);
		}

		void NkMeshSystem::DrawAll(NkICommandBuffer *cmd, NkMeshHandle h, uint32 instances) {
			auto *e = mMeshes.Find(h.id);
			if (!e)
				return;
			for (uint32 i = 0; i < (uint32)e->subMeshes.Size(); i++)
				DrawSubMesh(cmd, h, i, instances);
		}

		// ── Primitives ────────────────────────────────────────────────────────────
		inline uint32 PackColor(uint8 r, uint8 g, uint8 b, uint8 a = 255) {
			return ((uint32)a << 24) | ((uint32)b << 16) | ((uint32)g << 8) | r;
		}

		void NkMeshSystem::BuildPrimitives() {
			if (mPrimitivesBuilt)
				return;

			// ── CUBE ──────────────────────────────────────────────────────────────
			{
				// (25/12/2026) Les 24 sommets et 36 indices viennent de NkBuildCubeData
				// (NkCubeAtlas.cpp), ou le bloc d'avant est DEPLACE tel quel : une seule source pour le rendu et
				// pour la peinture de Nogee. Seul changement : uv2 recoit l'atlas 3 x 2 (avant : {0, 0}) ; uv
				// est le meme au bit pres (banc (m13) de Nogee, contre-epreuve NK_CUBE_MUTATION=uv-modifie).
				NkVector<NkVertex3D> verts;
				NkVector<uint32> idx;
				NkBuildCubeData(verts, idx);
				NkMeshDesc d = NkMeshDesc::Simple(NkVertexLayout::Default3D(), verts.Data(), 24, idx.Data(), 36);
				d.debugName = "Cube";
				d.bounds = NkAABB::Unit();

				// Phase M.8 : 6 sous-meshes (un par face) pour material slots.
				// Face order matches `n[6]` above :
				//   slot 0 = +Z (avant), 1 = -Z (arriere), 2 = -X (gauche),
				//   slot 3 = +X (droite), 4 = +Y (dessus), 5 = -Y (dessous).
				// DrawAll(cmd, cube) itere les 6 -> rendu identique au single mesh.
				// Si dc.materialSlots est rempli, le renderer bind un material
				// different par face.
				static const char *kFaceNames[6] = {"+Z front", "-Z back", "-X left",
													"+X right", "+Y top",  "-Y bottom"};
				for (int f = 0; f < 6; f++) {
					NkSubMesh sm;
					sm.name = NkString(kFaceNames[f]);
					sm.firstIndex = (uint32)(f * 6);
					sm.indexCount = 6;
					sm.bounds = d.bounds;
					d.subMeshes.PushBack(sm);
				}
				mCube = Create(d);
			}

			// ── PLANE ─────────────────────────────────────────────────────────────
			// (25/12/2026) les sommets viennent de NkBuildPlaneData (NkPrimitiveData.cpp, une seule source). Avant :
			// NkVertex3D verts[4];
			// uint32 idx[6];
			// verts[0] = {{-0.5f, 0, 0.5f}, {0, 1, 0}, {1, 0, 0}, {0, 1}, {0, 1}, PackColor(255, 255, 255)};
			// verts[1] = {{0.5f, 0, 0.5f}, {0, 1, 0}, {1, 0, 0}, {1, 1}, {1, 1}, PackColor(255, 255, 255)};
			// verts[2] = {{0.5f, 0, -0.5f}, {0, 1, 0}, {1, 0, 0}, {1, 0}, {1, 0}, PackColor(255, 255, 255)};
			// verts[3] = {{-0.5f, 0, -0.5f}, {0, 1, 0}, {1, 0, 0}, {0, 0}, {0, 0}, PackColor(255, 255, 255)};
			// idx[0] = 0; idx[1] = 2; idx[2] = 1; idx[3] = 0; idx[4] = 3; idx[5] = 2;
			// NkMeshDesc d = NkMeshDesc::Simple(NkVertexLayout::Default3D(), verts, 4, idx, 6);
			{
				NkVector<NkVertex3D> verts;
				NkVector<uint32> idx;
				NkBuildPlaneData(verts, idx);
				NkMeshDesc d = NkMeshDesc::Simple(NkVertexLayout::Default3D(), verts.Data(), 4, idx.Data(), 6);
				d.debugName = "Plane";
				d.bounds = {{-0.5f, 0, -0.5f}, {0.5f, 0, 0.5f}};
				mPlane = Create(d);
			}

			// ── QUAD (NDC, pour fullscreen post-process) ──────────────────────────
			// (25/12/2026) les sommets viennent de NkBuildQuadData (NkPrimitiveData.cpp). Avant :
			// NkVertex3D verts[4];
			// uint32 idx[6];
			// verts[0] = {{-1, -1, 0}, {0, 0, 1}, {1, 0, 0}, {0, 0}, {0, 0}, PackColor(255, 255, 255)};
			// verts[1] = {{1, -1, 0}, {0, 0, 1}, {1, 0, 0}, {1, 0}, {1, 0}, PackColor(255, 255, 255)};
			// verts[2] = {{1, 1, 0}, {0, 0, 1}, {1, 0, 0}, {1, 1}, {1, 1}, PackColor(255, 255, 255)};
			// verts[3] = {{-1, 1, 0}, {0, 0, 1}, {1, 0, 0}, {0, 1}, {0, 1}, PackColor(255, 255, 255)};
			// idx[0] = 0; idx[1] = 1; idx[2] = 2; idx[3] = 0; idx[4] = 2; idx[5] = 3;
			// NkMeshDesc d = NkMeshDesc::Simple(NkVertexLayout::Default3D(), verts, 4, idx, 6);
			{
				NkVector<NkVertex3D> verts;
				NkVector<uint32> idx;
				NkBuildQuadData(verts, idx);
				NkMeshDesc d = NkMeshDesc::Simple(NkVertexLayout::Default3D(), verts.Data(), 4, idx.Data(), 6);
				d.debugName = "NDCQuad";
				mQuad = Create(d);
			}

			// ── SPHERE ────────────────────────────────────────────────────────────
			{
				NkVector<NkVertex3D> v;
				NkVector<uint32> i;
				BuildSphereData(32, 32, v, i);
				NkMeshDesc d = NkMeshDesc::Simple(NkVertexLayout::Default3D(), v.Data(), (uint32)v.Size(), i.Data(),
												  (uint32)i.Size());
				d.debugName = "Sphere";
				d.bounds = NkAABB::Unit();
				mSphere = Create(d);
			}

			// ── ICOSPHERE ─────────────────────────────────────────────────────────
			{
				NkVector<NkVertex3D> v;
				NkVector<uint32> i;
				BuildIcosphereData(3, v, i);
				NkMeshDesc d = NkMeshDesc::Simple(NkVertexLayout::Default3D(), v.Data(), (uint32)v.Size(), i.Data(),
												  (uint32)i.Size());
				d.debugName = "Icosphere";
				d.bounds = NkAABB::Unit();
				mIcosphere = Create(d);
			}

			// ── CYLINDER ─────────────────────────────────────────────────────────
			{
				const uint32 segs = 32;
				NkVector<NkVertex3D> v;
				NkVector<uint32> idx;
				uint32 white = PackColor(255, 255, 255);
				for (uint32 s = 0; s <= segs; s++) {
					float32 a = 2.f * NK_PI * s / segs;
					float32 c = cosf(a), sn = sinf(a);
					NkVertex3D top, bot;
					top.pos = {c * 0.5f, 0.5f, sn * 0.5f};
					top.normal = {c, 0, sn};
					top.tangent = {-sn, 0, c};
					top.uv = {(float32)s / segs, 0};
					top.color = white;
					bot.pos = {c * 0.5f, -0.5f, sn * 0.5f};
					bot.normal = {c, 0, sn};
					bot.tangent = {-sn, 0, c};
					bot.uv = {(float32)s / segs, 1};
					bot.color = white;
					v.PushBack(top);
					v.PushBack(bot);
				}
				for (uint32 s = 0; s < segs; s++) {
					uint32 b = s * 2;
					idx.PushBack(b);
					idx.PushBack(b + 1);
					idx.PushBack(b + 2);
					idx.PushBack(b + 1);
					idx.PushBack(b + 3);
					idx.PushBack(b + 2);
				}
				NkMeshDesc d = NkMeshDesc::Simple(NkVertexLayout::Default3D(), v.Data(), (uint32)v.Size(), idx.Data(),
												  (uint32)idx.Size());
				d.debugName = "Cylinder";
				d.bounds = {{-0.5f, -0.5f, -0.5f}, {0.5f, 0.5f, 0.5f}};
				mCylinder = Create(d);
			}

			// ── CONE ─────────────────────────────────────────────────────────────
			{
				const uint32 segs = 32;
				NkVector<NkVertex3D> v;
				NkVector<uint32> idx;
				uint32 white = PackColor(255, 255, 255);
				NkVertex3D tip;
				tip.pos = {0, 0.5f, 0};
				tip.normal = {0, 1, 0};
				tip.color = white;
				v.PushBack(tip);
				for (uint32 s = 0; s <= segs; s++) {
					float32 a = 2 * NK_PI * s / segs;
					NkVertex3D b;
					b.pos = {cosf(a) * 0.5f, -0.5f, sinf(a) * 0.5f};
					b.normal = {cosf(a), 0.5f, sinf(a)};
					b.color = white;
					b.uv = {(float32)s / segs, 1.f};
					v.PushBack(b);
				}
				for (uint32 s = 0; s < segs; s++) {
					idx.PushBack(0);
					idx.PushBack(s + 1);
					idx.PushBack(s + 2);
				}
				NkMeshDesc d = NkMeshDesc::Simple(NkVertexLayout::Default3D(), v.Data(), (uint32)v.Size(), idx.Data(),
												  (uint32)idx.Size());
				d.debugName = "Cone";
				d.bounds = {{-0.5f, -0.5f, -0.5f}, {0.5f, 0.5f, 0.5f}};
				mCone = Create(d);
			}

			// ── CAPSULE = CYLINDRE + 2 demi-sphères ───────────────────────────────
			// (simplifié — utilise un cylindre pour l'instant)
			// Primitives FERMEES : le cylindre etait un tube sans chapeaux, le
			// cone n'avait pas de base (constate dans le modeleur), la capsule
			// devient une vraie capsule.
			mPrimitivesBuilt = true; // evite toute re-entree des createurs
			mCylinder = CreateCylinderMesh(32);
			mCone = CreateConeMesh(32);
			mCapsule = CreateCapsuleMesh(24, 8);

			mPrimitivesBuilt = true;
		}

		void NkMeshSystem::BuildSphereData(uint32 stacks, uint32 slices, NkVector<NkVertex3D> &v,
										   NkVector<uint32> &idx) {
			// (25/12/2026) une seule source : NkBuildSphereData (NkPrimitiveData.cpp), le corps recopie mot pour mot.
			NkBuildSphereData(stacks, slices, v, idx);
		}

		// (25/12/2026) L'ANCIEN CORPS, garde en commentaire (il vit maintenant dans NkPrimitiveData.cpp) :
#if 0
		void NkMeshSystem::BuildSphereData(uint32 stacks, uint32 slices, NkVector<NkVertex3D> &v,
										   NkVector<uint32> &idx) {
			uint32 white = PackColor(255, 255, 255);
			for (uint32 i = 0; i <= stacks; i++) {
				const bool pole = (i == 0 || i == stacks);
				float32 phi = NK_PI * i / stacks;
				// sinf(NK_PI) vaut 1.2e-16, pas 0 : au pole sud les sommets se retrouvent
				// disperses sur ~6e-17 unite au lieu d'etre exactement confondus. C'est
				// invisible a l'oeil mais cela met en echec toute soudure/comparaison
				// exacte de positions (edition, deduplication). On force la valeur exacte.
				float32 sp = pole ? 0.f : sinf(phi);
				float32 cp = (i == 0) ? 1.f : ((i == stacks) ? -1.f : cosf(phi));
				for (uint32 j = 0; j <= slices; j++) {
					float32 theta = 2 * NK_PI * j / slices;
					float32 x = sp * cosf(theta);
					float32 y = cp;
					float32 z = sp * sinf(theta);
					NkVertex3D vt;
					vt.pos = {x * 0.5f, y * 0.5f, z * 0.5f};
					vt.normal = pole ? NkVec3f{0.f, cp, 0.f} : NkVec3f{x, y, z};
					vt.tangent = {-sinf(theta), 0, cosf(theta)};
					// COUTURE : la colonne j=0 (u=0) et la colonne j=slices (u=1) occupent la
					// MEME position -> le dedoublement est VOULU et obligatoire. Une sphere
					// fermee ne peut pas porter un depliage UV continu (il faut couper quelque
					// part) ; sans cette colonne dupliquee, u sauterait de 1 a 0 a l'interieur
					// d'un triangle et les derivees d'UV feraient choisir le mip le plus grossier
					// sur toute une bande -> trait flou visible. Blender fait exactement pareil.
					//
					// AUX POLES : u decale d'un demi-pas. Les deux sommets de base du triangle
					// polaire portent u=j/slices et u=(j+1)/slices ; centrer le sommet du pole
					// entre les deux evite l'etirement en eventail de la texture au sommet.
					vt.uv = {pole ? ((float32)j + 0.5f) / slices : (float32)j / slices,
							 1.f - (float32)i / stacks};
					vt.color = white;
					v.PushBack(vt);
				}
			}
			// Les rangees polaires sont degenerees : leurs slices+1 sommets sont confondus.
			// Emettre le quad complet y produit un triangle d'aire nulle (64 sur 2048 en
			// 32x32, soit 3,1 % de la charge de sommets pour zero pixel). On emet un
			// EVENTAIL au pole, comme le fait Blender.
			const uint32 S1 = slices + 1;
			for (uint32 i = 0; i < stacks; i++)
				for (uint32 j = 0; j < slices; j++) {
					const uint32 b = i * S1 + j;
					if (i == 0) {
						// Eventail nord : (pole_j, base_j, base_j+1). Le sommet polaire
						// choisi est b (u = (j+0.5)/slices), centre entre les deux bases.
						idx.PushBack(b);
						idx.PushBack(b + S1);
						idx.PushBack(b + S1 + 1);
					} else if (i + 1 == stacks) {
						// Eventail sud : (haut_j, pole_j, haut_j+1).
						idx.PushBack(b);
						idx.PushBack(b + S1);
						idx.PushBack(b + 1);
					} else {
						idx.PushBack(b);
						idx.PushBack(b + S1);
						idx.PushBack(b + 1);
						idx.PushBack(b + 1);
						idx.PushBack(b + S1);
						idx.PushBack(b + S1 + 1);
					}
				}
		}
#endif

		void NkMeshSystem::BuildIcosphereData(uint32 subs, NkVector<NkVertex3D> &v, NkVector<uint32> &idx) {
			// (25/12/2026) une seule source : NkBuildIcosphereData (NkPrimitiveData.cpp), le corps recopie mot pour
			// mot.
			NkBuildIcosphereData(subs, v, idx);
		}

		// (25/12/2026) L'ANCIEN CORPS, garde en commentaire (il vit maintenant dans NkPrimitiveData.cpp) :
#if 0
		void NkMeshSystem::BuildIcosphereData(uint32 subs, NkVector<NkVertex3D> &v, NkVector<uint32> &idx) {
			// Icosahedron base
			float32 phi = (1.f + sqrtf(5.f)) * 0.5f;
			float32 d = 1.f / sqrtf(1.f + phi * phi);
			float32 p = phi * d;
			NkVec3f base[12] = {{-d, p, 0},	 {d, p, 0},	 {-d, -p, 0}, {d, -p, 0}, {0, -d, p},  {0, d, p},
								{0, -d, -p}, {0, d, -p}, {p, 0, -d},  {p, 0, d},  {-p, 0, -d}, {-p, 0, d}};
			uint32 baseFaces[20][3] = {{0, 11, 5}, {0, 5, 1},  {0, 1, 7},	{0, 7, 10}, {0, 10, 11},
									   {1, 5, 9},  {5, 11, 4}, {11, 10, 2}, {10, 7, 6}, {7, 1, 8},
									   {3, 9, 4},  {3, 4, 2},  {3, 2, 6},	{3, 6, 8},	{3, 8, 9},
									   {4, 9, 5},  {2, 4, 11}, {6, 2, 10},	{8, 6, 7},	{9, 8, 1}};
			uint32 white = PackColor(255, 255, 255);
			for (auto &p3 : base) {
				float32 l = sqrtf(p3.x * p3.x + p3.y * p3.y + p3.z * p3.z);
				NkVertex3D vt;
				vt.pos = {p3.x / l * 0.5f, p3.y / l * 0.5f, p3.z / l * 0.5f};
				vt.normal = {p3.x / l, p3.y / l, p3.z / l};
				// TANGENTE : elle manquait -- le TBN du shader se construisait
				// sur un vecteur nul et l'eclairage partait en vrille. Direction
				// de la longitude, comme la sphere UV ; aux poles (x=z=0), +X.
				{
					const float32 tl = sqrtf(p3.x * p3.x + p3.z * p3.z);
					if (tl > 1e-6f)
						vt.tangent = {-p3.z / tl, 0.f, p3.x / tl};
					else
						vt.tangent = {1.f, 0.f, 0.f};
				}
				vt.uv = {(atan2f(p3.z, p3.x) / (2 * NK_PI) + 0.5f), (asinf(p3.y / l) / NK_PI + 0.5f)};
				vt.color = white;
				v.PushBack(vt);
			}
			// ENROULEMENT INVERSE au moment de l'emission : la table des faces
			// est la table classique de l'icosaedre, anti-horaire vue de
			// l'exterieur (convention OpenGL) -- or NOS faces avant sont
			// HORAIRES (sphere UV, cylindre, cone : tous horaires). Emise telle
			// quelle, l'icosphere montrait son envers : eclairage inverse.
			for (auto &f : baseFaces) {
				idx.PushBack(f[0]);
				idx.PushBack(f[2]);
				idx.PushBack(f[1]);
			}
			// TODO: subdivisions
			(void)subs;
		}
#endif

		NkMeshDesc NkMeshDesc::Simple(const NkVertexLayout &l, const void *verts, uint32 vc, const uint32 *inds,
									  uint32 ic) {
			NkMeshDesc d;
			d.layout = l;
			d.vertices = verts;
			d.vertexCount = vc;
			d.indices = inds;
			d.indexCount = ic;
			// Meshes "Simple" = petits meshes procéduraux/inline (primitives, meshes
			// éditables) -> on garde la copie CPU (éditables sans readback). Les GROS
			// assets importés (NkMeshSystem::Import) construisent un NkMeshDesc brut
			// avec keepCPU=false par défaut -> pas de gaspillage RAM au runtime jeu.
			d.keepCPU = true;
			return d;
		}

		// ── Getters primitives ────────────────────────────────────────────────────
		NkMeshHandle NkMeshSystem::GetCube() {
			BuildPrimitives();
			return mCube;
		}

		NkMeshHandle NkMeshSystem::GetSphere(uint32, uint32) {
			BuildPrimitives();
			return mSphere;
		}

		NkMeshHandle NkMeshSystem::GetIcosphere(uint32) {
			BuildPrimitives();
			return mIcosphere;
		}

		NkMeshHandle NkMeshSystem::GetPlane(uint32, uint32) {
			BuildPrimitives();
			return mPlane;
		}

		NkMeshHandle NkMeshSystem::GetQuad() {
			BuildPrimitives();
			return mQuad;
		}

		NkMeshHandle NkMeshSystem::GetCylinder(uint32) {
			BuildPrimitives();
			return mCylinder;
		}

		NkMeshHandle NkMeshSystem::GetCone(uint32) {
			BuildPrimitives();
			return mCone;
		}

		NkMeshHandle NkMeshSystem::GetCapsule(uint32) {
			BuildPrimitives();
			return mCapsule;
		}

		// ── GENERATEURS PARAMETRIQUES (menu Ajouter du modeleur) ─────────────────
		// Un mesh NEUF par appel (l'appelant garde le handle). Les chapeaux sont
		// emis dans les deux sens : visibles quelle que soit la politique de
		// culling, pour un cout negligeable.
		// (25/12/2026) NkPushCapDisc et les corps des Create*Mesh ci-dessous vivent maintenant dans NkPrimitiveData.cpp
		// (une seule source pour la forme) ; les anciens corps restent ici en commentaire.
#if 0
		static void NkPushCapDisc(NkVector<NkVertex3D> &v, NkVector<uint32> &idx, float32 y,
								  float32 radius, float32 ny, uint32 segs, uint32 white) {
			const uint32 base = (uint32)v.Size();
			NkVertex3D ctr;
			ctr.pos = {0.f, y, 0.f};
			ctr.normal = {0.f, ny, 0.f};
			ctr.tangent = {1.f, 0.f, 0.f};
			ctr.uv = {0.5f, 0.5f};
			ctr.color = white;
			v.PushBack(ctr);
			for (uint32 s2 = 0; s2 <= segs; s2++) {
				float32 a = 2.f * NK_PI * s2 / segs;
				NkVertex3D b;
				b.pos = {cosf(a) * radius, y, sinf(a) * radius};
				b.normal = {0.f, ny, 0.f};
				b.tangent = {-sinf(a), 0.f, cosf(a)};
				b.uv = {0.5f + cosf(a) * 0.5f, 0.5f + sinf(a) * 0.5f};
				b.color = white;
				v.PushBack(b);
			}
			for (uint32 s2 = 0; s2 < segs; s2++) {
				idx.PushBack(base);
				idx.PushBack(base + 1 + s2);
				idx.PushBack(base + 2 + s2);
				idx.PushBack(base);
				idx.PushBack(base + 2 + s2);
				idx.PushBack(base + 1 + s2);
			}
		}
#endif
		NkMeshHandle NkMeshSystem::CreateSphereMesh(uint32 stacks, uint32 slices) {
			if (stacks < 3)
				stacks = 3;
			if (slices < 3)
				slices = 3;
			NkVector<NkVertex3D> v;
			NkVector<uint32> idx;
			BuildSphereData(stacks, slices, v, idx);
			{
				NkMeshDesc d = NkMeshDesc::Simple(NkVertexLayout::Default3D(), v.Data(), (uint32)v.Size(), idx.Data(),
												  (uint32)idx.Size());
				d.debugName = "SphereParam";
				d.bounds = NkAABB::Unit();
				return Create(d);
			}
		}

		NkMeshHandle NkMeshSystem::CreateIcosphereMesh(uint32 subdivisions) {
			if (subdivisions > 5)
				subdivisions = 5;
			NkVector<NkVertex3D> v;
			NkVector<uint32> idx;
			BuildIcosphereData(subdivisions, v, idx);
			{
				NkMeshDesc d = NkMeshDesc::Simple(NkVertexLayout::Default3D(), v.Data(), (uint32)v.Size(), idx.Data(),
												  (uint32)idx.Size());
				d.debugName = "IcoParam";
				d.bounds = NkAABB::Unit();
				return Create(d);
			}
		}

		NkMeshHandle NkMeshSystem::CreatePlaneMesh(uint32 divX, uint32 divY) {
			if (divX < 1)
				divX = 1;
			if (divY < 1)
				divY = 1;
			if (divX > 128)
				divX = 128;
			if (divY > 128)
				divY = 128;
			NkVector<NkVertex3D> v;
			NkVector<uint32> idx;
			const uint32 white = PackColor(255, 255, 255);
			// DEUX NAPPES de sommets, une par face. L'ancienne version dupliquait
			// seulement les TRIANGLES (deux enroulements sur les memes sommets a
			// normale +Y) : vu de dessous, le plan s'eclairait donc comme un
			// dessus -- soleil au zenith, face inferieure illuminee. Chaque face
			// porte desormais SA normale ; le dessous s'eteint par N.L.
			for (uint32 j = 0; j <= divY; j++)
				for (uint32 i = 0; i <= divX; i++) {
					NkVertex3D p2;
					p2.pos = {(float32)i / divX - 0.5f, 0.f, (float32)j / divY - 0.5f};
					p2.normal = {0.f, 1.f, 0.f};
					p2.tangent = {1.f, 0.f, 0.f};
					p2.uv = {(float32)i / divX, (float32)j / divY};
					p2.color = white;
					v.PushBack(p2);
				}
			const uint32 n1 = (uint32)v.Size(); // debut de la nappe du dessous
			for (uint32 j = 0; j <= divY; j++)
				for (uint32 i = 0; i <= divX; i++) {
					NkVertex3D p2;
					p2.pos = {(float32)i / divX - 0.5f, 0.f, (float32)j / divY - 0.5f};
					p2.normal = {0.f, -1.f, 0.f};
					// tangente miroir : garde le triedre (T, B, N) direct cote pile
					p2.tangent = {-1.f, 0.f, 0.f};
					p2.uv = {(float32)i / divX, (float32)j / divY};
					p2.color = white;
					v.PushBack(p2);
				}
			for (uint32 j = 0; j < divY; j++)
				for (uint32 i = 0; i < divX; i++) {
					const uint32 a = j * (divX + 1) + i;
					const uint32 b = a + divX + 1;
					// enroulement visible d'EN BAS -> nappe du dessous (normale -Y)
					idx.PushBack(n1 + a);
					idx.PushBack(n1 + b);
					idx.PushBack(n1 + a + 1);
					idx.PushBack(n1 + a + 1);
					idx.PushBack(n1 + b);
					idx.PushBack(n1 + b + 1);
					// enroulement visible d'EN HAUT -> nappe du dessus (normale +Y)
					idx.PushBack(a);
					idx.PushBack(a + 1);
					idx.PushBack(b);
					idx.PushBack(a + 1);
					idx.PushBack(b + 1);
					idx.PushBack(b);
				}
			{
				NkMeshDesc d = NkMeshDesc::Simple(NkVertexLayout::Default3D(), v.Data(), (uint32)v.Size(), idx.Data(),
												  (uint32)idx.Size());
				d.debugName = "PlaneParam";
				d.bounds = NkAABB{{-0.5f, -0.01f, -0.5f}, {0.5f, 0.01f, 0.5f}};
				return Create(d);
			}
		}

		// (25/12/2026) LES CORPS DES QUATRE GENERATEURS viennent de NkPrimitiveData.cpp (une seule source) ; le
		// descripteur (nom, boite) reste ici, comme avant. Les anciens corps suivent, en commentaire.
		NkMeshHandle NkMeshSystem::CreateCylinderMesh(uint32 segs) {
			NkVector<NkVertex3D> v;
			NkVector<uint32> idx;
			NkBuildCylinderData(segs, v, idx);
			NkMeshDesc d = NkMeshDesc::Simple(NkVertexLayout::Default3D(), v.Data(), (uint32)v.Size(), idx.Data(),
											  (uint32)idx.Size());
			d.debugName = "CylinderParam";
			d.bounds = NkAABB::Unit();
			return Create(d);
		}

		NkMeshHandle NkMeshSystem::CreateConeMesh(uint32 segs) {
			NkVector<NkVertex3D> v;
			NkVector<uint32> idx;
			NkBuildConeData(segs, v, idx);
			NkMeshDesc d = NkMeshDesc::Simple(NkVertexLayout::Default3D(), v.Data(), (uint32)v.Size(), idx.Data(),
											  (uint32)idx.Size());
			d.debugName = "ConeParam";
			d.bounds = NkAABB::Unit();
			return Create(d);
		}

		NkMeshHandle NkMeshSystem::CreateTorusMesh(uint32 majorSegs, uint32 minorSegs, float32 minorRadius) {
			NkVector<NkVertex3D> v;
			NkVector<uint32> idx;
			float32 rMin = minorRadius;
			NkBuildTorusData(majorSegs, minorSegs, minorRadius, v, idx, &rMin);
			NkMeshDesc d = NkMeshDesc::Simple(NkVertexLayout::Default3D(), v.Data(), (uint32)v.Size(), idx.Data(),
											  (uint32)idx.Size());
			d.debugName = "TorusParam";
			d.bounds = NkAABB{{-0.5f, -rMin, -0.5f}, {0.5f, rMin, 0.5f}};
			return Create(d);
		}

		NkMeshHandle NkMeshSystem::CreateCapsuleMesh(uint32 segs, uint32 rings) {
			NkVector<NkVertex3D> v;
			NkVector<uint32> idx;
			NkBuildCapsuleData(segs, rings, v, idx);
			NkMeshDesc d = NkMeshDesc::Simple(NkVertexLayout::Default3D(), v.Data(), (uint32)v.Size(), idx.Data(),
											  (uint32)idx.Size());
			d.debugName = "CapsuleParam";
			d.bounds = NkAABB{{-0.25f, -0.5f, -0.25f}, {0.25f, 0.5f, 0.25f}};
			return Create(d);
		}

#if 0
		NkMeshHandle NkMeshSystem::CreateCylinderMesh(uint32 segs) {
			if (segs < 3)
				segs = 3;
			if (segs > 256)
				segs = 256;
			NkVector<NkVertex3D> v;
			NkVector<uint32> idx;
			const uint32 white = PackColor(255, 255, 255);
			for (uint32 s2 = 0; s2 <= segs; s2++) {
				float32 a = 2.f * NK_PI * s2 / segs;
				float32 c = cosf(a), sn = sinf(a);
				NkVertex3D top, bot;
				top.pos = {c * 0.5f, 0.5f, sn * 0.5f};
				top.normal = {c, 0, sn};
				top.tangent = {-sn, 0, c};
				top.uv = {(float32)s2 / segs, 0};
				top.color = white;
				bot = top;
				bot.pos = {c * 0.5f, -0.5f, sn * 0.5f};
				bot.uv = {(float32)s2 / segs, 1};
				v.PushBack(top);
				v.PushBack(bot);
			}
			for (uint32 s2 = 0; s2 < segs; s2++) {
				uint32 b = s2 * 2;
				idx.PushBack(b);
				idx.PushBack(b + 1);
				idx.PushBack(b + 2);
				idx.PushBack(b + 1);
				idx.PushBack(b + 3);
				idx.PushBack(b + 2);
			}
			// FERME : les deux chapeaux (c'etait un tube ouvert, Rihen).
			NkPushCapDisc(v, idx, 0.5f, 0.5f, 1.f, segs, white);
			NkPushCapDisc(v, idx, -0.5f, 0.5f, -1.f, segs, white);
			{
				NkMeshDesc d = NkMeshDesc::Simple(NkVertexLayout::Default3D(), v.Data(),
												  (uint32)v.Size(), idx.Data(), (uint32)idx.Size());
				d.debugName = "CylinderParam";
				d.bounds = NkAABB::Unit();
				return Create(d);
			}
		}
		NkMeshHandle NkMeshSystem::CreateConeMesh(uint32 segs) {
			if (segs < 3)
				segs = 3;
			if (segs > 256)
				segs = 256;
			NkVector<NkVertex3D> v;
			NkVector<uint32> idx;
			const uint32 white = PackColor(255, 255, 255);
			NkVertex3D tip;
			tip.pos = {0, 0.5f, 0};
			tip.normal = {0, 1, 0};
			tip.tangent = {1, 0, 0};
			tip.uv = {0.5f, 0.f};
			tip.color = white;
			v.PushBack(tip);
			for (uint32 s2 = 0; s2 <= segs; s2++) {
				float32 a = 2 * NK_PI * s2 / segs;
				NkVertex3D b;
				b.pos = {cosf(a) * 0.5f, -0.5f, sinf(a) * 0.5f};
				b.normal = {cosf(a), 0.5f, sinf(a)};
				b.tangent = {-sinf(a), 0.f, cosf(a)};
				b.uv = {(float32)s2 / segs, 1.f};
				b.color = white;
				v.PushBack(b);
			}
			for (uint32 s2 = 0; s2 < segs; s2++) {
				idx.PushBack(0);
				idx.PushBack(s2 + 1);
				idx.PushBack(s2 + 2);
			}
			// FERME : la base (elle manquait).
			NkPushCapDisc(v, idx, -0.5f, 0.5f, -1.f, segs, white);
			{
				NkMeshDesc d = NkMeshDesc::Simple(NkVertexLayout::Default3D(), v.Data(),
												  (uint32)v.Size(), idx.Data(), (uint32)idx.Size());
				d.debugName = "ConeParam";
				d.bounds = NkAABB::Unit();
				return Create(d);
			}
		}
		NkMeshHandle NkMeshSystem::CreateTorusMesh(uint32 majorSegs, uint32 minorSegs,
												   float32 minorRadius) {
			if (majorSegs < 3)
				majorSegs = 3;
			if (majorSegs > 256)
				majorSegs = 256;
			if (minorSegs < 3)
				minorSegs = 3;
			if (minorSegs > 128)
				minorSegs = 128;
			float32 rMin = minorRadius; // rayon INTERNE demande (Rihen)
			if (rMin < 0.02f)
				rMin = 0.02f;
			if (rMin > 0.45f)
				rMin = 0.45f;
			const float32 rMaj = 0.5f - rMin;
			NkVector<NkVertex3D> v;
			NkVector<uint32> idx;
			const uint32 white = PackColor(255, 255, 255);
			for (uint32 j = 0; j <= minorSegs; j++) {
				const float32 ph = 2.f * NK_PI * j / minorSegs;
				const float32 cp = cosf(ph), sp = sinf(ph);
				for (uint32 i = 0; i <= majorSegs; i++) {
					const float32 th = 2.f * NK_PI * i / majorSegs;
					const float32 ct = cosf(th), st2 = sinf(th);
					NkVertex3D p2;
					p2.pos = {(rMaj + rMin * cp) * ct, rMin * sp, (rMaj + rMin * cp) * st2};
					p2.normal = {cp * ct, sp, cp * st2};
					p2.tangent = {-st2, 0.f, ct};
					p2.uv = {(float32)i / majorSegs, (float32)j / minorSegs};
					p2.color = white;
					v.PushBack(p2);
				}
			}
			// ENROULEMENT HORAIRE vu de l'exterieur (nos faces avant, comme la
			// sphere UV) : l'ancien ordre (a, b, a+1) etait anti-horaire -- le
			// tore montrait son envers et l'eclairage semblait inverse alors
			// que les normales, elles, etaient justes.
			for (uint32 j = 0; j < minorSegs; j++)
				for (uint32 i = 0; i < majorSegs; i++) {
					const uint32 a = j * (majorSegs + 1) + i;
					const uint32 b = a + majorSegs + 1;
					idx.PushBack(a);
					idx.PushBack(a + 1);
					idx.PushBack(b);
					idx.PushBack(a + 1);
					idx.PushBack(b + 1);
					idx.PushBack(b);
				}
			{
				NkMeshDesc d = NkMeshDesc::Simple(NkVertexLayout::Default3D(), v.Data(),
												  (uint32)v.Size(), idx.Data(), (uint32)idx.Size());
				d.debugName = "TorusParam";
				d.bounds = NkAABB{{-0.5f, -rMin, -0.5f}, {0.5f, rMin, 0.5f}};
				return Create(d);
			}
		}
		NkMeshHandle NkMeshSystem::CreateCapsuleMesh(uint32 segs, uint32 rings) {
			if (segs < 3)
				segs = 3;
			if (segs > 128)
				segs = 128;
			if (rings < 2)
				rings = 2;
			if (rings > 32)
				rings = 32;
			const float32 r = 0.25f, hh = 0.25f;
			NkVector<NkVertex3D> v;
			NkVector<uint32> idx;
			const uint32 white = PackColor(255, 255, 255);
			const uint32 rows = rings * 2 + 2;
			for (uint32 k = 0; k < rows; k++) {
				const bool topH = k <= rings;
				const float32 th = topH ? (NK_PI * 0.5f) * k / rings
										: (NK_PI * 0.5f) + (NK_PI * 0.5f) * (k - rings - 1) / rings;
				const float32 y = (topH ? hh : -hh) + r * cosf(th);
				const float32 rad = r * sinf(th);
				for (uint32 s2 = 0; s2 <= segs; s2++) {
					const float32 a = 2.f * NK_PI * s2 / segs;
					NkVertex3D p2;
					p2.pos = {cosf(a) * rad, y, sinf(a) * rad};
					p2.normal = {sinf(th) * cosf(a), cosf(th), sinf(th) * sinf(a)};
					p2.tangent = {-sinf(a), 0.f, cosf(a)};
					p2.uv = {(float32)s2 / segs, (float32)k / (rows - 1)};
					p2.color = white;
					v.PushBack(p2);
				}
			}
			for (uint32 k = 0; k + 1 < rows; k++)
				for (uint32 s2 = 0; s2 < segs; s2++) {
					const uint32 a = k * (segs + 1) + s2;
					const uint32 b = a + segs + 1;
					idx.PushBack(a);
					idx.PushBack(b);
					idx.PushBack(a + 1);
					idx.PushBack(a + 1);
					idx.PushBack(b);
					idx.PushBack(b + 1);
				}
			{
				NkMeshDesc d = NkMeshDesc::Simple(NkVertexLayout::Default3D(), v.Data(),
												  (uint32)v.Size(), idx.Data(), (uint32)idx.Size());
				d.debugName = "CapsuleParam";
				d.bounds = NkAABB{{-0.25f, -0.5f, -0.25f}, {0.25f, 0.5f, 0.25f}};
				return Create(d);
			}
		}
#endif

	} // namespace renderer
} // namespace nkentseu
