// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// NkSLCodeGenGLSL.cpp
// Génération GLSL 4.30+ depuis l'AST NkSL.
// =============================================================================
#include "NKSL/CodeGen/NkSLCodeGen.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKContainers/String/NkStringAlgorithms.h"

namespace nkentseu {

	// =============================================================================
	// Utilitaires de base partagés
	// =============================================================================
	NkString NkSLCodeGenBase::Indent() const {
		NkString s;
		for (uint32 i = 0; i < mIndent; i++)
			s += "    ";
		return s;
	}

	NkString NkSLCodeGenBase::BaseTypeToString(NkSLBaseType t) {
		switch (t) {
			case NkSLBaseType::NK_SLBaseType_Void:
				return "void";
			case NkSLBaseType::NK_SLBaseType_Bool:
				return "bool";
			case NkSLBaseType::NK_SLBaseType_Int:
				return "int";
			case NkSLBaseType::NK_SLBaseType_Ivec2:
				return "ivec2";
			case NkSLBaseType::NK_SLBaseType_Ivec3:
				return "ivec3";
			case NkSLBaseType::NK_SLBaseType_Ivec4:
				return "ivec4";
			case NkSLBaseType::NK_SLBaseType_Uint:
				return "uint";
			case NkSLBaseType::NK_SLBaseType_Uvec2:
				return "uvec2";
			case NkSLBaseType::NK_SLBaseType_Uvec3:
				return "uvec3";
			case NkSLBaseType::NK_SLBaseType_Uvec4:
				return "uvec4";
			case NkSLBaseType::NK_SLBaseType_Float:
				return "float";
			case NkSLBaseType::NK_SLBaseType_Vec2:
				return "vec2";
			case NkSLBaseType::NK_SLBaseType_Vec3:
				return "vec3";
			case NkSLBaseType::NK_SLBaseType_Vec4:
				return "vec4";
			case NkSLBaseType::NK_SLBaseType_Double:
				return "double";
			case NkSLBaseType::NK_SLBaseType_Half: // FP16 natif (additif) —
												   // GL_EXT_shader_explicit_arithmetic_types_float16
				return "float16_t";
			// (13/11/2026, plan RTX etape 2) GL_EXT_ray_query (seules les cibles Vulkan / SPIR-V y arrivent)
			case NkSLBaseType::NK_SLBaseType_Accel_Struct:
				return "accelerationStructureEXT";
			case NkSLBaseType::NK_SLBaseType_Ray_Query:
				return "rayQueryEXT";
			case NkSLBaseType::NK_SLBaseType_Dvec2:
				return "dvec2";
			case NkSLBaseType::NK_SLBaseType_Dvec3:
				return "dvec3";
			case NkSLBaseType::NK_SLBaseType_Dvec4:
				return "dvec4";
			case NkSLBaseType::NK_SLBaseType_Mat2:
				return "mat2";
			case NkSLBaseType::NK_SLBaseType_Mat3:
				return "mat3";
			case NkSLBaseType::NK_SLBaseType_Mat4:
				return "mat4";
			case NkSLBaseType::NK_SLBaseType_Mat2x3:
				return "mat2x3";
			case NkSLBaseType::NK_SLBaseType_Mat2x4:
				return "mat2x4";
			case NkSLBaseType::NK_SLBaseType_Mat3x2:
				return "mat3x2";
			case NkSLBaseType::NK_SLBaseType_Mat3x4:
				return "mat3x4";
			case NkSLBaseType::NK_SLBaseType_Mat4x2:
				return "mat4x2";
			case NkSLBaseType::NK_SLBaseType_Mat4x3:
				return "mat4x3";
			case NkSLBaseType::NK_SLBaseType_Dmat2:
				return "dmat2";
			case NkSLBaseType::NK_SLBaseType_Dmat3:
				return "dmat3";
			case NkSLBaseType::NK_SLBaseType_Dmat4:
				return "dmat4";
			case NkSLBaseType::NK_SLBaseType_Sampler_2D:
				return "sampler2D";
			case NkSLBaseType::NK_SLBaseType_Sampler_2D_Shadow:
				return "sampler2DShadow";
			case NkSLBaseType::NK_SLBaseType_Sampler_2D_Array:
				return "sampler2DArray";
			case NkSLBaseType::NK_SLBaseType_Sampler_2D_Array_Shadow:
				return "sampler2DArrayShadow";
			case NkSLBaseType::NK_SLBaseType_Sampler_Cube:
				return "samplerCube";
			case NkSLBaseType::NK_SLBaseType_Sampler_Cube_Shadow:
				return "samplerCubeShadow";
			case NkSLBaseType::NK_SLBaseType_Sampler_3D:
				return "sampler3D";
			case NkSLBaseType::NK_SLBaseType_Isampler_2D:
				return "isampler2D";
			case NkSLBaseType::NK_SLBaseType_Usampler_2D:
				return "usampler2D";
			case NkSLBaseType::NK_SLBaseType_Image_2D:
				return "image2D";
			case NkSLBaseType::NK_SLBaseType_Iimage_2D:
				return "iimage2D";
			case NkSLBaseType::NK_SLBaseType_Uimage_2D:
				return "uimage2D";
			// --- Samplers/images additionnels (noms GLSL natifs) ---
			case NkSLBaseType::NK_SLBaseType_Sampler_1D:
				return "sampler1D";
			case NkSLBaseType::NK_SLBaseType_Sampler_1D_Array:
				return "sampler1DArray";
			case NkSLBaseType::NK_SLBaseType_Sampler_Cube_Array:
				return "samplerCubeArray";
			case NkSLBaseType::NK_SLBaseType_Sampler_Cube_Array_Shadow:
				return "samplerCubeArrayShadow";
			case NkSLBaseType::NK_SLBaseType_Sampler_2_Dms:
				return "sampler2DMS";
			case NkSLBaseType::NK_SLBaseType_Isampler_1D:
				return "isampler1D";
			case NkSLBaseType::NK_SLBaseType_Usampler_1D:
				return "usampler1D";
			case NkSLBaseType::NK_SLBaseType_Isampler_3D:
				return "isampler3D";
			case NkSLBaseType::NK_SLBaseType_Usampler_3D:
				return "usampler3D";
			case NkSLBaseType::NK_SLBaseType_Isampler_Cube:
				return "isamplerCube";
			case NkSLBaseType::NK_SLBaseType_Usampler_Cube:
				return "usamplerCube";
			case NkSLBaseType::NK_SLBaseType_Isampler_2D_Array:
				return "isampler2DArray";
			case NkSLBaseType::NK_SLBaseType_Usampler_2D_Array:
				return "usampler2DArray";
			case NkSLBaseType::NK_SLBaseType_Isampler_Cube_Array:
				return "isamplerCubeArray";
			case NkSLBaseType::NK_SLBaseType_Usampler_Cube_Array:
				return "usamplerCubeArray";
			case NkSLBaseType::NK_SLBaseType_Image_1D:
				return "image1D";
			case NkSLBaseType::NK_SLBaseType_Iimage_1D:
				return "iimage1D";
			case NkSLBaseType::NK_SLBaseType_Uimage_1D:
				return "uimage1D";
			case NkSLBaseType::NK_SLBaseType_Image_3D:
				return "image3D";
			case NkSLBaseType::NK_SLBaseType_Iimage_3D:
				return "iimage3D";
			case NkSLBaseType::NK_SLBaseType_Uimage_3D:
				return "uimage3D";
			case NkSLBaseType::NK_SLBaseType_Image_Cube:
				return "imageCube";
			case NkSLBaseType::NK_SLBaseType_Iimage_Cube:
				return "iimageCube";
			case NkSLBaseType::NK_SLBaseType_Uimage_Cube:
				return "uimageCube";
			case NkSLBaseType::NK_SLBaseType_Image_2D_Array:
				return "image2DArray";
			case NkSLBaseType::NK_SLBaseType_Iimage_2D_Array:
				return "iimage2DArray";
			case NkSLBaseType::NK_SLBaseType_Uimage_2D_Array:
				return "uimage2DArray";
			default:
				return "float";
		}
	}

	NkString NkSLCodeGenBase::TypeToString(NkSLTypeNode *t) {
		if (!t)
			return "void";
		if (t->baseType == NkSLBaseType::NK_SLBaseType_Struct)
			return t->typeName;
		NkString s = BaseTypeToString(t->baseType);
		if (t->arraySize > 0) {
			char buf[32];
			nkentseu::NkSnprintf(buf, sizeof(buf), "[%u]", t->arraySize);
			s += NkString(buf);
		} else if (t->isUnsized) {
			s += "[]";
		}
		return s;
	}

	// =============================================================================
	// GLSL
	// =============================================================================
	NkString NkSLCodeGenGLSL::BuiltinToGLSL(const NkString &name, NkSLStage stage) {
		if (name == "gl_Position")
			return "gl_Position";
		if (name == "gl_FragCoord")
			return "gl_FragCoord";
		if (name == "gl_FragDepth")
			return "gl_FragDepth";
		if (name == "gl_VertexID")
			return "gl_VertexID";
		if (name == "gl_InstanceID")
			return "gl_InstanceID";
		if (name == "gl_FrontFacing")
			return "gl_FrontFacing";
		if (name == "gl_LocalInvocationID")
			return "gl_LocalInvocationID";
		if (name == "gl_GlobalInvocationID")
			return "gl_GlobalInvocationID";
		if (name == "gl_WorkGroupID")
			return "gl_WorkGroupID";
		return name;
	}

	NkString NkSLCodeGenGLSL::TypeQualifier(NkSLVarDeclNode *v, int bindingBase) {
		if (!v->type)
			return "";
		bool isSamplerOrImage = NkSLTypeIsSampler(v->type->baseType) || NkSLTypeIsImage(v->type->baseType);
		if (isSamplerOrImage) {
			int b = v->binding.HasBinding() ? v->binding.binding : mAutoBinding++;
			char buf[64];
			nkentseu::NkSnprintf(buf, sizeof(buf), "layout(binding = %d) ", b + bindingBase);
			return NkString(buf);
		}
		return "";
	}

	// =============================================================================
	NkSLCompileResult NkSLCodeGenGLSL::Generate(NkSLProgramNode *ast, NkSLStage stage, const NkSLCompileOptions &opts) {
		mOpts = &opts;
		mStage = stage;
		mOutput = "";
		mErrors.Clear();

		GenProgram(ast);

		// FP16 natif (additif) : si `float16_t` apparaît dans le texte généré,
		// injecter l'extension requise juste après #version (post-traitement,
		// cf commentaire de NkSLInjectExtensionIfUsed).
		mOutput = NkSLInjectExtensionIfUsed(mOutput, "float16_t",
											"#extension GL_EXT_shader_explicit_arithmetic_types_float16 : require");

		NkSLCompileResult res;
		res.success = mErrors.Empty();
		res.source = mOutput;
		res.target = NkSLTarget::NK_SLTarget_GLSL;
		res.stage = stage;
		res.errors = mErrors;
		res.warnings = mWarnings;
		for (uint32 i = 0; i < (uint32)res.source.Size(); i++)
			res.bytecode.PushBack((uint8)res.source[i]);
		return res;
	}

	void NkSLCodeGenGLSL::GenProgram(NkSLProgramNode *prog) {
		// Header
		uint32 ver = mOpts->glslVersion;
		if (ver < 430)
			ver = 430;
		char buf[128];
		nkentseu::NkSnprintf(buf, sizeof(buf), "#version %u core\n", ver);
		EmitLine(NkString(buf));
		EmitNewLine();

		// Taille de workgroup compute (renseignée depuis l'AST).
		mLocalSizeX = prog->localSizeX;
		mLocalSizeY = prog->localSizeY;
		mLocalSizeZ = prog->localSizeZ;

		// Extensions
		if (mStage == NkSLStage::NK_SLStage_Compute) {
			EmitLine("#extension GL_ARB_compute_shader : require");
			EmitNewLine();
			char lsbuf[96];
			nkentseu::NkSnprintf(lsbuf, sizeof(lsbuf),
								 "layout(local_size_x = %u, local_size_y = %u, local_size_z = %u) in;", mLocalSizeX,
								 mLocalSizeY, mLocalSizeZ);
			EmitLine(NkString(lsbuf));
			EmitNewLine();
		}

		// Précision par défaut (pour ES)
		if (mOpts->glslEs) {
			EmitLine("precision highp float;");
			EmitLine("precision highp int;");
			EmitNewLine();
		}

		// Pré-passe : détecter varyings-out / UBO / push_constant (Y-flip) + collecter
		// le layout du push_constant pour l'émuler en `_PushConstants[]` (GL).
		mHasVaryingOut = mHasUBO = mHasPushConst = mHasInputs = false;
		mPushInstance = "";
		mPushMembers.Clear();
		mPushVec4Count = 0;
		auto std140 = [](NkSLBaseType t, uint32 &align, uint32 &size) {
			switch (t) {
				case NkSLBaseType::NK_SLBaseType_Float:
				case NkSLBaseType::NK_SLBaseType_Int:
				case NkSLBaseType::NK_SLBaseType_Uint:
				case NkSLBaseType::NK_SLBaseType_Bool:
					align = 4;
					size = 4;
					break;
				case NkSLBaseType::NK_SLBaseType_Vec2:
				case NkSLBaseType::NK_SLBaseType_Ivec2:
					align = 8;
					size = 8;
					break;
				case NkSLBaseType::NK_SLBaseType_Vec3:
				case NkSLBaseType::NK_SLBaseType_Ivec3:
					align = 16;
					size = 12;
					break;
				case NkSLBaseType::NK_SLBaseType_Vec4:
				case NkSLBaseType::NK_SLBaseType_Ivec4:
					align = 16;
					size = 16;
					break;
				case NkSLBaseType::NK_SLBaseType_Mat3:
					align = 16;
					size = 48;
					break;
				case NkSLBaseType::NK_SLBaseType_Mat4:
					align = 16;
					size = 64;
					break;
				default:
					align = 4;
					size = 4;
					break;
			}
		};
		for (auto *child : prog->children) {
			if (!child)
				continue;
			if (child->kind == NkSLNodeKind::NK_SLNodeKind_Decl_Uniform_Block ||
				child->kind == NkSLNodeKind::NK_SLNodeKind_Decl_Storage_Block ||
				child->kind == NkSLNodeKind::NK_SLNodeKind_Decl_Push_Constant) {
				auto *b = static_cast<NkSLBlockDeclNode *>(child);
				const bool isPush = (child->kind == NkSLNodeKind::NK_SLNodeKind_Decl_Push_Constant) ||
									(b->storage == NkSLStorageQual::NK_SLStorageQual_Push_Constant);
				if (isPush) {
					mHasPushConst = true;
					mPushInstance = b->instanceName;
					uint32 cursor = 0;
					for (auto *m : b->members) {
						if (!m || !m->type)
							continue;
						uint32 al, sz;
						std140(m->type->baseType, al, sz);
						cursor = (cursor + al - 1) & ~(al - 1);
						mPushMembers.PushBack({m->name, cursor, m->type->baseType});
						cursor += sz;
					}
					mPushVec4Count = (cursor + 15) / 16;
				} else {
					mHasUBO = true;
				}
			} else if (child->kind == NkSLNodeKind::NK_SLNodeKind_Decl_Output) {
				mHasVaryingOut = true;
			} else if (child->kind == NkSLNodeKind::NK_SLNodeKind_Decl_Input) {
				mHasInputs = true;
			} else if (child->kind == NkSLNodeKind::NK_SLNodeKind_Decl_Var) {
				auto *v = static_cast<NkSLVarDeclNode *>(child);
				if (v->storage == NkSLStorageQual::NK_SLStorageQual_Out)
					mHasVaryingOut = true;
				if (v->storage == NkSLStorageQual::NK_SLStorageQual_In)
					mHasInputs = true;
				if (v->storage == NkSLStorageQual::NK_SLStorageQual_Push_Constant)
					mHasPushConst = true;
			}
		}

		// Déclarations
		for (auto *child : prog->children) {
			GenDecl(child);
		}
	}

	void NkSLCodeGenGLSL::GenDecl(NkSLNode *node) {
		if (!node)
			return;
		switch (node->kind) {
			case NkSLNodeKind::NK_SLNodeKind_Decl_Struct:
				GenStruct(static_cast<NkSLStructDeclNode *>(node));
				break;
			case NkSLNodeKind::NK_SLNodeKind_Decl_Uniform_Block:
			case NkSLNodeKind::NK_SLNodeKind_Decl_Storage_Block:
			case NkSLNodeKind::NK_SLNodeKind_Decl_Push_Constant:
				GenBlock(static_cast<NkSLBlockDeclNode *>(node));
				break;
			case NkSLNodeKind::NK_SLNodeKind_Decl_Function:
				GenFunction(static_cast<NkSLFunctionDeclNode *>(node));
				break;
			case NkSLNodeKind::NK_SLNodeKind_Decl_Var:
			case NkSLNodeKind::NK_SLNodeKind_Decl_Input:
			case NkSLNodeKind::NK_SLNodeKind_Decl_Output:
				GenVarDecl(static_cast<NkSLVarDeclNode *>(node), true);
				break;
			case NkSLNodeKind::NK_SLNodeKind_Annotation_Binding:
			case NkSLNodeKind::NK_SLNodeKind_Annotation_Location:
			case NkSLNodeKind::NK_SLNodeKind_Annotation_Stage:
			case NkSLNodeKind::NK_SLNodeKind_Annotation_Entry:
			case NkSLNodeKind::NK_SLNodeKind_Annotation_Builtin:
				// Annotations GLSL : intégrées dans les déclarations suivantes
				// On les ignore ici car elles ont déjà été absorbées par le sémantique
				break;
			default:
				break;
		}
	}

	void NkSLCodeGenGLSL::GenVarDecl(NkSLVarDeclNode *v, bool isGlobal) {
		if (!v || !v->type)
			return;
		NkString line;

		if (isGlobal) {
			// Qualificateur de layout pour les bindings
			bool isSamplerOrImage = NkSLTypeIsSampler(v->type->baseType) || NkSLTypeIsImage(v->type->baseType);
			if (isSamplerOrImage && mOpts->flattenGLSLBindings) {
				int b = v->binding.HasBinding() ? v->binding.binding : mAutoBinding++;
				char buf[96];
				// Une storage image en écriture EXIGE un qualifier de format en GLSL.
				if (NkSLTypeIsImage(v->type->baseType) && v->binding.HasImageFormat())
					nkentseu::NkSnprintf(buf, sizeof(buf), "layout(binding = %d, %s) ", b,
										 v->binding.imageFormat.CStr());
				else
					nkentseu::NkSnprintf(buf, sizeof(buf), "layout(binding = %d) ", b);
				line += NkString(buf);
			} else if (v->storage == NkSLStorageQual::NK_SLStorageQual_In ||
					   v->storage == NkSLStorageQual::NK_SLStorageQual_Out) {
				// Interface in/out : TOUJOURS emettre une location (explicite ou
				// auto-assignee dans l'ordre de declaration). Sans ca, le linker GL
				// choisit des locations d'attributs arbitraires -> mismatch avec le
				// vertex layout du device -> ecran noir. Le vertex-out et le
				// fragment-in matchent car declares dans le meme ordre.
				int loc;
				if (v->binding.HasLocation())
					loc = v->binding.location;
				else
					loc = (v->storage == NkSLStorageQual::NK_SLStorageQual_In) ? mAutoInLoc++ : mAutoOutLoc++;
				char buf[64];
				nkentseu::NkSnprintf(buf, sizeof(buf), "layout(location = %d) ", loc);
				line += NkString(buf);
			} else if (v->binding.HasLocation()) {
				char buf[64];
				nkentseu::NkSnprintf(buf, sizeof(buf), "layout(location = %d) ", v->binding.location);
				line += NkString(buf);
			}

			// Qualificateur d'interpolation
			if (v->interp == NkSLInterpolation::NK_SLInterpolation_Flat)
				line += "flat ";
			if (v->interp == NkSLInterpolation::NK_SLInterpolation_Noperspective)
				line += "noperspective ";

			// Qualificateur de stockage
			switch (v->storage) {
				case NkSLStorageQual::NK_SLStorageQual_In:
					line += "in ";
					break;
				case NkSLStorageQual::NK_SLStorageQual_Out:
					line += "out ";
					break;
				case NkSLStorageQual::NK_SLStorageQual_Uniform:
					if (!NkSLTypeIsSampler(v->type->baseType) && !NkSLTypeIsImage(v->type->baseType))
						line += "uniform ";
					else
						line += "uniform ";
					break;
				case NkSLStorageQual::NK_SLStorageQual_Shared:
					line += "shared ";
					break;
				default:
					break;
			}
			if (v->isConst)
				line += "const ";
		} else {
			if (v->isConst)
				line += "const ";
		}

		if (v->precision != NkSLPrecision::NK_SLPrecision_None) {
			if (v->precision == NkSLPrecision::NK_SLPrecision_Lowp)
				line += "lowp ";
			else if (v->precision == NkSLPrecision::NK_SLPrecision_Mediump)
				line += "mediump ";
			else if (v->precision == NkSLPrecision::NK_SLPrecision_Highp)
				line += "highp ";
		}

		// Type SANS dimension d'array, puis array postfixée C-style `type nom[N]`
		// (convention NkSL = comme en C++). On n'utilise pas TypeToString ici car il
		// ajoute déjà `[N]` pour les types de base (mais pas les structs) → double.
		NkString typeStr = (v->type->baseType == NkSLBaseType::NK_SLBaseType_Struct)
							   ? v->type->typeName
							   : BaseTypeToString(v->type->baseType);
		line += typeStr + " " + v->name;
		if (v->type->arraySize > 0) {
			char buf[32];
			nkentseu::NkSnprintf(buf, sizeof(buf), "[%u]", v->type->arraySize);
			line += NkString(buf);
		} else if (v->type->isUnsized) {
			line += "[]";
		}

		if (v->initializer) {
			line += " = " + GenExpr(v->initializer);
		}
		EmitLine(line + ";");
	}

	// Réécrit l'accès à un membre du push_constant en lecture du tableau _PushConstants[]
	// (émulation GL). vi = index vec4 ; comp = composante (pour les scalaires).
	NkString NkSLCodeGenGLSL::RewritePushMember(const NkString &name) {
		for (auto &pm : mPushMembers) {
			if (pm.name != name)
				continue;
			const uint32 vi = pm.byteOffset / 16;
			const uint32 comp = (pm.byteOffset % 16) / 4;
			char buf[160];
			switch (pm.type) {
				case NkSLBaseType::NK_SLBaseType_Mat4:
					nkentseu::NkSnprintf(
						buf, sizeof(buf),
						"mat4(_PushConstants[%u], _PushConstants[%u], _PushConstants[%u], _PushConstants[%u])", vi,
						vi + 1, vi + 2, vi + 3);
					return NkString(buf);
				case NkSLBaseType::NK_SLBaseType_Mat3:
					nkentseu::NkSnprintf(buf, sizeof(buf),
										 "mat3(_PushConstants[%u].xyz, _PushConstants[%u].xyz, _PushConstants[%u].xyz)",
										 vi, vi + 1, vi + 2);
					return NkString(buf);
				case NkSLBaseType::NK_SLBaseType_Vec4:
					nkentseu::NkSnprintf(buf, sizeof(buf), "_PushConstants[%u]", vi);
					return NkString(buf);
				case NkSLBaseType::NK_SLBaseType_Vec3:
					nkentseu::NkSnprintf(buf, sizeof(buf), "_PushConstants[%u].xyz", vi);
					return NkString(buf);
				case NkSLBaseType::NK_SLBaseType_Vec2:
					nkentseu::NkSnprintf(buf, sizeof(buf), "_PushConstants[%u].xy", vi);
					return NkString(buf);
				default: {
					const char *sw = (comp == 0) ? "x" : (comp == 1) ? "y" : (comp == 2) ? "z" : "w";
					nkentseu::NkSnprintf(buf, sizeof(buf), "_PushConstants[%u].%s", vi, sw);
					return NkString(buf);
				}
			}
		}
		return "";
	}

	void NkSLCodeGenGLSL::GenBlock(NkSLBlockDeclNode *b) {
		// Push constant émulé en GL : `uniform vec4 _PushConstants[N];` (le device écrit
		// via glUniform4fv ; cf. NkOpenglCommandBuffer). Les accès inst.membre sont
		// réécrits dans GenExpr (RewritePushMember).
		if ((b->storage == NkSLStorageQual::NK_SLStorageQual_Push_Constant ||
			 b->kind == NkSLNodeKind::NK_SLNodeKind_Decl_Push_Constant) &&
			mPushVec4Count > 0) {
			char buf[64];
			nkentseu::NkSnprintf(buf, sizeof(buf), "uniform vec4 _PushConstants[%u];", mPushVec4Count);
			EmitLine(NkString(buf));
			EmitNewLine();
			return;
		}
		NkString line;
		// Les storage buffers (SSBO) exigent std430 (les arrays non-dimensionnés y sont
		// valides et le packing est serré) ; les uniform blocks (UBO) utilisent std140.
		const char *pk = (b->storage == NkSLStorageQual::NK_SLStorageQual_Buffer) ? "std430" : "std140";
		// binding layout
		if (b->binding.HasBinding()) {
			char buf[128];
			if (b->binding.HasSet() && !mOpts->flattenGLSLBindings) {
				nkentseu::NkSnprintf(buf, sizeof(buf), "layout(set = %d, binding = %d, %s) ", b->binding.set,
									 b->binding.binding, pk);
			} else {
				int flat = b->binding.HasBinding() ? b->binding.binding : mAutoBinding++;
				nkentseu::NkSnprintf(buf, sizeof(buf), "layout(binding = %d, %s) ", flat, pk);
			}
			Emit(NkString(buf));
		} else {
			// Pas de binding explicite : auto-assigner via le compteur PARTAGE
			// mAutoBinding (le MEME que les samplers/images), en ordre de declaration.
			// Crucial : le device GL utilise le numero de binding du descriptor set a
			// la fois comme point de bind UBO (glBindBufferRange) ET comme unite de
			// texture (glBindTextureUnit). Donc UBO=0, sampler1=1, sampler2=2 doivent
			// suivre une numerotation UNIFIEE qui reproduit le descriptor layout.
			// (Un compteur separe pour les UBO decalait les samplers -> ecran noir.)
			char buf[64];
			nkentseu::NkSnprintf(buf, sizeof(buf), "layout(binding = %d, %s) ", mAutoBinding++, pk);
			Emit(NkString(buf));
		}

		// Qualificateur du block
		switch (b->storage) {
			case NkSLStorageQual::NK_SLStorageQual_Uniform:
				Emit("uniform ");
				break;
			case NkSLStorageQual::NK_SLStorageQual_Buffer:
				Emit("buffer ");
				break;
			case NkSLStorageQual::NK_SLStorageQual_Push_Constant:
				Emit("uniform ");
				break;
			default:
				break;
		}

		EmitLine(b->blockName);
		EmitLine("{");
		IndentPush();
		for (auto *m : b->members)
			GenVarDecl(m, false);
		IndentPop();
		if (!b->instanceName.Empty())
			EmitLine("} " + b->instanceName + ";");
		else
			EmitLine("};");
		EmitNewLine();
	}

	void NkSLCodeGenGLSL::GenStruct(NkSLStructDeclNode *s) {
		EmitLine("struct " + s->name);
		EmitLine("{");
		IndentPush();
		for (auto *m : s->members)
			GenVarDecl(m, false);
		IndentPop();
		EmitLine("};");
		EmitNewLine();
	}

	void NkSLCodeGenGLSL::GenFunction(NkSLFunctionDeclNode *fn) {
		// Signature
		NkString sig = TypeToString(fn->returnType) + " " + fn->name + "(";
		for (uint32 i = 0; i < (uint32)fn->params.Size(); i++) {
			auto *p = fn->params[i];
			if (i > 0)
				sig += ", ";
			switch (p->storage) {
				case NkSLStorageQual::NK_SLStorageQual_In:
					sig += "in ";
					break;
				case NkSLStorageQual::NK_SLStorageQual_Out:
					sig += "out ";
					break;
				case NkSLStorageQual::NK_SLStorageQual_Inout:
					sig += "inout ";
					break;
				default:
					break;
			}
			sig += TypeToString(p->type);
			if (!p->name.Empty())
				sig += " " + p->name;
		}
		sig += ")";

		if (!fn->body) {
			EmitLine(sig + ";");
			EmitNewLine();
			return;
		}

		EmitLine(sig);
		// Injection du Y-flip NDC (Vulkan Y-bas → OpenGL Y-haut) en DERNIÈRE instruction
		// du main() vertex, si demandé (mOpts->glFlipYPosition). Équivalent du flip_vert_y
		// de SPIRV-Cross : la source NkSL est en convention Vulkan, GL inverse à la sortie.
		// Règle (réplique NkShaderConvert::flip_vert_y, gardée par !stage_inputs.empty()) :
		// flip seulement si le VS a des INPUTS (sinon fullscreen/skybox en NDC direct), ET
		// des varyings en sortie (pas depth-only/shadow), ET pas 2D-pur-PC (push sans UBO).
		// (18/11/2026) « @gl-flip-y » (glForceFlipYPosition) : ce VS n'a que des constantes poussees mais rend de la
		// GEOMETRIE en convention Vulkan (motion.vert.nksl) ; le prendre pour du 2D pur le rasterisait a l'envers.
		const bool purePC = mHasPushConst && !mHasUBO && !(mOpts && mOpts->glForceFlipYPosition);
		const bool depthOnly = !mHasVaryingOut;
		const bool flipY = mOpts && mOpts->glFlipYPosition && mStage == NkSLStage::NK_SLStage_Vertex &&
						   (fn->isEntry || fn->name == "main") && fn->body &&
						   fn->body->kind == NkSLNodeKind::NK_SLNodeKind_Stmt_Block && mHasInputs && !purePC &&
						   !depthOnly;
		if (flipY) {
			EmitLine("{");
			IndentPush();
			for (auto *c : fn->body->children)
				GenStmt(c);
			EmitLine("gl_Position.y = -gl_Position.y;");
			IndentPop();
			EmitLine("}");
		} else {
			GenStmt(fn->body);
		}
		EmitNewLine();
	}

	void NkSLCodeGenGLSL::GenStmt(NkSLNode *node) {
		if (!node)
			return;
		switch (node->kind) {
			case NkSLNodeKind::NK_SLNodeKind_Stmt_Block: {
				EmitLine("{");
				IndentPush();
				for (auto *c : node->children)
					GenStmt(c);
				IndentPop();
				EmitLine("}");
				break;
			}
			case NkSLNodeKind::NK_SLNodeKind_Stmt_Expr: {
				if (!node->children.Empty())
					EmitLine(GenExpr(node->children[0]) + ";");
				break;
			}
			case NkSLNodeKind::NK_SLNodeKind_Decl_Var: {
				GenVarDecl(static_cast<NkSLVarDeclNode *>(node), false);
				break;
			}
			case NkSLNodeKind::NK_SLNodeKind_Stmt_If: {
				auto *n = static_cast<NkSLIfNode *>(node);
				EmitLine("if (" + GenExpr(n->condition) + ")");
				GenStmt(n->thenBranch);
				if (n->elseBranch) {
					EmitLine("else");
					GenStmt(n->elseBranch);
				}
				break;
			}
			case NkSLNodeKind::NK_SLNodeKind_Stmt_For: {
				auto *n = static_cast<NkSLForNode *>(node);
				NkString init, cond, inc;
				if (n->init) {
					// init est parfois une déclaration
					if (n->init->kind == NkSLNodeKind::NK_SLNodeKind_Decl_Var) {
						auto *vd = static_cast<NkSLVarDeclNode *>(n->init);
						init = TypeToString(vd->type) + " " + vd->name;
						if (vd->initializer)
							init += " = " + GenExpr(vd->initializer);
					} else {
						init = GenExpr(n->init);
					}
				}
				if (n->condition)
					cond = GenExpr(n->condition);
				if (n->increment)
					inc = GenExpr(n->increment);
				EmitLine("for (" + init + "; " + cond + "; " + inc + ")");
				GenStmt(n->body);
				break;
			}
			case NkSLNodeKind::NK_SLNodeKind_Stmt_While: {
				auto *n = static_cast<NkSLWhileNode *>(node);
				EmitLine("while (" + GenExpr(n->condition) + ")");
				GenStmt(n->body);
				break;
			}
			case NkSLNodeKind::NK_SLNodeKind_Stmt_Do_While: {
				EmitLine("do");
				GenStmt(node->children[0]);
				EmitLine("while (" + GenExpr(node->children[1]) + ");");
				break;
			}
			case NkSLNodeKind::NK_SLNodeKind_Stmt_Return: {
				auto *n = static_cast<NkSLReturnNode *>(node);
				if (n->value)
					EmitLine("return " + GenExpr(n->value) + ";");
				else
					EmitLine("return;");
				break;
			}
			case NkSLNodeKind::NK_SLNodeKind_Stmt_Break:
				EmitLine("break;");
				break;
			case NkSLNodeKind::NK_SLNodeKind_Stmt_Continue:
				EmitLine("continue;");
				break;
			case NkSLNodeKind::NK_SLNodeKind_Stmt_Discard:
				EmitLine("discard;");
				break;
			case NkSLNodeKind::NK_SLNodeKind_Stmt_Switch: {
				EmitLine("switch (" + GenExpr(node->children[0]) + ")");
				EmitLine("{");
				for (uint32 i = 1; i < (uint32)node->children.Size(); i++)
					GenStmt(node->children[i]);
				EmitLine("}");
				break;
			}
			case NkSLNodeKind::NK_SLNodeKind_Stmt_Case: {
				if (!node->children.Empty())
					EmitLine("case " + GenExpr(node->children[0]) + ":");
				else
					EmitLine("default:");
				break;
			}
			default:
				// Déclaration imbriquée ou expression
				if (node->kind == NkSLNodeKind::NK_SLNodeKind_Stmt_Expr && !node->children.Empty())
					EmitLine(GenExpr(node->children[0]) + ";");
				break;
		}
	}

	NkString NkSLCodeGenGLSL::GenExpr(NkSLNode *node) {
		if (!node)
			return "";
		switch (node->kind) {
			case NkSLNodeKind::NK_SLNodeKind_Expr_Literal:
				return LiteralToStr(static_cast<NkSLLiteralNode *>(node));
			case NkSLNodeKind::NK_SLNodeKind_Expr_Ident: {
				auto *id = static_cast<NkSLIdentNode *>(node);
				return BuiltinToGLSL(id->name, mStage);
			}
			case NkSLNodeKind::NK_SLNodeKind_Expr_Unary: {
				auto *u = static_cast<NkSLUnaryNode *>(node);
				NkString operand = GenExpr(u->operand);
				return u->prefix ? (u->op + operand) : (operand + u->op);
			}
			case NkSLNodeKind::NK_SLNodeKind_Expr_Binary: {
				auto *b = static_cast<NkSLBinaryNode *>(node);
				return "(" + GenExpr(b->left) + " " + b->op + " " + GenExpr(b->right) + ")";
			}
			case NkSLNodeKind::NK_SLNodeKind_Expr_Ternary: {
				return "(" + GenExpr(node->children[0]) + " ? " + GenExpr(node->children[1]) + " : " +
					   GenExpr(node->children[2]) + ")";
			}
			case NkSLNodeKind::NK_SLNodeKind_Expr_Assign: {
				auto *a = static_cast<NkSLAssignNode *>(node);
				return GenExpr(a->lhs) + " " + a->op + " " + GenExpr(a->rhs);
			}
			case NkSLNodeKind::NK_SLNodeKind_Expr_Call:
				return GenCall(static_cast<NkSLCallNode *>(node));
			case NkSLNodeKind::NK_SLNodeKind_Expr_Member: {
				auto *m = static_cast<NkSLMemberNode *>(node);
				// Push constant GL : inst.membre → reconstruction depuis _PushConstants[].
				if (!mPushInstance.Empty() && m->object && m->object->kind == NkSLNodeKind::NK_SLNodeKind_Expr_Ident &&
					static_cast<NkSLIdentNode *>(m->object)->name == mPushInstance) {
					NkString rw = RewritePushMember(m->member);
					if (!rw.Empty())
						return rw;
				}
				return GenExpr(m->object) + "." + m->member;
			}
			case NkSLNodeKind::NK_SLNodeKind_Expr_Index: {
				auto *idx = static_cast<NkSLIndexNode *>(node);
				return GenExpr(idx->array) + "[" + GenExpr(idx->index) + "]";
			}
			case NkSLNodeKind::NK_SLNodeKind_Expr_Cast: {
				auto *c = static_cast<NkSLCastNode *>(node);
				return TypeToString(c->targetType) + "(" + GenExpr(c->expr) + ")";
			}
			case NkSLNodeKind::NK_SLNodeKind_Stmt_Expr:
				return node->children.Empty() ? "" : GenExpr(node->children[0]);
			default:
				return "/* unknown expr */";
		}
	}

	NkString NkSLCodeGenGLSL::GenCall(NkSLCallNode *call) {
		// GLSL : appels identiques au NkSL sauf quelques intrinsèques
		NkString callee = call->calleeExpr ? GenExpr(call->calleeExpr) : call->callee;
		// FP16 natif (additif) : constructeur `half(x)` NkSL -> `float16_t(x)` GLSL.
		if (callee == "half")
			callee = "float16_t";
		NkString args;
		for (uint32 i = 0; i < (uint32)call->args.Size(); i++) {
			if (i > 0)
				args += ", ";
			args += GenExpr(call->args[i]);
		}
		return callee + "(" + args + ")";
	}

	// =============================================================================
	// LiteralToStr — implémentation partageable (utilisée par GenExpr)
	// =============================================================================
	NkString NkSLCodeGenGLSL::LiteralToStr(NkSLLiteralNode *lit) {
		char buf[64];
		switch (lit->baseType) {
			case NkSLBaseType::NK_SLBaseType_Int:
				nkentseu::NkSnprintf(buf, sizeof(buf), "%lld", (long long)lit->intVal);
				return buf;
			case NkSLBaseType::NK_SLBaseType_Uint:
				nkentseu::NkSnprintf(buf, sizeof(buf), "%lluu", (unsigned long long)lit->uintVal);
				return buf;
			case NkSLBaseType::NK_SLBaseType_Float: {
				nkentseu::NkSnprintf(buf, sizeof(buf), "%.8g", lit->floatVal);
				bool hasDot = false;
				for (int i = 0; buf[i]; i++)
					if (buf[i] == '.' || buf[i] == 'e' || buf[i] == 'E')
						hasDot = true;
				NkString s(buf);
				if (!hasDot)
					s += ".0";
				return s;
			}
			case NkSLBaseType::NK_SLBaseType_Double:
				nkentseu::NkSnprintf(buf, sizeof(buf), "%.16glf", lit->floatVal);
				return buf;
			case NkSLBaseType::NK_SLBaseType_Bool:
				return lit->boolVal ? "true" : "false";
			default:
				return "0";
		}
	}

	// NkSLBaseTypeName / NkSLTypeName — libres globaux déclarés dans NkSLCodeGen.h
	const char *NkSLBaseTypeName(NkSLBaseType t) {
		switch (t) {
			case NkSLBaseType::NK_SLBaseType_Void:
				return "void";
			case NkSLBaseType::NK_SLBaseType_Bool:
				return "bool";
			case NkSLBaseType::NK_SLBaseType_Int:
				return "int";
			case NkSLBaseType::NK_SLBaseType_Ivec2:
				return "ivec2";
			case NkSLBaseType::NK_SLBaseType_Ivec3:
				return "ivec3";
			case NkSLBaseType::NK_SLBaseType_Ivec4:
				return "ivec4";
			case NkSLBaseType::NK_SLBaseType_Uint:
				return "uint";
			case NkSLBaseType::NK_SLBaseType_Uvec2:
				return "uvec2";
			case NkSLBaseType::NK_SLBaseType_Uvec3:
				return "uvec3";
			case NkSLBaseType::NK_SLBaseType_Uvec4:
				return "uvec4";
			case NkSLBaseType::NK_SLBaseType_Float:
				return "float";
			case NkSLBaseType::NK_SLBaseType_Vec2:
				return "vec2";
			case NkSLBaseType::NK_SLBaseType_Vec3:
				return "vec3";
			case NkSLBaseType::NK_SLBaseType_Vec4:
				return "vec4";
			case NkSLBaseType::NK_SLBaseType_Double:
				return "double";
			case NkSLBaseType::NK_SLBaseType_Dvec2:
				return "dvec2";
			case NkSLBaseType::NK_SLBaseType_Dvec3:
				return "dvec3";
			case NkSLBaseType::NK_SLBaseType_Dvec4:
				return "dvec4";
			case NkSLBaseType::NK_SLBaseType_Mat2:
				return "mat2";
			case NkSLBaseType::NK_SLBaseType_Mat3:
				return "mat3";
			case NkSLBaseType::NK_SLBaseType_Mat4:
				return "mat4";
			case NkSLBaseType::NK_SLBaseType_Mat2x3:
				return "mat2x3";
			case NkSLBaseType::NK_SLBaseType_Mat2x4:
				return "mat2x4";
			case NkSLBaseType::NK_SLBaseType_Mat3x2:
				return "mat3x2";
			case NkSLBaseType::NK_SLBaseType_Mat3x4:
				return "mat3x4";
			case NkSLBaseType::NK_SLBaseType_Mat4x2:
				return "mat4x2";
			case NkSLBaseType::NK_SLBaseType_Mat4x3:
				return "mat4x3";
			case NkSLBaseType::NK_SLBaseType_Dmat2:
				return "dmat2";
			case NkSLBaseType::NK_SLBaseType_Dmat3:
				return "dmat3";
			case NkSLBaseType::NK_SLBaseType_Dmat4:
				return "dmat4";
			case NkSLBaseType::NK_SLBaseType_Sampler_2D:
				return "sampler2D";
			case NkSLBaseType::NK_SLBaseType_Sampler_2D_Shadow:
				return "sampler2DShadow";
			case NkSLBaseType::NK_SLBaseType_Sampler_2D_Array:
				return "sampler2DArray";
			case NkSLBaseType::NK_SLBaseType_Sampler_2D_Array_Shadow:
				return "sampler2DArrayShadow";
			case NkSLBaseType::NK_SLBaseType_Sampler_Cube:
				return "samplerCube";
			case NkSLBaseType::NK_SLBaseType_Sampler_Cube_Shadow:
				return "samplerCubeShadow";
			case NkSLBaseType::NK_SLBaseType_Sampler_3D:
				return "sampler3D";
			case NkSLBaseType::NK_SLBaseType_Isampler_2D:
				return "isampler2D";
			case NkSLBaseType::NK_SLBaseType_Usampler_2D:
				return "usampler2D";
			case NkSLBaseType::NK_SLBaseType_Image_2D:
				return "image2D";
			case NkSLBaseType::NK_SLBaseType_Iimage_2D:
				return "iimage2D";
			case NkSLBaseType::NK_SLBaseType_Uimage_2D:
				return "uimage2D";
			case NkSLBaseType::NK_SLBaseType_Half: // FP16 natif (additif) —
												   // GL_EXT_shader_explicit_arithmetic_types_float16
				return "float16_t";
			case NkSLBaseType::NK_SLBaseType_Accel_Struct: // (13/11/2026, plan RTX etape 2)
				return "accelerationStructure";
			case NkSLBaseType::NK_SLBaseType_Ray_Query:
				return "rayQuery";
			default:
				return "float";
		}
	}

	NkString NkSLTypeName(NkSLBaseType t) {
		return NkString(NkSLBaseTypeName(t));
	}

} // namespace nkentseu