# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
"""
Banc de nk_enum_values.py : la règle des valeurs d'énumération (CONVENTIONS_CODE.md § 5.1).

Trois familles de cas, sans compilateur :
  - les propositions : chaque forme d'origine (PascalCase, UPPER_SNAKE, NK_XXX, NK_<TYPE>_XXX,
    kXxx) donne le nom attendu, sigles compris ;
  - la conformité : une valeur conforme ne bouge pas, une valeur fautive est refusée ;
  - l'idempotence : toute proposition est conforme.

Usage : banc_nk_enum_values.py [--tool chemin/nk_enum_values.py]   (rend 0 si tout passe)
Contre-épreuve : une copie mutée de l'outil, passée par --tool, doit faire échouer le banc.
"""

import argparse
import importlib.util
import os
import sys

# (type, [valeurs], {ancienne: nouvelle attendue})
PROPOSALS = [
    ("NkSocketDir", ["Input", "Output"], {"Input": "NK_SocketDir_Input", "Output": "NK_SocketDir_Output"}),
    ("NkKeyType", ["LeftShift", "F1", "Value0"],
     {"LeftShift": "NK_KeyType_Left_Shift", "F1": "NK_KeyType_F1", "Value0": "NK_KeyType_Value_0"}),
    ("NkEncodingType", ["NK_ASCII", "NK_UTF8", "NK_UTF16"],
     {"NK_ASCII": "NK_EncodingType_ASCII", "NK_UTF8": "NK_EncodingType_UTF8", "NK_UTF16": "NK_EncodingType_UTF16"}),
    ("NkGraphicsApi", ["OpenGL", "DX11", "DX12", "Vulkan", "Metal", "WebGPU", "OpenGLES"],
     {"OpenGL": "NK_GraphicsApi_OpenGL", "DX11": "NK_GraphicsApi_DX11", "DX12": "NK_GraphicsApi_DX12",
      "Vulkan": "NK_GraphicsApi_Vulkan", "Metal": "NK_GraphicsApi_Metal", "WebGPU": "NK_GraphicsApi_WebGPU",
      "OpenGLES": "NK_GraphicsApi_OpenGLES"}),
    ("NkExrCompression", ["Rle", "Zips", "Piz", "Pxr24", "B44", "B44A", "Dwaa"],
     {"Rle": "NK_ExrCompression_RLE", "Zips": "NK_ExrCompression_ZIPS", "Piz": "NK_ExrCompression_PIZ",
      "Pxr24": "NK_ExrCompression_PXR24", "B44": "NK_ExrCompression_B44", "B44A": "NK_ExrCompression_B44A",
      "Dwaa": "NK_ExrCompression_DWAA"}),
    ("NkImageFormat", ["Ppm", "Qoi", "Ico", "Exr"],
     {"Ppm": "NK_ImageFormat_PPM", "Qoi": "NK_ImageFormat_QOI", "Ico": "NK_ImageFormat_ICO",
      "Exr": "NK_ImageFormat_EXR"}),
    ("NkPropertyKind", ["Vec2", "MAT4", "Int32", "BBone"],
     {"Vec2": "NK_PropertyKind_Vec2", "MAT4": "NK_PropertyKind_Mat4", "Int32": "NK_PropertyKind_Int32",
      "BBone": "NK_PropertyKind_BBone"}),
    ("NkEncodingType", ["NK_UTF16LE", "NK_UTF32BE"],
     {"NK_UTF16LE": "NK_EncodingType_UTF16_LE", "NK_UTF32BE": "NK_EncodingType_UTF32_BE"}),
    ("NkFontKind", ["VectorCff", "DejaVuSansMono"],
     {"VectorCff": "NK_FontKind_Vector_CFF", "DejaVuSansMono": "NK_FontKind_DejaVu_Sans_Mono"}),
    ("NkProviderKind", ["OpenAI", "NK_OPENAI_COMPAT"],
     {"OpenAI": "NK_ProviderKind_OpenAI", "NK_OPENAI_COMPAT": "NK_ProviderKind_OpenAI_Compat"}),
    ("NkKey", ["NK_KEY_A", "NK_KEY_LEFT_SHIFT", "NK_KEY_F12"],
     {"NK_KEY_A": "NK_Key_A", "NK_KEY_LEFT_SHIFT": "NK_Key_Left_Shift", "NK_KEY_F12": "NK_Key_F12"}),
    ("NkLogLevel", ["NK_LOG_TRACE", "NK_LOG_INFO", "NK_LOG_ERROR"],
     {"NK_LOG_TRACE": "NK_LogLevel_Trace", "NK_LOG_INFO": "NK_LogLevel_Info", "NK_LOG_ERROR": "NK_LogLevel_Error"}),
    ("NkPixelFormat", ["RGBA8Unorm", "R8G8B8A8_UNORM", "BC7", "Depth24Stencil8"],
     {"RGBA8Unorm": "NK_PixelFormat_RGBA8_Unorm", "R8G8B8A8_UNORM": "NK_PixelFormat_R8G8B8A8_Unorm",
      "BC7": "NK_PixelFormat_BC7", "Depth24Stencil8": "NK_PixelFormat_Depth_24_Stencil_8"}),
    ("NkTextureType", ["Texture2D", "Texture2DArray", "TEXTURE_3D", "Cube"],
     {"Texture2D": "NK_TextureType_Texture_2D", "Texture2DArray": "NK_TextureType_Texture_2D_Array",
      "TEXTURE_3D": "NK_TextureType_Texture_3D", "Cube": "NK_TextureType_Cube"}),
    ("NkSolver", ["kIKSolver", "kFKChain", "GpuSkinning", "UiLayer", "Id"],
     {"kIKSolver": "NK_Solver_IK_Solver", "kFKChain": "NK_Solver_FK_Chain", "GpuSkinning": "NK_Solver_GPU_Skinning",
      "UiLayer": "NK_Solver_UI_Layer", "Id": "NK_Solver_ID"}),
    ("State", ["IDLE", "RUNNING"], {"IDLE": "NK_State_Idle", "RUNNING": "NK_State_Running"}),
    # NK_Flux_Erreur est déjà conforme : pas de proposition (« (absente) »).
    ("NkFlux", ["Nk_Flux_Sortie", "NK_Flux_Erreur"], {"Nk_Flux_Sortie": "NK_Flux_Sortie", "NK_Flux_Erreur": "(absente)"}),
    ("NkAlias", ["Left", "LEFT"], {"Left": None, "LEFT": None}),
    # (24/12) Les nuanceurs (NKSL) : vecteurs et matrices d'un bloc, 2D puis MS, exp2, comparaisons en mots.
    ("NkSLBaseType", ["NK_IVEC2", "NK_DMAT3", "NK_MAT2X3", "NK_DMAT4X2", "NK_SAMPLER2DMS", "NK_SUBPASS_INPUT_MS",
                      "NK_SAMPLER2D_ARRAY"],
     {"NK_IVEC2": "NK_SLBaseType_Ivec2", "NK_DMAT3": "NK_SLBaseType_Dmat3", "NK_MAT2X3": "NK_SLBaseType_Mat2x3",
      "NK_DMAT4X2": "NK_SLBaseType_Dmat4x2", "NK_SAMPLER2DMS": "NK_SLBaseType_Sampler_2D_MS",
      "NK_SUBPASS_INPUT_MS": "NK_SLBaseType_Subpass_Input_MS", "NK_SAMPLER2D_ARRAY": "NK_SLBaseType_Sampler_2D_Array"}),
    ("NkSLOp", ["OP_EXP2", "OP_LOG2", "OP_LE", "OP_GE", "OP_LT", "OP_CMP_NE"],
     {"OP_EXP2": "NK_SLOp_Op_Exp2", "OP_LOG2": "NK_SLOp_Op_Log2", "OP_LE": "NK_SLOp_Op_Le", "OP_GE": "NK_SLOp_Op_Ge",
      "OP_LT": "NK_SLOp_Op_Lt", "OP_CMP_NE": "NK_SLOp_Op_Cmp_Ne"}),
    ("NkSLBaseType", ["NK_SLBaseType_Ivec_2", "NK_SLBaseType_Mat2_X3"],
     {"NK_SLBaseType_Ivec_2": "NK_SLBaseType_Ivec2", "NK_SLBaseType_Mat2_X3": "NK_SLBaseType_Mat2x3"}),
    # (25/12) Seconde passe : un préfixe que porte aussi une valeur déjà conforme reste (avant : NK_SLOp_MOV à côté
    # de NK_SLOp_Op_Add, NK_ShaderAnnotationKind_Ivec2 à côté de NK_ShaderAnnotationKind_Type_Vec2).
    ("NkSLOp", ["NK_SLOp_Op_Add", "NK_SLOp_Op_Mov", "NK_SLOp_Op_LT", "NK_SLOp_Op_Cmp_LE"],
     {"NK_SLOp_Op_Mov": "NK_SLOp_Op_MOV", "NK_SLOp_Op_LT": "NK_SLOp_Op_Lt", "NK_SLOp_Op_Cmp_LE": "NK_SLOp_Op_Cmp_Le",
      "NK_SLOp_Op_Add": "(absente)"}),
    ("NkShaderAnnotationKind", ["NK_ShaderAnnotationKind_Color", "NK_ShaderAnnotationKind_Type_Vec2",
                                "NK_ShaderAnnotationKind_Type_Ivec_2", "NK_ShaderAnnotationKind_Type_Ivec_3"],
     {"NK_ShaderAnnotationKind_Type_Ivec_2": "NK_ShaderAnnotationKind_Type_Ivec2",
      "NK_ShaderAnnotationKind_Type_Ivec_3": "NK_ShaderAnnotationKind_Type_Ivec3"}),
    # Une valeur conforme qui ne porte pas le préfixe le laisse retirer des autres, comme avant.
    ("NkMouseButton", ["NK_MB_LEFT", "NK_MB_RIGHT", "NK_MouseButton_Max"],
     {"NK_MB_LEFT": "NK_MouseButton_Left", "NK_MB_RIGHT": "NK_MouseButton_Right", "NK_MouseButton_Max": "(absente)"}),
]

# (type, valeur, conforme attendu)
CONFORMITY = [
    ("NkKeyType", "NK_KeyType_Left_Shift", True),
    ("NkKeyType", "NK_KeyType_F1", True),
    ("NkKeyType", "NK_KeyType_Value_0", True),
    ("NkGraphicsApi", "NK_GraphicsApi_OpenGL", True),
    ("NkBoneDisplay", "NK_BoneDisplay_BBone", True),
    ("NkPropertyKind", "NK_PropertyKind_Vec2", True),
    # (24/12) Un vecteur ou une matrice coupé par « _ » n'est plus conforme (sortie d'avant : Vec_2, Mat2_X3).
    ("NkPropertyKind", "NK_PropertyKind_Vec_2", False),
    ("NkSLBaseType", "NK_SLBaseType_Mat2_X3", False),
    ("NkSLBaseType", "NK_SLBaseType_Mat2x3", True),
    # (30/12/2026) Le canal gris garde sa taille collée, comme RGBA8 : Gray8 conforme, Gray_8 ne l'est plus.
    ("NkImagePixelFormat", "NK_ImagePixelFormat_Gray8", True),
    ("NkImagePixelFormat", "NK_ImagePixelFormat_Gray_8", False),
    ("NkImagePixelFormat", "NK_ImagePixelFormat_Gray_A16", True),
    # (30/12/2026) Le nombre de lobes reste collé au filtre : Lanczos3 conforme, Lanczos_3 ne l'est plus.
    ("NkResizeFilter", "NK_ResizeFilter_Lanczos3", True),
    ("NkResizeFilter", "NK_ResizeFilter_Lanczos_3", False),
    ("NkSLOp", "NK_SLOp_Op_LE", False),
    ("NkSLOp", "NK_SLOp_Op_Le", True),
    ("NkGamepadButton", "NK_GamepadButton_LT", True),
    ("NkPixelFormat", "NK_PixelFormat_RGBA8_Unorm", True),
    ("NkTextureType", "NK_TextureType_Texture_2D_Array", True),
    # (25/12) Sigles du rendu gardés en capitales (NKRenderer) ; leur forme mêlée n'est pas conforme.
    ("NkDrawableCategory", "NK_DrawableCategory_VFX", True),
    ("NkFrameBinding", "NK_FrameBinding_Lights_SSBO", True),
    ("NkIKMethod", "NK_IKMethod_CCD", True),
    ("NkIKMethod", "NK_IKMethod_FBIK", True),
    ("NkIKMethod", "NK_IKMethod_Ccd", False),
    # (25/12) Tailles d'image et formats de photo gardés en capitales (NKCamera), fusionnés avec ceux du rendu.
    ("NkCameraResolution", "NK_CameraResolution_QVGA", True),
    ("NkCameraResolution", "NK_CameraResolution_FHD", True),
    ("NkPhotoFormat", "NK_PhotoFormat_HEIF", True),
    ("NkCameraResolution", "NK_CameraResolution_Qvga", False),
    ("NkKeyType", "LeftShift", False),
    ("NkKeyType", "NK_KEY_TYPE_LEFT_SHIFT", False),
    ("NkKeyType", "NK_KeyType_LeftShift", False),
    ("NkKeyType", "NK_KeyType_LEFT", False),
    ("NkKeyType", "NK_KeyType_", False),
    ("NkKeyType", "NK_Key_Left", False),
    ("NkGraphicsApi", "NK_GraphicsApi_Opengl", False),
    ("NkGraphicsApi", "NK_GraphicsApi_Dx11", False),
    ("NkSolver", "NK_Solver_Id", False),
    # (28/12) « Arm » est le bras ; « ARM » en capitales reste le processeur.
    ("NkAvTorsoKind", "NK_AvTorsoKind_Upper_Arm", True),
    ("NkAvZone", "NK_AvZone_Zone_Arm_L", True),
    ("NkCpuArch", "NK_CpuArch_ARM64", True),
]


def load(path):
    """
    @brief Charge l'outil comme module Python.
    @param path Chemin de nk_enum_values.py.
    @return Le module chargé.
    """
    spec = importlib.util.spec_from_file_location("nk_enum_values_banc", path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def main():
    parser = argparse.ArgumentParser(description="Banc de nk_enum_values.py")
    parser.add_argument("--tool", default=os.path.join(os.path.dirname(os.path.abspath(__file__)), "nk_enum_values.py"))
    options = parser.parse_args()
    tool = load(options.tool)

    faults = []
    checked = 0
    for type_name, values, expected in PROPOSALS:
        result = tool.propose(type_name, values)
        for value, wanted in expected.items():
            checked += 1
            got = result.get(value, ("(absente)", ""))[0]
            if got != wanted:
                faults.append(f"{type_name}::{value} : {got} au lieu de {wanted}")
            if got is not None and got != "(absente)" and not tool.is_conform(got, type_name):
                faults.append(f"{type_name}::{value} : la proposition {got} n'est pas conforme")

    for type_name, value, wanted in CONFORMITY:
        checked += 1
        got = tool.is_conform(value, type_name)
        if got != wanted:
            faults.append(f"conformité de {type_name}::{value} : {got} au lieu de {wanted}")

    # Une valeur conforme ne bouge pas : propose ne lui donne pas de ligne.
    checked += 1
    result = tool.propose("NkKeyType", ["NK_KeyType_Left_Shift", "RightShift"])
    if "NK_KeyType_Left_Shift" in result:
        faults.append("une valeur conforme reçoit une proposition")

    # (24/12) Le code tiers et le code hors service ne sont jamais jugés : sans ce saut, NKWindow
    # (third_party/WebView2) gardait 1522 fautes et le contrôle ne pouvait jamais tomber à 0.
    not_ours = getattr(tool, "not_ours", None)
    for path, wanted in (("D:/a/Kernel/Runtime/NKWindow/third_party/WebView2/WebView2.h", True),
                         ("D:\\a\\Mod\\ThirdParty\\Lib.h", True),
                         ("D:/a/Mod/3rdparty/x.h", True),
                         ("D:/a/Mod/src/hors_service/Vieux.h", True),
                         ("D:/a/Mod/src/NkThird_partyAdapter.h", False),
                         ("D:/a/Mod/include/NkWindow.h", False)):
        checked += 1
        got = not_ours(path) if not_ours else None
        if got != wanted:
            faults.append(f"code tiers ou hors service : {path} -> {got} au lieu de {wanted}")

    for fault in faults:
        print("ÉCHEC", fault)
    print(f"banc nk_enum_values : {checked} contrôles, {len(faults)} faute(s)")
    return 1 if faults else 0


if __name__ == "__main__":
    sys.exit(main())
