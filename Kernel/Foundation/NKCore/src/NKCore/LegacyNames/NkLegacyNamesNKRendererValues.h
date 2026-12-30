/**
 * @file NkLegacyNamesNKRendererValues.h
 * @brief Les anciennes valeurs et macros (NK_...) du module NKRenderer, obsolètes.
 * @details Morceau de NkLegacyNames.h, qui l'inclut. Généré par Tools/EnglishNaming/nk_compat_header.py :
 *          ne pas modifier à la main.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCORE_NKLEGACYNAMESNKRENDERERVALUES_H__
#define __NKENTSEU_NKCORE_NKLEGACYNAMESNKRENDERERVALUES_H__

#define NK_AI_ALBEDO NK_AIChannel_Albedo
#define NK_AI_COLOR NK_AIChannel_Color
#define NK_AI_CUSTOM NK_AIChannel_Custom
#define NK_AI_DEPTH NK_AIChannel_Depth
#define NK_AI_FP16 NK_AIDataFormat_FP16
#define NK_AI_FP32 NK_AIDataFormat_FP32
#define NK_AI_INSTANCE_ID NK_AIChannel_Instance_ID
#define NK_AI_MOTION NK_AIChannel_Motion
#define NK_AI_NONE NK_AIChannel_None
#define NK_AI_NORMAL NK_AIChannel_Normal
#define NK_AI_UINT8 NK_AIDataFormat_Uint8
#define NK_ALPHA_TEST NK_RenderQueue_Alpha_Test
#define NK_ANIME NK_MaterialType_Anime
#define NK_AO NK_ViewMode_AO
#define NK_ARCHIVIZ NK_MaterialType_Archiviz
#define NK_BACKGROUND NK_RenderQueue_Background
#define NK_BALL_SOCKET NK_IKConstraintType_Ball_Socket
#define NK_BIND_BONES_SSBO NK_ObjectBinding_Bones_SSBO
#define NK_BIND_BRDF_LUT NK_FrameBinding_BRDF_LUT
#define NK_BIND_CAMERA_UBO NK_FrameBinding_Camera_UBO
#define NK_BIND_CLUSTERS_SSBO NK_FrameBinding_Clusters_SSBO
#define NK_BIND_IBL_IRRADIANCE NK_FrameBinding_IBL_Irradiance
#define NK_BIND_IBL_SPECULAR NK_FrameBinding_IBL_Specular
#define NK_BIND_INSTANCE_SSBO NK_ObjectBinding_Instance_SSBO
#define NK_BIND_LIGHTS_SSBO NK_FrameBinding_Lights_SSBO
#define NK_BIND_LIGHTS_UBO NK_FrameBinding_Lights_UBO
#define NK_BIND_OBJECT_UBO NK_ObjectBinding_Object_UBO
#define NK_BIND_PBR_PARAMS NK_MaterialBinding_PBR_Params
#define NK_BIND_PP_INPUT NK_PostProcessBinding_PP_Input
#define NK_BIND_SHADOW_ATLAS NK_FrameBinding_Shadow_Atlas
#define NK_BIND_TEX_ALBEDO NK_MaterialBinding_Tex_Albedo
#define NK_BIND_TEX_AO NK_MaterialBinding_Tex_AO
#define NK_BIND_TEX_EMISSIVE NK_MaterialBinding_Tex_Emissive
#define NK_BIND_TEX_NORMAL NK_MaterialBinding_Tex_Normal
#define NK_BIND_TEX_ORM NK_MaterialBinding_Tex_Orm
#define NK_BITANGENT NK_VertexAttr_Bitangent
#define NK_BRUSH_ERR_BAD_NUMBER NK_BrushParse_Err_Bad_Number
#define NK_BRUSH_ERR_MAGIC NK_BrushParse_Err_Magic
#define NK_BRUSH_ERR_NO_NAME NK_BrushParse_Err_No_Name
#define NK_BRUSH_ERR_OUT_OF_RANGE NK_BrushParse_Err_Out_Of_Range
#define NK_BRUSH_ERR_UNKNOWN_FALLOFF NK_BrushParse_Err_Unknown_Falloff
#define NK_BRUSH_ERR_UNKNOWN_OP NK_BrushParse_Err_Unknown_Op
#define NK_BRUSH_ERR_VERSION NK_BrushParse_Err_Version
#define NK_BRUSH_OK NK_BrushParse_OK
#define NK_BlitCible_Cible NK_BlitTarget_Target
#define NK_BlitCible_Ecran NK_BlitTarget_Screen
#define NK_CANAL_ABSENT NK_TerrainStatus_Missing_Channel
#define NK_CAR_PAINT NK_MaterialType_Car_Paint
#define NK_CCD NK_IKMethod_CCD
#define NK_CHAMP_INVALIDE NK_SandStatus_Invalid_Field
#define NK_CINEMATIC NK_RenderQuality_Cinematic
#define NK_CLOTH NK_MaterialType_Cloth
#define NK_COURBE_ACES NK_ToneOperator_Aces
#define NK_COURBE_AUCUNE NK_ToneOperator_None
#define NK_COURBE_NEUTRE NK_ToneOperator_Neutral
#define NK_COURBE_REINHARD NK_ToneOperator_Reinhard
#define NK_CUBE_ATLAS_LIGNES NK_CUBE_ATLAS_ROWS
#define NK_CULLED_BACKFACE NK_CullResult_Culled_Backface
#define NK_CULLED_DISTANCE NK_CullResult_Culled_Distance
#define NK_CULLED_FRUSTUM NK_CullResult_Culled_Frustum
#define NK_CULLED_OCCLUSION NK_CullResult_Culled_Occlusion
#define NK_Cout_Comparer NK_Cost_Compare
#define NK_Cout_Grille NK_Cost_Grid
#define NK_Cout_Joindre NK_Cost_Join
#define NK_Cout_Lancer NK_Cost_Launch
#define NK_Cout_Lier NK_Cost_Link
#define NK_Cout_Nombre NK_Cost_Count
#define NK_Cout_Ouvrir NK_Cost_Open
#define NK_Cout_Sondes NK_Cost_Probes
#define NK_CreaturePoids_Construction NK_CreatureWeights_Construction
#define NK_CreaturePoids_Rigide NK_CreatureWeights_Rigid
#define NK_DEBUG_AO NK_MaterialType_Debug_AO
#define NK_DEBUG_DEPTH NK_MaterialType_Debug_Depth
#define NK_DEBUG_NORMALS NK_MaterialType_Debug_Normals
#define NK_DEBUG_UV NK_MaterialType_Debug_UV
#define NK_DEFERRED NK_PipelineMode_Deferred
#define NK_DENOISE_AUTO NK_DenoiserBackend_Auto
#define NK_DENOISE_NRD NK_DenoiserBackend_NRD
#define NK_DENOISE_OIDN NK_DenoiserBackend_OIDN
#define NK_DENOISE_SPATIAL NK_DenoiserBackend_Spatial
#define NK_DENOISE_TAA NK_DenoiserBackend_TAA
#define NK_DEPTH NK_ViewMode_Depth
#define NK_DIMENSIONS_INCOMPATIBLES NK_SandStatus_Incompatible_Dimensions
#define NK_DIRECTIONAL NK_LightType_Directional
#define NK_DRAWABLE_2D NK_DrawableCategory_2D
#define NK_DRAWABLE_DEBUG NK_DrawableCategory_Debug
#define NK_DRAWABLE_OPAQUE NK_DrawableCategory_Opaque
#define NK_DRAWABLE_TRANSPARENT NK_DrawableCategory_Transparent
#define NK_DRAWABLE_VFX NK_DrawableCategory_VFX
#define NK_EMISSIVE NK_MaterialType_Emissive
#define NK_EMOTION_ANGER NK_Emotion_Anger
#define NK_EMOTION_COUNT NK_Emotion_Count
#define NK_EMOTION_DISGUST NK_Emotion_Disgust
#define NK_EMOTION_FEAR NK_Emotion_Fear
#define NK_EMOTION_JOY NK_Emotion_Joy
#define NK_EMOTION_NEUTRAL NK_Emotion_Neutral
#define NK_EMOTION_SADNESS NK_Emotion_Sadness
#define NK_EMOTION_SURPRISE NK_Emotion_Surprise
#define NK_ENV_HDR_FILE NK_EnvSource_HDR_File
#define NK_ENV_NONE NK_EnvSource_None
#define NK_ENV_PROCEDURAL NK_EnvSource_Procedural
#define NK_ERR_ALREADY_EXISTS NK_RResult_Err_Already_Exists
#define NK_ERR_BAD_FORMAT NK_RResult_Err_Bad_Format
#define NK_ERR_COMPILE_FAILED NK_RResult_Err_Compile_Failed
#define NK_ERR_DEVICE_LOST NK_RResult_Err_Device_Lost
#define NK_ERR_DEVICE_REMOVED NK_RResult_Err_Device_Removed
#define NK_ERR_INVALID_ARGUMENT NK_RResult_Err_Invalid_Argument
#define NK_ERR_INVALID_DEVICE NK_RResult_Err_Invalid_Device
#define NK_ERR_INVALID_HANDLE NK_RResult_Err_Invalid_Handle
#define NK_ERR_IO NK_RResult_Err_IO
#define NK_ERR_LINK_FAILED NK_RResult_Err_Link_Failed
#define NK_ERR_NOT_FOUND NK_RResult_Err_Not_Found
#define NK_ERR_NOT_SUPPORTED NK_RResult_Err_Not_Supported
#define NK_ERR_OUT_OF_MEMORY NK_RResult_Err_Out_Of_Memory
#define NK_ERR_UNKNOWN NK_RResult_Err_Unknown
#define NK_ERR_VALIDATION_FAILED NK_RResult_Err_Validation_Failed
#define NK_EVICTING NK_StreamState_Evicting
#define NK_Etape_Cuisson NK_Stage_Bake
#define NK_Etape_Montee NK_Stage_Rise
#define NK_Etape_Repos NK_Stage_Idle
#define NK_FABRIK NK_IKMethod_Fabrik
#define NK_FALLBACK_USED NK_RResult_Fallback_Used
#define NK_FALLOFF_CONSTANT NK_SculptFalloffKind_Constant
#define NK_FALLOFF_COUNT NK_SculptFalloffKind_Count
#define NK_FALLOFF_LINEAR NK_SculptFalloffKind_Linear
#define NK_FALLOFF_SHARP NK_SculptFalloffKind_Sharp
#define NK_FALLOFF_SMOOTH NK_SculptFalloffKind_Smooth
#define NK_FALLOFF_SPHERE NK_SculptFalloffKind_Sphere
#define NK_FBIK NK_IKMethod_FBIK
#define NK_FOLIAGE NK_MaterialType_Foliage
#define NK_FORMAT_INCONNU NK_TerrainStatus_Unknown_Format
#define NK_FORWARD NK_PipelineMode_Forward
#define NK_FORWARD_PLUS NK_PipelineMode_Forward_Plus
#define NK_FamilleLiaison_Charniere NK_JointFamily_Hinge
#define NK_FamilleLiaison_Fixe NK_JointFamily_Fixed
#define NK_FamilleLiaison_Glissiere NK_JointFamily_Slider
#define NK_FluidFluxLimiter_Aucun NK_FluidFluxLimiter_None
#define NK_FluidFluxLimiter_Ordre_1 NK_FluidFluxLimiter_Order_1
#define NK_GLASS NK_MaterialType_Glass
#define NK_GLOW_2D NK_MaterialType_Glow_2D
#define NK_HAIR NK_MaterialType_Hair
#define NK_HIGH NK_RenderQuality_High
#define NK_HINGE NK_IKConstraintType_Hinge
#define NK_IMAGE_INVALIDE NK_TerrainStatus_Invalid_Image
#define NK_IMAGE_TROP_PETITE NK_TerrainStatus_Image_Too_Small
#define NK_INFLATE NK_SculptBrushMode_Inflate
#define NK_JOINTS NK_VertexAttr_Joints
#define NK_LAYERED NK_MaterialType_Layered
#define NK_LAYERED_V1 NK_MaterialType_Layered_V1
#define NK_LAYER_MASK_CONSTANT NK_LayerMaskSource_Constant
#define NK_LAYER_MASK_LAYER_ALPHA NK_LayerMaskSource_Layer_Alpha
#define NK_LAYER_MASK_TEX_A NK_LayerMaskSource_Tex_A
#define NK_LAYER_MASK_TEX_B NK_LayerMaskSource_Tex_B
#define NK_LAYER_MASK_TEX_G NK_LayerMaskSource_Tex_G
#define NK_LAYER_MASK_TEX_R NK_LayerMaskSource_Tex_R
#define NK_LAYER_MASK_UV_X NK_LayerMaskSource_UV_X
#define NK_LAYER_MASK_UV_Y NK_LayerMaskSource_UV_Y
#define NK_LAYER_MASK_VCOLOR_A NK_LayerMaskSource_Vcolor_A
#define NK_LAYER_MASK_VCOLOR_B NK_LayerMaskSource_Vcolor_B
#define NK_LAYER_MASK_VCOLOR_G NK_LayerMaskSource_Vcolor_G
#define NK_LAYER_MASK_VCOLOR_R NK_LayerMaskSource_Vcolor_R
#define NK_LIGHTING NK_PassType_Lighting
#define NK_LOADING NK_StreamState_Loading
#define NK_LOW NK_RenderQuality_Low
#define NK_LOWER NK_SculptBrushMode_Lower
#define NK_MASK NK_SculptBrushMode_Mask
#define NK_MATIERE_METAL NK_ProcMaterial_Metal
#define NK_MATIERE_PEAU NK_ProcMaterial_Skin
#define NK_MATIERE_PLASTIQUE NK_ProcMaterial_Plastic
#define NK_MATIERE_TISSU NK_ProcMaterial_Fabric
#define NK_MAT_GROUPES_MAX NK_MAT_GROUPS_MAX
#define NK_MAT_GROUPE_PRISES_MAX NK_MAT_GROUP_SOCKETS_MAX
#define NK_MAT_NOM_MAX NK_MAT_NAME_MAX
#define NK_MEDIUM NK_RenderQuality_Medium
#define NK_MOBILE NK_RenderQuality_Mobile
#define NK_MPROP_CANAL_UV NK_MPROP_UV_CHANNEL
#define NK_MPROP_SORTIE_ETAGE NK_MPROP_OUTPUT_STAGE
#define NK_MPROP_SORTIE_NOM NK_MPROP_OUTPUT_NAME
#define NK_MatPointsErreur_Absente NK_MatPointsError_Missing
#define NK_MatPointsErreur_Mal_Formee NK_MatPointsError_Malformed
#define NK_MatPointsErreur_Non_Triee NK_MatPointsError_Unsorted
#define NK_MatPointsErreur_OK NK_MatPointsError_OK
#define NK_MatPointsErreur_Pas_Assez NK_MatPointsError_Not_Enough
#define NK_MatPointsErreur_Positions_Egales NK_MatPointsError_Equal_Positions
#define NK_MatPointsErreur_Trop_D_Elements NK_MatPointsError_Too_Many_Elements
#define NK_MatPointsErreur_Vide NK_MatPointsError_Empty
#define NK_MatRegistreErreur_Deja_Enregistre NK_MatRegistryError_Already_Registered
#define NK_MatRegistreErreur_Deja_Statique NK_MatRegistryError_Already_Static
#define NK_MatRegistreErreur_Nom_Trop_Long NK_MatRegistryError_Name_Too_Long
#define NK_MatRegistreErreur_Nom_Vide NK_MatRegistryError_Name_Empty
#define NK_MatRegistreErreur_OK NK_MatRegistryError_OK
#define NK_MatRegistreErreur_Plein NK_MatRegistryError_Full
#define NK_MatRegistreErreur_Sans_Prise NK_MatRegistryError_No_Socket
#define NK_MatRegistreErreur_Trop_De_Prises NK_MatRegistryError_Too_Many_Sockets
#define NK_MatiereClasse_Beton NK_MaterialClass_Concrete
#define NK_MatiereClasse_Bois NK_MaterialClass_Wood
#define NK_MatiereClasse_Carrelage NK_MaterialClass_Tiles
#define NK_MatiereClasse_Ceramique NK_MaterialClass_Ceramic
#define NK_MatiereClasse_Classes NK_MaterialClass_Count
#define NK_MatiereClasse_Cuir NK_MaterialClass_Leather
#define NK_MatiereClasse_Emissif NK_MaterialClass_Emissive
#define NK_MatiereClasse_Enduit NK_MaterialClass_Plaster
#define NK_MatiereClasse_Feuillage NK_MaterialClass_Foliage
#define NK_MatiereClasse_Herbe NK_MaterialClass_Grass
#define NK_MatiereClasse_Metal NK_MaterialClass_Metal
#define NK_MatiereClasse_Peinture NK_MaterialClass_Paint
#define NK_MatiereClasse_Pierre NK_MaterialClass_Stone
#define NK_MatiereClasse_Placage NK_MaterialClass_Veneer
#define NK_MatiereClasse_Tissu NK_MaterialClass_Fabric
#define NK_MatiereClasse_Velours NK_MaterialClass_Velvet
#define NK_MatiereClasse_Verre NK_MaterialClass_Glass
#define NK_Matiere_Metal NK_ProcMaterial_Metal
#define NK_Matiere_Peau NK_ProcMaterial_Skin
#define NK_Matiere_Plastique NK_ProcMaterial_Plastic
#define NK_Matiere_Tissu NK_ProcMaterial_Fabric
#define NK_MeshEditOp_Nettoyer_Isoles NK_MeshEditOp_Clean_Isolated
#define NK_Mode_Ecrire NK_Mode_Write
#define NK_Mode_Empreinte NK_Mode_Fingerprint
#define NK_Mode_Lire NK_Mode_Read
#define NK_Moment_Nombre NK_Moment_Count
#define NK_NOT_READY NK_RResult_Not_Ready
#define NK_NRD_REBLUR NK_NRDMode_Reblur
#define NK_NRD_RELAX NK_NRDMode_Relax
#define NK_NRD_SIGMA NK_NRDMode_Sigma
#define NK_OVERLAY NK_RenderQueue_Overlay
#define NK_OperateurTons_Aces NK_ToneOperator_Aces
#define NK_OperateurTons_Aucune NK_ToneOperator_None
#define NK_OperateurTons_Neutre NK_ToneOperator_Neutral
#define NK_OperateurTons_Reinhard NK_ToneOperator_Reinhard
#define NK_PARAMETRE_HORS_DOMAINE NK_SandStatus_Parameter_Out_Of_Range
#define NK_PARTIAL NK_RResult_Partial
#define NK_PBR_METALLIC NK_MaterialType_PBR_Metallic
#define NK_PBR_O_ALBEDO NK_PBROverrideBit_Albedo
#define NK_PBR_O_ANISOTROPY NK_PBROverrideBit_Anisotropy
#define NK_PBR_O_AO NK_PBROverrideBit_AO
#define NK_PBR_O_CLEARCOAT NK_PBROverrideBit_Clearcoat
#define NK_PBR_O_EMISSIVE NK_PBROverrideBit_Emissive
#define NK_PBR_O_METALLIC NK_PBROverrideBit_Metallic
#define NK_PBR_O_NORMAL_STR NK_PBROverrideBit_Normal_Str
#define NK_PBR_O_REFL_FLOOR NK_PBROverrideBit_Refl_Floor
#define NK_PBR_O_ROUGHNESS NK_PBROverrideBit_Roughness
#define NK_PBR_O_SHEEN NK_PBROverrideBit_Sheen
#define NK_PBR_O_SUBSURFACE NK_PBROverrideBit_Subsurface
#define NK_PBR_SPECULAR NK_MaterialType_PBR_Specular
#define NK_PENDING NK_StreamState_Pending
#define NK_PINCH NK_SculptBrushMode_Pinch
#define NK_PIXEL_ART NK_MaterialType_Pixel_Art
#define NK_PLANAR NK_IKConstraintType_Planar
#define NK_POSITION NK_VertexAttr_Position
#define NK_POST_PROCESS NK_PassType_Post_Process
#define NK_PREMULT NK_BlendMode_Premult
#define NK_R32Cause_Aucune NK_R32Cause_None
#define NK_R32Cause_Cible_Vide NK_R32Cause_Target_Empty
#define NK_R32Cause_Designation_Inconnue NK_R32Cause_Unknown_Designation
#define NK_R32Cause_Groupe_Inconnu NK_R32Cause_Unknown_Group
#define NK_R32Cause_Reference_Changee_Hors_Version NK_R32Cause_Reference_Changed_Outside_Version
#define NK_R32Genre_Adresse NK_R32Kind_Address
#define NK_R32Genre_Critere NK_R32Kind_Criterion
#define NK_R32Genre_Groupe NK_R32Kind_Group
#define NK_R32Genre_Partie NK_R32Kind_Part
#define NK_R32Lieu_Bout_Debut NK_R32Place_Start_End
#define NK_R32Lieu_Bout_Fin NK_R32Place_Far_End
#define NK_R32Lieu_Tube NK_R32Place_Tube
#define NK_R32LigneeType_Coupe NK_R32LineageType_Cut
#define NK_R32LigneeType_Fusion NK_R32LineageType_Merge
#define NK_R32LigneeType_Renomme NK_R32LineageType_Renamed
#define NK_R32LigneeType_Reoriente NK_R32LineageType_Reoriented
#define NK_R32LigneeType_Supprime NK_R32LineageType_Removed
#define NK_R32Statut_A_Confirmer NK_R32Status_To_Confirm
#define NK_R32Statut_Appliquee NK_R32Status_Applied
#define NK_R32Statut_Orpheline NK_R32Status_Orphan
#define NK_R32Statut_Reportee NK_R32Status_Postponed
#define NK_R32Verbe_Deplacer NK_R32Verb_Move
#define NK_R32Verbe_Echelle NK_R32Verb_Scale
#define NK_R32Verbe_Extruder NK_R32Verb_Extrude
#define NK_R32Verbe_Inserer NK_R32Verb_Insert
#define NK_R32Verbe_Supprimer NK_R32Verb_Delete
#define NK_R32_ARC_ECHANTILLONS NK_R32_ARC_SAMPLES
#define NK_R32_CIBLE_MAX NK_R32_TARGET_MAX
#define NK_R32_EPS_ADRESSE NK_R32_EPS_ADDRESS
#define NK_R32_NOM_MAX NK_R32_NAME_MAX
#define NK_RAISE NK_SculptBrushMode_Raise
#define NK_REFL_FLOOR NK_MaterialType_Refl_Floor
#define NK_RESIDENT NK_StreamState_Resident
#define NK_RrLecture_Absente NK_RrRead_Missing
#define NK_RrLecture_Autre_Scene NK_RrRead_Other_Scene
#define NK_RrLecture_Etrangere NK_RrRead_Foreign
#define NK_RrLecture_Lue NK_RrRead_Done
#define NK_RrLecture_Sans_Reflets NK_RrRead_No_Reflections
#define NK_RrLecture_Tronquee NK_RrRead_Truncated
#define NK_RrNiveauImage_Complet NK_RrImageLevel_Full
#define NK_RrNiveauImage_Moyen NK_RrImageLevel_Medium
#define NK_RrNiveauImage_Telephone NK_RrImageLevel_Phone
#define NK_RrOrigine_Cuite NK_RrOrigin_Baked
#define NK_RrOrigine_Refusee NK_RrOrigin_Refused
#define NK_RrOrigine_Relue NK_RrOrigin_Reread
#define NK_RrOrigine_Relue_Ancien NK_RrOrigin_Reread_Old
#define NK_RrOrigine_Rien NK_RrOrigin_Nothing
#define NK_RrPartImage_Ambiance NK_RrImagePart_Ambiance
#define NK_RrPartImage_Ciel NK_RrImagePart_Sky
#define NK_RrPartImage_Expo_Locale NK_RrImagePart_Local_Exposure
#define NK_RrPartImage_Fond NK_RrImagePart_Background
#define NK_RrPartImage_Matieres NK_RrImagePart_Materials
#define NK_RrPartImage_Ombres NK_RrImagePart_Shadows
#define NK_RrPartImage_Post NK_RrImagePart_Post
#define NK_RrPartImage_Tout NK_RrImagePart_All
#define NK_SCENE_JETON_MAX NK_SCENE_TOKEN_MAX
#define NK_SCENE_RAYON_DEFAUT NK_SCENE_DEFAULT_RADIUS
#define NK_SCENE_REFUS NK_SCENE_REFUSAL
#define NK_SCULPT_OP_COUNT NK_SculptOp_Count
#define NK_SCULPT_OP_MASK NK_SculptOp_Mask
#define NK_SCULPT_OP_NORMAL NK_SculptOp_Normal
#define NK_SCULPT_OP_SMOOTH NK_SculptOp_Smooth
#define NK_SELECT_SEUIL NK_SELECT_THRESHOLD
#define NK_SET_FRAME NK_DescSetIndex_Frame
#define NK_SET_MATERIAL NK_DescSetIndex_Material
#define NK_SET_OBJECT NK_DescSetIndex_Object
#define NK_SET_POSTPROCESS NK_DescSetIndex_Postprocess
#define NK_SHADOW NK_PassType_Shadow
#define NK_SHARP NK_SculptFalloff_Sharp
#define NK_SKETCH NK_MaterialType_Sketch
#define NK_SKIN NK_MaterialType_Skin
#define NK_SKY_ALIEN NK_SkyModel_Alien
#define NK_SKY_ATMOSPHERE NK_SkyModel_Atmosphere
#define NK_SKY_GRADIENT NK_SkyModel_Gradient
#define NK_SKY_HOSEK NK_SkyModel_Hosek
#define NK_SKY_PHYSICAL NK_SkyModel_Physical
#define NK_SKY_PRAGUE NK_SkyModel_Prague
#define NK_SPLINE NK_IKMethod_Spline
#define NK_SPOT NK_LightType_Spot
#define NK_SPRITE_2D NK_MaterialType_Sprite_2D
#define NK_SS_2D_ESSENTIALS NK_SubsystemFlags_2D_Essentials
#define NK_SS_3D_BASE NK_SubsystemFlags_3D_Base
#define NK_SS_ALL NK_SubsystemFlags_All
#define NK_SS_ANIMATION NK_SubsystemFlags_Animation
#define NK_SS_DEBUG NK_SubsystemFlags_Debug
#define NK_SS_GPU_CULLING NK_SubsystemFlags_GPU_Culling
#define NK_SS_NONE NK_SubsystemFlags_None
#define NK_SS_OFFSCREEN NK_SubsystemFlags_Offscreen
#define NK_SS_OVERLAY NK_SubsystemFlags_Overlay
#define NK_SS_POST_PROCESS NK_SubsystemFlags_Post_Process
#define NK_SS_RAYTRACING NK_SubsystemFlags_Raytracing
#define NK_SS_RENDER2D NK_SubsystemFlags_Render_2D
#define NK_SS_RENDER3D NK_SubsystemFlags_Render_3D
#define NK_SS_SHADOW NK_SubsystemFlags_Shadow
#define NK_SS_SIMULATION NK_SubsystemFlags_Simulation
#define NK_SS_TEXT NK_SubsystemFlags_Text
#define NK_SS_UI NK_SubsystemFlags_UI
#define NK_SS_VFX NK_SubsystemFlags_VFX
#define NK_STYLE_CARTOON NK_RenderStyle_Cartoon
#define NK_STYLE_REALISTE NK_RenderStyle_Realiste
#define NK_STYLE_RENDU_DESSINE NK_RenderLook_Drawn
#define NK_STYLE_RENDU_PERSONNALISE NK_RenderLook_Custom
#define NK_STYLE_RENDU_REALISTE NK_RenderLook_Realistic
#define NK_STYLE_RIHEN NK_RenderStyle_Rihen
#define NK_SableStatut_Champ_Invalide NK_SandStatus_Invalid_Field
#define NK_SableStatut_Dimensions_Incompatibles NK_SandStatus_Incompatible_Dimensions
#define NK_SableStatut_OK NK_SandStatus_OK
#define NK_SableStatut_Parametre_Hors_Domaine NK_SandStatus_Parameter_Out_Of_Range
#define NK_SceneSection_Entete NK_SceneSection_Header
#define NK_SceneSection_Forme NK_SceneSection_Shape
#define NK_Step_Bake NK_Stage_Bake
#define NK_StyleRendu_Dessine NK_RenderLook_Drawn
#define NK_StyleRendu_Personnalise NK_RenderLook_Custom
#define NK_StyleRendu_Realiste NK_RenderLook_Realistic
#define NK_TANGENT NK_VertexAttr_Tangent
#define NK_TERRAIN NK_MaterialType_Terrain
#define NK_TERRAIN_HERBE NK_TerrainLayer_Grass
#define NK_TERRAIN_NEIGE NK_TerrainLayer_Snow
#define NK_TERRAIN_ROCHE NK_TerrainLayer_Rock
#define NK_TERRAIN_TERRE NK_TerrainLayer_Dirt
#define NK_TEXCOORD0 NK_VertexAttr_Texcoord_0
#define NK_TEXCOORD1 NK_VertexAttr_Texcoord_1
#define NK_TILED_DEFERRED NK_PipelineMode_Tiled_Deferred
#define NK_TOON NK_MaterialType_Toon
#define NK_TOON_INK NK_MaterialType_Toon_Ink
#define NK_TOON_O_ALBEDO NK_ToonOverrideBit_Albedo
#define NK_TOON_O_BANDS NK_ToonOverrideBit_Bands
#define NK_TOON_O_DESSIN NK_ToonOverrideBit_Dessin
#define NK_TOON_O_INDIRECT NK_ToonOverrideBit_Indirect
#define NK_TOON_O_MATCAP NK_ToonOverrideBit_Matcap
#define NK_TOON_O_OUTLINE NK_ToonOverrideBit_Outline
#define NK_TOON_O_RIM NK_ToonOverrideBit_Rim
#define NK_TOON_O_SHADOW_COLOR NK_ToonOverrideBit_Shadow_Color
#define NK_TOON_O_SHADOW_SMOOTH NK_ToonOverrideBit_Shadow_Smooth
#define NK_TOON_O_SHADOW_TH NK_ToonOverrideBit_Shadow_Th
#define NK_TOON_O_SPEC NK_ToonOverrideBit_Spec
#define NK_TWIST NK_IKConstraintType_Twist
#define NK_TWO_BONE NK_IKMethod_Two_Bone
#define NK_TerrainCouche_Herbe NK_TerrainLayer_Grass
#define NK_TerrainCouche_Neige NK_TerrainLayer_Snow
#define NK_TerrainCouche_Roche NK_TerrainLayer_Rock
#define NK_TerrainCouche_Terre NK_TerrainLayer_Dirt
#define NK_TerrainStatut_Canal_Absent NK_TerrainStatus_Missing_Channel
#define NK_TerrainStatut_Format_Inconnu NK_TerrainStatus_Unknown_Format
#define NK_TerrainStatut_Image_Invalide NK_TerrainStatus_Invalid_Image
#define NK_TerrainStatut_Image_Trop_Petite NK_TerrainStatus_Image_Too_Small
#define NK_TerrainStatut_OK NK_TerrainStatus_OK
#define NK_U16x4 NK_VertexFmt_U16_X4
#define NK_U8x4_NORM NK_VertexFmt_U8_X4_Norm
#define NK_UI_OVERLAY NK_PassType_UI_Overlay
#define NK_ULTRA NK_RenderQuality_Ultra
#define NK_UNLOADED NK_StreamState_Unloaded
#define NK_UPBGE_EEVEE NK_MaterialType_Upbge_Eevee
#define NK_UVRefus_Arete_Non_Manifold NK_UVRefusal_Non_Manifold_Edge
#define NK_UVRefus_Aucun NK_UVRefusal_None
#define NK_UVRefus_Coins_Soudes NK_UVRefusal_Welded_Corners
#define NK_UVRefus_Ilot_Non_Disque NK_UVRefusal_Island_Not_Disk
#define NK_UVRefus_Maillage_Vide NK_UVRefusal_Empty_Mesh
#define NK_UVRefus_Solveur_Non_Converge NK_UVRefusal_Solver_Not_Converged
#define NK_VERS_CIBLE NK_BlitTarget_Target
#define NK_VERS_ECRAN NK_BlitTarget_Screen
#define NK_VISIBLE NK_CullResult_Visible
#define NK_VOLUME NK_MaterialType_Volume
#define NK_VOXEL_FORME_BOITE NK_VoxelShape_Box
#define NK_VOXEL_FORME_ELLIPSOIDE NK_VoxelShape_Ellipsoid
#define NK_VoxelForme_Boite NK_VoxelShape_Box
#define NK_VoxelForme_Ellipsoide NK_VoxelShape_Ellipsoid
#define NK_WATERCOLOR NK_MaterialType_Watercolor
#define NK_WEIGHTS NK_VertexAttr_Weights
#define NK_WIREFRAME_MAT NK_MaterialType_Wireframe_Mat

#if defined(__clang__)
#pragma clang deprecated(NK_AI_ALBEDO, "ancien nom, remplacé par NK_AIChannel_Albedo")
#pragma clang deprecated(NK_AI_COLOR, "ancien nom, remplacé par NK_AIChannel_Color")
#pragma clang deprecated(NK_AI_CUSTOM, "ancien nom, remplacé par NK_AIChannel_Custom")
#pragma clang deprecated(NK_AI_DEPTH, "ancien nom, remplacé par NK_AIChannel_Depth")
#pragma clang deprecated(NK_AI_FP16, "ancien nom, remplacé par NK_AIDataFormat_FP16")
#pragma clang deprecated(NK_AI_FP32, "ancien nom, remplacé par NK_AIDataFormat_FP32")
#pragma clang deprecated(NK_AI_INSTANCE_ID, "ancien nom, remplacé par NK_AIChannel_Instance_ID")
#pragma clang deprecated(NK_AI_MOTION, "ancien nom, remplacé par NK_AIChannel_Motion")
#pragma clang deprecated(NK_AI_NONE, "ancien nom, remplacé par NK_AIChannel_None")
#pragma clang deprecated(NK_AI_NORMAL, "ancien nom, remplacé par NK_AIChannel_Normal")
#pragma clang deprecated(NK_AI_UINT8, "ancien nom, remplacé par NK_AIDataFormat_Uint8")
#pragma clang deprecated(NK_ALPHA_TEST, "ancien nom, remplacé par NK_RenderQueue_Alpha_Test")
#pragma clang deprecated(NK_ANIME, "ancien nom, remplacé par NK_MaterialType_Anime")
#pragma clang deprecated(NK_AO, "ancien nom, remplacé par NK_ViewMode_AO")
#pragma clang deprecated(NK_ARCHIVIZ, "ancien nom, remplacé par NK_MaterialType_Archiviz")
#pragma clang deprecated(NK_BACKGROUND, "ancien nom, remplacé par NK_RenderQueue_Background")
#pragma clang deprecated(NK_BALL_SOCKET, "ancien nom, remplacé par NK_IKConstraintType_Ball_Socket")
#pragma clang deprecated(NK_BIND_BONES_SSBO, "ancien nom, remplacé par NK_ObjectBinding_Bones_SSBO")
#pragma clang deprecated(NK_BIND_BRDF_LUT, "ancien nom, remplacé par NK_FrameBinding_BRDF_LUT")
#pragma clang deprecated(NK_BIND_CAMERA_UBO, "ancien nom, remplacé par NK_FrameBinding_Camera_UBO")
#pragma clang deprecated(NK_BIND_CLUSTERS_SSBO, "ancien nom, remplacé par NK_FrameBinding_Clusters_SSBO")
#pragma clang deprecated(NK_BIND_IBL_IRRADIANCE, "ancien nom, remplacé par NK_FrameBinding_IBL_Irradiance")
#pragma clang deprecated(NK_BIND_IBL_SPECULAR, "ancien nom, remplacé par NK_FrameBinding_IBL_Specular")
#pragma clang deprecated(NK_BIND_INSTANCE_SSBO, "ancien nom, remplacé par NK_ObjectBinding_Instance_SSBO")
#pragma clang deprecated(NK_BIND_LIGHTS_SSBO, "ancien nom, remplacé par NK_FrameBinding_Lights_SSBO")
#pragma clang deprecated(NK_BIND_LIGHTS_UBO, "ancien nom, remplacé par NK_FrameBinding_Lights_UBO")
#pragma clang deprecated(NK_BIND_OBJECT_UBO, "ancien nom, remplacé par NK_ObjectBinding_Object_UBO")
#pragma clang deprecated(NK_BIND_PBR_PARAMS, "ancien nom, remplacé par NK_MaterialBinding_PBR_Params")
#pragma clang deprecated(NK_BIND_PP_INPUT, "ancien nom, remplacé par NK_PostProcessBinding_PP_Input")
#pragma clang deprecated(NK_BIND_SHADOW_ATLAS, "ancien nom, remplacé par NK_FrameBinding_Shadow_Atlas")
#pragma clang deprecated(NK_BIND_TEX_ALBEDO, "ancien nom, remplacé par NK_MaterialBinding_Tex_Albedo")
#pragma clang deprecated(NK_BIND_TEX_AO, "ancien nom, remplacé par NK_MaterialBinding_Tex_AO")
#pragma clang deprecated(NK_BIND_TEX_EMISSIVE, "ancien nom, remplacé par NK_MaterialBinding_Tex_Emissive")
#pragma clang deprecated(NK_BIND_TEX_NORMAL, "ancien nom, remplacé par NK_MaterialBinding_Tex_Normal")
#pragma clang deprecated(NK_BIND_TEX_ORM, "ancien nom, remplacé par NK_MaterialBinding_Tex_Orm")
#pragma clang deprecated(NK_BITANGENT, "ancien nom, remplacé par NK_VertexAttr_Bitangent")
#pragma clang deprecated(NK_BRUSH_ERR_BAD_NUMBER, "ancien nom, remplacé par NK_BrushParse_Err_Bad_Number")
#pragma clang deprecated(NK_BRUSH_ERR_MAGIC, "ancien nom, remplacé par NK_BrushParse_Err_Magic")
#pragma clang deprecated(NK_BRUSH_ERR_NO_NAME, "ancien nom, remplacé par NK_BrushParse_Err_No_Name")
#pragma clang deprecated(NK_BRUSH_ERR_OUT_OF_RANGE, "ancien nom, remplacé par NK_BrushParse_Err_Out_Of_Range")
#pragma clang deprecated(NK_BRUSH_ERR_UNKNOWN_FALLOFF, "ancien nom, remplacé par NK_BrushParse_Err_Unknown_Falloff")
#pragma clang deprecated(NK_BRUSH_ERR_UNKNOWN_OP, "ancien nom, remplacé par NK_BrushParse_Err_Unknown_Op")
#pragma clang deprecated(NK_BRUSH_ERR_VERSION, "ancien nom, remplacé par NK_BrushParse_Err_Version")
#pragma clang deprecated(NK_BRUSH_OK, "ancien nom, remplacé par NK_BrushParse_OK")
#pragma clang deprecated(NK_BlitCible_Cible, "ancien nom, remplacé par NK_BlitTarget_Target")
#pragma clang deprecated(NK_BlitCible_Ecran, "ancien nom, remplacé par NK_BlitTarget_Screen")
#pragma clang deprecated(NK_CANAL_ABSENT, "ancien nom, remplacé par NK_TerrainStatus_Missing_Channel")
#pragma clang deprecated(NK_CAR_PAINT, "ancien nom, remplacé par NK_MaterialType_Car_Paint")
#pragma clang deprecated(NK_CCD, "ancien nom, remplacé par NK_IKMethod_CCD")
#pragma clang deprecated(NK_CHAMP_INVALIDE, "ancien nom, remplacé par NK_SandStatus_Invalid_Field")
#pragma clang deprecated(NK_CINEMATIC, "ancien nom, remplacé par NK_RenderQuality_Cinematic")
#pragma clang deprecated(NK_CLOTH, "ancien nom, remplacé par NK_MaterialType_Cloth")
#pragma clang deprecated(NK_COURBE_ACES, "ancien nom, remplacé par NK_ToneOperator_Aces")
#pragma clang deprecated(NK_COURBE_AUCUNE, "ancien nom, remplacé par NK_ToneOperator_None")
#pragma clang deprecated(NK_COURBE_NEUTRE, "ancien nom, remplacé par NK_ToneOperator_Neutral")
#pragma clang deprecated(NK_COURBE_REINHARD, "ancien nom, remplacé par NK_ToneOperator_Reinhard")
#pragma clang deprecated(NK_CUBE_ATLAS_LIGNES, "ancien nom, remplacé par NK_CUBE_ATLAS_ROWS")
#pragma clang deprecated(NK_CULLED_BACKFACE, "ancien nom, remplacé par NK_CullResult_Culled_Backface")
#pragma clang deprecated(NK_CULLED_DISTANCE, "ancien nom, remplacé par NK_CullResult_Culled_Distance")
#pragma clang deprecated(NK_CULLED_FRUSTUM, "ancien nom, remplacé par NK_CullResult_Culled_Frustum")
#pragma clang deprecated(NK_CULLED_OCCLUSION, "ancien nom, remplacé par NK_CullResult_Culled_Occlusion")
#pragma clang deprecated(NK_Cout_Comparer, "ancien nom, remplacé par NK_Cost_Compare")
#pragma clang deprecated(NK_Cout_Grille, "ancien nom, remplacé par NK_Cost_Grid")
#pragma clang deprecated(NK_Cout_Joindre, "ancien nom, remplacé par NK_Cost_Join")
#pragma clang deprecated(NK_Cout_Lancer, "ancien nom, remplacé par NK_Cost_Launch")
#pragma clang deprecated(NK_Cout_Lier, "ancien nom, remplacé par NK_Cost_Link")
#pragma clang deprecated(NK_Cout_Nombre, "ancien nom, remplacé par NK_Cost_Count")
#pragma clang deprecated(NK_Cout_Ouvrir, "ancien nom, remplacé par NK_Cost_Open")
#pragma clang deprecated(NK_Cout_Sondes, "ancien nom, remplacé par NK_Cost_Probes")
#pragma clang deprecated(NK_CreaturePoids_Construction, "ancien nom, remplacé par NK_CreatureWeights_Construction")
#pragma clang deprecated(NK_CreaturePoids_Rigide, "ancien nom, remplacé par NK_CreatureWeights_Rigid")
#pragma clang deprecated(NK_DEBUG_AO, "ancien nom, remplacé par NK_MaterialType_Debug_AO")
#pragma clang deprecated(NK_DEBUG_DEPTH, "ancien nom, remplacé par NK_MaterialType_Debug_Depth")
#pragma clang deprecated(NK_DEBUG_NORMALS, "ancien nom, remplacé par NK_MaterialType_Debug_Normals")
#pragma clang deprecated(NK_DEBUG_UV, "ancien nom, remplacé par NK_MaterialType_Debug_UV")
#pragma clang deprecated(NK_DEFERRED, "ancien nom, remplacé par NK_PipelineMode_Deferred")
#pragma clang deprecated(NK_DENOISE_AUTO, "ancien nom, remplacé par NK_DenoiserBackend_Auto")
#pragma clang deprecated(NK_DENOISE_NRD, "ancien nom, remplacé par NK_DenoiserBackend_NRD")
#pragma clang deprecated(NK_DENOISE_OIDN, "ancien nom, remplacé par NK_DenoiserBackend_OIDN")
#pragma clang deprecated(NK_DENOISE_SPATIAL, "ancien nom, remplacé par NK_DenoiserBackend_Spatial")
#pragma clang deprecated(NK_DENOISE_TAA, "ancien nom, remplacé par NK_DenoiserBackend_TAA")
#pragma clang deprecated(NK_DEPTH, "ancien nom, remplacé par NK_ViewMode_Depth")
#pragma clang deprecated(NK_DIMENSIONS_INCOMPATIBLES, "ancien nom, remplacé par NK_SandStatus_Incompatible_Dimensions")
#pragma clang deprecated(NK_DIRECTIONAL, "ancien nom, remplacé par NK_LightType_Directional")
#pragma clang deprecated(NK_DRAWABLE_2D, "ancien nom, remplacé par NK_DrawableCategory_2D")
#pragma clang deprecated(NK_DRAWABLE_DEBUG, "ancien nom, remplacé par NK_DrawableCategory_Debug")
#pragma clang deprecated(NK_DRAWABLE_OPAQUE, "ancien nom, remplacé par NK_DrawableCategory_Opaque")
#pragma clang deprecated(NK_DRAWABLE_TRANSPARENT, "ancien nom, remplacé par NK_DrawableCategory_Transparent")
#pragma clang deprecated(NK_DRAWABLE_VFX, "ancien nom, remplacé par NK_DrawableCategory_VFX")
#pragma clang deprecated(NK_EMISSIVE, "ancien nom, remplacé par NK_MaterialType_Emissive")
#pragma clang deprecated(NK_EMOTION_ANGER, "ancien nom, remplacé par NK_Emotion_Anger")
#pragma clang deprecated(NK_EMOTION_COUNT, "ancien nom, remplacé par NK_Emotion_Count")
#pragma clang deprecated(NK_EMOTION_DISGUST, "ancien nom, remplacé par NK_Emotion_Disgust")
#pragma clang deprecated(NK_EMOTION_FEAR, "ancien nom, remplacé par NK_Emotion_Fear")
#pragma clang deprecated(NK_EMOTION_JOY, "ancien nom, remplacé par NK_Emotion_Joy")
#pragma clang deprecated(NK_EMOTION_NEUTRAL, "ancien nom, remplacé par NK_Emotion_Neutral")
#pragma clang deprecated(NK_EMOTION_SADNESS, "ancien nom, remplacé par NK_Emotion_Sadness")
#pragma clang deprecated(NK_EMOTION_SURPRISE, "ancien nom, remplacé par NK_Emotion_Surprise")
#pragma clang deprecated(NK_ENV_HDR_FILE, "ancien nom, remplacé par NK_EnvSource_HDR_File")
#pragma clang deprecated(NK_ENV_NONE, "ancien nom, remplacé par NK_EnvSource_None")
#pragma clang deprecated(NK_ENV_PROCEDURAL, "ancien nom, remplacé par NK_EnvSource_Procedural")
#pragma clang deprecated(NK_ERR_ALREADY_EXISTS, "ancien nom, remplacé par NK_RResult_Err_Already_Exists")
#pragma clang deprecated(NK_ERR_BAD_FORMAT, "ancien nom, remplacé par NK_RResult_Err_Bad_Format")
#pragma clang deprecated(NK_ERR_COMPILE_FAILED, "ancien nom, remplacé par NK_RResult_Err_Compile_Failed")
#pragma clang deprecated(NK_ERR_DEVICE_LOST, "ancien nom, remplacé par NK_RResult_Err_Device_Lost")
#pragma clang deprecated(NK_ERR_DEVICE_REMOVED, "ancien nom, remplacé par NK_RResult_Err_Device_Removed")
#pragma clang deprecated(NK_ERR_INVALID_ARGUMENT, "ancien nom, remplacé par NK_RResult_Err_Invalid_Argument")
#pragma clang deprecated(NK_ERR_INVALID_DEVICE, "ancien nom, remplacé par NK_RResult_Err_Invalid_Device")
#pragma clang deprecated(NK_ERR_INVALID_HANDLE, "ancien nom, remplacé par NK_RResult_Err_Invalid_Handle")
#pragma clang deprecated(NK_ERR_IO, "ancien nom, remplacé par NK_RResult_Err_IO")
#pragma clang deprecated(NK_ERR_LINK_FAILED, "ancien nom, remplacé par NK_RResult_Err_Link_Failed")
#pragma clang deprecated(NK_ERR_NOT_FOUND, "ancien nom, remplacé par NK_RResult_Err_Not_Found")
#pragma clang deprecated(NK_ERR_NOT_SUPPORTED, "ancien nom, remplacé par NK_RResult_Err_Not_Supported")
#pragma clang deprecated(NK_ERR_OUT_OF_MEMORY, "ancien nom, remplacé par NK_RResult_Err_Out_Of_Memory")
#pragma clang deprecated(NK_ERR_UNKNOWN, "ancien nom, remplacé par NK_RResult_Err_Unknown")
#pragma clang deprecated(NK_ERR_VALIDATION_FAILED, "ancien nom, remplacé par NK_RResult_Err_Validation_Failed")
#pragma clang deprecated(NK_EVICTING, "ancien nom, remplacé par NK_StreamState_Evicting")
#pragma clang deprecated(NK_Etape_Cuisson, "ancien nom, remplacé par NK_Stage_Bake")
#pragma clang deprecated(NK_Etape_Montee, "ancien nom, remplacé par NK_Stage_Rise")
#pragma clang deprecated(NK_Etape_Repos, "ancien nom, remplacé par NK_Stage_Idle")
#pragma clang deprecated(NK_FABRIK, "ancien nom, remplacé par NK_IKMethod_Fabrik")
#pragma clang deprecated(NK_FALLBACK_USED, "ancien nom, remplacé par NK_RResult_Fallback_Used")
#pragma clang deprecated(NK_FALLOFF_CONSTANT, "ancien nom, remplacé par NK_SculptFalloffKind_Constant")
#pragma clang deprecated(NK_FALLOFF_COUNT, "ancien nom, remplacé par NK_SculptFalloffKind_Count")
#pragma clang deprecated(NK_FALLOFF_LINEAR, "ancien nom, remplacé par NK_SculptFalloffKind_Linear")
#pragma clang deprecated(NK_FALLOFF_SHARP, "ancien nom, remplacé par NK_SculptFalloffKind_Sharp")
#pragma clang deprecated(NK_FALLOFF_SMOOTH, "ancien nom, remplacé par NK_SculptFalloffKind_Smooth")
#pragma clang deprecated(NK_FALLOFF_SPHERE, "ancien nom, remplacé par NK_SculptFalloffKind_Sphere")
#pragma clang deprecated(NK_FBIK, "ancien nom, remplacé par NK_IKMethod_FBIK")
#pragma clang deprecated(NK_FOLIAGE, "ancien nom, remplacé par NK_MaterialType_Foliage")
#pragma clang deprecated(NK_FORMAT_INCONNU, "ancien nom, remplacé par NK_TerrainStatus_Unknown_Format")
#pragma clang deprecated(NK_FORWARD, "ancien nom, remplacé par NK_PipelineMode_Forward")
#pragma clang deprecated(NK_FORWARD_PLUS, "ancien nom, remplacé par NK_PipelineMode_Forward_Plus")
#pragma clang deprecated(NK_FamilleLiaison_Charniere, "ancien nom, remplacé par NK_JointFamily_Hinge")
#pragma clang deprecated(NK_FamilleLiaison_Fixe, "ancien nom, remplacé par NK_JointFamily_Fixed")
#pragma clang deprecated(NK_FamilleLiaison_Glissiere, "ancien nom, remplacé par NK_JointFamily_Slider")
#pragma clang deprecated(NK_FluidFluxLimiter_Aucun, "ancien nom, remplacé par NK_FluidFluxLimiter_None")
#pragma clang deprecated(NK_FluidFluxLimiter_Ordre_1, "ancien nom, remplacé par NK_FluidFluxLimiter_Order_1")
#pragma clang deprecated(NK_GLASS, "ancien nom, remplacé par NK_MaterialType_Glass")
#pragma clang deprecated(NK_GLOW_2D, "ancien nom, remplacé par NK_MaterialType_Glow_2D")
#pragma clang deprecated(NK_HAIR, "ancien nom, remplacé par NK_MaterialType_Hair")
#pragma clang deprecated(NK_HIGH, "ancien nom, remplacé par NK_RenderQuality_High")
#pragma clang deprecated(NK_HINGE, "ancien nom, remplacé par NK_IKConstraintType_Hinge")
#pragma clang deprecated(NK_IMAGE_INVALIDE, "ancien nom, remplacé par NK_TerrainStatus_Invalid_Image")
#pragma clang deprecated(NK_IMAGE_TROP_PETITE, "ancien nom, remplacé par NK_TerrainStatus_Image_Too_Small")
#pragma clang deprecated(NK_INFLATE, "ancien nom, remplacé par NK_SculptBrushMode_Inflate")
#pragma clang deprecated(NK_JOINTS, "ancien nom, remplacé par NK_VertexAttr_Joints")
#pragma clang deprecated(NK_LAYERED, "ancien nom, remplacé par NK_MaterialType_Layered")
#pragma clang deprecated(NK_LAYERED_V1, "ancien nom, remplacé par NK_MaterialType_Layered_V1")
#pragma clang deprecated(NK_LAYER_MASK_CONSTANT, "ancien nom, remplacé par NK_LayerMaskSource_Constant")
#pragma clang deprecated(NK_LAYER_MASK_LAYER_ALPHA, "ancien nom, remplacé par NK_LayerMaskSource_Layer_Alpha")
#pragma clang deprecated(NK_LAYER_MASK_TEX_A, "ancien nom, remplacé par NK_LayerMaskSource_Tex_A")
#pragma clang deprecated(NK_LAYER_MASK_TEX_B, "ancien nom, remplacé par NK_LayerMaskSource_Tex_B")
#pragma clang deprecated(NK_LAYER_MASK_TEX_G, "ancien nom, remplacé par NK_LayerMaskSource_Tex_G")
#pragma clang deprecated(NK_LAYER_MASK_TEX_R, "ancien nom, remplacé par NK_LayerMaskSource_Tex_R")
#pragma clang deprecated(NK_LAYER_MASK_UV_X, "ancien nom, remplacé par NK_LayerMaskSource_UV_X")
#pragma clang deprecated(NK_LAYER_MASK_UV_Y, "ancien nom, remplacé par NK_LayerMaskSource_UV_Y")
#pragma clang deprecated(NK_LAYER_MASK_VCOLOR_A, "ancien nom, remplacé par NK_LayerMaskSource_Vcolor_A")
#pragma clang deprecated(NK_LAYER_MASK_VCOLOR_B, "ancien nom, remplacé par NK_LayerMaskSource_Vcolor_B")
#pragma clang deprecated(NK_LAYER_MASK_VCOLOR_G, "ancien nom, remplacé par NK_LayerMaskSource_Vcolor_G")
#pragma clang deprecated(NK_LAYER_MASK_VCOLOR_R, "ancien nom, remplacé par NK_LayerMaskSource_Vcolor_R")
#pragma clang deprecated(NK_LIGHTING, "ancien nom, remplacé par NK_PassType_Lighting")
#pragma clang deprecated(NK_LOADING, "ancien nom, remplacé par NK_StreamState_Loading")
#pragma clang deprecated(NK_LOW, "ancien nom, remplacé par NK_RenderQuality_Low")
#pragma clang deprecated(NK_LOWER, "ancien nom, remplacé par NK_SculptBrushMode_Lower")
#pragma clang deprecated(NK_MASK, "ancien nom, remplacé par NK_SculptBrushMode_Mask")
#pragma clang deprecated(NK_MATIERE_METAL, "ancien nom, remplacé par NK_ProcMaterial_Metal")
#pragma clang deprecated(NK_MATIERE_PEAU, "ancien nom, remplacé par NK_ProcMaterial_Skin")
#pragma clang deprecated(NK_MATIERE_PLASTIQUE, "ancien nom, remplacé par NK_ProcMaterial_Plastic")
#pragma clang deprecated(NK_MATIERE_TISSU, "ancien nom, remplacé par NK_ProcMaterial_Fabric")
#pragma clang deprecated(NK_MAT_GROUPES_MAX, "ancien nom, remplacé par NK_MAT_GROUPS_MAX")
#pragma clang deprecated(NK_MAT_GROUPE_PRISES_MAX, "ancien nom, remplacé par NK_MAT_GROUP_SOCKETS_MAX")
#pragma clang deprecated(NK_MAT_NOM_MAX, "ancien nom, remplacé par NK_MAT_NAME_MAX")
#pragma clang deprecated(NK_MEDIUM, "ancien nom, remplacé par NK_RenderQuality_Medium")
#pragma clang deprecated(NK_MOBILE, "ancien nom, remplacé par NK_RenderQuality_Mobile")
#pragma clang deprecated(NK_MPROP_CANAL_UV, "ancien nom, remplacé par NK_MPROP_UV_CHANNEL")
#pragma clang deprecated(NK_MPROP_SORTIE_ETAGE, "ancien nom, remplacé par NK_MPROP_OUTPUT_STAGE")
#pragma clang deprecated(NK_MPROP_SORTIE_NOM, "ancien nom, remplacé par NK_MPROP_OUTPUT_NAME")
#pragma clang deprecated(NK_MatPointsErreur_Absente, "ancien nom, remplacé par NK_MatPointsError_Missing")
#pragma clang deprecated(NK_MatPointsErreur_Mal_Formee, "ancien nom, remplacé par NK_MatPointsError_Malformed")
#pragma clang deprecated(NK_MatPointsErreur_Non_Triee, "ancien nom, remplacé par NK_MatPointsError_Unsorted")
#pragma clang deprecated(NK_MatPointsErreur_OK, "ancien nom, remplacé par NK_MatPointsError_OK")
#pragma clang deprecated(NK_MatPointsErreur_Pas_Assez, "ancien nom, remplacé par NK_MatPointsError_Not_Enough")
#pragma clang deprecated(NK_MatPointsErreur_Positions_Egales, "ancien nom, remplacé par NK_MatPointsError_Equal_Positions")
#pragma clang deprecated(NK_MatPointsErreur_Trop_D_Elements, "ancien nom, remplacé par NK_MatPointsError_Too_Many_Elements")
#pragma clang deprecated(NK_MatPointsErreur_Vide, "ancien nom, remplacé par NK_MatPointsError_Empty")
#pragma clang deprecated(NK_MatRegistreErreur_Deja_Enregistre, "ancien nom, remplacé par NK_MatRegistryError_Already_Registered")
#pragma clang deprecated(NK_MatRegistreErreur_Deja_Statique, "ancien nom, remplacé par NK_MatRegistryError_Already_Static")
#pragma clang deprecated(NK_MatRegistreErreur_Nom_Trop_Long, "ancien nom, remplacé par NK_MatRegistryError_Name_Too_Long")
#pragma clang deprecated(NK_MatRegistreErreur_Nom_Vide, "ancien nom, remplacé par NK_MatRegistryError_Name_Empty")
#pragma clang deprecated(NK_MatRegistreErreur_OK, "ancien nom, remplacé par NK_MatRegistryError_OK")
#pragma clang deprecated(NK_MatRegistreErreur_Plein, "ancien nom, remplacé par NK_MatRegistryError_Full")
#pragma clang deprecated(NK_MatRegistreErreur_Sans_Prise, "ancien nom, remplacé par NK_MatRegistryError_No_Socket")
#pragma clang deprecated(NK_MatRegistreErreur_Trop_De_Prises, "ancien nom, remplacé par NK_MatRegistryError_Too_Many_Sockets")
#pragma clang deprecated(NK_MatiereClasse_Beton, "ancien nom, remplacé par NK_MaterialClass_Concrete")
#pragma clang deprecated(NK_MatiereClasse_Bois, "ancien nom, remplacé par NK_MaterialClass_Wood")
#pragma clang deprecated(NK_MatiereClasse_Carrelage, "ancien nom, remplacé par NK_MaterialClass_Tiles")
#pragma clang deprecated(NK_MatiereClasse_Ceramique, "ancien nom, remplacé par NK_MaterialClass_Ceramic")
#pragma clang deprecated(NK_MatiereClasse_Classes, "ancien nom, remplacé par NK_MaterialClass_Count")
#pragma clang deprecated(NK_MatiereClasse_Cuir, "ancien nom, remplacé par NK_MaterialClass_Leather")
#pragma clang deprecated(NK_MatiereClasse_Emissif, "ancien nom, remplacé par NK_MaterialClass_Emissive")
#pragma clang deprecated(NK_MatiereClasse_Enduit, "ancien nom, remplacé par NK_MaterialClass_Plaster")
#pragma clang deprecated(NK_MatiereClasse_Feuillage, "ancien nom, remplacé par NK_MaterialClass_Foliage")
#pragma clang deprecated(NK_MatiereClasse_Herbe, "ancien nom, remplacé par NK_MaterialClass_Grass")
#pragma clang deprecated(NK_MatiereClasse_Metal, "ancien nom, remplacé par NK_MaterialClass_Metal")
#pragma clang deprecated(NK_MatiereClasse_Peinture, "ancien nom, remplacé par NK_MaterialClass_Paint")
#pragma clang deprecated(NK_MatiereClasse_Pierre, "ancien nom, remplacé par NK_MaterialClass_Stone")
#pragma clang deprecated(NK_MatiereClasse_Placage, "ancien nom, remplacé par NK_MaterialClass_Veneer")
#pragma clang deprecated(NK_MatiereClasse_Tissu, "ancien nom, remplacé par NK_MaterialClass_Fabric")
#pragma clang deprecated(NK_MatiereClasse_Velours, "ancien nom, remplacé par NK_MaterialClass_Velvet")
#pragma clang deprecated(NK_MatiereClasse_Verre, "ancien nom, remplacé par NK_MaterialClass_Glass")
#pragma clang deprecated(NK_Matiere_Metal, "ancien nom, remplacé par NK_ProcMaterial_Metal")
#pragma clang deprecated(NK_Matiere_Peau, "ancien nom, remplacé par NK_ProcMaterial_Skin")
#pragma clang deprecated(NK_Matiere_Plastique, "ancien nom, remplacé par NK_ProcMaterial_Plastic")
#pragma clang deprecated(NK_Matiere_Tissu, "ancien nom, remplacé par NK_ProcMaterial_Fabric")
#pragma clang deprecated(NK_MeshEditOp_Nettoyer_Isoles, "ancien nom, remplacé par NK_MeshEditOp_Clean_Isolated")
#pragma clang deprecated(NK_Mode_Ecrire, "ancien nom, remplacé par NK_Mode_Write")
#pragma clang deprecated(NK_Mode_Empreinte, "ancien nom, remplacé par NK_Mode_Fingerprint")
#pragma clang deprecated(NK_Mode_Lire, "ancien nom, remplacé par NK_Mode_Read")
#pragma clang deprecated(NK_Moment_Nombre, "ancien nom, remplacé par NK_Moment_Count")
#pragma clang deprecated(NK_NOT_READY, "ancien nom, remplacé par NK_RResult_Not_Ready")
#pragma clang deprecated(NK_NRD_REBLUR, "ancien nom, remplacé par NK_NRDMode_Reblur")
#pragma clang deprecated(NK_NRD_RELAX, "ancien nom, remplacé par NK_NRDMode_Relax")
#pragma clang deprecated(NK_NRD_SIGMA, "ancien nom, remplacé par NK_NRDMode_Sigma")
#pragma clang deprecated(NK_OVERLAY, "ancien nom, remplacé par NK_RenderQueue_Overlay")
#pragma clang deprecated(NK_OperateurTons_Aces, "ancien nom, remplacé par NK_ToneOperator_Aces")
#pragma clang deprecated(NK_OperateurTons_Aucune, "ancien nom, remplacé par NK_ToneOperator_None")
#pragma clang deprecated(NK_OperateurTons_Neutre, "ancien nom, remplacé par NK_ToneOperator_Neutral")
#pragma clang deprecated(NK_OperateurTons_Reinhard, "ancien nom, remplacé par NK_ToneOperator_Reinhard")
#pragma clang deprecated(NK_PARAMETRE_HORS_DOMAINE, "ancien nom, remplacé par NK_SandStatus_Parameter_Out_Of_Range")
#pragma clang deprecated(NK_PARTIAL, "ancien nom, remplacé par NK_RResult_Partial")
#pragma clang deprecated(NK_PBR_METALLIC, "ancien nom, remplacé par NK_MaterialType_PBR_Metallic")
#pragma clang deprecated(NK_PBR_O_ALBEDO, "ancien nom, remplacé par NK_PBROverrideBit_Albedo")
#pragma clang deprecated(NK_PBR_O_ANISOTROPY, "ancien nom, remplacé par NK_PBROverrideBit_Anisotropy")
#pragma clang deprecated(NK_PBR_O_AO, "ancien nom, remplacé par NK_PBROverrideBit_AO")
#pragma clang deprecated(NK_PBR_O_CLEARCOAT, "ancien nom, remplacé par NK_PBROverrideBit_Clearcoat")
#pragma clang deprecated(NK_PBR_O_EMISSIVE, "ancien nom, remplacé par NK_PBROverrideBit_Emissive")
#pragma clang deprecated(NK_PBR_O_METALLIC, "ancien nom, remplacé par NK_PBROverrideBit_Metallic")
#pragma clang deprecated(NK_PBR_O_NORMAL_STR, "ancien nom, remplacé par NK_PBROverrideBit_Normal_Str")
#pragma clang deprecated(NK_PBR_O_REFL_FLOOR, "ancien nom, remplacé par NK_PBROverrideBit_Refl_Floor")
#pragma clang deprecated(NK_PBR_O_ROUGHNESS, "ancien nom, remplacé par NK_PBROverrideBit_Roughness")
#pragma clang deprecated(NK_PBR_O_SHEEN, "ancien nom, remplacé par NK_PBROverrideBit_Sheen")
#pragma clang deprecated(NK_PBR_O_SUBSURFACE, "ancien nom, remplacé par NK_PBROverrideBit_Subsurface")
#pragma clang deprecated(NK_PBR_SPECULAR, "ancien nom, remplacé par NK_MaterialType_PBR_Specular")
#pragma clang deprecated(NK_PENDING, "ancien nom, remplacé par NK_StreamState_Pending")
#pragma clang deprecated(NK_PINCH, "ancien nom, remplacé par NK_SculptBrushMode_Pinch")
#pragma clang deprecated(NK_PIXEL_ART, "ancien nom, remplacé par NK_MaterialType_Pixel_Art")
#pragma clang deprecated(NK_PLANAR, "ancien nom, remplacé par NK_IKConstraintType_Planar")
#pragma clang deprecated(NK_POSITION, "ancien nom, remplacé par NK_VertexAttr_Position")
#pragma clang deprecated(NK_POST_PROCESS, "ancien nom, remplacé par NK_PassType_Post_Process")
#pragma clang deprecated(NK_PREMULT, "ancien nom, remplacé par NK_BlendMode_Premult")
#pragma clang deprecated(NK_R32Cause_Aucune, "ancien nom, remplacé par NK_R32Cause_None")
#pragma clang deprecated(NK_R32Cause_Cible_Vide, "ancien nom, remplacé par NK_R32Cause_Target_Empty")
#pragma clang deprecated(NK_R32Cause_Designation_Inconnue, "ancien nom, remplacé par NK_R32Cause_Unknown_Designation")
#pragma clang deprecated(NK_R32Cause_Groupe_Inconnu, "ancien nom, remplacé par NK_R32Cause_Unknown_Group")
#pragma clang deprecated(NK_R32Cause_Reference_Changee_Hors_Version, "ancien nom, remplacé par NK_R32Cause_Reference_Changed_Outside_Version")
#pragma clang deprecated(NK_R32Genre_Adresse, "ancien nom, remplacé par NK_R32Kind_Address")
#pragma clang deprecated(NK_R32Genre_Critere, "ancien nom, remplacé par NK_R32Kind_Criterion")
#pragma clang deprecated(NK_R32Genre_Groupe, "ancien nom, remplacé par NK_R32Kind_Group")
#pragma clang deprecated(NK_R32Genre_Partie, "ancien nom, remplacé par NK_R32Kind_Part")
#pragma clang deprecated(NK_R32Lieu_Bout_Debut, "ancien nom, remplacé par NK_R32Place_Start_End")
#pragma clang deprecated(NK_R32Lieu_Bout_Fin, "ancien nom, remplacé par NK_R32Place_Far_End")
#pragma clang deprecated(NK_R32Lieu_Tube, "ancien nom, remplacé par NK_R32Place_Tube")
#pragma clang deprecated(NK_R32LigneeType_Coupe, "ancien nom, remplacé par NK_R32LineageType_Cut")
#pragma clang deprecated(NK_R32LigneeType_Fusion, "ancien nom, remplacé par NK_R32LineageType_Merge")
#pragma clang deprecated(NK_R32LigneeType_Renomme, "ancien nom, remplacé par NK_R32LineageType_Renamed")
#pragma clang deprecated(NK_R32LigneeType_Reoriente, "ancien nom, remplacé par NK_R32LineageType_Reoriented")
#pragma clang deprecated(NK_R32LigneeType_Supprime, "ancien nom, remplacé par NK_R32LineageType_Removed")
#pragma clang deprecated(NK_R32Statut_A_Confirmer, "ancien nom, remplacé par NK_R32Status_To_Confirm")
#pragma clang deprecated(NK_R32Statut_Appliquee, "ancien nom, remplacé par NK_R32Status_Applied")
#pragma clang deprecated(NK_R32Statut_Orpheline, "ancien nom, remplacé par NK_R32Status_Orphan")
#pragma clang deprecated(NK_R32Statut_Reportee, "ancien nom, remplacé par NK_R32Status_Postponed")
#pragma clang deprecated(NK_R32Verbe_Deplacer, "ancien nom, remplacé par NK_R32Verb_Move")
#pragma clang deprecated(NK_R32Verbe_Echelle, "ancien nom, remplacé par NK_R32Verb_Scale")
#pragma clang deprecated(NK_R32Verbe_Extruder, "ancien nom, remplacé par NK_R32Verb_Extrude")
#pragma clang deprecated(NK_R32Verbe_Inserer, "ancien nom, remplacé par NK_R32Verb_Insert")
#pragma clang deprecated(NK_R32Verbe_Supprimer, "ancien nom, remplacé par NK_R32Verb_Delete")
#pragma clang deprecated(NK_R32_ARC_ECHANTILLONS, "ancien nom, remplacé par NK_R32_ARC_SAMPLES")
#pragma clang deprecated(NK_R32_CIBLE_MAX, "ancien nom, remplacé par NK_R32_TARGET_MAX")
#pragma clang deprecated(NK_R32_EPS_ADRESSE, "ancien nom, remplacé par NK_R32_EPS_ADDRESS")
#pragma clang deprecated(NK_R32_NOM_MAX, "ancien nom, remplacé par NK_R32_NAME_MAX")
#pragma clang deprecated(NK_RAISE, "ancien nom, remplacé par NK_SculptBrushMode_Raise")
#pragma clang deprecated(NK_REFL_FLOOR, "ancien nom, remplacé par NK_MaterialType_Refl_Floor")
#pragma clang deprecated(NK_RESIDENT, "ancien nom, remplacé par NK_StreamState_Resident")
#pragma clang deprecated(NK_RrLecture_Absente, "ancien nom, remplacé par NK_RrRead_Missing")
#pragma clang deprecated(NK_RrLecture_Autre_Scene, "ancien nom, remplacé par NK_RrRead_Other_Scene")
#pragma clang deprecated(NK_RrLecture_Etrangere, "ancien nom, remplacé par NK_RrRead_Foreign")
#pragma clang deprecated(NK_RrLecture_Lue, "ancien nom, remplacé par NK_RrRead_Done")
#pragma clang deprecated(NK_RrLecture_Sans_Reflets, "ancien nom, remplacé par NK_RrRead_No_Reflections")
#pragma clang deprecated(NK_RrLecture_Tronquee, "ancien nom, remplacé par NK_RrRead_Truncated")
#pragma clang deprecated(NK_RrNiveauImage_Complet, "ancien nom, remplacé par NK_RrImageLevel_Full")
#pragma clang deprecated(NK_RrNiveauImage_Moyen, "ancien nom, remplacé par NK_RrImageLevel_Medium")
#pragma clang deprecated(NK_RrNiveauImage_Telephone, "ancien nom, remplacé par NK_RrImageLevel_Phone")
#pragma clang deprecated(NK_RrOrigine_Cuite, "ancien nom, remplacé par NK_RrOrigin_Baked")
#pragma clang deprecated(NK_RrOrigine_Refusee, "ancien nom, remplacé par NK_RrOrigin_Refused")
#pragma clang deprecated(NK_RrOrigine_Relue, "ancien nom, remplacé par NK_RrOrigin_Reread")
#pragma clang deprecated(NK_RrOrigine_Relue_Ancien, "ancien nom, remplacé par NK_RrOrigin_Reread_Old")
#pragma clang deprecated(NK_RrOrigine_Rien, "ancien nom, remplacé par NK_RrOrigin_Nothing")
#pragma clang deprecated(NK_RrPartImage_Ambiance, "ancien nom, remplacé par NK_RrImagePart_Ambiance")
#pragma clang deprecated(NK_RrPartImage_Ciel, "ancien nom, remplacé par NK_RrImagePart_Sky")
#pragma clang deprecated(NK_RrPartImage_Expo_Locale, "ancien nom, remplacé par NK_RrImagePart_Local_Exposure")
#pragma clang deprecated(NK_RrPartImage_Fond, "ancien nom, remplacé par NK_RrImagePart_Background")
#pragma clang deprecated(NK_RrPartImage_Matieres, "ancien nom, remplacé par NK_RrImagePart_Materials")
#pragma clang deprecated(NK_RrPartImage_Ombres, "ancien nom, remplacé par NK_RrImagePart_Shadows")
#pragma clang deprecated(NK_RrPartImage_Post, "ancien nom, remplacé par NK_RrImagePart_Post")
#pragma clang deprecated(NK_RrPartImage_Tout, "ancien nom, remplacé par NK_RrImagePart_All")
#pragma clang deprecated(NK_SCENE_JETON_MAX, "ancien nom, remplacé par NK_SCENE_TOKEN_MAX")
#pragma clang deprecated(NK_SCENE_RAYON_DEFAUT, "ancien nom, remplacé par NK_SCENE_DEFAULT_RADIUS")
#pragma clang deprecated(NK_SCENE_REFUS, "ancien nom, remplacé par NK_SCENE_REFUSAL")
#pragma clang deprecated(NK_SCULPT_OP_COUNT, "ancien nom, remplacé par NK_SculptOp_Count")
#pragma clang deprecated(NK_SCULPT_OP_MASK, "ancien nom, remplacé par NK_SculptOp_Mask")
#pragma clang deprecated(NK_SCULPT_OP_NORMAL, "ancien nom, remplacé par NK_SculptOp_Normal")
#pragma clang deprecated(NK_SCULPT_OP_SMOOTH, "ancien nom, remplacé par NK_SculptOp_Smooth")
#pragma clang deprecated(NK_SELECT_SEUIL, "ancien nom, remplacé par NK_SELECT_THRESHOLD")
#pragma clang deprecated(NK_SET_FRAME, "ancien nom, remplacé par NK_DescSetIndex_Frame")
#pragma clang deprecated(NK_SET_MATERIAL, "ancien nom, remplacé par NK_DescSetIndex_Material")
#pragma clang deprecated(NK_SET_OBJECT, "ancien nom, remplacé par NK_DescSetIndex_Object")
#pragma clang deprecated(NK_SET_POSTPROCESS, "ancien nom, remplacé par NK_DescSetIndex_Postprocess")
#pragma clang deprecated(NK_SHADOW, "ancien nom, remplacé par NK_PassType_Shadow")
#pragma clang deprecated(NK_SHARP, "ancien nom, remplacé par NK_SculptFalloff_Sharp")
#pragma clang deprecated(NK_SKETCH, "ancien nom, remplacé par NK_MaterialType_Sketch")
#pragma clang deprecated(NK_SKIN, "ancien nom, remplacé par NK_MaterialType_Skin")
#pragma clang deprecated(NK_SKY_ALIEN, "ancien nom, remplacé par NK_SkyModel_Alien")
#pragma clang deprecated(NK_SKY_ATMOSPHERE, "ancien nom, remplacé par NK_SkyModel_Atmosphere")
#pragma clang deprecated(NK_SKY_GRADIENT, "ancien nom, remplacé par NK_SkyModel_Gradient")
#pragma clang deprecated(NK_SKY_HOSEK, "ancien nom, remplacé par NK_SkyModel_Hosek")
#pragma clang deprecated(NK_SKY_PHYSICAL, "ancien nom, remplacé par NK_SkyModel_Physical")
#pragma clang deprecated(NK_SKY_PRAGUE, "ancien nom, remplacé par NK_SkyModel_Prague")
#pragma clang deprecated(NK_SPLINE, "ancien nom, remplacé par NK_IKMethod_Spline")
#pragma clang deprecated(NK_SPOT, "ancien nom, remplacé par NK_LightType_Spot")
#pragma clang deprecated(NK_SPRITE_2D, "ancien nom, remplacé par NK_MaterialType_Sprite_2D")
#pragma clang deprecated(NK_SS_2D_ESSENTIALS, "ancien nom, remplacé par NK_SubsystemFlags_2D_Essentials")
#pragma clang deprecated(NK_SS_3D_BASE, "ancien nom, remplacé par NK_SubsystemFlags_3D_Base")
#pragma clang deprecated(NK_SS_ALL, "ancien nom, remplacé par NK_SubsystemFlags_All")
#pragma clang deprecated(NK_SS_ANIMATION, "ancien nom, remplacé par NK_SubsystemFlags_Animation")
#pragma clang deprecated(NK_SS_DEBUG, "ancien nom, remplacé par NK_SubsystemFlags_Debug")
#pragma clang deprecated(NK_SS_GPU_CULLING, "ancien nom, remplacé par NK_SubsystemFlags_GPU_Culling")
#pragma clang deprecated(NK_SS_NONE, "ancien nom, remplacé par NK_SubsystemFlags_None")
#pragma clang deprecated(NK_SS_OFFSCREEN, "ancien nom, remplacé par NK_SubsystemFlags_Offscreen")
#pragma clang deprecated(NK_SS_OVERLAY, "ancien nom, remplacé par NK_SubsystemFlags_Overlay")
#pragma clang deprecated(NK_SS_POST_PROCESS, "ancien nom, remplacé par NK_SubsystemFlags_Post_Process")
#pragma clang deprecated(NK_SS_RAYTRACING, "ancien nom, remplacé par NK_SubsystemFlags_Raytracing")
#pragma clang deprecated(NK_SS_RENDER2D, "ancien nom, remplacé par NK_SubsystemFlags_Render_2D")
#pragma clang deprecated(NK_SS_RENDER3D, "ancien nom, remplacé par NK_SubsystemFlags_Render_3D")
#pragma clang deprecated(NK_SS_SHADOW, "ancien nom, remplacé par NK_SubsystemFlags_Shadow")
#pragma clang deprecated(NK_SS_SIMULATION, "ancien nom, remplacé par NK_SubsystemFlags_Simulation")
#pragma clang deprecated(NK_SS_TEXT, "ancien nom, remplacé par NK_SubsystemFlags_Text")
#pragma clang deprecated(NK_SS_UI, "ancien nom, remplacé par NK_SubsystemFlags_UI")
#pragma clang deprecated(NK_SS_VFX, "ancien nom, remplacé par NK_SubsystemFlags_VFX")
#pragma clang deprecated(NK_STYLE_CARTOON, "ancien nom, remplacé par NK_RenderStyle_Cartoon")
#pragma clang deprecated(NK_STYLE_REALISTE, "ancien nom, remplacé par NK_RenderStyle_Realiste")
#pragma clang deprecated(NK_STYLE_RENDU_DESSINE, "ancien nom, remplacé par NK_RenderLook_Drawn")
#pragma clang deprecated(NK_STYLE_RENDU_PERSONNALISE, "ancien nom, remplacé par NK_RenderLook_Custom")
#pragma clang deprecated(NK_STYLE_RENDU_REALISTE, "ancien nom, remplacé par NK_RenderLook_Realistic")
#pragma clang deprecated(NK_STYLE_RIHEN, "ancien nom, remplacé par NK_RenderStyle_Rihen")
#pragma clang deprecated(NK_SableStatut_Champ_Invalide, "ancien nom, remplacé par NK_SandStatus_Invalid_Field")
#pragma clang deprecated(NK_SableStatut_Dimensions_Incompatibles, "ancien nom, remplacé par NK_SandStatus_Incompatible_Dimensions")
#pragma clang deprecated(NK_SableStatut_OK, "ancien nom, remplacé par NK_SandStatus_OK")
#pragma clang deprecated(NK_SableStatut_Parametre_Hors_Domaine, "ancien nom, remplacé par NK_SandStatus_Parameter_Out_Of_Range")
#pragma clang deprecated(NK_SceneSection_Entete, "ancien nom, remplacé par NK_SceneSection_Header")
#pragma clang deprecated(NK_SceneSection_Forme, "ancien nom, remplacé par NK_SceneSection_Shape")
#pragma clang deprecated(NK_Step_Bake, "ancien nom, remplacé par NK_Stage_Bake")
#pragma clang deprecated(NK_StyleRendu_Dessine, "ancien nom, remplacé par NK_RenderLook_Drawn")
#pragma clang deprecated(NK_StyleRendu_Personnalise, "ancien nom, remplacé par NK_RenderLook_Custom")
#pragma clang deprecated(NK_StyleRendu_Realiste, "ancien nom, remplacé par NK_RenderLook_Realistic")
#pragma clang deprecated(NK_TANGENT, "ancien nom, remplacé par NK_VertexAttr_Tangent")
#pragma clang deprecated(NK_TERRAIN, "ancien nom, remplacé par NK_MaterialType_Terrain")
#pragma clang deprecated(NK_TERRAIN_HERBE, "ancien nom, remplacé par NK_TerrainLayer_Grass")
#pragma clang deprecated(NK_TERRAIN_NEIGE, "ancien nom, remplacé par NK_TerrainLayer_Snow")
#pragma clang deprecated(NK_TERRAIN_ROCHE, "ancien nom, remplacé par NK_TerrainLayer_Rock")
#pragma clang deprecated(NK_TERRAIN_TERRE, "ancien nom, remplacé par NK_TerrainLayer_Dirt")
#pragma clang deprecated(NK_TEXCOORD0, "ancien nom, remplacé par NK_VertexAttr_Texcoord_0")
#pragma clang deprecated(NK_TEXCOORD1, "ancien nom, remplacé par NK_VertexAttr_Texcoord_1")
#pragma clang deprecated(NK_TILED_DEFERRED, "ancien nom, remplacé par NK_PipelineMode_Tiled_Deferred")
#pragma clang deprecated(NK_TOON, "ancien nom, remplacé par NK_MaterialType_Toon")
#pragma clang deprecated(NK_TOON_INK, "ancien nom, remplacé par NK_MaterialType_Toon_Ink")
#pragma clang deprecated(NK_TOON_O_ALBEDO, "ancien nom, remplacé par NK_ToonOverrideBit_Albedo")
#pragma clang deprecated(NK_TOON_O_BANDS, "ancien nom, remplacé par NK_ToonOverrideBit_Bands")
#pragma clang deprecated(NK_TOON_O_DESSIN, "ancien nom, remplacé par NK_ToonOverrideBit_Dessin")
#pragma clang deprecated(NK_TOON_O_INDIRECT, "ancien nom, remplacé par NK_ToonOverrideBit_Indirect")
#pragma clang deprecated(NK_TOON_O_MATCAP, "ancien nom, remplacé par NK_ToonOverrideBit_Matcap")
#pragma clang deprecated(NK_TOON_O_OUTLINE, "ancien nom, remplacé par NK_ToonOverrideBit_Outline")
#pragma clang deprecated(NK_TOON_O_RIM, "ancien nom, remplacé par NK_ToonOverrideBit_Rim")
#pragma clang deprecated(NK_TOON_O_SHADOW_COLOR, "ancien nom, remplacé par NK_ToonOverrideBit_Shadow_Color")
#pragma clang deprecated(NK_TOON_O_SHADOW_SMOOTH, "ancien nom, remplacé par NK_ToonOverrideBit_Shadow_Smooth")
#pragma clang deprecated(NK_TOON_O_SHADOW_TH, "ancien nom, remplacé par NK_ToonOverrideBit_Shadow_Th")
#pragma clang deprecated(NK_TOON_O_SPEC, "ancien nom, remplacé par NK_ToonOverrideBit_Spec")
#pragma clang deprecated(NK_TWIST, "ancien nom, remplacé par NK_IKConstraintType_Twist")
#pragma clang deprecated(NK_TWO_BONE, "ancien nom, remplacé par NK_IKMethod_Two_Bone")
#pragma clang deprecated(NK_TerrainCouche_Herbe, "ancien nom, remplacé par NK_TerrainLayer_Grass")
#pragma clang deprecated(NK_TerrainCouche_Neige, "ancien nom, remplacé par NK_TerrainLayer_Snow")
#pragma clang deprecated(NK_TerrainCouche_Roche, "ancien nom, remplacé par NK_TerrainLayer_Rock")
#pragma clang deprecated(NK_TerrainCouche_Terre, "ancien nom, remplacé par NK_TerrainLayer_Dirt")
#pragma clang deprecated(NK_TerrainStatut_Canal_Absent, "ancien nom, remplacé par NK_TerrainStatus_Missing_Channel")
#pragma clang deprecated(NK_TerrainStatut_Format_Inconnu, "ancien nom, remplacé par NK_TerrainStatus_Unknown_Format")
#pragma clang deprecated(NK_TerrainStatut_Image_Invalide, "ancien nom, remplacé par NK_TerrainStatus_Invalid_Image")
#pragma clang deprecated(NK_TerrainStatut_Image_Trop_Petite, "ancien nom, remplacé par NK_TerrainStatus_Image_Too_Small")
#pragma clang deprecated(NK_TerrainStatut_OK, "ancien nom, remplacé par NK_TerrainStatus_OK")
#pragma clang deprecated(NK_U16x4, "ancien nom, remplacé par NK_VertexFmt_U16_X4")
#pragma clang deprecated(NK_U8x4_NORM, "ancien nom, remplacé par NK_VertexFmt_U8_X4_Norm")
#pragma clang deprecated(NK_UI_OVERLAY, "ancien nom, remplacé par NK_PassType_UI_Overlay")
#pragma clang deprecated(NK_ULTRA, "ancien nom, remplacé par NK_RenderQuality_Ultra")
#pragma clang deprecated(NK_UNLOADED, "ancien nom, remplacé par NK_StreamState_Unloaded")
#pragma clang deprecated(NK_UPBGE_EEVEE, "ancien nom, remplacé par NK_MaterialType_Upbge_Eevee")
#pragma clang deprecated(NK_UVRefus_Arete_Non_Manifold, "ancien nom, remplacé par NK_UVRefusal_Non_Manifold_Edge")
#pragma clang deprecated(NK_UVRefus_Aucun, "ancien nom, remplacé par NK_UVRefusal_None")
#pragma clang deprecated(NK_UVRefus_Coins_Soudes, "ancien nom, remplacé par NK_UVRefusal_Welded_Corners")
#pragma clang deprecated(NK_UVRefus_Ilot_Non_Disque, "ancien nom, remplacé par NK_UVRefusal_Island_Not_Disk")
#pragma clang deprecated(NK_UVRefus_Maillage_Vide, "ancien nom, remplacé par NK_UVRefusal_Empty_Mesh")
#pragma clang deprecated(NK_UVRefus_Solveur_Non_Converge, "ancien nom, remplacé par NK_UVRefusal_Solver_Not_Converged")
#pragma clang deprecated(NK_VERS_CIBLE, "ancien nom, remplacé par NK_BlitTarget_Target")
#pragma clang deprecated(NK_VERS_ECRAN, "ancien nom, remplacé par NK_BlitTarget_Screen")
#pragma clang deprecated(NK_VISIBLE, "ancien nom, remplacé par NK_CullResult_Visible")
#pragma clang deprecated(NK_VOLUME, "ancien nom, remplacé par NK_MaterialType_Volume")
#pragma clang deprecated(NK_VOXEL_FORME_BOITE, "ancien nom, remplacé par NK_VoxelShape_Box")
#pragma clang deprecated(NK_VOXEL_FORME_ELLIPSOIDE, "ancien nom, remplacé par NK_VoxelShape_Ellipsoid")
#pragma clang deprecated(NK_VoxelForme_Boite, "ancien nom, remplacé par NK_VoxelShape_Box")
#pragma clang deprecated(NK_VoxelForme_Ellipsoide, "ancien nom, remplacé par NK_VoxelShape_Ellipsoid")
#pragma clang deprecated(NK_WATERCOLOR, "ancien nom, remplacé par NK_MaterialType_Watercolor")
#pragma clang deprecated(NK_WEIGHTS, "ancien nom, remplacé par NK_VertexAttr_Weights")
#pragma clang deprecated(NK_WIREFRAME_MAT, "ancien nom, remplacé par NK_MaterialType_Wireframe_Mat")
#endif

#endif // __NKENTSEU_NKCORE_NKLEGACYNAMESNKRENDERERVALUES_H__
