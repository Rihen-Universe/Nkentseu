---
titre: Migrating NKRenderer: former and new names
resume: The former names of NKRenderer and their English names, taken from the renaming tables.
ordre: 91
versions: dev
cles: migration renaming former names new names english enumerations headers nkrenderer
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

The whole guide and the method: [Moving to the English names](@/guides/migration-noms-anglais).

## The names

| Former name | New name | Kind |
|---|---|---|
| `renderer::pontoidn` | `renderer::oidnbridge` | namespace |
| `renderer::NkRefletsEcran` | `renderer::NkScreenReflections` | class |
| `renderer::NkRendHandle` | `renderer::NkRenderHandle` | class |
| `renderer::NkRrLumiereVive` | `renderer::NkRrLiveLight` | class |
| `renderer::NkVoxelRayons` | `renderer::NkVoxelRadii` | class |
| `renderer::matgraph::detail::NkMatEtageSortie` | `renderer::matgraph::detail::NkMatOutputStage` | struct |
| `renderer::matgraph::detail::NkMatNoeudIndisponible` | `renderer::matgraph::detail::NkMatUnavailableNode` | struct |
| `renderer::matgraph::detail::NkMatValeurCPU` | `renderer::matgraph::detail::NkMatCPUValue` | struct |
| `renderer::matgraph::NkMatCanal` | `renderer::matgraph::NkMatChannel` | struct |
| `renderer::matgraph::NkMatSortieMateriau` | `renderer::matgraph::NkMatMaterialOutput` | struct |
| `renderer::NkAdCritere` | `renderer::NkAdCriterion` | struct |
| `renderer::NkArgileReglages` | `renderer::NkClaySettings` | struct |
| `renderer::NkClBanc` | `renderer::NkClBench` | struct |
| `renderer::NkClMaillage` | `renderer::NkClMesh` | struct |
| `renderer::NkClReglages` | `renderer::NkClSettings` | struct |
| `renderer::NkCourbePoint` | `renderer::NkCurvePoint` | struct |
| `renderer::NkCourbeTons` | `renderer::NkToneCurve` | struct |
| `renderer::NkCreatureCriteres` | `renderer::NkCreatureCriteria` | struct |
| `renderer::NkCreatureMesure` | `renderer::NkCreatureMetrics` | struct |
| `renderer::NkCreatureVolumesRapport` | `renderer::NkCreatureVolumesReport` | struct |
| `renderer::NkDenoiseBilan` | `renderer::NkDenoiseSummary` | struct |
| `renderer::NkEnvironmentSystem::NkIBLDiffere` | `renderer::NkEnvironmentSystem::NkIBLDeferred` | struct |
| `renderer::NkEtalonnage` | `renderer::NkColorGrading` | struct |
| `renderer::NkEtalonnagePixel` | `renderer::NkColorGradingPixel` | struct |
| `renderer::NkFamilleParams` | `renderer::NkFamilyParams` | struct |
| `renderer::NkFamillePiece` | `renderer::NkFamilyPart` | struct |
| `renderer::NkFilmRendu` | `renderer::NkRenderFilm` | struct |
| `renderer::NkFinition` | `renderer::NkFinish` | struct |
| `renderer::NkHosekCiel` | `renderer::NkHosekSky` | struct |
| `renderer::NkIsolesRapport` | `renderer::NkIsolatedReport` | struct |
| `renderer::NkLissageAretesParams` | `renderer::NkEdgeSmoothingParams` | struct |
| `renderer::NkLissageRapport` | `renderer::NkSmoothingReport` | struct |
| `renderer::NkMatiereParams` | `renderer::NkProcMaterialParams` | struct |
| `renderer::NkMLSRapport` | `renderer::NkMLSReport` | struct |
| `renderer::NkPhotoJeu` | `renderer::NkPhotoSet` | struct |
| `renderer::NkR32AdresseFace` | `renderer::NkR32FaceAddress` | struct |
| `renderer::NkR32AdresseSommet` | `renderer::NkR32VertexAddress` | struct |
| `renderer::NkR32Etat` | `renderer::NkR32State` | struct |
| `renderer::NkR32Groupe` | `renderer::NkR32Group` | struct |
| `renderer::NkR32Lignee` | `renderer::NkR32Lineage` | struct |
| `renderer::NkR32Origine` | `renderer::NkR32Origin` | struct |
| `renderer::NkR32Os` | `renderer::NkR32Bone` | struct |
| `renderer::NkR32Peau` | `renderer::NkR32Skin` | struct |
| `renderer::NkR32Pile` | `renderer::NkR32Stack` | struct |
| `renderer::NkR32Repere` | `renderer::NkR32Frame` | struct |
| `renderer::NkR32Resultat` | `renderer::NkR32Result` | struct |
| `renderer::NkRefletsEcran::BlocPasse` | `renderer::NkScreenReflections::PassBlock` | struct |
| `renderer::NkRrAmbiantTempsReel` | `renderer::NkRrRealtimeAmbient` | struct |
| `renderer::NkRrBilanChargement` | `renderer::NkRrLoadSummary` | struct |
| `renderer::NkRrBilanCuisson` | `renderer::NkRrBakeSummary` | struct |
| `renderer::NkRrBilanImage` | `renderer::NkRrImageSummary` | struct |
| `renderer::NkRrBilanPlacement` | `renderer::NkRrPlacementSummary` | struct |
| `renderer::NkRrChoixSondes` | `renderer::NkRrProbeChoice` | struct |
| `renderer::NkRrEffetAmbiance` | `renderer::NkRrAmbianceEffect` | struct |
| `renderer::NkRrEmpreinte` | `renderer::NkRrFingerprint` | struct |
| `renderer::NkRrGrille` | `renderer::NkRrGrid` | struct |
| `renderer::NkRrLumierePrecalculee` | `renderer::NkRrBakedLight` | struct |
| `renderer::NkRrLumiereVive::Bilan` | `renderer::NkRrLiveLight::Summary` | struct |
| `renderer::NkRrLumiereVive::Etat` | `renderer::NkRrLiveLight::State` | struct |
| `renderer::NkRrMatiere` | `renderer::NkRrMaterial` | struct |
| `renderer::NkRrMorceau` | `renderer::NkRrPiece` | struct |
| `renderer::NkRrNuitTempsReel` | `renderer::NkRrRealtimeNight` | struct |
| `renderer::NkRrPrecalculApplique` | `renderer::NkRrPrecomputeApplied` | struct |
| `renderer::NkRrReglagesImage` | `renderer::NkRrImageSettings` | struct |
| `renderer::NkRrReglagesImage::Brume` | `renderer::NkRrImageSettings::FogSettings` | struct |
| `renderer::NkRrReglagesImage::Ombres` | `renderer::NkRrImageSettings::ShadowSettings` | struct |
| `renderer::NkRrReglagesPrecalcul` | `renderer::NkRrPrecomputeSettings` | struct |
| `renderer::NkRrScenePreparee` | `renderer::NkRrPreparedScene` | struct |
| `renderer::NkRrSoleilTempsReel` | `renderer::NkRrRealtimeSun` | struct |
| `renderer::NkRrSondesDemande` | `renderer::NkRrProbesRequest` | struct |
| `renderer::NkRrSondesGPU` | `renderer::NkRrGpuProbes` | struct |
| `renderer::NkRrVue` | `renderer::NkRrView` | struct |
| `renderer::NkRrVueProgressive` | `renderer::NkRrProgressiveView` | struct |
| `renderer::NkScAttribue` | `renderer::NkScAssigned` | struct |
| `renderer::NkScAttribution::Interne` | `renderer::NkScAttribution::Internal` | struct |
| `renderer::NkScLampePiece` | `renderer::NkScRoomLamp` | struct |
| `renderer::NkSdGrille` | `renderer::NkSdGrid` | struct |
| `renderer::NkSdReglages` | `renderer::NkSdSettings` | struct |
| `renderer::NkSrReglages` | `renderer::NkSrSettings` | struct |
| `renderer::NkTcPaquet` | `renderer::NkTcPacket` | struct |
| `renderer::NkTcReglages` | `renderer::NkTcSettings` | struct |
| `renderer::NkTerrainPoids` | `renderer::NkTerrainWeights` | struct |
| `renderer::NkTerrainSable` | `renderer::NkTerrainSand` | struct |
| `renderer::NkTerrainSableParams` | `renderer::NkTerrainSandParams` | struct |
| `renderer::NkUVAutoBilan` | `renderer::NkUVAutoSummary` | struct |
| `renderer::NkVoxelRayons::Touche` | `renderer::NkVoxelRadii::Hit` | struct |
| `renderer::NkVxBilan` | `renderer::NkVxSummary` | struct |
| `renderer::NkVxCiel` | `renderer::NkVxSky` | struct |
| `renderer::NkVxReglages` | `renderer::NkVxSettings` | struct |
| `renderer::matgraph::NkMatPointsErreur` | `renderer::matgraph::NkMatPointsError` | enum |
| `renderer::matgraph::NkMatRegistreErreur` | `renderer::matgraph::NkMatRegistryError` | enum |
| `renderer::NkCreaturePoids` | `renderer::NkCreatureWeights` | enum |
| `renderer::NkFamilleLiaison` | `renderer::NkJointFamily` | enum |
| `renderer::NkMatiere` | `renderer::NkProcMaterial` | enum |
| `renderer::NkMatiereClasse` | `renderer::NkMaterialClass` | enum |
| `renderer::NkOperateurTons` | `renderer::NkToneOperator` | enum |
| `renderer::NkPostProcessStack::NkBlitCible` | `renderer::NkPostProcessStack::NkBlitTarget` | enum |
| `renderer::NkR32Lieu` | `renderer::NkR32Place` | enum |
| `renderer::NkR32LigneeType` | `renderer::NkR32LineageType` | enum |
| `renderer::NkR32Statut` | `renderer::NkR32Status` | enum |
| `renderer::NkR32Verbe` | `renderer::NkR32Verb` | enum |
| `renderer::NkRrLecture` | `renderer::NkRrRead` | enum |
| `renderer::NkRrLumiereVive::Cout` | `renderer::NkRrLiveLight::Cost` | enum |
| `renderer::NkRrLumiereVive::Etape` | `renderer::NkRrLiveLight::Stage` | enum |
| `renderer::NkRrNiveauImage` | `renderer::NkRrImageLevel` | enum |
| `renderer::NkRrOrigine` | `renderer::NkRrOrigin` | enum |
| `renderer::NkRrPartImage` | `renderer::NkRrImagePart` | enum |
| `renderer::NkSableStatut` | `renderer::NkSandStatus` | enum |
| `renderer::NkStyleRendu` | `renderer::NkRenderLook` | enum |
| `renderer::NkTerrainCouche` | `renderer::NkTerrainLayer` | enum |
| `renderer::NkTerrainStatut` | `renderer::NkTerrainStatus` | enum |
| `renderer::NkUVRefus` | `renderer::NkUVRefusal` | enum |
| `renderer::NkVoxelForme` | `renderer::NkVoxelShape` | enum |
| `renderer::matgraph::NkMatGraphError::Cycle` | `renderer::matgraph::NkMatGraphError::NK_MatGraphError_Cycle` | enum value |
| `renderer::matgraph::NkMatGraphError::MultipleOutput` | `renderer::matgraph::NkMatGraphError::NK_MatGraphError_Multiple_Output` | enum value |
| `renderer::matgraph::NkMatGraphError::NoOutput` | `renderer::matgraph::NkMatGraphError::NK_MatGraphError_No_Output` | enum value |
| `renderer::matgraph::NkMatGraphError::Ok` | `renderer::matgraph::NkMatGraphError::NK_MatGraphError_OK` | enum value |
| `renderer::matgraph::NkMatGraphError::OutputUnlinked` | `renderer::matgraph::NkMatGraphError::NK_MatGraphError_Output_Unlinked` | enum value |
| `renderer::matgraph::NkMatGraphError::UnknownNodeType` | `renderer::matgraph::NkMatGraphError::NK_MatGraphError_Unknown_Node_Type` | enum value |
| `renderer::matgraph::NkMatPointsErreur::Absente` | `renderer::matgraph::NkMatPointsError::NK_MatPointsError_Missing` | enum value |
| `renderer::matgraph::NkMatPointsErreur::MalFormee` | `renderer::matgraph::NkMatPointsError::NK_MatPointsError_Malformed` | enum value |
| `renderer::matgraph::NkMatPointsErreur::NonTriee` | `renderer::matgraph::NkMatPointsError::NK_MatPointsError_Unsorted` | enum value |
| `renderer::matgraph::NkMatPointsErreur::Ok` | `renderer::matgraph::NkMatPointsError::NK_MatPointsError_OK` | enum value |
| `renderer::matgraph::NkMatPointsErreur::PasAssez` | `renderer::matgraph::NkMatPointsError::NK_MatPointsError_Not_Enough` | enum value |
| `renderer::matgraph::NkMatPointsErreur::PositionsEgales` | `renderer::matgraph::NkMatPointsError::NK_MatPointsError_Equal_Positions` | enum value |
| `renderer::matgraph::NkMatPointsErreur::TropDElements` | `renderer::matgraph::NkMatPointsError::NK_MatPointsError_Too_Many_Elements` | enum value |
| `renderer::matgraph::NkMatPointsErreur::Vide` | `renderer::matgraph::NkMatPointsError::NK_MatPointsError_Empty` | enum value |
| `renderer::matgraph::NkMatRegistreErreur::DejaEnregistre` | `renderer::matgraph::NkMatRegistryError::NK_MatRegistryError_Already_Registered` | enum value |
| `renderer::matgraph::NkMatRegistreErreur::DejaStatique` | `renderer::matgraph::NkMatRegistryError::NK_MatRegistryError_Already_Static` | enum value |
| `renderer::matgraph::NkMatRegistreErreur::NomTropLong` | `renderer::matgraph::NkMatRegistryError::NK_MatRegistryError_Name_Too_Long` | enum value |
| `renderer::matgraph::NkMatRegistreErreur::NomVide` | `renderer::matgraph::NkMatRegistryError::NK_MatRegistryError_Name_Empty` | enum value |
| `renderer::matgraph::NkMatRegistreErreur::Ok` | `renderer::matgraph::NkMatRegistryError::NK_MatRegistryError_OK` | enum value |
| `renderer::matgraph::NkMatRegistreErreur::Plein` | `renderer::matgraph::NkMatRegistryError::NK_MatRegistryError_Full` | enum value |
| `renderer::matgraph::NkMatRegistreErreur::SansPrise` | `renderer::matgraph::NkMatRegistryError::NK_MatRegistryError_No_Socket` | enum value |
| `renderer::matgraph::NkMatRegistreErreur::TropDePrises` | `renderer::matgraph::NkMatRegistryError::NK_MatRegistryError_Too_Many_Sockets` | enum value |
| `renderer::NkAIChannel::NK_AI_ALBEDO` | `renderer::NkAIChannel::NK_AIChannel_Albedo` | enum value |
| `renderer::NkAIChannel::NK_AI_COLOR` | `renderer::NkAIChannel::NK_AIChannel_Color` | enum value |
| `renderer::NkAIChannel::NK_AI_CUSTOM` | `renderer::NkAIChannel::NK_AIChannel_Custom` | enum value |
| `renderer::NkAIChannel::NK_AI_DEPTH` | `renderer::NkAIChannel::NK_AIChannel_Depth` | enum value |
| `renderer::NkAIChannel::NK_AI_INSTANCE_ID` | `renderer::NkAIChannel::NK_AIChannel_Instance_ID` | enum value |
| `renderer::NkAIChannel::NK_AI_MOTION` | `renderer::NkAIChannel::NK_AIChannel_Motion` | enum value |
| `renderer::NkAIChannel::NK_AI_NONE` | `renderer::NkAIChannel::NK_AIChannel_None` | enum value |
| `renderer::NkAIChannel::NK_AI_NORMAL` | `renderer::NkAIChannel::NK_AIChannel_Normal` | enum value |
| `renderer::NkAIDataFormat::NK_AI_FP16` | `renderer::NkAIDataFormat::NK_AIDataFormat_FP16` | enum value |
| `renderer::NkAIDataFormat::NK_AI_FP32` | `renderer::NkAIDataFormat::NK_AIDataFormat_FP32` | enum value |
| `renderer::NkAIDataFormat::NK_AI_UINT8` | `renderer::NkAIDataFormat::NK_AIDataFormat_Uint8` | enum value |
| `renderer::NkBlendMode::NK_ADDITIVE` | `renderer::NkBlendMode::NK_BlendMode_Additive` | enum value |
| `renderer::NkBlendMode::NK_ALPHA` | `renderer::NkBlendMode::NK_BlendMode_Alpha` | enum value |
| `renderer::NkBlendMode::NK_MULTIPLY` | `renderer::NkBlendMode::NK_BlendMode_Multiply` | enum value |
| `renderer::NkBlendMode::NK_OPAQUE` | `renderer::NkBlendMode::NK_BlendMode_Opaque` | enum value |
| `renderer::NkBlendMode::NK_PREMULT` | `renderer::NkBlendMode::NK_BlendMode_Premult` | enum value |
| `renderer::NkBlendMode::NK_SCREEN` | `renderer::NkBlendMode::NK_BlendMode_Screen` | enum value |
| `renderer::NkBrushParse::NK_BRUSH_ERR_BAD_NUMBER` | `renderer::NkBrushParse::NK_BrushParse_Err_Bad_Number` | enum value |
| `renderer::NkBrushParse::NK_BRUSH_ERR_MAGIC` | `renderer::NkBrushParse::NK_BrushParse_Err_Magic` | enum value |
| `renderer::NkBrushParse::NK_BRUSH_ERR_NO_NAME` | `renderer::NkBrushParse::NK_BrushParse_Err_No_Name` | enum value |
| `renderer::NkBrushParse::NK_BRUSH_ERR_OUT_OF_RANGE` | `renderer::NkBrushParse::NK_BrushParse_Err_Out_Of_Range` | enum value |
| `renderer::NkBrushParse::NK_BRUSH_ERR_UNKNOWN_FALLOFF` | `renderer::NkBrushParse::NK_BrushParse_Err_Unknown_Falloff` | enum value |
| `renderer::NkBrushParse::NK_BRUSH_ERR_UNKNOWN_OP` | `renderer::NkBrushParse::NK_BrushParse_Err_Unknown_Op` | enum value |
| `renderer::NkBrushParse::NK_BRUSH_ERR_VERSION` | `renderer::NkBrushParse::NK_BrushParse_Err_Version` | enum value |
| `renderer::NkBrushParse::NK_BRUSH_OK` | `renderer::NkBrushParse::NK_BrushParse_OK` | enum value |
| `renderer::NkCreaturePoids::Nk_CreaturePoids_Construction` | `renderer::NkCreatureWeights::NK_CreatureWeights_Construction` | enum value |
| `renderer::NkCreaturePoids::Nk_CreaturePoids_Rigide` | `renderer::NkCreatureWeights::NK_CreatureWeights_Rigid` | enum value |
| `renderer::NkCreatureSkinning::Nk_CreatureSkinning_Lineaire` | `renderer::NkCreatureSkinning::NK_CreatureSkinning_Lineaire` | enum value |
| `renderer::NkCreatureSkinning::Nk_CreatureSkinning_QuaternionsDuaux` | `renderer::NkCreatureSkinning::NK_CreatureSkinning_Quaternions_Duaux` | enum value |
| `renderer::NkCullMode::NK_BACK` | `renderer::NkCullMode::NK_CullMode_Back` | enum value |
| `renderer::NkCullMode::NK_FRONT` | `renderer::NkCullMode::NK_CullMode_Front` | enum value |
| `renderer::NkCullMode::NK_NONE` | `renderer::NkCullMode::NK_CullMode_None` | enum value |
| `renderer::NkCullResult::NK_CULLED_BACKFACE` | `renderer::NkCullResult::NK_CullResult_Culled_Backface` | enum value |
| `renderer::NkCullResult::NK_CULLED_DISTANCE` | `renderer::NkCullResult::NK_CullResult_Culled_Distance` | enum value |
| `renderer::NkCullResult::NK_CULLED_FRUSTUM` | `renderer::NkCullResult::NK_CullResult_Culled_Frustum` | enum value |
| `renderer::NkCullResult::NK_CULLED_OCCLUSION` | `renderer::NkCullResult::NK_CullResult_Culled_Occlusion` | enum value |
| `renderer::NkCullResult::NK_VISIBLE` | `renderer::NkCullResult::NK_CullResult_Visible` | enum value |
| `renderer::NkDenoiserBackend::NK_DENOISE_AUTO` | `renderer::NkDenoiserBackend::NK_DenoiserBackend_Auto` | enum value |
| `renderer::NkDenoiserBackend::NK_DENOISE_NRD` | `renderer::NkDenoiserBackend::NK_DenoiserBackend_NRD` | enum value |
| `renderer::NkDenoiserBackend::NK_DENOISE_OIDN` | `renderer::NkDenoiserBackend::NK_DenoiserBackend_OIDN` | enum value |
| `renderer::NkDenoiserBackend::NK_DENOISE_SPATIAL` | `renderer::NkDenoiserBackend::NK_DenoiserBackend_Spatial` | enum value |
| `renderer::NkDenoiserBackend::NK_DENOISE_TAA` | `renderer::NkDenoiserBackend::NK_DenoiserBackend_TAA` | enum value |
| `renderer::NkDescSetIndex::NK_SET_FRAME` | `renderer::NkDescSetIndex::NK_DescSetIndex_Frame` | enum value |
| `renderer::NkDescSetIndex::NK_SET_MATERIAL` | `renderer::NkDescSetIndex::NK_DescSetIndex_Material` | enum value |
| `renderer::NkDescSetIndex::NK_SET_OBJECT` | `renderer::NkDescSetIndex::NK_DescSetIndex_Object` | enum value |
| `renderer::NkDescSetIndex::NK_SET_POSTPROCESS` | `renderer::NkDescSetIndex::NK_DescSetIndex_Postprocess` | enum value |
| `renderer::NkDrawableCategory::NK_DRAWABLE_2D` | `renderer::NkDrawableCategory::NK_DrawableCategory_2D` | enum value |
| `renderer::NkDrawableCategory::NK_DRAWABLE_DEBUG` | `renderer::NkDrawableCategory::NK_DrawableCategory_Debug` | enum value |
| `renderer::NkDrawableCategory::NK_DRAWABLE_OPAQUE` | `renderer::NkDrawableCategory::NK_DrawableCategory_Opaque` | enum value |
| `renderer::NkDrawableCategory::NK_DRAWABLE_TRANSPARENT` | `renderer::NkDrawableCategory::NK_DrawableCategory_Transparent` | enum value |
| `renderer::NkDrawableCategory::NK_DRAWABLE_VFX` | `renderer::NkDrawableCategory::NK_DrawableCategory_VFX` | enum value |
| `renderer::NkEditMesh::DeleteMode::Edges` | `renderer::NkEditMesh::DeleteMode::NK_DeleteMode_Edges` | enum value |
| `renderer::NkEditMesh::DeleteMode::Faces` | `renderer::NkEditMesh::DeleteMode::NK_DeleteMode_Faces` | enum value |
| `renderer::NkEditMesh::DeleteMode::Verts` | `renderer::NkEditMesh::DeleteMode::NK_DeleteMode_Verts` | enum value |
| `renderer::NkEmitterShape::BOX` | `renderer::NkEmitterShape::NK_EmitterShape_Box` | enum value |
| `renderer::NkEmitterShape::CONE` | `renderer::NkEmitterShape::NK_EmitterShape_Cone` | enum value |
| `renderer::NkEmitterShape::DISK` | `renderer::NkEmitterShape::NK_EmitterShape_Disk` | enum value |
| `renderer::NkEmitterShape::EDGE` | `renderer::NkEmitterShape::NK_EmitterShape_Edge` | enum value |
| `renderer::NkEmitterShape::POINT` | `renderer::NkEmitterShape::NK_EmitterShape_Point` | enum value |
| `renderer::NkEmitterShape::SPHERE` | `renderer::NkEmitterShape::NK_EmitterShape_Sphere` | enum value |
| `renderer::NkEmotion::NK_EMOTION_ANGER` | `renderer::NkEmotion::NK_Emotion_Anger` | enum value |
| `renderer::NkEmotion::NK_EMOTION_COUNT` | `renderer::NkEmotion::NK_Emotion_Count` | enum value |
| `renderer::NkEmotion::NK_EMOTION_DISGUST` | `renderer::NkEmotion::NK_Emotion_Disgust` | enum value |
| `renderer::NkEmotion::NK_EMOTION_FEAR` | `renderer::NkEmotion::NK_Emotion_Fear` | enum value |
| `renderer::NkEmotion::NK_EMOTION_JOY` | `renderer::NkEmotion::NK_Emotion_Joy` | enum value |
| `renderer::NkEmotion::NK_EMOTION_NEUTRAL` | `renderer::NkEmotion::NK_Emotion_Neutral` | enum value |
| `renderer::NkEmotion::NK_EMOTION_SADNESS` | `renderer::NkEmotion::NK_Emotion_Sadness` | enum value |
| `renderer::NkEmotion::NK_EMOTION_SURPRISE` | `renderer::NkEmotion::NK_Emotion_Surprise` | enum value |
| `renderer::NkEnvSource::NK_ENV_HDR_FILE` | `renderer::NkEnvSource::NK_EnvSource_HDR_File` | enum value |
| `renderer::NkEnvSource::NK_ENV_NONE` | `renderer::NkEnvSource::NK_EnvSource_None` | enum value |
| `renderer::NkEnvSource::NK_ENV_PROCEDURAL` | `renderer::NkEnvSource::NK_EnvSource_Procedural` | enum value |
| `renderer::NkExtrudeParams::Direction::AlongNormals` | `renderer::NkExtrudeParams::Direction::NK_Direction_Along_Normals` | enum value |
| `renderer::NkExtrudeParams::Direction::Region` | `renderer::NkExtrudeParams::Direction::NK_Direction_Region` | enum value |
| `renderer::NkExtrudeParams::Direction::ToCursor` | `renderer::NkExtrudeParams::Direction::NK_Direction_To_Cursor` | enum value |
| `renderer::NkFamilleLiaison::Charniere` | `renderer::NkJointFamily::NK_JointFamily_Hinge` | enum value |
| `renderer::NkFamilleLiaison::Fixe` | `renderer::NkJointFamily::NK_JointFamily_Fixed` | enum value |
| `renderer::NkFamilleLiaison::Glissiere` | `renderer::NkJointFamily::NK_JointFamily_Slider` | enum value |
| `renderer::NkFillMode::NK_SOLID` | `renderer::NkFillMode::NK_FillMode_Solid` | enum value |
| `renderer::NkFillMode::NK_WIREFRAME` | `renderer::NkFillMode::NK_FillMode_Wireframe` | enum value |
| `renderer::NkFluidFluxLimiter::Aucun` | `renderer::NkFluidFluxLimiter::NK_FluidFluxLimiter_None` | enum value |
| `renderer::NkFluidFluxLimiter::MinMod` | `renderer::NkFluidFluxLimiter::NK_FluidFluxLimiter_Min_Mod` | enum value |
| `renderer::NkFluidFluxLimiter::Ordre1` | `renderer::NkFluidFluxLimiter::NK_FluidFluxLimiter_Order_1` | enum value |
| `renderer::NkFluidFluxLimiter::Superbee` | `renderer::NkFluidFluxLimiter::NK_FluidFluxLimiter_Superbee` | enum value |
| `renderer::NkFluidFluxLimiter::VanLeer` | `renderer::NkFluidFluxLimiter::NK_FluidFluxLimiter_Van_Leer` | enum value |
| `renderer::NkForceFieldType::CURL` | `renderer::NkForceFieldType::NK_ForceFieldType_Curl` | enum value |
| `renderer::NkForceFieldType::NONE` | `renderer::NkForceFieldType::NK_ForceFieldType_None` | enum value |
| `renderer::NkForceFieldType::TURBULENCE` | `renderer::NkForceFieldType::NK_ForceFieldType_Turbulence` | enum value |
| `renderer::NkForceFieldType::UNIFORM` | `renderer::NkForceFieldType::NK_ForceFieldType_Uniform` | enum value |
| `renderer::NkForceFieldType::VORTEX` | `renderer::NkForceFieldType::NK_ForceFieldType_Vortex` | enum value |
| `renderer::NkFrameBinding::NK_BIND_BRDF_LUT` | `renderer::NkFrameBinding::NK_FrameBinding_BRDF_LUT` | enum value |
| `renderer::NkFrameBinding::NK_BIND_CAMERA_UBO` | `renderer::NkFrameBinding::NK_FrameBinding_Camera_UBO` | enum value |
| `renderer::NkFrameBinding::NK_BIND_CLUSTERS_SSBO` | `renderer::NkFrameBinding::NK_FrameBinding_Clusters_SSBO` | enum value |
| `renderer::NkFrameBinding::NK_BIND_IBL_IRRADIANCE` | `renderer::NkFrameBinding::NK_FrameBinding_IBL_Irradiance` | enum value |
| `renderer::NkFrameBinding::NK_BIND_IBL_SPECULAR` | `renderer::NkFrameBinding::NK_FrameBinding_IBL_Specular` | enum value |
| `renderer::NkFrameBinding::NK_BIND_LIGHTS_SSBO` | `renderer::NkFrameBinding::NK_FrameBinding_Lights_SSBO` | enum value |
| `renderer::NkFrameBinding::NK_BIND_LIGHTS_UBO` | `renderer::NkFrameBinding::NK_FrameBinding_Lights_UBO` | enum value |
| `renderer::NkFrameBinding::NK_BIND_SHADOW_ATLAS` | `renderer::NkFrameBinding::NK_FrameBinding_Shadow_Atlas` | enum value |
| `renderer::NkGLTFInterp::CUBICSPLINE` | `renderer::NkGLTFInterp::NK_GLTFInterp_Cubicspline` | enum value |
| `renderer::NkGLTFInterp::LINEAR` | `renderer::NkGLTFInterp::NK_GLTFInterp_Linear` | enum value |
| `renderer::NkGLTFInterp::STEP` | `renderer::NkGLTFInterp::NK_GLTFInterp_Step` | enum value |
| `renderer::NkGLTFPath::ROTATION` | `renderer::NkGLTFPath::NK_GLTFPath_Rotation` | enum value |
| `renderer::NkGLTFPath::SCALE` | `renderer::NkGLTFPath::NK_GLTFPath_Scale` | enum value |
| `renderer::NkGLTFPath::TRANSLATION` | `renderer::NkGLTFPath::NK_GLTFPath_Translation` | enum value |
| `renderer::NkGLTFPath::WEIGHTS` | `renderer::NkGLTFPath::NK_GLTFPath_Weights` | enum value |
| `renderer::NkIKConstraintType::NK_BALL_SOCKET` | `renderer::NkIKConstraintType::NK_IKConstraintType_Ball_Socket` | enum value |
| `renderer::NkIKConstraintType::NK_FREE` | `renderer::NkIKConstraintType::NK_IKConstraintType_Free` | enum value |
| `renderer::NkIKConstraintType::NK_HINGE` | `renderer::NkIKConstraintType::NK_IKConstraintType_Hinge` | enum value |
| `renderer::NkIKConstraintType::NK_PLANAR` | `renderer::NkIKConstraintType::NK_IKConstraintType_Planar` | enum value |
| `renderer::NkIKConstraintType::NK_TWIST` | `renderer::NkIKConstraintType::NK_IKConstraintType_Twist` | enum value |
| `renderer::NkIKMethod::NK_CCD` | `renderer::NkIKMethod::NK_IKMethod_CCD` | enum value |
| `renderer::NkIKMethod::NK_FABRIK` | `renderer::NkIKMethod::NK_IKMethod_Fabrik` | enum value |
| `renderer::NkIKMethod::NK_FBIK` | `renderer::NkIKMethod::NK_IKMethod_FBIK` | enum value |
| `renderer::NkIKMethod::NK_SPLINE` | `renderer::NkIKMethod::NK_IKMethod_Spline` | enum value |
| `renderer::NkIKMethod::NK_TWO_BONE` | `renderer::NkIKMethod::NK_IKMethod_Two_Bone` | enum value |
| `renderer::NkLayerMaskSource::NK_LAYER_MASK_CONSTANT` | `renderer::NkLayerMaskSource::NK_LayerMaskSource_Constant` | enum value |
| `renderer::NkLayerMaskSource::NK_LAYER_MASK_LAYER_ALPHA` | `renderer::NkLayerMaskSource::NK_LayerMaskSource_Layer_Alpha` | enum value |
| `renderer::NkLayerMaskSource::NK_LAYER_MASK_TEX_A` | `renderer::NkLayerMaskSource::NK_LayerMaskSource_Tex_A` | enum value |
| `renderer::NkLayerMaskSource::NK_LAYER_MASK_TEX_B` | `renderer::NkLayerMaskSource::NK_LayerMaskSource_Tex_B` | enum value |
| `renderer::NkLayerMaskSource::NK_LAYER_MASK_TEX_G` | `renderer::NkLayerMaskSource::NK_LayerMaskSource_Tex_G` | enum value |
| `renderer::NkLayerMaskSource::NK_LAYER_MASK_TEX_R` | `renderer::NkLayerMaskSource::NK_LayerMaskSource_Tex_R` | enum value |
| `renderer::NkLayerMaskSource::NK_LAYER_MASK_UV_X` | `renderer::NkLayerMaskSource::NK_LayerMaskSource_UV_X` | enum value |
| `renderer::NkLayerMaskSource::NK_LAYER_MASK_UV_Y` | `renderer::NkLayerMaskSource::NK_LayerMaskSource_UV_Y` | enum value |
| `renderer::NkLayerMaskSource::NK_LAYER_MASK_VCOLOR_A` | `renderer::NkLayerMaskSource::NK_LayerMaskSource_Vcolor_A` | enum value |
| `renderer::NkLayerMaskSource::NK_LAYER_MASK_VCOLOR_B` | `renderer::NkLayerMaskSource::NK_LayerMaskSource_Vcolor_B` | enum value |
| `renderer::NkLayerMaskSource::NK_LAYER_MASK_VCOLOR_G` | `renderer::NkLayerMaskSource::NK_LayerMaskSource_Vcolor_G` | enum value |
| `renderer::NkLayerMaskSource::NK_LAYER_MASK_VCOLOR_R` | `renderer::NkLayerMaskSource::NK_LayerMaskSource_Vcolor_R` | enum value |
| `renderer::NkLightGizmo::Style::BlenderWire` | `renderer::NkLightGizmo::Style::NK_Style_Blender_Wire` | enum value |
| `renderer::NkLightGizmo::Style::Solid3D` | `renderer::NkLightGizmo::Style::NK_Style_Solid_3D` | enum value |
| `renderer::NkLightGizmo::Style::UnrealBillboard` | `renderer::NkLightGizmo::Style::NK_Style_Unreal_Billboard` | enum value |
| `renderer::NkLightScaleMeaning::Dimensions` | `renderer::NkLightScaleMeaning::NK_LightScaleMeaning_Dimensions` | enum value |
| `renderer::NkLightScaleMeaning::None` | `renderer::NkLightScaleMeaning::NK_LightScaleMeaning_None` | enum value |
| `renderer::NkLightScaleMeaning::Range` | `renderer::NkLightScaleMeaning::NK_LightScaleMeaning_Range` | enum value |
| `renderer::NkLightType::NK_AREA` | `renderer::NkLightType::NK_LightType_Area` | enum value |
| `renderer::NkLightType::NK_DIRECTIONAL` | `renderer::NkLightType::NK_LightType_Directional` | enum value |
| `renderer::NkLightType::NK_POINT` | `renderer::NkLightType::NK_LightType_Point` | enum value |
| `renderer::NkLightType::NK_SPOT` | `renderer::NkLightType::NK_LightType_Spot` | enum value |
| `renderer::NkMaterialBinding::NK_BIND_PBR_PARAMS` | `renderer::NkMaterialBinding::NK_MaterialBinding_PBR_Params` | enum value |
| `renderer::NkMaterialBinding::NK_BIND_TEX_ALBEDO` | `renderer::NkMaterialBinding::NK_MaterialBinding_Tex_Albedo` | enum value |
| `renderer::NkMaterialBinding::NK_BIND_TEX_AO` | `renderer::NkMaterialBinding::NK_MaterialBinding_Tex_AO` | enum value |
| `renderer::NkMaterialBinding::NK_BIND_TEX_EMISSIVE` | `renderer::NkMaterialBinding::NK_MaterialBinding_Tex_Emissive` | enum value |
| `renderer::NkMaterialBinding::NK_BIND_TEX_NORMAL` | `renderer::NkMaterialBinding::NK_MaterialBinding_Tex_Normal` | enum value |
| `renderer::NkMaterialBinding::NK_BIND_TEX_ORM` | `renderer::NkMaterialBinding::NK_MaterialBinding_Tex_Orm` | enum value |
| `renderer::NkMaterialInstance::Param::Kind::B` | `renderer::NkMaterialInstance::Param::Kind::NK_Param_B` | enum value |
| `renderer::NkMaterialInstance::Param::Kind::F` | `renderer::NkMaterialInstance::Param::Kind::NK_Param_F` | enum value |
| `renderer::NkMaterialInstance::Param::Kind::I` | `renderer::NkMaterialInstance::Param::Kind::NK_Param_I` | enum value |
| `renderer::NkMaterialInstance::Param::Kind::TEX` | `renderer::NkMaterialInstance::Param::Kind::NK_Param_Tex` | enum value |
| `renderer::NkMaterialInstance::Param::Kind::V2` | `renderer::NkMaterialInstance::Param::Kind::NK_Param_V2` | enum value |
| `renderer::NkMaterialInstance::Param::Kind::V3` | `renderer::NkMaterialInstance::Param::Kind::NK_Param_V3` | enum value |
| `renderer::NkMaterialInstance::Param::Kind::V4` | `renderer::NkMaterialInstance::Param::Kind::NK_Param_V4` | enum value |
| `renderer::NkMaterialType::NK_ANIME` | `renderer::NkMaterialType::NK_MaterialType_Anime` | enum value |
| `renderer::NkMaterialType::NK_ARCHIVIZ` | `renderer::NkMaterialType::NK_MaterialType_Archiviz` | enum value |
| `renderer::NkMaterialType::NK_CAR_PAINT` | `renderer::NkMaterialType::NK_MaterialType_Car_Paint` | enum value |
| `renderer::NkMaterialType::NK_CLOTH` | `renderer::NkMaterialType::NK_MaterialType_Cloth` | enum value |
| `renderer::NkMaterialType::NK_CUSTOM` | `renderer::NkMaterialType::NK_MaterialType_Custom` | enum value |
| `renderer::NkMaterialType::NK_DEBUG_AO` | `renderer::NkMaterialType::NK_MaterialType_Debug_AO` | enum value |
| `renderer::NkMaterialType::NK_DEBUG_DEPTH` | `renderer::NkMaterialType::NK_MaterialType_Debug_Depth` | enum value |
| `renderer::NkMaterialType::NK_DEBUG_NORMALS` | `renderer::NkMaterialType::NK_MaterialType_Debug_Normals` | enum value |
| `renderer::NkMaterialType::NK_DEBUG_UV` | `renderer::NkMaterialType::NK_MaterialType_Debug_UV` | enum value |
| `renderer::NkMaterialType::NK_EMISSIVE` | `renderer::NkMaterialType::NK_MaterialType_Emissive` | enum value |
| `renderer::NkMaterialType::NK_FLAT` | `renderer::NkMaterialType::NK_MaterialType_Flat` | enum value |
| `renderer::NkMaterialType::NK_FOLIAGE` | `renderer::NkMaterialType::NK_MaterialType_Foliage` | enum value |
| `renderer::NkMaterialType::NK_GLASS` | `renderer::NkMaterialType::NK_MaterialType_Glass` | enum value |
| `renderer::NkMaterialType::NK_GLOW_2D` | `renderer::NkMaterialType::NK_MaterialType_Glow_2D` | enum value |
| `renderer::NkMaterialType::NK_HAIR` | `renderer::NkMaterialType::NK_MaterialType_Hair` | enum value |
| `renderer::NkMaterialType::NK_LAYERED` | `renderer::NkMaterialType::NK_MaterialType_Layered` | enum value |
| `renderer::NkMaterialType::NK_LAYERED_V1` | `renderer::NkMaterialType::NK_MaterialType_Layered_V1` | enum value |
| `renderer::NkMaterialType::NK_PBR_METALLIC` | `renderer::NkMaterialType::NK_MaterialType_PBR_Metallic` | enum value |
| `renderer::NkMaterialType::NK_PBR_SPECULAR` | `renderer::NkMaterialType::NK_MaterialType_PBR_Specular` | enum value |
| `renderer::NkMaterialType::NK_PIXEL_ART` | `renderer::NkMaterialType::NK_MaterialType_Pixel_Art` | enum value |
| `renderer::NkMaterialType::NK_REFL_FLOOR` | `renderer::NkMaterialType::NK_MaterialType_Refl_Floor` | enum value |
| `renderer::NkMaterialType::NK_SKETCH` | `renderer::NkMaterialType::NK_MaterialType_Sketch` | enum value |
| `renderer::NkMaterialType::NK_SKIN` | `renderer::NkMaterialType::NK_MaterialType_Skin` | enum value |
| `renderer::NkMaterialType::NK_SPRITE_2D` | `renderer::NkMaterialType::NK_MaterialType_Sprite_2D` | enum value |
| `renderer::NkMaterialType::NK_TERRAIN` | `renderer::NkMaterialType::NK_MaterialType_Terrain` | enum value |
| `renderer::NkMaterialType::NK_TOON` | `renderer::NkMaterialType::NK_MaterialType_Toon` | enum value |
| `renderer::NkMaterialType::NK_TOON_INK` | `renderer::NkMaterialType::NK_MaterialType_Toon_Ink` | enum value |
| `renderer::NkMaterialType::NK_UNLIT` | `renderer::NkMaterialType::NK_MaterialType_Unlit` | enum value |
| `renderer::NkMaterialType::NK_UPBGE_EEVEE` | `renderer::NkMaterialType::NK_MaterialType_Upbge_Eevee` | enum value |
| `renderer::NkMaterialType::NK_VOLUME` | `renderer::NkMaterialType::NK_MaterialType_Volume` | enum value |
| `renderer::NkMaterialType::NK_WATER` | `renderer::NkMaterialType::NK_MaterialType_Water` | enum value |
| `renderer::NkMaterialType::NK_WATERCOLOR` | `renderer::NkMaterialType::NK_MaterialType_Watercolor` | enum value |
| `renderer::NkMaterialType::NK_WIREFRAME_MAT` | `renderer::NkMaterialType::NK_MaterialType_Wireframe_Mat` | enum value |
| `renderer::NkMatiere::NK_MATIERE_METAL` | `renderer::NkProcMaterial::NK_ProcMaterial_Metal` | enum value |
| `renderer::NkMatiere::NK_MATIERE_PEAU` | `renderer::NkProcMaterial::NK_ProcMaterial_Skin` | enum value |
| `renderer::NkMatiere::NK_MATIERE_PLASTIQUE` | `renderer::NkProcMaterial::NK_ProcMaterial_Plastic` | enum value |
| `renderer::NkMatiere::NK_MATIERE_TISSU` | `renderer::NkProcMaterial::NK_ProcMaterial_Fabric` | enum value |
| `renderer::NkMatiereClasse::kMatBeton` | `renderer::NkMaterialClass::NK_MaterialClass_Concrete` | enum value |
| `renderer::NkMatiereClasse::kMatBois` | `renderer::NkMaterialClass::NK_MaterialClass_Wood` | enum value |
| `renderer::NkMatiereClasse::kMatCarrelage` | `renderer::NkMaterialClass::NK_MaterialClass_Tiles` | enum value |
| `renderer::NkMatiereClasse::kMatCeramique` | `renderer::NkMaterialClass::NK_MaterialClass_Ceramic` | enum value |
| `renderer::NkMatiereClasse::kMatClasses` | `renderer::NkMaterialClass::NK_MaterialClass_Count` | enum value |
| `renderer::NkMatiereClasse::kMatCuir` | `renderer::NkMaterialClass::NK_MaterialClass_Leather` | enum value |
| `renderer::NkMatiereClasse::kMatEmissif` | `renderer::NkMaterialClass::NK_MaterialClass_Emissive` | enum value |
| `renderer::NkMatiereClasse::kMatEnduit` | `renderer::NkMaterialClass::NK_MaterialClass_Plaster` | enum value |
| `renderer::NkMatiereClasse::kMatFeuillage` | `renderer::NkMaterialClass::NK_MaterialClass_Foliage` | enum value |
| `renderer::NkMatiereClasse::kMatHerbe` | `renderer::NkMaterialClass::NK_MaterialClass_Grass` | enum value |
| `renderer::NkMatiereClasse::kMatMetal` | `renderer::NkMaterialClass::NK_MaterialClass_Metal` | enum value |
| `renderer::NkMatiereClasse::kMatPeinture` | `renderer::NkMaterialClass::NK_MaterialClass_Paint` | enum value |
| `renderer::NkMatiereClasse::kMatPierre` | `renderer::NkMaterialClass::NK_MaterialClass_Stone` | enum value |
| `renderer::NkMatiereClasse::kMatPlacage` | `renderer::NkMaterialClass::NK_MaterialClass_Veneer` | enum value |
| `renderer::NkMatiereClasse::kMatTissu` | `renderer::NkMaterialClass::NK_MaterialClass_Fabric` | enum value |
| `renderer::NkMatiereClasse::kMatVelours` | `renderer::NkMaterialClass::NK_MaterialClass_Velvet` | enum value |
| `renderer::NkMatiereClasse::kMatVerre` | `renderer::NkMaterialClass::NK_MaterialClass_Glass` | enum value |
| `renderer::NkMergeParams::Mode::AtCursor` | `renderer::NkMergeParams::Mode::NK_Mode_At_Cursor` | enum value |
| `renderer::NkMergeParams::Mode::ByDistance` | `renderer::NkMergeParams::Mode::NK_Mode_By_Distance` | enum value |
| `renderer::NkMergeParams::Mode::Center` | `renderer::NkMergeParams::Mode::NK_Mode_Center` | enum value |
| `renderer::NkMergeParams::Mode::Collapse` | `renderer::NkMergeParams::Mode::NK_Mode_Collapse` | enum value |
| `renderer::NkMergeParams::Mode::First` | `renderer::NkMergeParams::Mode::NK_Mode_First` | enum value |
| `renderer::NkMergeParams::Mode::Last` | `renderer::NkMergeParams::Mode::NK_Mode_Last` | enum value |
| `renderer::NkMeshEditOp::Bevel` | `renderer::NkMeshEditOp::NK_MeshEditOp_Bevel` | enum value |
| `renderer::NkMeshEditOp::Bisect` | `renderer::NkMeshEditOp::NK_MeshEditOp_Bisect` | enum value |
| `renderer::NkMeshEditOp::Delete` | `renderer::NkMeshEditOp::NK_MeshEditOp_Delete` | enum value |
| `renderer::NkMeshEditOp::DeleteEdges` | `renderer::NkMeshEditOp::NK_MeshEditOp_Delete_Edges` | enum value |
| `renderer::NkMeshEditOp::DeleteVerts` | `renderer::NkMeshEditOp::NK_MeshEditOp_Delete_Verts` | enum value |
| `renderer::NkMeshEditOp::Dissolve` | `renderer::NkMeshEditOp::NK_MeshEditOp_Dissolve` | enum value |
| `renderer::NkMeshEditOp::EdgeSplit` | `renderer::NkMeshEditOp::NK_MeshEditOp_Edge_Split` | enum value |
| `renderer::NkMeshEditOp::Extrude` | `renderer::NkMeshEditOp::NK_MeshEditOp_Extrude` | enum value |
| `renderer::NkMeshEditOp::ExtrudeEdges` | `renderer::NkMeshEditOp::NK_MeshEditOp_Extrude_Edges` | enum value |
| `renderer::NkMeshEditOp::ExtrudeVerts` | `renderer::NkMeshEditOp::NK_MeshEditOp_Extrude_Verts` | enum value |
| `renderer::NkMeshEditOp::Inset` | `renderer::NkMeshEditOp::NK_MeshEditOp_Inset` | enum value |
| `renderer::NkMeshEditOp::LisserAretes` | `renderer::NkMeshEditOp::NK_MeshEditOp_Lisser_Aretes` | enum value |
| `renderer::NkMeshEditOp::LoopCut` | `renderer::NkMeshEditOp::NK_MeshEditOp_Loop_Cut` | enum value |
| `renderer::NkMeshEditOp::MakeFace` | `renderer::NkMeshEditOp::NK_MeshEditOp_Make_Face` | enum value |
| `renderer::NkMeshEditOp::MaskAll` | `renderer::NkMeshEditOp::NK_MeshEditOp_Mask_All` | enum value |
| `renderer::NkMeshEditOp::Merge` | `renderer::NkMeshEditOp::NK_MeshEditOp_Merge` | enum value |
| `renderer::NkMeshEditOp::Move` | `renderer::NkMeshEditOp::NK_MeshEditOp_Move` | enum value |
| `renderer::NkMeshEditOp::NettoyerIsoles` | `renderer::NkMeshEditOp::NK_MeshEditOp_Clean_Isolated` | enum value |
| `renderer::NkMeshEditOp::None` | `renderer::NkMeshEditOp::NK_MeshEditOp_None` | enum value |
| `renderer::NkMeshEditOp::ProjeterSurface` | `renderer::NkMeshEditOp::NK_MeshEditOp_Projeter_Surface` | enum value |
| `renderer::NkMeshEditOp::Sculpt` | `renderer::NkMeshEditOp::NK_MeshEditOp_Sculpt` | enum value |
| `renderer::NkMeshEditOp::SculptTransform` | `renderer::NkMeshEditOp::NK_MeshEditOp_Sculpt_Transform` | enum value |
| `renderer::NkMeshEditOp::ShrinkFatten` | `renderer::NkMeshEditOp::NK_MeshEditOp_Shrink_Fatten` | enum value |
| `renderer::NkMeshEditOp::Spin` | `renderer::NkMeshEditOp::NK_MeshEditOp_Spin` | enum value |
| `renderer::NkMeshEditOp::Subdivide` | `renderer::NkMeshEditOp::NK_MeshEditOp_Subdivide` | enum value |
| `renderer::NkMeshEditOp::ToSphere` | `renderer::NkMeshEditOp::NK_MeshEditOp_To_Sphere` | enum value |
| `renderer::NkModifierType::Array` | `renderer::NkModifierType::NK_ModifierType_Array` | enum value |
| `renderer::NkModifierType::Bevel` | `renderer::NkModifierType::NK_ModifierType_Bevel` | enum value |
| `renderer::NkModifierType::Build` | `renderer::NkModifierType::NK_ModifierType_Build` | enum value |
| `renderer::NkModifierType::Cast` | `renderer::NkModifierType::NK_ModifierType_Cast` | enum value |
| `renderer::NkModifierType::Decimate` | `renderer::NkModifierType::NK_ModifierType_Decimate` | enum value |
| `renderer::NkModifierType::EdgeSplit` | `renderer::NkModifierType::NK_ModifierType_Edge_Split` | enum value |
| `renderer::NkModifierType::Mask` | `renderer::NkModifierType::NK_ModifierType_Mask` | enum value |
| `renderer::NkModifierType::Mirror` | `renderer::NkModifierType::NK_ModifierType_Mirror` | enum value |
| `renderer::NkModifierType::Screw` | `renderer::NkModifierType::NK_ModifierType_Screw` | enum value |
| `renderer::NkModifierType::SimpleDeform` | `renderer::NkModifierType::NK_ModifierType_Simple_Deform` | enum value |
| `renderer::NkModifierType::Smooth` | `renderer::NkModifierType::NK_ModifierType_Smooth` | enum value |
| `renderer::NkModifierType::SmoothByAngle` | `renderer::NkModifierType::NK_ModifierType_Smooth_By_Angle` | enum value |
| `renderer::NkModifierType::Solidify` | `renderer::NkModifierType::NK_ModifierType_Solidify` | enum value |
| `renderer::NkModifierType::Subsurf` | `renderer::NkModifierType::NK_ModifierType_Subsurf` | enum value |
| `renderer::NkModifierType::Triangulate` | `renderer::NkModifierType::NK_ModifierType_Triangulate` | enum value |
| `renderer::NkModifierType::Wave` | `renderer::NkModifierType::NK_ModifierType_Wave` | enum value |
| `renderer::NkModifierType::Weld` | `renderer::NkModifierType::NK_ModifierType_Weld` | enum value |
| `renderer::NkModParamType::Nk_ModParamType_Bool` | `renderer::NkModParamType::NK_ModParamType_Bool` | enum value |
| `renderer::NkModParamType::Nk_ModParamType_Float` | `renderer::NkModParamType::NK_ModParamType_Float` | enum value |
| `renderer::NkModParamType::Nk_ModParamType_Int` | `renderer::NkModParamType::NK_ModParamType_Int` | enum value |
| `renderer::NkModParamType::Nk_ModParamType_Vec3` | `renderer::NkModParamType::NK_ModParamType_Vec3` | enum value |
| `renderer::NkNRDMode::NK_NRD_REBLUR` | `renderer::NkNRDMode::NK_NRDMode_Reblur` | enum value |
| `renderer::NkNRDMode::NK_NRD_RELAX` | `renderer::NkNRDMode::NK_NRDMode_Relax` | enum value |
| `renderer::NkNRDMode::NK_NRD_SIGMA` | `renderer::NkNRDMode::NK_NRDMode_Sigma` | enum value |
| `renderer::NkObjectBinding::NK_BIND_BONES_SSBO` | `renderer::NkObjectBinding::NK_ObjectBinding_Bones_SSBO` | enum value |
| `renderer::NkObjectBinding::NK_BIND_INSTANCE_SSBO` | `renderer::NkObjectBinding::NK_ObjectBinding_Instance_SSBO` | enum value |
| `renderer::NkObjectBinding::NK_BIND_OBJECT_UBO` | `renderer::NkObjectBinding::NK_ObjectBinding_Object_UBO` | enum value |
| `renderer::NkOperateurTons::NK_COURBE_ACES` | `renderer::NkToneOperator::NK_ToneOperator_Aces` | enum value |
| `renderer::NkOperateurTons::NK_COURBE_AUCUNE` | `renderer::NkToneOperator::NK_ToneOperator_None` | enum value |
| `renderer::NkOperateurTons::NK_COURBE_NEUTRE` | `renderer::NkToneOperator::NK_ToneOperator_Neutral` | enum value |
| `renderer::NkOperateurTons::NK_COURBE_REINHARD` | `renderer::NkToneOperator::NK_ToneOperator_Reinhard` | enum value |
| `renderer::NkPassType::NK_COMPUTE` | `renderer::NkPassType::NK_PassType_Compute` | enum value |
| `renderer::NkPassType::NK_CUSTOM` | `renderer::NkPassType::NK_PassType_Custom` | enum value |
| `renderer::NkPassType::NK_GEOMETRY` | `renderer::NkPassType::NK_PassType_Geometry` | enum value |
| `renderer::NkPassType::NK_LIGHTING` | `renderer::NkPassType::NK_PassType_Lighting` | enum value |
| `renderer::NkPassType::NK_POST_PROCESS` | `renderer::NkPassType::NK_PassType_Post_Process` | enum value |
| `renderer::NkPassType::NK_PRESENT` | `renderer::NkPassType::NK_PassType_Present` | enum value |
| `renderer::NkPassType::NK_SHADOW` | `renderer::NkPassType::NK_PassType_Shadow` | enum value |
| `renderer::NkPassType::NK_TRANSPARENT` | `renderer::NkPassType::NK_PassType_Transparent` | enum value |
| `renderer::NkPassType::NK_UI_OVERLAY` | `renderer::NkPassType::NK_PassType_UI_Overlay` | enum value |
| `renderer::NkPBROverrideBit::NK_PBR_O_ALBEDO` | `renderer::NkPBROverrideBit::NK_PBROverrideBit_Albedo` | enum value |
| `renderer::NkPBROverrideBit::NK_PBR_O_ANISOTROPY` | `renderer::NkPBROverrideBit::NK_PBROverrideBit_Anisotropy` | enum value |
| `renderer::NkPBROverrideBit::NK_PBR_O_AO` | `renderer::NkPBROverrideBit::NK_PBROverrideBit_AO` | enum value |
| `renderer::NkPBROverrideBit::NK_PBR_O_CLEARCOAT` | `renderer::NkPBROverrideBit::NK_PBROverrideBit_Clearcoat` | enum value |
| `renderer::NkPBROverrideBit::NK_PBR_O_EMISSIVE` | `renderer::NkPBROverrideBit::NK_PBROverrideBit_Emissive` | enum value |
| `renderer::NkPBROverrideBit::NK_PBR_O_METALLIC` | `renderer::NkPBROverrideBit::NK_PBROverrideBit_Metallic` | enum value |
| `renderer::NkPBROverrideBit::NK_PBR_O_NORMAL_STR` | `renderer::NkPBROverrideBit::NK_PBROverrideBit_Normal_Str` | enum value |
| `renderer::NkPBROverrideBit::NK_PBR_O_REFL_FLOOR` | `renderer::NkPBROverrideBit::NK_PBROverrideBit_Refl_Floor` | enum value |
| `renderer::NkPBROverrideBit::NK_PBR_O_ROUGHNESS` | `renderer::NkPBROverrideBit::NK_PBROverrideBit_Roughness` | enum value |
| `renderer::NkPBROverrideBit::NK_PBR_O_SHEEN` | `renderer::NkPBROverrideBit::NK_PBROverrideBit_Sheen` | enum value |
| `renderer::NkPBROverrideBit::NK_PBR_O_SUBSURFACE` | `renderer::NkPBROverrideBit::NK_PBROverrideBit_Subsurface` | enum value |
| `renderer::NkPCFMode::NONE` | `renderer::NkPCFMode::NK_PCFMode_None` | enum value |
| `renderer::NkPCFMode::PCF3x3` | `renderer::NkPCFMode::NK_PCFMode_PCF3_X3` | enum value |
| `renderer::NkPCFMode::PCF5x5` | `renderer::NkPCFMode::NK_PCFMode_PCF5_X5` | enum value |
| `renderer::NkPCFMode::PCSS` | `renderer::NkPCFMode::NK_PCFMode_PCSS` | enum value |
| `renderer::NkPCFMode::POISSON` | `renderer::NkPCFMode::NK_PCFMode_Poisson` | enum value |
| `renderer::NkPipelineMode::NK_DEFERRED` | `renderer::NkPipelineMode::NK_PipelineMode_Deferred` | enum value |
| `renderer::NkPipelineMode::NK_FORWARD` | `renderer::NkPipelineMode::NK_PipelineMode_Forward` | enum value |
| `renderer::NkPipelineMode::NK_FORWARD_PLUS` | `renderer::NkPipelineMode::NK_PipelineMode_Forward_Plus` | enum value |
| `renderer::NkPipelineMode::NK_TILED_DEFERRED` | `renderer::NkPipelineMode::NK_PipelineMode_Tiled_Deferred` | enum value |
| `renderer::NkPlanarFaceMode::BACK_ONLY` | `renderer::NkPlanarFaceMode::NK_PlanarFaceMode_Back_Only` | enum value |
| `renderer::NkPlanarFaceMode::BOTH` | `renderer::NkPlanarFaceMode::NK_PlanarFaceMode_Both` | enum value |
| `renderer::NkPlanarFaceMode::FRONT_ONLY` | `renderer::NkPlanarFaceMode::NK_PlanarFaceMode_Front_Only` | enum value |
| `renderer::NkPostProcessBinding::NK_BIND_PP_INPUT` | `renderer::NkPostProcessBinding::NK_PostProcessBinding_PP_Input` | enum value |
| `renderer::NkPostProcessStack::NkBlitCible::NK_VERS_CIBLE` | `renderer::NkPostProcessStack::NkBlitTarget::NK_BlitTarget_Target` | enum value |
| `renderer::NkPostProcessStack::NkBlitCible::NK_VERS_ECRAN` | `renderer::NkPostProcessStack::NkBlitTarget::NK_BlitTarget_Screen` | enum value |
| `renderer::NkProportionalParams::Falloff::Constant` | `renderer::NkProportionalParams::Falloff::NK_Falloff_Constant` | enum value |
| `renderer::NkProportionalParams::Falloff::Linear` | `renderer::NkProportionalParams::Falloff::NK_Falloff_Linear` | enum value |
| `renderer::NkProportionalParams::Falloff::Root` | `renderer::NkProportionalParams::Falloff::NK_Falloff_Root` | enum value |
| `renderer::NkProportionalParams::Falloff::Sharp` | `renderer::NkProportionalParams::Falloff::NK_Falloff_Sharp` | enum value |
| `renderer::NkProportionalParams::Falloff::Smooth` | `renderer::NkProportionalParams::Falloff::NK_Falloff_Smooth` | enum value |
| `renderer::NkProportionalParams::Falloff::Sphere` | `renderer::NkProportionalParams::Falloff::NK_Falloff_Sphere` | enum value |
| `renderer::NkR32Auteur::Nk_R32Auteur_Auto` | `renderer::NkR32Auteur::NK_R32Auteur_Auto` | enum value |
| `renderer::NkR32Auteur::Nk_R32Auteur_Humain` | `renderer::NkR32Auteur::NK_R32Auteur_Humain` | enum value |
| `renderer::NkR32Auteur::Nk_R32Auteur_Ia` | `renderer::NkR32Auteur::NK_R32Auteur_Ia` | enum value |
| `renderer::NkR32Cause::Nk_R32Cause_Aucune` | `renderer::NkR32Cause::NK_R32Cause_None` | enum value |
| `renderer::NkR32Cause::Nk_R32Cause_CibleVide` | `renderer::NkR32Cause::NK_R32Cause_Target_Empty` | enum value |
| `renderer::NkR32Cause::Nk_R32Cause_DesignationInconnue` | `renderer::NkR32Cause::NK_R32Cause_Unknown_Designation` | enum value |
| `renderer::NkR32Cause::Nk_R32Cause_DesignationPasEnG0` | `renderer::NkR32Cause::NK_R32Cause_Designation_Pas_En_G0` | enum value |
| `renderer::NkR32Cause::Nk_R32Cause_GroupeInconnu` | `renderer::NkR32Cause::NK_R32Cause_Unknown_Group` | enum value |
| `renderer::NkR32Cause::Nk_R32Cause_OperationEchouee` | `renderer::NkR32Cause::NK_R32Cause_Operation_Echouee` | enum value |
| `renderer::NkR32Cause::Nk_R32Cause_OsDisparu` | `renderer::NkR32Cause::NK_R32Cause_OS_Disparu` | enum value |
| `renderer::NkR32Cause::Nk_R32Cause_ReferenceChangeeHorsVersion` | `renderer::NkR32Cause::NK_R32Cause_Reference_Changed_Outside_Version` | enum value |
| `renderer::NkR32Cause::Nk_R32Cause_RejeuInterrompu` | `renderer::NkR32Cause::NK_R32Cause_Rejeu_Interrompu` | enum value |
| `renderer::NkR32Cause::Nk_R32Cause_RenommageAConfirmer` | `renderer::NkR32Cause::NK_R32Cause_Renommage_A_Confirmer` | enum value |
| `renderer::NkR32Cause::Nk_R32Cause_RenommageRefuse` | `renderer::NkR32Cause::NK_R32Cause_Renommage_Refuse` | enum value |
| `renderer::NkR32Lieu::Nk_R32Lieu_BoutDebut` | `renderer::NkR32Place::NK_R32Place_Start_End` | enum value |
| `renderer::NkR32Lieu::Nk_R32Lieu_BoutFin` | `renderer::NkR32Place::NK_R32Place_Far_End` | enum value |
| `renderer::NkR32Lieu::Nk_R32Lieu_Tube` | `renderer::NkR32Place::NK_R32Place_Tube` | enum value |
| `renderer::NkR32LigneeType::Nk_R32LigneeType_Coupe` | `renderer::NkR32LineageType::NK_R32LineageType_Cut` | enum value |
| `renderer::NkR32LigneeType::Nk_R32LigneeType_Fusion` | `renderer::NkR32LineageType::NK_R32LineageType_Merge` | enum value |
| `renderer::NkR32LigneeType::Nk_R32LigneeType_Renomme` | `renderer::NkR32LineageType::NK_R32LineageType_Renamed` | enum value |
| `renderer::NkR32LigneeType::Nk_R32LigneeType_Reoriente` | `renderer::NkR32LineageType::NK_R32LineageType_Reoriented` | enum value |
| `renderer::NkR32LigneeType::Nk_R32LigneeType_Supprime` | `renderer::NkR32LineageType::NK_R32LineageType_Removed` | enum value |
| `renderer::NkR32Role::Nk_R32Role_Base` | `renderer::NkR32Role::NK_R32Role_Base` | enum value |
| `renderer::NkR32Role::Nk_R32Role_Bout` | `renderer::NkR32Role::NK_R32Role_Bout` | enum value |
| `renderer::NkR32Role::Nk_R32Role_Flanc` | `renderer::NkR32Role::NK_R32Role_Flanc` | enum value |
| `renderer::NkR32Statut::Nk_R32Statut_AConfirmer` | `renderer::NkR32Status::NK_R32Status_To_Confirm` | enum value |
| `renderer::NkR32Statut::Nk_R32Statut_Appliquee` | `renderer::NkR32Status::NK_R32Status_Applied` | enum value |
| `renderer::NkR32Statut::Nk_R32Statut_Orpheline` | `renderer::NkR32Status::NK_R32Status_Orphan` | enum value |
| `renderer::NkR32Statut::Nk_R32Statut_Reportee` | `renderer::NkR32Status::NK_R32Status_Postponed` | enum value |
| `renderer::NkR32Verbe::Nk_R32Verbe_Deplacer` | `renderer::NkR32Verb::NK_R32Verb_Move` | enum value |
| `renderer::NkR32Verbe::Nk_R32Verbe_Echelle` | `renderer::NkR32Verb::NK_R32Verb_Scale` | enum value |
| `renderer::NkR32Verbe::Nk_R32Verbe_Extruder` | `renderer::NkR32Verb::NK_R32Verb_Extrude` | enum value |
| `renderer::NkR32Verbe::Nk_R32Verbe_Inserer` | `renderer::NkR32Verb::NK_R32Verb_Insert` | enum value |
| `renderer::NkR32Verbe::Nk_R32Verbe_Supprimer` | `renderer::NkR32Verb::NK_R32Verb_Delete` | enum value |
| `renderer::NkRendererImpl::NkFrameState::Idle` | `renderer::NkRendererImpl::NkFrameState::NK_FrameState_Idle` | enum value |
| `renderer::NkRendererImpl::NkFrameState::Recording` | `renderer::NkRendererImpl::NkFrameState::NK_FrameState_Recording` | enum value |
| `renderer::NkRendererImpl::NkFrameState::Submitted` | `renderer::NkRendererImpl::NkFrameState::NK_FrameState_Submitted` | enum value |
| `renderer::NkRenderQuality::NK_CINEMATIC` | `renderer::NkRenderQuality::NK_RenderQuality_Cinematic` | enum value |
| `renderer::NkRenderQuality::NK_HIGH` | `renderer::NkRenderQuality::NK_RenderQuality_High` | enum value |
| `renderer::NkRenderQuality::NK_LOW` | `renderer::NkRenderQuality::NK_RenderQuality_Low` | enum value |
| `renderer::NkRenderQuality::NK_MEDIUM` | `renderer::NkRenderQuality::NK_RenderQuality_Medium` | enum value |
| `renderer::NkRenderQuality::NK_MOBILE` | `renderer::NkRenderQuality::NK_RenderQuality_Mobile` | enum value |
| `renderer::NkRenderQuality::NK_ULTRA` | `renderer::NkRenderQuality::NK_RenderQuality_Ultra` | enum value |
| `renderer::NkRenderQueue::NK_ALPHA_TEST` | `renderer::NkRenderQueue::NK_RenderQueue_Alpha_Test` | enum value |
| `renderer::NkRenderQueue::NK_BACKGROUND` | `renderer::NkRenderQueue::NK_RenderQueue_Background` | enum value |
| `renderer::NkRenderQueue::NK_OPAQUE` | `renderer::NkRenderQueue::NK_RenderQueue_Opaque` | enum value |
| `renderer::NkRenderQueue::NK_OVERLAY` | `renderer::NkRenderQueue::NK_RenderQueue_Overlay` | enum value |
| `renderer::NkRenderQueue::NK_TRANSPARENT` | `renderer::NkRenderQueue::NK_RenderQueue_Transparent` | enum value |
| `renderer::NkRenderStyle::NK_STYLE_CARTOON` | `renderer::NkRenderStyle::NK_RenderStyle_Cartoon` | enum value |
| `renderer::NkRenderStyle::NK_STYLE_REALISTE` | `renderer::NkRenderStyle::NK_RenderStyle_Realiste` | enum value |
| `renderer::NkRenderStyle::NK_STYLE_RIHEN` | `renderer::NkRenderStyle::NK_RenderStyle_Rihen` | enum value |
| `renderer::NkRResult::NK_ERR_ALREADY_EXISTS` | `renderer::NkRResult::NK_RResult_Err_Already_Exists` | enum value |
| `renderer::NkRResult::NK_ERR_BAD_FORMAT` | `renderer::NkRResult::NK_RResult_Err_Bad_Format` | enum value |
| `renderer::NkRResult::NK_ERR_COMPILE_FAILED` | `renderer::NkRResult::NK_RResult_Err_Compile_Failed` | enum value |
| `renderer::NkRResult::NK_ERR_DEVICE_LOST` | `renderer::NkRResult::NK_RResult_Err_Device_Lost` | enum value |
| `renderer::NkRResult::NK_ERR_DEVICE_REMOVED` | `renderer::NkRResult::NK_RResult_Err_Device_Removed` | enum value |
| `renderer::NkRResult::NK_ERR_INVALID_ARGUMENT` | `renderer::NkRResult::NK_RResult_Err_Invalid_Argument` | enum value |
| `renderer::NkRResult::NK_ERR_INVALID_DEVICE` | `renderer::NkRResult::NK_RResult_Err_Invalid_Device` | enum value |
| `renderer::NkRResult::NK_ERR_INVALID_HANDLE` | `renderer::NkRResult::NK_RResult_Err_Invalid_Handle` | enum value |
| `renderer::NkRResult::NK_ERR_IO` | `renderer::NkRResult::NK_RResult_Err_IO` | enum value |
| `renderer::NkRResult::NK_ERR_LINK_FAILED` | `renderer::NkRResult::NK_RResult_Err_Link_Failed` | enum value |
| `renderer::NkRResult::NK_ERR_NOT_FOUND` | `renderer::NkRResult::NK_RResult_Err_Not_Found` | enum value |
| `renderer::NkRResult::NK_ERR_NOT_SUPPORTED` | `renderer::NkRResult::NK_RResult_Err_Not_Supported` | enum value |
| `renderer::NkRResult::NK_ERR_OUT_OF_MEMORY` | `renderer::NkRResult::NK_RResult_Err_Out_Of_Memory` | enum value |
| `renderer::NkRResult::NK_ERR_UNKNOWN` | `renderer::NkRResult::NK_RResult_Err_Unknown` | enum value |
| `renderer::NkRResult::NK_ERR_VALIDATION_FAILED` | `renderer::NkRResult::NK_RResult_Err_Validation_Failed` | enum value |
| `renderer::NkRResult::NK_FALLBACK_USED` | `renderer::NkRResult::NK_RResult_Fallback_Used` | enum value |
| `renderer::NkRResult::NK_NOT_READY` | `renderer::NkRResult::NK_RResult_Not_Ready` | enum value |
| `renderer::NkRResult::NK_OK` | `renderer::NkRResult::NK_RResult_OK` | enum value |
| `renderer::NkRResult::NK_PARTIAL` | `renderer::NkRResult::NK_RResult_Partial` | enum value |
| `renderer::NkRrLecture::Absente` | `renderer::NkRrRead::NK_RrRead_Missing` | enum value |
| `renderer::NkRrLecture::AutreScene` | `renderer::NkRrRead::NK_RrRead_Other_Scene` | enum value |
| `renderer::NkRrLecture::Etrangere` | `renderer::NkRrRead::NK_RrRead_Foreign` | enum value |
| `renderer::NkRrLecture::Lue` | `renderer::NkRrRead::NK_RrRead_Done` | enum value |
| `renderer::NkRrLecture::SansReflets` | `renderer::NkRrRead::NK_RrRead_No_Reflections` | enum value |
| `renderer::NkRrLecture::Tronquee` | `renderer::NkRrRead::NK_RrRead_Truncated` | enum value |
| `renderer::NkRrLiveLight::Cout::NK_Cout_Comparer` | `renderer::NkRrLiveLight::Cost::NK_Cost_Compare` | enum value |
| `renderer::NkRrLiveLight::Cout::NK_Cout_Grille` | `renderer::NkRrLiveLight::Cost::NK_Cost_Grid` | enum value |
| `renderer::NkRrLiveLight::Cout::NK_Cout_Lancer` | `renderer::NkRrLiveLight::Cost::NK_Cost_Launch` | enum value |
| `renderer::NkRrLiveLight::Cout::NK_Cout_Sondes` | `renderer::NkRrLiveLight::Cost::NK_Cost_Probes` | enum value |
| `renderer::NkRrLumiereVive::Cout::Comparer` | `renderer::NkRrLiveLight::Cout::NK_Cout_Comparer` | enum value |
| `renderer::NkRrLumiereVive::Cout::Grille` | `renderer::NkRrLiveLight::Cout::NK_Cout_Grille` | enum value |
| `renderer::NkRrLumiereVive::Cout::Joindre` | `renderer::NkRrLiveLight::Cout::NK_Cost_Join` | enum value |
| `renderer::NkRrLumiereVive::Cout::Lancer` | `renderer::NkRrLiveLight::Cout::NK_Cout_Lancer` | enum value |
| `renderer::NkRrLumiereVive::Cout::Lier` | `renderer::NkRrLiveLight::Cout::NK_Cost_Link` | enum value |
| `renderer::NkRrLumiereVive::Cout::Nombre` | `renderer::NkRrLiveLight::Cout::NK_Cost_Count` | enum value |
| `renderer::NkRrLumiereVive::Cout::Ouvrir` | `renderer::NkRrLiveLight::Cout::NK_Cost_Open` | enum value |
| `renderer::NkRrLumiereVive::Cout::Sondes` | `renderer::NkRrLiveLight::Cout::NK_Cout_Sondes` | enum value |
| `renderer::NkRrLumiereVive::Etape::Cuisson` | `renderer::NkRrLiveLight::Stage::NK_Stage_Bake` | enum value |
| `renderer::NkRrLumiereVive::Etape::Montee` | `renderer::NkRrLiveLight::Stage::NK_Stage_Rise` | enum value |
| `renderer::NkRrLumiereVive::Etape::Repos` | `renderer::NkRrLiveLight::Stage::NK_Stage_Idle` | enum value |
| `renderer::NkRrLumiereVive::Moment::Ciel` | `renderer::NkRrLiveLight::Moment::NK_Moment_Ciel` | enum value |
| `renderer::NkRrLumiereVive::Moment::Faces` | `renderer::NkRrLiveLight::Moment::NK_Moment_Faces` | enum value |
| `renderer::NkRrLumiereVive::Moment::Finie` | `renderer::NkRrLiveLight::Moment::NK_Moment_Finie` | enum value |
| `renderer::NkRrLumiereVive::Moment::Injection` | `renderer::NkRrLiveLight::Moment::NK_Moment_Injection` | enum value |
| `renderer::NkRrLumiereVive::Moment::Lancer` | `renderer::NkRrLiveLight::Moment::NK_Moment_Lancer` | enum value |
| `renderer::NkRrLumiereVive::Moment::Montee` | `renderer::NkRrLiveLight::Moment::NK_Moment_Montee` | enum value |
| `renderer::NkRrLumiereVive::Moment::Montree` | `renderer::NkRrLiveLight::Moment::NK_Moment_Montree` | enum value |
| `renderer::NkRrLumiereVive::Moment::Nombre` | `renderer::NkRrLiveLight::Moment::NK_Moment_Count` | enum value |
| `renderer::NkRrLumiereVive::Moment::Rebonds` | `renderer::NkRrLiveLight::Moment::NK_Moment_Rebonds` | enum value |
| `renderer::NkRrLumiereVive::Moment::Sondes` | `renderer::NkRrLiveLight::Moment::NK_Moment_Sondes` | enum value |
| `renderer::NkRrLumiereVive::Moment::Vu` | `renderer::NkRrLiveLight::Moment::NK_Moment_Vu` | enum value |
| `renderer::NkRrNiveauImage::Complet` | `renderer::NkRrImageLevel::NK_RrImageLevel_Full` | enum value |
| `renderer::NkRrNiveauImage::Moyen` | `renderer::NkRrImageLevel::NK_RrImageLevel_Medium` | enum value |
| `renderer::NkRrNiveauImage::Telephone` | `renderer::NkRrImageLevel::NK_RrImageLevel_Phone` | enum value |
| `renderer::NkRrOrigine::Cuite` | `renderer::NkRrOrigin::NK_RrOrigin_Baked` | enum value |
| `renderer::NkRrOrigine::Refusee` | `renderer::NkRrOrigin::NK_RrOrigin_Refused` | enum value |
| `renderer::NkRrOrigine::Relue` | `renderer::NkRrOrigin::NK_RrOrigin_Reread` | enum value |
| `renderer::NkRrOrigine::RelueAncien` | `renderer::NkRrOrigin::NK_RrOrigin_Reread_Old` | enum value |
| `renderer::NkRrOrigine::Rien` | `renderer::NkRrOrigin::NK_RrOrigin_Nothing` | enum value |
| `renderer::NkRrPartImage::kNkRrImageAmbiance` | `renderer::NkRrImagePart::NK_RrImagePart_Ambiance` | enum value |
| `renderer::NkRrPartImage::kNkRrImageCiel` | `renderer::NkRrImagePart::NK_RrImagePart_Sky` | enum value |
| `renderer::NkRrPartImage::kNkRrImageExpoLocale` | `renderer::NkRrImagePart::NK_RrImagePart_Local_Exposure` | enum value |
| `renderer::NkRrPartImage::kNkRrImageFond` | `renderer::NkRrImagePart::NK_RrImagePart_Background` | enum value |
| `renderer::NkRrPartImage::kNkRrImageMatieres` | `renderer::NkRrImagePart::NK_RrImagePart_Materials` | enum value |
| `renderer::NkRrPartImage::kNkRrImageOmbres` | `renderer::NkRrImagePart::NK_RrImagePart_Shadows` | enum value |
| `renderer::NkRrPartImage::kNkRrImagePost` | `renderer::NkRrImagePart::NK_RrImagePart_Post` | enum value |
| `renderer::NkRrPartImage::kNkRrImageTout` | `renderer::NkRrImagePart::NK_RrImagePart_All` | enum value |
| `renderer::NkSableStatut::NK_CHAMP_INVALIDE` | `renderer::NkSandStatus::NK_SandStatus_Invalid_Field` | enum value |
| `renderer::NkSableStatut::NK_DIMENSIONS_INCOMPATIBLES` | `renderer::NkSandStatus::NK_SandStatus_Incompatible_Dimensions` | enum value |
| `renderer::NkSableStatut::NK_OK` | `renderer::NkSandStatus::NK_SandStatus_OK` | enum value |
| `renderer::NkSableStatut::NK_PARAMETRE_HORS_DOMAINE` | `renderer::NkSandStatus::NK_SandStatus_Parameter_Out_Of_Range` | enum value |
| `renderer::NkSculptBrushMode::NK_COUNT` | `renderer::NkSculptBrushMode::NK_SculptBrushMode_Count` | enum value |
| `renderer::NkSculptBrushMode::NK_FLATTEN` | `renderer::NkSculptBrushMode::NK_SculptBrushMode_Flatten` | enum value |
| `renderer::NkSculptBrushMode::NK_INFLATE` | `renderer::NkSculptBrushMode::NK_SculptBrushMode_Inflate` | enum value |
| `renderer::NkSculptBrushMode::NK_LOWER` | `renderer::NkSculptBrushMode::NK_SculptBrushMode_Lower` | enum value |
| `renderer::NkSculptBrushMode::NK_MASK` | `renderer::NkSculptBrushMode::NK_SculptBrushMode_Mask` | enum value |
| `renderer::NkSculptBrushMode::NK_PAINT` | `renderer::NkSculptBrushMode::NK_SculptBrushMode_Paint` | enum value |
| `renderer::NkSculptBrushMode::NK_PINCH` | `renderer::NkSculptBrushMode::NK_SculptBrushMode_Pinch` | enum value |
| `renderer::NkSculptBrushMode::NK_RAISE` | `renderer::NkSculptBrushMode::NK_SculptBrushMode_Raise` | enum value |
| `renderer::NkSculptBrushMode::NK_SMOOTH` | `renderer::NkSculptBrushMode::NK_SculptBrushMode_Smooth` | enum value |
| `renderer::NkSculptFalloff::NK_CONSTANT` | `renderer::NkSculptFalloff::NK_SculptFalloff_Constant` | enum value |
| `renderer::NkSculptFalloff::NK_COUNT` | `renderer::NkSculptFalloff::NK_SculptFalloff_Count` | enum value |
| `renderer::NkSculptFalloff::NK_LINEAR` | `renderer::NkSculptFalloff::NK_SculptFalloff_Linear` | enum value |
| `renderer::NkSculptFalloff::NK_SHARP` | `renderer::NkSculptFalloff::NK_SculptFalloff_Sharp` | enum value |
| `renderer::NkSculptFalloff::NK_SMOOTH` | `renderer::NkSculptFalloff::NK_SculptFalloff_Smooth` | enum value |
| `renderer::NkSculptFalloff::NK_SPHERE` | `renderer::NkSculptFalloff::NK_SculptFalloff_Sphere` | enum value |
| `renderer::NkSculptFalloffKind::NK_FALLOFF_CONSTANT` | `renderer::NkSculptFalloffKind::NK_SculptFalloffKind_Constant` | enum value |
| `renderer::NkSculptFalloffKind::NK_FALLOFF_COUNT` | `renderer::NkSculptFalloffKind::NK_SculptFalloffKind_Count` | enum value |
| `renderer::NkSculptFalloffKind::NK_FALLOFF_LINEAR` | `renderer::NkSculptFalloffKind::NK_SculptFalloffKind_Linear` | enum value |
| `renderer::NkSculptFalloffKind::NK_FALLOFF_SHARP` | `renderer::NkSculptFalloffKind::NK_SculptFalloffKind_Sharp` | enum value |
| `renderer::NkSculptFalloffKind::NK_FALLOFF_SMOOTH` | `renderer::NkSculptFalloffKind::NK_SculptFalloffKind_Smooth` | enum value |
| `renderer::NkSculptFalloffKind::NK_FALLOFF_SPHERE` | `renderer::NkSculptFalloffKind::NK_SculptFalloffKind_Sphere` | enum value |
| `renderer::NkSculptOp::NK_SCULPT_OP_COUNT` | `renderer::NkSculptOp::NK_SculptOp_Count` | enum value |
| `renderer::NkSculptOp::NK_SCULPT_OP_MASK` | `renderer::NkSculptOp::NK_SculptOp_Mask` | enum value |
| `renderer::NkSculptOp::NK_SCULPT_OP_NORMAL` | `renderer::NkSculptOp::NK_SculptOp_Normal` | enum value |
| `renderer::NkSculptOp::NK_SCULPT_OP_SMOOTH` | `renderer::NkSculptOp::NK_SculptOp_Smooth` | enum value |
| `renderer::NkShaderStage::NK_COMPUTE` | `renderer::NkShaderStage::NK_ShaderStage_Compute` | enum value |
| `renderer::NkShaderStage::NK_FRAGMENT` | `renderer::NkShaderStage::NK_ShaderStage_Fragment` | enum value |
| `renderer::NkShaderStage::NK_GEOMETRY` | `renderer::NkShaderStage::NK_ShaderStage_Geometry` | enum value |
| `renderer::NkShaderStage::NK_MESH` | `renderer::NkShaderStage::NK_ShaderStage_Mesh` | enum value |
| `renderer::NkShaderStage::NK_TASK` | `renderer::NkShaderStage::NK_ShaderStage_Task` | enum value |
| `renderer::NkShaderStage::NK_TESS_CTRL` | `renderer::NkShaderStage::NK_ShaderStage_Tess_Ctrl` | enum value |
| `renderer::NkShaderStage::NK_TESS_EVAL` | `renderer::NkShaderStage::NK_ShaderStage_Tess_Eval` | enum value |
| `renderer::NkShaderStage::NK_VERTEX` | `renderer::NkShaderStage::NK_ShaderStage_Vertex` | enum value |
| `renderer::NkSimTarget::AUTO` | `renderer::NkSimTarget::NK_SimTarget_Auto` | enum value |
| `renderer::NkSimTarget::CPU` | `renderer::NkSimTarget::NK_SimTarget_CPU` | enum value |
| `renderer::NkSimTarget::GPU` | `renderer::NkSimTarget::NK_SimTarget_GPU` | enum value |
| `renderer::NkSkyModel::NK_SKY_ALIEN` | `renderer::NkSkyModel::NK_SkyModel_Alien` | enum value |
| `renderer::NkSkyModel::NK_SKY_ATMOSPHERE` | `renderer::NkSkyModel::NK_SkyModel_Atmosphere` | enum value |
| `renderer::NkSkyModel::NK_SKY_GRADIENT` | `renderer::NkSkyModel::NK_SkyModel_Gradient` | enum value |
| `renderer::NkSkyModel::NK_SKY_HOSEK` | `renderer::NkSkyModel::NK_SkyModel_Hosek` | enum value |
| `renderer::NkSkyModel::NK_SKY_PHYSICAL` | `renderer::NkSkyModel::NK_SkyModel_Physical` | enum value |
| `renderer::NkSkyModel::NK_SKY_PRAGUE` | `renderer::NkSkyModel::NK_SkyModel_Prague` | enum value |
| `renderer::NkStreamState::NK_EVICTING` | `renderer::NkStreamState::NK_StreamState_Evicting` | enum value |
| `renderer::NkStreamState::NK_LOADING` | `renderer::NkStreamState::NK_StreamState_Loading` | enum value |
| `renderer::NkStreamState::NK_PENDING` | `renderer::NkStreamState::NK_StreamState_Pending` | enum value |
| `renderer::NkStreamState::NK_RESIDENT` | `renderer::NkStreamState::NK_StreamState_Resident` | enum value |
| `renderer::NkStreamState::NK_UNLOADED` | `renderer::NkStreamState::NK_StreamState_Unloaded` | enum value |
| `renderer::NkStyleRendu::NK_STYLE_RENDU_DESSINE` | `renderer::NkRenderLook::NK_RenderLook_Drawn` | enum value |
| `renderer::NkStyleRendu::NK_STYLE_RENDU_PERSONNALISE` | `renderer::NkRenderLook::NK_RenderLook_Custom` | enum value |
| `renderer::NkStyleRendu::NK_STYLE_RENDU_REALISTE` | `renderer::NkRenderLook::NK_RenderLook_Realistic` | enum value |
| `renderer::NkSubsystemFlags::NK_SS_2D_ESSENTIALS` | `renderer::NkSubsystemFlags::NK_SubsystemFlags_2D_Essentials` | enum value |
| `renderer::NkSubsystemFlags::NK_SS_3D_BASE` | `renderer::NkSubsystemFlags::NK_SubsystemFlags_3D_Base` | enum value |
| `renderer::NkSubsystemFlags::NK_SS_ALL` | `renderer::NkSubsystemFlags::NK_SubsystemFlags_All` | enum value |
| `renderer::NkSubsystemFlags::NK_SS_ANIMATION` | `renderer::NkSubsystemFlags::NK_SubsystemFlags_Animation` | enum value |
| `renderer::NkSubsystemFlags::NK_SS_DEBUG` | `renderer::NkSubsystemFlags::NK_SubsystemFlags_Debug` | enum value |
| `renderer::NkSubsystemFlags::NK_SS_GPU_CULLING` | `renderer::NkSubsystemFlags::NK_SubsystemFlags_GPU_Culling` | enum value |
| `renderer::NkSubsystemFlags::NK_SS_NONE` | `renderer::NkSubsystemFlags::NK_SubsystemFlags_None` | enum value |
| `renderer::NkSubsystemFlags::NK_SS_OFFSCREEN` | `renderer::NkSubsystemFlags::NK_SubsystemFlags_Offscreen` | enum value |
| `renderer::NkSubsystemFlags::NK_SS_OVERLAY` | `renderer::NkSubsystemFlags::NK_SubsystemFlags_Overlay` | enum value |
| `renderer::NkSubsystemFlags::NK_SS_POST_PROCESS` | `renderer::NkSubsystemFlags::NK_SubsystemFlags_Post_Process` | enum value |
| `renderer::NkSubsystemFlags::NK_SS_RAYTRACING` | `renderer::NkSubsystemFlags::NK_SubsystemFlags_Raytracing` | enum value |
| `renderer::NkSubsystemFlags::NK_SS_RENDER2D` | `renderer::NkSubsystemFlags::NK_SubsystemFlags_Render_2D` | enum value |
| `renderer::NkSubsystemFlags::NK_SS_RENDER3D` | `renderer::NkSubsystemFlags::NK_SubsystemFlags_Render_3D` | enum value |
| `renderer::NkSubsystemFlags::NK_SS_SHADOW` | `renderer::NkSubsystemFlags::NK_SubsystemFlags_Shadow` | enum value |
| `renderer::NkSubsystemFlags::NK_SS_SIMULATION` | `renderer::NkSubsystemFlags::NK_SubsystemFlags_Simulation` | enum value |
| `renderer::NkSubsystemFlags::NK_SS_TEXT` | `renderer::NkSubsystemFlags::NK_SubsystemFlags_Text` | enum value |
| `renderer::NkSubsystemFlags::NK_SS_UI` | `renderer::NkSubsystemFlags::NK_SubsystemFlags_UI` | enum value |
| `renderer::NkSubsystemFlags::NK_SS_VFX` | `renderer::NkSubsystemFlags::NK_SubsystemFlags_VFX` | enum value |
| `renderer::NkTerrainCouche::NK_TERRAIN_HERBE` | `renderer::NkTerrainLayer::NK_TerrainLayer_Grass` | enum value |
| `renderer::NkTerrainCouche::NK_TERRAIN_NEIGE` | `renderer::NkTerrainLayer::NK_TerrainLayer_Snow` | enum value |
| `renderer::NkTerrainCouche::NK_TERRAIN_ROCHE` | `renderer::NkTerrainLayer::NK_TerrainLayer_Rock` | enum value |
| `renderer::NkTerrainCouche::NK_TERRAIN_TERRE` | `renderer::NkTerrainLayer::NK_TerrainLayer_Dirt` | enum value |
| `renderer::NkTerrainStatut::NK_CANAL_ABSENT` | `renderer::NkTerrainStatus::NK_TerrainStatus_Missing_Channel` | enum value |
| `renderer::NkTerrainStatut::NK_FORMAT_INCONNU` | `renderer::NkTerrainStatus::NK_TerrainStatus_Unknown_Format` | enum value |
| `renderer::NkTerrainStatut::NK_IMAGE_INVALIDE` | `renderer::NkTerrainStatus::NK_TerrainStatus_Invalid_Image` | enum value |
| `renderer::NkTerrainStatut::NK_IMAGE_TROP_PETITE` | `renderer::NkTerrainStatus::NK_TerrainStatus_Image_Too_Small` | enum value |
| `renderer::NkTerrainStatut::NK_OK` | `renderer::NkTerrainStatus::NK_TerrainStatus_OK` | enum value |
| `renderer::NkToonOverrideBit::NK_TOON_O_ALBEDO` | `renderer::NkToonOverrideBit::NK_ToonOverrideBit_Albedo` | enum value |
| `renderer::NkToonOverrideBit::NK_TOON_O_BANDS` | `renderer::NkToonOverrideBit::NK_ToonOverrideBit_Bands` | enum value |
| `renderer::NkToonOverrideBit::NK_TOON_O_DESSIN` | `renderer::NkToonOverrideBit::NK_ToonOverrideBit_Dessin` | enum value |
| `renderer::NkToonOverrideBit::NK_TOON_O_INDIRECT` | `renderer::NkToonOverrideBit::NK_ToonOverrideBit_Indirect` | enum value |
| `renderer::NkToonOverrideBit::NK_TOON_O_MATCAP` | `renderer::NkToonOverrideBit::NK_ToonOverrideBit_Matcap` | enum value |
| `renderer::NkToonOverrideBit::NK_TOON_O_OUTLINE` | `renderer::NkToonOverrideBit::NK_ToonOverrideBit_Outline` | enum value |
| `renderer::NkToonOverrideBit::NK_TOON_O_RIM` | `renderer::NkToonOverrideBit::NK_ToonOverrideBit_Rim` | enum value |
| `renderer::NkToonOverrideBit::NK_TOON_O_SHADOW_COLOR` | `renderer::NkToonOverrideBit::NK_ToonOverrideBit_Shadow_Color` | enum value |
| `renderer::NkToonOverrideBit::NK_TOON_O_SHADOW_SMOOTH` | `renderer::NkToonOverrideBit::NK_ToonOverrideBit_Shadow_Smooth` | enum value |
| `renderer::NkToonOverrideBit::NK_TOON_O_SHADOW_TH` | `renderer::NkToonOverrideBit::NK_ToonOverrideBit_Shadow_Th` | enum value |
| `renderer::NkToonOverrideBit::NK_TOON_O_SPEC` | `renderer::NkToonOverrideBit::NK_ToonOverrideBit_Spec` | enum value |
| `renderer::NkUVRefus::AreteNonManifold` | `renderer::NkUVRefusal::NK_UVRefusal_Non_Manifold_Edge` | enum value |
| `renderer::NkUVRefus::Aucun` | `renderer::NkUVRefusal::NK_UVRefusal_None` | enum value |
| `renderer::NkUVRefus::CoinsSoudes` | `renderer::NkUVRefusal::NK_UVRefusal_Welded_Corners` | enum value |
| `renderer::NkUVRefus::IlotNonDisque` | `renderer::NkUVRefusal::NK_UVRefusal_Island_Not_Disk` | enum value |
| `renderer::NkUVRefus::MaillageVide` | `renderer::NkUVRefusal::NK_UVRefusal_Empty_Mesh` | enum value |
| `renderer::NkUVRefus::SolveurNonConverge` | `renderer::NkUVRefusal::NK_UVRefusal_Solver_Not_Converged` | enum value |
| `renderer::NkVertexAttr::NK_BITANGENT` | `renderer::NkVertexAttr::NK_VertexAttr_Bitangent` | enum value |
| `renderer::NkVertexAttr::NK_COLOR` | `renderer::NkVertexAttr::NK_VertexAttr_Color` | enum value |
| `renderer::NkVertexAttr::NK_CUSTOM` | `renderer::NkVertexAttr::NK_VertexAttr_Custom` | enum value |
| `renderer::NkVertexAttr::NK_JOINTS` | `renderer::NkVertexAttr::NK_VertexAttr_Joints` | enum value |
| `renderer::NkVertexAttr::NK_NORMAL` | `renderer::NkVertexAttr::NK_VertexAttr_Normal` | enum value |
| `renderer::NkVertexAttr::NK_POSITION` | `renderer::NkVertexAttr::NK_VertexAttr_Position` | enum value |
| `renderer::NkVertexAttr::NK_TANGENT` | `renderer::NkVertexAttr::NK_VertexAttr_Tangent` | enum value |
| `renderer::NkVertexAttr::NK_TEXCOORD0` | `renderer::NkVertexAttr::NK_VertexAttr_Texcoord_0` | enum value |
| `renderer::NkVertexAttr::NK_TEXCOORD1` | `renderer::NkVertexAttr::NK_VertexAttr_Texcoord_1` | enum value |
| `renderer::NkVertexAttr::NK_WEIGHTS` | `renderer::NkVertexAttr::NK_VertexAttr_Weights` | enum value |
| `renderer::NkVertexFmt::NK_F1` | `renderer::NkVertexFmt::NK_VertexFmt_F1` | enum value |
| `renderer::NkVertexFmt::NK_F2` | `renderer::NkVertexFmt::NK_VertexFmt_F2` | enum value |
| `renderer::NkVertexFmt::NK_F3` | `renderer::NkVertexFmt::NK_VertexFmt_F3` | enum value |
| `renderer::NkVertexFmt::NK_F4` | `renderer::NkVertexFmt::NK_VertexFmt_F4` | enum value |
| `renderer::NkVertexFmt::NK_U16x4` | `renderer::NkVertexFmt::NK_VertexFmt_U16_X4` | enum value |
| `renderer::NkVertexFmt::NK_U8x4_NORM` | `renderer::NkVertexFmt::NK_VertexFmt_U8_X4_Norm` | enum value |
| `renderer::NkViewMode::NK_AO` | `renderer::NkViewMode::NK_ViewMode_AO` | enum value |
| `renderer::NkViewMode::NK_DEPTH` | `renderer::NkViewMode::NK_ViewMode_Depth` | enum value |
| `renderer::NkViewMode::NK_NORMALS` | `renderer::NkViewMode::NK_ViewMode_Normals` | enum value |
| `renderer::NkViewMode::NK_SOLID` | `renderer::NkViewMode::NK_ViewMode_Solid` | enum value |
| `renderer::NkViewMode::NK_UNLIT` | `renderer::NkViewMode::NK_ViewMode_Unlit` | enum value |
| `renderer::NkViewMode::NK_UV` | `renderer::NkViewMode::NK_ViewMode_UV` | enum value |
| `renderer::NkViewMode::NK_WIREFRAME` | `renderer::NkViewMode::NK_ViewMode_Wireframe` | enum value |
| `renderer::NkVoxelBrushMode::NK_ADD` | `renderer::NkVoxelBrushMode::NK_VoxelBrushMode_Add` | enum value |
| `renderer::NkVoxelBrushMode::NK_COUNT` | `renderer::NkVoxelBrushMode::NK_VoxelBrushMode_Count` | enum value |
| `renderer::NkVoxelBrushMode::NK_FLATTEN` | `renderer::NkVoxelBrushMode::NK_VoxelBrushMode_Flatten` | enum value |
| `renderer::NkVoxelBrushMode::NK_PAINT` | `renderer::NkVoxelBrushMode::NK_VoxelBrushMode_Paint` | enum value |
| `renderer::NkVoxelBrushMode::NK_SMOOTH` | `renderer::NkVoxelBrushMode::NK_VoxelBrushMode_Smooth` | enum value |
| `renderer::NkVoxelBrushMode::NK_SUB` | `renderer::NkVoxelBrushMode::NK_VoxelBrushMode_Sub` | enum value |
| `renderer::NkVoxelFalloff::NK_CONSTANT` | `renderer::NkVoxelFalloff::NK_VoxelFalloff_Constant` | enum value |
| `renderer::NkVoxelFalloff::NK_COUNT` | `renderer::NkVoxelFalloff::NK_VoxelFalloff_Count` | enum value |
| `renderer::NkVoxelFalloff::NK_LINEAR` | `renderer::NkVoxelFalloff::NK_VoxelFalloff_Linear` | enum value |
| `renderer::NkVoxelFalloff::NK_SMOOTH` | `renderer::NkVoxelFalloff::NK_VoxelFalloff_Smooth` | enum value |
| `renderer::NkVoxelFalloff::NK_SPHERE` | `renderer::NkVoxelFalloff::NK_VoxelFalloff_Sphere` | enum value |
| `renderer::NkVoxelForme::NK_VOXEL_FORME_BOITE` | `renderer::NkVoxelShape::NK_VoxelShape_Box` | enum value |
| `renderer::NkVoxelForme::NK_VOXEL_FORME_ELLIPSOIDE` | `renderer::NkVoxelShape::NK_VoxelShape_Ellipsoid` | enum value |
| `renderer::NkVSMShadowQuality::NONE` | `renderer::NkVSMShadowQuality::NK_VSMShadowQuality_None` | enum value |
| `renderer::NkVSMShadowQuality::PCF3x3` | `renderer::NkVSMShadowQuality::NK_VSMShadowQuality_PCF3_X3` | enum value |
| `renderer::NkVSMShadowQuality::PCF5x5` | `renderer::NkVSMShadowQuality::NK_VSMShadowQuality_PCF5_X5` | enum value |
| `renderer::NkVSMShadowQuality::PCSS` | `renderer::NkVSMShadowQuality::NK_VSMShadowQuality_PCSS` | enum value |
| `renderer::NkVSMShadowQuality::POISSON` | `renderer::NkVSMShadowQuality::NK_VSMShadowQuality_Poisson` | enum value |
| `renderer::NkVSMSlotType::DIR_CASCADE` | `renderer::NkVSMSlotType::NK_VSMSlotType_Dir_Cascade` | enum value |
| `renderer::NkVSMSlotType::POINT_FACE` | `renderer::NkVSMSlotType::NK_VSMSlotType_Point_Face` | enum value |
| `renderer::NkVSMSlotType::SPOT` | `renderer::NkVSMSlotType::NK_VSMSlotType_Spot` | enum value |
| `renderer::matgraph::detail::MatCopieNom` | `renderer::matgraph::detail::MatCopyName` | function |
| `renderer::matgraph::detail::MatLongueur` | `renderer::matgraph::detail::MatLength` | function |
| `renderer::matgraph::detail::OpEst` | `renderer::matgraph::detail::OpIs` | function |
| `renderer::matgraph::detail::PutNom` | `renderer::matgraph::detail::PutName` | function |
| `renderer::matgraph::detail::PutValeur` | `renderer::matgraph::detail::PutValue` | function |
| `renderer::matgraph::detail::TrouveSourceParPixel` | `renderer::matgraph::detail::FindSourcePerPixel` | function |
| `renderer::matgraph::NkMatCanalUVAt` | `renderer::matgraph::NkMatUVChannelAt` | function |
| `renderer::matgraph::NkMatCanalUVCount` | `renderer::matgraph::NkMatUVChannelCount` | function |
| `renderer::matgraph::NkMatCleEgale` | `renderer::matgraph::NkMatKeyEquals` | function |
| `renderer::matgraph::NkMatConvNormaleAt` | `renderer::matgraph::NkMatNormalConvAt` | function |
| `renderer::matgraph::NkMatConvNormaleCount` | `renderer::matgraph::NkMatNormalConvCount` | function |
| `renderer::matgraph::NkMatCourbeErreurNom` | `renderer::matgraph::NkMatCurveErrorName` | function |
| `renderer::matgraph::NkMatEnregistreGroupe` | `renderer::matgraph::NkMatRegisterGroup` | function |
| `renderer::matgraph::NkMatEtageSortieAt` | `renderer::matgraph::NkMatOutputStageAt` | function |
| `renderer::matgraph::NkMatEtageSortieCount` | `renderer::matgraph::NkMatOutputStageCount` | function |
| `renderer::matgraph::NkMatLisCourbe` | `renderer::matgraph::NkMatReadCurve` | function |
| `renderer::matgraph::NkMatNoeudsPourPrise` | `renderer::matgraph::NkMatNodesForSocket` | function |
| `renderer::matgraph::NkMatNoeudsPourPriseDe` | `renderer::matgraph::NkMatNodesForSocketOf` | function |
| `renderer::matgraph::NkMatNomPublicValide` | `renderer::matgraph::NkMatValidPublicName` | function |
| `renderer::matgraph::NkMatOpVecteurAt` | `renderer::matgraph::NkMatVectorOpAt` | function |
| `renderer::matgraph::NkMatOpVecteurCount` | `renderer::matgraph::NkMatVectorOpCount` | function |
| `renderer::matgraph::NkMatOpVecteurRendUnScalaire` | `renderer::matgraph::NkMatVectorOpReturnsScalar` | function |
| `renderer::matgraph::NkMatPriseAccepteUnLien` | `renderer::matgraph::NkMatSocketAcceptsLink` | function |
| `renderer::matgraph::NkMatRampeErreurNom` | `renderer::matgraph::NkMatRampErrorName` | function |
| `renderer::matgraph::NkMatRegistreErreurNom` | `renderer::matgraph::NkMatRegistryErrorName` | function |
| `renderer::matgraph::NkMatTrouveAttribut` | `renderer::matgraph::NkMatFindAttribute` | function |
| `renderer::matgraph::NkMatTrouveBornage` | `renderer::matgraph::NkMatFindClamping` | function |
| `renderer::matgraph::NkMatTrouveCanalUV` | `renderer::matgraph::NkMatFindUVChannel` | function |
| `renderer::matgraph::NkMatTrouveConvNormale` | `renderer::matgraph::NkMatFindNormalConv` | function |
| `renderer::matgraph::NkMatTrouveEtageSortie` | `renderer::matgraph::NkMatFindOutputStage` | function |
| `renderer::matgraph::NkMatTrouveInterp` | `renderer::matgraph::NkMatFindInterp` | function |
| `renderer::matgraph::NkMatTrouveOperation` | `renderer::matgraph::NkMatFindOperation` | function |
| `renderer::matgraph::NkMatTrouveOpVecteur` | `renderer::matgraph::NkMatFindVectorOp` | function |
| `renderer::matgraph::NkMatTrouveTypeDegrade` | `renderer::matgraph::NkMatFindGradientType` | function |
| `renderer::matgraph::NkMatTrouveTypeOnde` | `renderer::matgraph::NkMatFindWaveType` | function |
| `renderer::NkAdAjouterPaquet` | `renderer::NkAdAddPacket` | function |
| `renderer::NkAdErreurType` | `renderer::NkAdStandardError` | function |
| `renderer::NkAdEtat` | `renderer::NkAdState` | function |
| `renderer::NkAdMasque` | `renderer::NkAdMask` | function |
| `renderer::NkAdVarianceEchantillon` | `renderer::NkAdSampleVariance` | function |
| `renderer::NkAgrandirEchelle` | `renderer::NkUpscaleScale` | function |
| `renderer::NkAgrandirLireReel` | `renderer::NkUpscaleReadReal` | function |
| `renderer::NkAgrandirNoyau` | `renderer::NkUpscaleKernel` | function |
| `renderer::NkAgrandirSansRejet` | `renderer::NkUpscaleNoRejection` | function |
| `renderer::NkAgrandirTaille` | `renderer::NkUpscaleSize` | function |
| `renderer::NkAmbianceNombre` | `renderer::NkAmbienceCount` | function |
| `renderer::NkArgileCleTempsReel` | `renderer::NkClayRealtimeKey` | function |
| `renderer::NkArgileLireEnv` | `renderer::NkClayReadEnv` | function |
| `renderer::NkArgileLireLigne` | `renderer::NkClayReadLine` | function |
| `renderer::NkArgilePrereglageNom` | `renderer::NkClayPresetName` | function |
| `renderer::NkArgileVersTraceur` | `renderer::NkClayToTracer` | function |
| `renderer::NkBrumeCouleurHorizon` | `renderer::NkFogHorizonColor` | function |
| `renderer::NkClBornePics` | `renderer::NkClClampPeaks` | function |
| `renderer::NkClCle` | `renderer::NkClKey` | function |
| `renderer::NkClCuire` | `renderer::NkClBake` | function |
| `renderer::NkClEcrire` | `renderer::NkClWrite` | function |
| `renderer::NkCleProfondeur` | `renderer::NkDepthKey` | function |
| `renderer::NkCpDensiteDepuisTaille` | `renderer::NkCpDensityFromSize` | function |
| `renderer::NkCpTaillePaillette` | `renderer::NkCpFlakeSize` | function |
| `renderer::NkCreatureConstruirePeau` | `renderer::NkCreatureBuildSkin` | function |
| `renderer::NkCreatureLireScene` | `renderer::NkCreatureReadScene` | function |
| `renderer::NkCreatureMesurer` | `renderer::NkCreatureMeasure` | function |
| `renderer::NkCreaturePoserVolumes` | `renderer::NkCreaturePlaceVolumes` | function |
| `renderer::NkDejaTrie` | `renderer::NkAlreadySorted` | function |
| `renderer::NkEditNettoyerIsoles` | `renderer::NkEditCleanIsolated` | function |
| `renderer::NkEstNaN` | `renderer::NkIsNaN` | function |
| `renderer::NkEtalonnageCuire` | `renderer::NkGradingBake` | function |
| `renderer::NkEtalonnageLireTable` | `renderer::NkGradingReadTable` | function |
| `renderer::NkEtalonnageLireTexte` | `renderer::NkGradingReadText` | function |
| `renderer::NkEtalonnageNomPreregle` | `renderer::NkGradingPresetName` | function |
| `renderer::NkEtalonnageTraceurCopier` | `renderer::NkTracerGradingCopy` | function |
| `renderer::NkEtalonnageTraceurGrain` | `renderer::NkTracerGradingGrain` | function |
| `renderer::NkEtalonnageTraceurGrainForce` | `renderer::NkTracerGradingGrainStrength` | function |
| `renderer::NkEtalonnageTraceurPixel` | `renderer::NkTracerGradingPixel` | function |
| `renderer::NkEtalonnageTraceurPoser` | `renderer::NkTracerGradingSet` | function |
| `renderer::NkEtalonnerCouleur` | `renderer::NkGradeColor` | function |
| `renderer::NkFamilleConnue` | `renderer::NkFamilyKnown` | function |
| `renderer::NkFamilleConstruire` | `renderer::NkFamilyBuild` | function |
| `renderer::NkFamilleDimensionPlausible` | `renderer::NkFamilyPlausibleDimension` | function |
| `renderer::NkFamilleFichierCharger` | `renderer::NkFamilyFileLoad` | function |
| `renderer::NkFamilleFichierConnue` | `renderer::NkFamilyFileKnown` | function |
| `renderer::NkFamilleFichierConstruire` | `renderer::NkFamilyFileBuild` | function |
| `renderer::NkFamilleFichierDossier` | `renderer::NkFamilyFileFolder` | function |
| `renderer::NkFamilleFichierFormulaire` | `renderer::NkFamilyFileForm` | function |
| `renderer::NkFamilleFichierNom` | `renderer::NkFamilyFileName` | function |
| `renderer::NkFamilleFormulaire` | `renderer::NkFamilyForm` | function |
| `renderer::NkFamilleNom` | `renderer::NkFamilyName` | function |
| `renderer::NkFamilleValeurAutorisee` | `renderer::NkFamilyAllowedValue` | function |
| `renderer::NkLireReelSigne` | `renderer::NkReadSignedReal` | function |
| `renderer::NkLumieresAjouterLuminaires` | `renderer::NkLightsAddLuminaires` | function |
| `renderer::NkLumiereValeurPourVue` | `renderer::NkLightValueForView` | function |
| `renderer::NkMatiereChemin` | `renderer::NkMaterialPath` | function |
| `renderer::NkMatiereGenerer` | `renderer::NkMaterialGenerate` | function |
| `renderer::NkMotionCommeGeometrieGL` | `renderer::NkMotionLikeGeometryGL` | function |
| `renderer::NkOmbreContact` | `renderer::NkContactShadow` | function |
| `renderer::NkOmbreContactReglage` | `renderer::NkContactShadowSetting` | function |
| `renderer::NkPostFinitionTraceur` | `renderer::NkTracerPostFinish` | function |
| `renderer::NkPostVignetteTraceur` | `renderer::NkTracerPostVignette` | function |
| `renderer::NkR32CauseNom` | `renderer::NkR32CauseName` | function |
| `renderer::NkR32ConstruirePeau` | `renderer::NkR32BuildSkin` | function |
| `renderer::NkR32Empreinte` | `renderer::NkR32Fingerprint` | function |
| `renderer::NkR32PileEcrire` | `renderer::NkR32StackWrite` | function |
| `renderer::NkR32PileLire` | `renderer::NkR32StackRead` | function |
| `renderer::NkR32StatutNom` | `renderer::NkR32StatusName` | function |
| `renderer::NkRrAjusterSceneSondes` | `renderer::NkRrFitProbeScene` | function |
| `renderer::NkRrBancReglagesImage` | `renderer::NkRrImageSettingsBench` | function |
| `renderer::NkRrBancSansFenetre` | `renderer::NkRrWindowlessBench` | function |
| `renderer::NkRrCheminCartePrecalculee` | `renderer::NkRrPrecomputedMapPath` | function |
| `renderer::NkRrCheminCle` | `renderer::NkRrKeyPath` | function |
| `renderer::NkRrCheminLumiereEntiere` | `renderer::NkRrFullLightPath` | function |
| `renderer::NkRrCleTempsReel` | `renderer::NkRrRealtimeKey` | function |
| `renderer::NkRrCuireCarteLumiere` | `renderer::NkRrBakeLightMap` | function |
| `renderer::NkRrCuireSondesReflet` | `renderer::NkRrBakeReflectionProbes` | function |
| `renderer::NkRrEcrireLumiere` | `renderer::NkRrWriteLight` | function |
| `renderer::NkRrEcrireLumierePrecalculee` | `renderer::NkRrWritePrecomputedLight` | function |
| `renderer::NkRrEmpreinteAtlas` | `renderer::NkRrAtlasFingerprint` | function |
| `renderer::NkRrFacteurCielTraceur` | `renderer::NkRrTracerSkyFactor` | function |
| `renderer::NkRrGrilleOuvrir` | `renderer::NkRrGridOpen` | function |
| `renderer::NkRrGrilleRemplir` | `renderer::NkRrGridFill` | function |
| `renderer::NkRrImageBorner` | `renderer::NkRrImageClamp` | function |
| `renderer::NkRrImageChemin` | `renderer::NkRrImagePath` | function |
| `renderer::NkRrImageCuireCiel` | `renderer::NkRrImageBakeSky` | function |
| `renderer::NkRrImageEcarts` | `renderer::NkRrImageDeviations` | function |
| `renderer::NkRrImageEcrire` | `renderer::NkRrImageWrite` | function |
| `renderer::NkRrImageLire` | `renderer::NkRrImageRead` | function |
| `renderer::NkRrImageLireFichier` | `renderer::NkRrImageReadFile` | function |
| `renderer::NkRrLectureSelonReflets` | `renderer::NkRrReadByReflections` | function |
| `renderer::NkRrLierSondes` | `renderer::NkRrBindProbes` | function |
| `renderer::NkRrLireLumierePrecalculee` | `renderer::NkRrReadPrecomputedLight` | function |
| `renderer::NkRrLireLumierePrecalculeeFichier` | `renderer::NkRrReadPrecomputedLightFile` | function |
| `renderer::NkRrMatiereCreer` | `renderer::NkRrMaterialCreate` | function |
| `renderer::NkRrMorceauLocal` | `renderer::NkRrLocalPiece` | function |
| `renderer::NkRrMorceauxSurfaces` | `renderer::NkRrSurfacePieces` | function |
| `renderer::NkRrNomLecture` | `renderer::NkRrReadName` | function |
| `renderer::NkRrNomQualite` | `renderer::NkRrQualityName` | function |
| `renderer::NkRrOuvrirSondes` | `renderer::NkRrOpenProbes` | function |
| `renderer::NkRrPlacerCarteLumiere` | `renderer::NkRrPlaceLightMap` | function |
| `renderer::NkRrPoserAmbianceTraceur` | `renderer::NkRrSetTracerAmbience` | function |
| `renderer::NkRrPoserPrecalcul` | `renderer::NkRrSetPrecompute` | function |
| `renderer::NkRrPrepareeChemin` | `renderer::NkRrPreparedPath` | function |
| `renderer::NkRrPrepareeEcrire` | `renderer::NkRrPreparedWrite` | function |
| `renderer::NkRrPrepareeEmpreinte` | `renderer::NkRrPreparedFingerprint` | function |
| `renderer::NkRrPrepareeLire` | `renderer::NkRrPreparedRead` | function |
| `renderer::NkRrReglagesDeLaQualite` | `renderer::NkRrQualitySettings` | function |
| `renderer::NkRrRetirerPrecalcul` | `renderer::NkRrRemovePrecompute` | function |
| `renderer::NkRrSondesCuire` | `renderer::NkRrProbesBake` | function |
| `renderer::NkRrVueAvancer` | `renderer::NkRrViewAdvance` | function |
| `renderer::NkRrVueDepartSiBouge` | `renderer::NkRrViewRestartIfMoved` | function |
| `renderer::NkRrVueEcrire` | `renderer::NkRrViewWrite` | function |
| `renderer::NkRrVueEcrirePng` | `renderer::NkRrViewWritePng` | function |
| `renderer::NkRrVueLire` | `renderer::NkRrViewRead` | function |
| `renderer::NkRrVueOublier` | `renderer::NkRrViewForget` | function |
| `renderer::NkRrVueTailleTravail` | `renderer::NkRrViewWorkSize` | function |
| `renderer::NkSableDeformabiliteDepuisPoids` | `renderer::NkSandDeformabilityFromWeights` | function |
| `renderer::NkSableEcrireSommets` | `renderer::NkSandWriteVertices` | function |
| `renderer::NkSableEmpreinte` | `renderer::NkSandFootprint` | function |
| `renderer::NkSableEmpreinteCapsule` | `renderer::NkSandCapsuleFootprint` | function |
| `renderer::NkSableHauteur` | `renderer::NkSandHeight` | function |
| `renderer::NkSableHauteurCombinee` | `renderer::NkSandCombinedHeight` | function |
| `renderer::NkSableHauteurs` | `renderer::NkSandHeights` | function |
| `renderer::NkSableInitDepuisNiveaux` | `renderer::NkSandInitFromLevels` | function |
| `renderer::NkSablePoserCone` | `renderer::NkSandPlaceCone` | function |
| `renderer::NkSableStatutNom` | `renderer::NkSandStatusName` | function |
| `renderer::NkScCielTypeCosDemiAngle` | `renderer::NkScSkyTypeCosHalfAngle` | function |
| `renderer::NkScCielTypeCouverture` | `renderer::NkScSkyTypeCoverage` | function |
| `renderer::NkScCielTypeLire` | `renderer::NkScSkyTypeRead` | function |
| `renderer::NkScCielTypeNom` | `renderer::NkScSkyTypeName` | function |
| `renderer::NkScPiecesSombres` | `renderer::NkScDarkRooms` | function |
| `renderer::NkScPiecesSombresNombre` | `renderer::NkScDarkRoomCount` | function |
| `renderer::NkSculptMasqueIgnore` | `renderer::NkSculptMaskIgnored` | function |
| `renderer::NkSdCuire` | `renderer::NkSdBake` | function |
| `renderer::NkSdDepuisDemi` | `renderer::NkSdFromHalf` | function |
| `renderer::NkSdVersDemi` | `renderer::NkSdToHalf` | function |
| `renderer::NkSrCote` | `renderer::NkSrSide` | function |
| `renderer::NkSrCuire` | `renderer::NkSrBake` | function |
| `renderer::NkSrEcrire` | `renderer::NkSrWrite` | function |
| `renderer::NkSsrParDefaut` | `renderer::NkSsrDefaults` | function |
| `renderer::NkTaaMasqueFeuillage` | `renderer::NkTaaFoliageMask` | function |
| `renderer::NkTaaVariantesBits` | `renderer::NkTaaVariantBits` | function |
| `renderer::NkTableCubeLire` | `renderer::NkCubeTableRead` | function |
| `renderer::NkTcAttendreEcritures` | `renderer::NkTcWaitWrites` | function |
| `renderer::NkTcBancMilieu` | `renderer::NkTcMediumBench` | function |
| `renderer::NkTcLibererGPU` | `renderer::NkTcReleaseGPU` | function |
| `renderer::NkTcMilieuBoite` | `renderer::NkTcMediumBox` | function |
| `renderer::NkTcPoserLumieres` | `renderer::NkTcSetLights` | function |
| `renderer::NkTcPoserMilieu` | `renderer::NkTcSetMedium` | function |
| `renderer::NkTcRayonsSonde` | `renderer::NkTcProbeRays` | function |
| `renderer::NkTcSondesGPUFinir` | `renderer::NkTcGPUProbesFinish` | function |
| `renderer::NkTcTransmissionRayon` | `renderer::NkTcRayTransmission` | function |
| `renderer::NkTerrainDepuisHeightMap` | `renderer::NkTerrainFromHeightMap` | function |
| `renderer::NkTerrainDepuisNiveaux` | `renderer::NkTerrainFromLevels` | function |
| `renderer::NkTerrainHauteurDepuisNiveau` | `renderer::NkTerrainHeightFromLevel` | function |
| `renderer::NkTerrainLireNiveaux` | `renderer::NkTerrainReadLevels` | function |
| `renderer::NkTerrainPoidsDepuisPente` | `renderer::NkTerrainWeightsFromSlope` | function |
| `renderer::NkTerrainPoidsDuMaillage` | `renderer::NkTerrainMeshWeights` | function |
| `renderer::NkTerrainSplatmapDepuisPoids` | `renderer::NkTerrainSplatmapFromWeights` | function |
| `renderer::NkTerrainStatutNom` | `renderer::NkTerrainStatusName` | function |
| `renderer::NkTrierParProfondeur` | `renderer::NkSortByDepth` | function |
| `renderer::NkTriInsertionReference` | `renderer::NkReferenceInsertionSort` | function |
| `renderer::NkTriStableProfondeurs` | `renderer::NkStableDepthSort` | function |
| `renderer::NkUVRefusName` | `renderer::NkUVRefusalName` | function |
| `renderer::NkVxSondesCuire` | `renderer::NkVxProbesBake` | function |
| `renderer::NkZrCoins` | `renderer::NkZrCorners` | function |
| `renderer::NkZrEcrireLigne` | `renderer::NkZrWriteLine` | function |
| `renderer::NkZrLireLigne` | `renderer::NkZrReadLine` | function |
| `renderer::NkZrLireTexte` | `renderer::NkZrReadText` | function |
| `renderer::NkZrNomDebruitage` | `renderer::NkZrDenoiseName` | function |
| `renderer::NkZrPoids` | `renderer::NkZrWeights` | function |
| `renderer::NkZrResoudre` | `renderer::NkZrSolve` | function |
| `renderer::pontoidn::Liberer` | `renderer::oidnbridge::Release` | function |
| `renderer::matgraph::detail::NkMatEvalCPU::Entree` | `renderer::matgraph::detail::NkMatEvalCPU::Entry` | method |
| `renderer::matgraph::detail::NkMatEvalCPU::Sortie` | `renderer::matgraph::detail::NkMatEvalCPU::Output` | method |
| `renderer::matgraph::NkMatCompileResult::TrouveParam` | `renderer::matgraph::NkMatCompileResult::FindParam` | method |
| `renderer::matgraph::NkMatCompileResult::TrouveSortie` | `renderer::matgraph::NkMatCompileResult::FindOutput` | method |
| `renderer::matgraph::NkMatRegistreProtos::Trouve` | `renderer::matgraph::NkMatRegistreProtos::Found` | method |
| `renderer::matgraph::NkMatRegistreProtos::Vide` | `renderer::matgraph::NkMatRegistreProtos::Empty` | method |
| `renderer::NkCourbeTons::EstIdentite` | `renderer::NkToneCurve::IsIdentity` | method |
| `renderer::NkCourbeTons::Evaluer` | `renderer::NkToneCurve::Evaluate` | method |
| `renderer::NkDenoiserSystem::LibererOIDN` | `renderer::NkDenoiserSystem::ReleaseOIDN` | method |
| `renderer::NkDenoiserSystem::OIDNDisponible` | `renderer::NkDenoiserSystem::OIDNAvailable` | method |
| `renderer::NkEditMesh::CompteTrait` | `renderer::NkEditMesh::CountStroke` | method |
| `renderer::NkEditMesh::CompteTraitInterieur` | `renderer::NkEditMesh::CountInnerStroke` | method |
| `renderer::NkEditMesh::EffaceTrait` | `renderer::NkEditMesh::EraseStroke` | method |
| `renderer::NkEditMesh::FaceSelAJour` | `renderer::NkEditMesh::FaceSelUpToDate` | method |
| `renderer::NkEditMesh::SelectionnerTrait` | `renderer::NkEditMesh::SelectStroke` | method |
| `renderer::NkEditMesh::TraceTrait` | `renderer::NkEditMesh::TraceStroke` | method |
| `renderer::NkEditOverlayStyle::Actif` | `renderer::NkEditOverlayStyle::Active` | method |
| `renderer::NkEditOverlayStyle::DemiMonde` | `renderer::NkEditOverlayStyle::HalfWorld` | method |
| `renderer::NkEnvironmentSystem::AttendreIBL` | `renderer::NkEnvironmentSystem::WaitIBL` | method |
| `renderer::NkEnvironmentSystem::EcrireIBL` | `renderer::NkEnvironmentSystem::WriteIBL` | method |
| `renderer::NkEnvironmentSystem::GetEchelleStockage` | `renderer::NkEnvironmentSystem::GetStorageScale` | method |
| `renderer::NkEnvironmentSystem::GetTableBrdfTraceur` | `renderer::NkEnvironmentSystem::GetTracerBrdfTable` | method |
| `renderer::NkEnvironmentSystem::SetTableBrdfTraceur` | `renderer::NkEnvironmentSystem::SetTracerBrdfTable` | method |
| `renderer::NkEtalonnage::EstNeutre` | `renderer::NkColorGrading::IsNeutral` | method |
| `renderer::NkEtalonnagePixel::Actif` | `renderer::NkColorGradingPixel::Active` | method |
| `renderer::NkFinition::Actif` | `renderer::NkFinish::Active` | method |
| `renderer::NkFluidGrid::AdvectFluxUnePasse` | `renderer::NkFluidGrid::AdvectFluxSinglePass` | method |
| `renderer::NkFluidGrid::AdvectFluxUnePasseLimitee` | `renderer::NkFluidGrid::AdvectFluxSinglePassLimited` | method |
| `renderer::NkMaterial::SetCouleursExactes` | `renderer::NkMaterial::SetExactColors` | method |
| `renderer::NkMaterial::SetDecoupeAlpha` | `renderer::NkMaterial::SetAlphaCutout` | method |
| `renderer::NkMaterial::SetEauDeuxPasses` | `renderer::NkMaterial::SetWaterTwoPasses` | method |
| `renderer::NkMaterial::SetEncre` | `renderer::NkMaterial::SetInk` | method |
| `renderer::NkMaterialInstance::SetCouleursExactes` | `renderer::NkMaterialInstance::SetExactColors` | method |
| `renderer::NkMaterialInstance::SetDecoupeAlpha` | `renderer::NkMaterialInstance::SetAlphaCutout` | method |
| `renderer::NkMaterialInstance::SetEauDeuxPasses` | `renderer::NkMaterialInstance::SetWaterTwoPasses` | method |
| `renderer::NkMaterialInstance::SetEncre` | `renderer::NkMaterialInstance::SetInk` | method |
| `renderer::NkMaterialSystem::InstanceEauDeuxPasses` | `renderer::NkMaterialSystem::InstanceWaterTwoPasses` | method |
| `renderer::NkMaterialSystem::InstanceEncrePx` | `renderer::NkMaterialSystem::InstanceInkPx` | method |
| `renderer::NkMaterialSystem::SetFeuillageCouverture` | `renderer::NkMaterialSystem::SetFoliageCoverage` | method |
| `renderer::NkPostProcessStack::ExpositionLocaleDepuisForce` | `renderer::NkPostProcessStack::LocalExposureFromStrength` | method |
| `renderer::NkPostProcessStack::GammaCouleurLUT` | `renderer::NkPostProcessStack::ColorGammaLUT` | method |
| `renderer::NkPostProcessStack::GammaSortie` | `renderer::NkPostProcessStack::OutputGamma` | method |
| `renderer::NkPostProcessStack::TAAMasqueFeuillage` | `renderer::NkPostProcessStack::TAAFoliageMask` | method |
| `renderer::NkR32Document::AjouterOs` | `renderer::NkR32Document::AddBone` | method |
| `renderer::NkR32Document::FusionnerOs` | `renderer::NkR32Document::MergeBones` | method |
| `renderer::NkR32Document::Trouver` | `renderer::NkR32Document::Find` | method |
| `renderer::NkR32Pile::Ajouter` | `renderer::NkR32Stack::Add` | method |
| `renderer::NkRefletsEcran::JeuSuivant` | `renderer::NkScreenReflections::NextSet` | method |
| `renderer::NkRefletsEcran::TailleDemi` | `renderer::NkScreenReflections::HalfSize` | method |
| `renderer::NkRefletsEcran::TailleNiveau` | `renderer::NkScreenReflections::LevelSize` | method |
| `renderer::NkRender3D::CompositeDessinEncre` | `renderer::NkRender3D::CompositeInkDraw` | method |
| `renderer::NkRender3D::CoupeSsr` | `renderer::NkRender3D::SsrCut` | method |
| `renderer::NkRender3D::DemandeLiaisonsSsr` | `renderer::NkRender3D::RequestSsrBindings` | method |
| `renderer::NkRender3D::EnsureDessinEncrePipeline` | `renderer::NkRender3D::EnsureInkDrawPipeline` | method |
| `renderer::NkRender3D::EnsureDessinMasquePipeline` | `renderer::NkRender3D::EnsureMaskDrawPipeline` | method |
| `renderer::NkRender3D::GetObjetsRefuses` | `renderer::NkRender3D::GetRefusedObjects` | method |
| `renderer::NkRender3D::IsDessinActif` | `renderer::NkRender3D::IsDrawingActive` | method |
| `renderer::NkRender3D::LiaisonsSsrPresentes` | `renderer::NkRender3D::SsrBindingsPresent` | method |
| `renderer::NkRender3D::NoterEncre` | `renderer::NkRender3D::RecordInk` | method |
| `renderer::NkRender3D::ObjetsDisponibles` | `renderer::NkRender3D::AvailableObjects` | method |
| `renderer::NkRender3D::ReconstruirePourSsr` | `renderer::NkRender3D::RebuildForSsr` | method |
| `renderer::NkRender3D::RenderDessinMasque` | `renderer::NkRender3D::RenderDrawingMask` | method |
| `renderer::NkRender3D::SetPoidsRefletF0` | `renderer::NkRender3D::SetReflectionWeightF0` | method |
| `renderer::NkRender3D::SetTableBrdfTraceur` | `renderer::NkRender3D::SetTracerBrdfTable` | method |
| `renderer::NkRender3D::SetTailleRendu` | `renderer::NkRender3D::SetRenderSize` | method |
| `renderer::NkRender3D::SigneYEcran` | `renderer::NkRender3D::ScreenYSign` | method |
| `renderer::NkRenderer::RefletsEcranActifs` | `renderer::NkRenderer::ScreenReflectionsActive` | method |
| `renderer::NkRendererImpl::RefletsEcranActifs` | `renderer::NkRendererImpl::ScreenReflectionsActive` | method |
| `renderer::NkRendererImpl::RemplirBlocSsr` | `renderer::NkRendererImpl::FillSsrBlock` | method |
| `renderer::NkRendererImpl::RenduH` | `renderer::NkRendererImpl::RenderH` | method |
| `renderer::NkRendererImpl::RenduW` | `renderer::NkRendererImpl::RenderW` | method |
| `renderer::NkRenderGraph::ChronoDebutHors` | `renderer::NkRenderGraph::ChronoBeginOutside` | method |
| `renderer::NkRenderGraph::ChronoFinHors` | `renderer::NkRenderGraph::ChronoEndOutside` | method |
| `renderer::NkRrLumiereVive::AJour` | `renderer::NkRrLiveLight::UpToDate` | method |
| `renderer::NkRrLumiereVive::AjouterLuminairesDirects` | `renderer::NkRrLiveLight::AddDirectLuminaires` | method |
| `renderer::NkRrLumiereVive::Attendre` | `renderer::NkRrLiveLight::Wait` | method |
| `renderer::NkRrLumiereVive::AttendreDepuisLaGrille` | `renderer::NkRrLiveLight::WaitFromGrid` | method |
| `renderer::NkRrLumiereVive::Cuire` | `renderer::NkRrLiveLight::Bake` | method |
| `renderer::NkRrLumiereVive::FilsDeCuisson` | `renderer::NkRrLiveLight::BakeThreads` | method |
| `renderer::NkRrLumiereVive::GetBilan` | `renderer::NkRrLiveLight::GetSummary` | method |
| `renderer::NkRrLumiereVive::MemeFond` | `renderer::NkRrLiveLight::SameBackground` | method |
| `renderer::NkRrLumiereVive::Memes` | `renderer::NkRrLiveLight::SameOnes` | method |
| `renderer::NkRrLumiereVive::PoserLuminaire` | `renderer::NkRrLiveLight::PlaceLuminaire` | method |
| `renderer::NkScAttribution::Fermer` | `renderer::NkScAttribution::Close` | method |
| `renderer::NkScAttribution::Ouvrir` | `renderer::NkScAttribution::Open` | method |
| `renderer::NkScAttribution::Repli` | `renderer::NkScAttribution::Fallback` | method |
| `renderer::NkShaderLibrary::SetVariante` | `renderer::NkShaderLibrary::SetVariant` | method |
| `renderer::NkTableCube::Lire` | `renderer::NkTableCube::Read` | method |
| `renderer::NkTerrainParams::DepuisMinMax` | `renderer::NkTerrainParams::FromMinMax` | method |
| `renderer::NkTerrainPoids::Somme` | `renderer::NkTerrainWeights::Sum` | method |
| `renderer::NkTerrainSable::Taille` | `renderer::NkTerrainSand::Size` | method |
| `renderer::NkTerrainSable::Valide` | `renderer::NkTerrainSand::Valid` | method |
| `renderer::NkTextureAssetIO::CompteRepliDit` | `renderer::NkTextureAssetIO::ReportedFallbackCount` | method |
| `renderer::NkTextureCache::Actif` | `renderer::NkTextureCache::Active` | method |
| `renderer::NkTextureCache::AjouterMsDecodage` | `renderer::NkTextureCache::AddDecodeMs` | method |
| `renderer::NkTextureCache::AjouterMsLecture` | `renderer::NkTextureCache::AddReadMs` | method |
| `renderer::NkTextureCache::AjouterMsTeleversement` | `renderer::NkTextureCache::AddUploadMs` | method |
| `renderer::NkTextureCache::Chemin` | `renderer::NkTextureCache::Path` | method |
| `renderer::NkTextureCache::CompterRefus` | `renderer::NkTextureCache::CountRefusal` | method |
| `renderer::NkTextureCache::CompterTouche` | `renderer::NkTextureCache::CountHit` | method |
| `renderer::NkTextureCache::DerniereDecision` | `renderer::NkTextureCache::LastDecision` | method |
| `renderer::NkTextureCache::Ecrire` | `renderer::NkTextureCache::Write` | method |
| `renderer::NkTextureCache::Empreinte` | `renderer::NkTextureCache::Fingerprint` | method |
| `renderer::NkTextureCache::MsLecture` | `renderer::NkTextureCache::MsRead` | method |
| `renderer::NkTextureCache::NoterDecision` | `renderer::NkTextureCache::RecordDecision` | method |
| `renderer::NkTextureCache::OctetsLus` | `renderer::NkTextureCache::BytesRead` | method |
| `renderer::NkTextureCache::Racine` | `renderer::NkTextureCache::Root` | method |
| `renderer::NkTextureCache::Refus` | `renderer::NkTextureCache::Refusal` | method |
| `renderer::NkTextureCache::Touches` | `renderer::NkTextureCache::Hits` | method |
| `renderer::NkTextureCache::Vider` | `renderer::NkTextureCache::Clear` | method |
| `renderer::NkTextureLibrary::CuireDansLeCache` | `renderer::NkTextureLibrary::BakeIntoCache` | method |
| `renderer::NkTextureLibrary::FormatGpuDepuisCode` | `renderer::NkTextureLibrary::GpuFormatFromCode` | method |
| `renderer::NkTextureLibrary::OctetsChaine` | `renderer::NkTextureLibrary::StringBytes` | method |
| `renderer::NkTextureLibrary::ReglagesDepuisOptions` | `renderer::NkTextureLibrary::SettingsFromOptions` | method |
| `renderer::NkVirtualShadowMaps::AllocSlotsUne` | `renderer::NkVirtualShadowMaps::AllocSlotsOne` | method |
| `renderer::NkVoxelAOSystem::Attendre` | `renderer::NkVoxelAOSystem::Wait` | method |
| `renderer::NkVoxelAOSystem::ConstruireAtlas` | `renderer::NkVoxelAOSystem::BuildAtlas` | method |
| `renderer::NkVoxelAOSystem::GetCouvertureTriangles` | `renderer::NkVoxelAOSystem::GetTriangleCoverage` | method |
| `renderer::NkVoxelAOSystem::GetLastRebondsEmpreinte` | `renderer::NkVoxelAOSystem::GetLastBouncesFingerprint` | method |
| `renderer::NkVoxelAOSystem::Groupe` | `renderer::NkVoxelAOSystem::Group` | method |
| `renderer::NkVoxelAOSystem::LargeurTexture` | `renderer::NkVoxelAOSystem::TextureWidth` | method |
| `renderer::NkVoxelAOSystem::MemeLumiere` | `renderer::NkVoxelAOSystem::SameLight` | method |
| `renderer::NkVoxelAOSystem::MemesLumieres` | `renderer::NkVoxelAOSystem::SameLights` | method |
| `renderer::NkVoxelAOSystem::OctetsTranche` | `renderer::NkVoxelAOSystem::SliceBytes` | method |
| `renderer::NkVoxelAOSystem::OpaciteAuPoint` | `renderer::NkVoxelAOSystem::OpacityAtPoint` | method |
| `renderer::NkVoxelAOSystem::OpaciteCPU` | `renderer::NkVoxelAOSystem::CPUOpacity` | method |
| `renderer::NkVoxelAOSystem::PoserAttente` | `renderer::NkVoxelAOSystem::SetPending` | method |
| `renderer::NkVoxelAOSystem::SetCouverture` | `renderer::NkVoxelAOSystem::SetCoverage` | method |
| `renderer::NkVoxelAOSystem::SetFiltre` | `renderer::NkVoxelAOSystem::SetFilter` | method |
| `renderer::NkVoxelAOSystem::SetGroupe` | `renderer::NkVoxelAOSystem::SetGroup` | method |
| `renderer::NkVoxelAOSystem::SetNiveaux` | `renderer::NkVoxelAOSystem::SetLevels` | method |
| `renderer::NkVoxelAOSystem::VersLumiere` | `renderer::NkVoxelAOSystem::TowardLight` | method |
| `renderer::NkVoxelRayons::Libre` | `renderer::NkVoxelRadii::Free` | method |
| `renderer::NkVoxelRayons::SolDehors` | `renderer::NkVoxelRadii::GroundOutside` | method |
| `renderer::NkVoxelRayons::Tirer` | `renderer::NkVoxelRadii::Draw` | method |
| `renderer::NkVxCiel::Lire` | `renderer::NkVxSky::Read` | method |
| `renderer::matgraph::detail::MatProtoDyn::noms` | `renderer::matgraph::detail::MatProtoDyn::names` | field |
| `renderer::matgraph::detail::NkMatEtageSortie::cle` | `renderer::matgraph::detail::NkMatOutputStage::key` | field |
| `renderer::matgraph::detail::NkMatEvalCPU::erreur` | `renderer::matgraph::detail::NkMatEvalCPU::error` | field |
| `renderer::matgraph::detail::NkMatNoeudIndisponible::cle` | `renderer::matgraph::detail::NkMatUnavailableNode::key` | field |
| `renderer::matgraph::NkMatCanal::cle` | `renderer::matgraph::NkMatChannel::key` | field |
| `renderer::matgraph::NkMatCompileOptions::sortieParPixel` | `renderer::matgraph::NkMatCompileOptions::outputPerPixel` | field |
| `renderer::matgraph::NkMatCompileResult::jeton` | `renderer::matgraph::NkMatCompileResult::token` | field |
| `renderer::matgraph::NkMatCompileResult::paramsTaille` | `renderer::matgraph::NkMatCompileResult::sizeParams` | field |
| `renderer::matgraph::NkMatOperation::cle` | `renderer::matgraph::NkMatOperation::key` | field |
| `renderer::matgraph::NkMatParamExpose::borneMax` | `renderer::matgraph::NkMatParamExpose::maxBound` | field |
| `renderer::matgraph::NkMatParamExpose::borneMin` | `renderer::matgraph::NkMatParamExpose::minBound` | field |
| `renderer::matgraph::NkMatParamExpose::decalage` | `renderer::matgraph::NkMatParamExpose::offset` | field |
| `renderer::matgraph::NkMatParamExpose::defaut` | `renderer::matgraph::NkMatParamExpose::fallback` | field |
| `renderer::matgraph::NkMatParamExpose::nom` | `renderer::matgraph::NkMatParamExpose::name` | field |
| `renderer::matgraph::NkMatParamExpose::prise` | `renderer::matgraph::NkMatParamExpose::socket` | field |
| `renderer::matgraph::NkMatParamExpose::remplissageAvant` | `renderer::matgraph::NkMatParamExpose::fillBefore` | field |
| `renderer::matgraph::NkMatParamExpose::taille` | `renderer::matgraph::NkMatParamExpose::size` | field |
| `renderer::matgraph::NkMatSocketDecl::constanteSeulement` | `renderer::matgraph::NkMatSocketDecl::constantOnly` | field |
| `renderer::matgraph::NkMatSortieMateriau::composantes` | `renderer::matgraph::NkMatMaterialOutput::components` | field |
| `renderer::matgraph::NkMatSortieMateriau::nom` | `renderer::matgraph::NkMatMaterialOutput::name` | field |
| `renderer::matgraph::NkMatSortieMateriau::valeur` | `renderer::matgraph::NkMatMaterialOutput::value` | field |
| `renderer::matgraph::NkMatSortieMateriau::valeurConnue` | `renderer::matgraph::NkMatMaterialOutput::knownValue` | field |
| `renderer::NkAdCritere::plancher` | `renderer::NkAdCriterion::floorValue` | field |
| `renderer::NkAdCritere::seuil` | `renderer::NkAdCriterion::threshold` | field |
| `renderer::NkAmbiance::cle` | `renderer::NkAmbiance::key` | field |
| `renderer::NkAmbiance::nom` | `renderer::NkAmbiance::name` | field |
| `renderer::NkAmbiance::sppMinTraceur` | `renderer::NkAmbiance::tracerMinSpp` | field |
| `renderer::NkArgileReglages::cle` | `renderer::NkClaySettings::key` | field |
| `renderer::NkArgileReglages::gris` | `renderer::NkClaySettings::grey` | field |
| `renderer::NkClMaillage::exclu` | `renderer::NkClMesh::excluded` | field |
| `renderer::NkClRect::tranche` | `renderer::NkClRect::slice` | field |
| `renderer::NkClReglages::diagRayon` | `renderer::NkClSettings::radiusDiagnostic` | field |
| `renderer::NkClReglages::rayons` | `renderer::NkClSettings::rays` | field |
| `renderer::NkClReglages::seuil` | `renderer::NkClSettings::threshold` | field |
| `renderer::NkClStats::msFin` | `renderer::NkClStats::msEnd` | field |
| `renderer::NkClStats::rayonsDirect` | `renderer::NkClStats::directRays` | field |
| `renderer::NkClStats::rayonsIndirect` | `renderer::NkClStats::indirectRays` | field |
| `renderer::NkCreatureCriteres::ecartSymetrie` | `renderer::NkCreatureCriteria::symmetryDeviation` | field |
| `renderer::NkCreatureCriteres::perteVolume` | `renderer::NkCreatureCriteria::volumeLoss` | field |
| `renderer::NkCreatureMesure::areteSansMiroirOs` | `renderer::NkCreatureMetrics::edgeWithoutBoneMirror` | field |
| `renderer::NkCreatureMesure::aretesBord` | `renderer::NkCreatureMetrics::boundaryEdges` | field |
| `renderer::NkCreatureMesure::aretesSansMiroir` | `renderer::NkCreatureMetrics::edgesWithoutMirror` | field |
| `renderer::NkCreatureMesure::articulationPerte` | `renderer::NkCreatureMetrics::jointLoss` | field |
| `renderer::NkCreatureMesure::articulationPire` | `renderer::NkCreatureMetrics::worstJoint` | field |
| `renderer::NkCreatureMesure::composantes` | `renderer::NkCreatureMetrics::components` | field |
| `renderer::NkCreatureMesure::ecartSymetrie` | `renderer::NkCreatureMetrics::symmetryDeviation` | field |
| `renderer::NkCreatureMesure::perteVolumeLocaleLineaire` | `renderer::NkCreatureMetrics::linearLocalVolumeLoss` | field |
| `renderer::NkCreatureMesure::perteVolumeLocalePire` | `renderer::NkCreatureMetrics::worstLocalVolumeLoss` | field |
| `renderer::NkCreatureMesure::perteVolumeTotalePire` | `renderer::NkCreatureMetrics::worstTotalVolumeLoss` | field |
| `renderer::NkCreatureMesure::pliuresPire` | `renderer::NkCreatureMetrics::worstFolds` | field |
| `renderer::NkCreatureMesure::sommeAttendue` | `renderer::NkCreatureMetrics::expectedSum` | field |
| `renderer::NkCreatureMesure::sommeEcarts` | `renderer::NkCreatureMetrics::deviationSum` | field |
| `renderer::NkCreatureVolume::avant` | `renderer::NkCreatureVolume::before` | field |
| `renderer::NkCreatureVolume::decalageAvant` | `renderer::NkCreatureVolume::offsetBefore` | field |
| `renderer::NkCreatureVolume::demiAxeAvant` | `renderer::NkCreatureVolume::forwardHalfAxis` | field |
| `renderer::NkCreatureVolume::demiAxeLong` | `renderer::NkCreatureVolume::longHalfAxis` | field |
| `renderer::NkCreatureVolume::demiAxeTravers` | `renderer::NkCreatureVolume::crossHalfAxis` | field |
| `renderer::NkCreatureVolume::nom` | `renderer::NkCreatureVolume::name` | field |
| `renderer::NkCreatureVolumesRapport::deplacementMax` | `renderer::NkCreatureVolumesReport::maxDisplacement` | field |
| `renderer::NkDenoiseBilan::fait` | `renderer::NkDenoiseSummary::done` | field |
| `renderer::NkDenoiseBilan::msFiltre` | `renderer::NkDenoiseSummary::msFilter` | field |
| `renderer::NkDenoiseBilan::peripherique` | `renderer::NkDenoiseSummary::device` | field |
| `renderer::NkDenoiseBilan::raison` | `renderer::NkDenoiseSummary::reason` | field |
| `renderer::NkDenoiseImage::couleur` | `renderer::NkDenoiseImage::color` | field |
| `renderer::NkDenoiseImage::echelle` | `renderer::NkDenoiseImage::scale` | field |
| `renderer::NkDenoiseImage::hauteur` | `renderer::NkDenoiseImage::height` | field |
| `renderer::NkDenoiseImage::largeur` | `renderer::NkDenoiseImage::width` | field |
| `renderer::NkDenoiseImage::normale` | `renderer::NkDenoiseImage::normal` | field |
| `renderer::NkDenoiseImage::sortie` | `renderer::NkDenoiseImage::output` | field |
| `renderer::NkEditMesh::Face::trait` | `renderer::NkEditMesh::Face::stroke` | field |
| `renderer::NkEditMesh::FaceAttrib::trait` | `renderer::NkEditMesh::FaceAttrib::stroke` | field |
| `renderer::NkEmBfpPhases::appels` | `renderer::NkEmBfpPhases::calls` | field |
| `renderer::NkEmIpPhases::appels` | `renderer::NkEmIpPhases::calls` | field |
| `renderer::NkEmIpPhases::compactFait` | `renderer::NkEmIpPhases::compactDone` | field |
| `renderer::NkEmIpPhases::compactRien` | `renderer::NkEmIpPhases::compactNothing` | field |
| `renderer::NkEnvironmentSystem::mDiffere` | `renderer::NkEnvironmentSystem::mDeferred` | field |
| `renderer::NkEnvironmentSystem::mEchelleStockage` | `renderer::NkEnvironmentSystem::mStorageScale` | field |
| `renderer::NkEnvironmentSystem::mEcritureDifferee` | `renderer::NkEnvironmentSystem::mDeferredWrite` | field |
| `renderer::NkEnvironmentSystem::mLutGardeeTraceur` | `renderer::NkEnvironmentSystem::mTracerKeptLut` | field |
| `renderer::NkEnvironmentSystem::mLutTaille` | `renderer::NkEnvironmentSystem::mLutSize` | field |
| `renderer::NkEnvironmentSystem::mTableBrdfTraceur` | `renderer::NkEnvironmentSystem::mTracerBrdfTable` | field |
| `renderer::NkEtalonnage::cadre` | `renderer::NkColorGrading::frame` | field |
| `renderer::NkEtalonnage::courbe` | `renderer::NkColorGrading::curve` | field |
| `renderer::NkEtalonnage::courbeCanal` | `renderer::NkColorGrading::channelCurve` | field |
| `renderer::NkEtalonnage::courbeS` | `renderer::NkColorGrading::sCurve` | field |
| `renderer::NkEtalonnage::ombresSeuil` | `renderer::NkColorGrading::shadowsThreshold` | field |
| `renderer::NkEtalonnage::releve` | `renderer::NkColorGrading::report` | field |
| `renderer::NkEtalonnagePixel::cadre` | `renderer::NkColorGradingPixel::frame` | field |
| `renderer::NkFamilleParams::famille` | `renderer::NkFamilyParams::family` | field |
| `renderer::NkFamilleParams::hauteur` | `renderer::NkFamilyParams::height` | field |
| `renderer::NkFamilleParams::largeur` | `renderer::NkFamilyParams::width` | field |
| `renderer::NkFamilleParams::nombre` | `renderer::NkFamilyParams::number` | field |
| `renderer::NkFamilleParams::profondeur` | `renderer::NkFamilyParams::depth` | field |
| `renderer::NkFamillePiece::liaison` | `renderer::NkFamilyPart::binding` | field |
| `renderer::NkFamillePiece::nom` | `renderer::NkFamilyPart::name` | field |
| `renderer::NkFilmRendu::actif` | `renderer::NkRenderFilm::active` | field |
| `renderer::NkFinition::bloomRayon` | `renderer::NkFinish::bloomRadius` | field |
| `renderer::NkFinition::bloomSeuil` | `renderer::NkFinish::bloomThreshold` | field |
| `renderer::NkFluidGridParams::temoinsMesure` | `renderer::NkFluidGridParams::measureControls` | field |
| `renderer::NkFluidGridStats::temoinsEteints` | `renderer::NkFluidGridStats::controlsOff` | field |
| `renderer::NkGLTFAnimChannel::interpFichier` | `renderer::NkGLTFAnimChannel::fileInterp` | field |
| `renderer::NkHosekCiel::echelle` | `renderer::NkHosekSky::scale` | field |
| `renderer::NkHosekCiel::fondu` | `renderer::NkHosekSky::fade` | field |
| `renderer::NkHosekCiel::versSoleil` | `renderer::NkHosekSky::towardSun` | field |
| `renderer::NkIsolesParams::ecartsTypes` | `renderer::NkIsolesParams::standardDeviations` | field |
| `renderer::NkIsolesParams::voisins` | `renderer::NkIsolesParams::neighbors` | field |
| `renderer::NkIsolesRapport::ecartType` | `renderer::NkIsolatedReport::standardDeviation` | field |
| `renderer::NkIsolesRapport::moyenne` | `renderer::NkIsolatedReport::mean` | field |
| `renderer::NkIsolesRapport::seuil` | `renderer::NkIsolatedReport::threshold` | field |
| `renderer::NkLissageAretesParams::rayonSpatial` | `renderer::NkEdgeSmoothingParams::spatialRadius` | field |
| `renderer::NkLissageRapport::deplacementMoyen` | `renderer::NkSmoothingReport::meanDisplacement` | field |
| `renderer::NkMaskAllParams::poids` | `renderer::NkMaskAllParams::weights` | field |
| `renderer::NkMaterialInstance::mEauDeuxPasses` | `renderer::NkMaterialInstance::mWaterTwoPasses` | field |
| `renderer::NkMaterialInstance::mOutlineDemande` | `renderer::NkMaterialInstance::mOutlineRequested` | field |
| `renderer::NkMaterialSystem::mFeuillageCouverture` | `renderer::NkMaterialSystem::mFoliageCoverage` | field |
| `renderer::NkMatiereParams::couleurPropre` | `renderer::NkProcMaterialParams::ownColor` | field |
| `renderer::NkMatiereParams::nom` | `renderer::NkProcMaterialParams::name` | field |
| `renderer::NkMatiereParams::tuileM` | `renderer::NkProcMaterialParams::tileM` | field |
| `renderer::NkMLSRapport::deplacementMoyen` | `renderer::NkMLSReport::meanDisplacement` | field |
| `renderer::NkMLSRapport::rayon` | `renderer::NkMLSReport::radius` | field |
| `renderer::NkMLSRapport::tropPeuDeVoisins` | `renderer::NkMLSReport::tooFewNeighbors` | field |
| `renderer::NkPhotoJeu::couleur` | `renderer::NkPhotoSet::color` | field |
| `renderer::NkPhotoJeu::echelle` | `renderer::NkPhotoSet::scale` | field |
| `renderer::NkPhotoJeu::normale` | `renderer::NkPhotoSet::normal` | field |
| `renderer::NkPostConfig::bloomRayonTraceur` | `renderer::NkPostConfig::tracerBloomRadius` | field |
| `renderer::NkPostConfig::contactRayon` | `renderer::NkPostConfig::contactRadius` | field |
| `renderer::NkPostConfig::courbe` | `renderer::NkPostConfig::curve` | field |
| `renderer::NkPostConfig::styleRendu` | `renderer::NkPostConfig::renderLook` | field |
| `renderer::NkPostConfig::taaVariantes` | `renderer::NkPostConfig::taaVariants` | field |
| `renderer::NkPostProcessStack::mLUTRacine` | `renderer::NkPostProcessStack::mRootLUT` | field |
| `renderer::NkPostProcessStack::mPipeFilmCopie` | `renderer::NkPostProcessStack::mPipeFilmCopy` | field |
| `renderer::NkProjectionMLSParams::ordre` | `renderer::NkProjectionMLSParams::order` | field |
| `renderer::NkProjectionMLSParams::rayonRelatif` | `renderer::NkProjectionMLSParams::relativeRadius` | field |
| `renderer::NkR32AdresseSommet::anneau` | `renderer::NkR32VertexAddress::ring` | field |
| `renderer::NkR32AdresseSommet::chaine` | `renderer::NkR32VertexAddress::chain` | field |
| `renderer::NkR32AdresseSommet::estBoucle` | `renderer::NkR32VertexAddress::isLoop` | field |
| `renderer::NkR32Clef::hauteur` | `renderer::NkR32Clef::height` | field |
| `renderer::NkR32Clef::largeur` | `renderer::NkR32Clef::width` | field |
| `renderer::NkR32Confirmation::ancien` | `renderer::NkR32Confirmation::old` | field |
| `renderer::NkR32Confirmation::estAccepte` | `renderer::NkR32Confirmation::isAccepted` | field |
| `renderer::NkR32Confirmation::nouveau` | `renderer::NkR32Confirmation::fresh` | field |
| `renderer::NkR32Document::largeurPli` | `renderer::NkR32Document::creaseWidth` | field |
| `renderer::NkR32Document::nom` | `renderer::NkR32Document::name` | field |
| `renderer::NkR32Etat::groupes` | `renderer::NkR32State::groups` | field |
| `renderer::NkR32Etat::journal` | `renderer::NkR32State::logOnce` | field |
| `renderer::NkR32Groupe::nom` | `renderer::NkR32Group::name` | field |
| `renderer::NkR32Lignee::refApres` | `renderer::NkR32Lineage::refAfter` | field |
| `renderer::NkR32Lignee::refAvant` | `renderer::NkR32Lineage::refBefore` | field |
| `renderer::NkR32Lignee::versionApres` | `renderer::NkR32Lineage::versionAfter` | field |
| `renderer::NkR32Lignee::versionAvant` | `renderer::NkR32Lineage::versionBefore` | field |
| `renderer::NkR32Operation::cible` | `renderer::NkR32Operation::target` | field |
| `renderer::NkR32Operation::groupe` | `renderer::NkR32Operation::group` | field |
| `renderer::NkR32Operation::valeur` | `renderer::NkR32Operation::value` | field |
| `renderer::NkR32Operation::valeur2` | `renderer::NkR32Operation::value2` | field |
| `renderer::NkR32Os::longueur` | `renderer::NkR32Bone::length` | field |
| `renderer::NkR32Os::nom` | `renderer::NkR32Bone::name` | field |
| `renderer::NkR32Os::racine` | `renderer::NkR32Bone::root` | field |
| `renderer::NkR32Os::rayon0` | `renderer::NkR32Bone::radius0` | field |
| `renderer::NkR32Os::rayon1` | `renderer::NkR32Bone::radius1` | field |
| `renderer::NkR32Repere::longueur` | `renderer::NkR32Frame::length` | field |
| `renderer::NkR32Repere::racine` | `renderer::NkR32Frame::root` | field |
| `renderer::NkRefletsEcran::BlocPasse::demi` | `renderer::NkScreenReflections::PassBlock::half` | field |
| `renderer::NkRefletsEcran::BlocPasse::vpAvant` | `renderer::NkScreenReflections::PassBlock::vpBefore` | field |
| `renderer::NkRefletsEcran::mEchecPasseSignale` | `renderer::NkScreenReflections::mPassFailureReported` | field |
| `renderer::NkRefletsEcran::mEchecSignale` | `renderer::NkScreenReflections::mFailureReported` | field |
| `renderer::NkRefletsEcran::mJeuxNiv` | `renderer::NkScreenReflections::mLevelSets` | field |
| `renderer::NkRefletsEcran::mJeuxPasse` | `renderer::NkScreenReflections::mPassSets` | field |
| `renderer::NkRefletsEcran::mJeuxPrep` | `renderer::NkScreenReflections::mPrepSets` | field |
| `renderer::NkRender3D::mDebugTris` | `renderer::NkRender3D::mDebugTriangles` | field |
| `renderer::NkRender3D::mDessinActif` | `renderer::NkRender3D::mDrawingActive` | field |
| `renderer::NkRender3D::mDessinEncrePipeline` | `renderer::NkRender3D::mInkDrawPipeline` | field |
| `renderer::NkRender3D::mDessinEncreRP` | `renderer::NkRender3D::mInkDrawRP` | field |
| `renderer::NkRender3D::mDessinEncreShader` | `renderer::NkRender3D::mInkDrawShader` | field |
| `renderer::NkRender3D::mDessinInterieurPx` | `renderer::NkRender3D::mDrawingInnerPx` | field |
| `renderer::NkRender3D::mDessinMasquePipeline` | `renderer::NkRender3D::mMaskDrawPipeline` | field |
| `renderer::NkRender3D::mDessinMasqueRP` | `renderer::NkRender3D::mMaskDrawRP` | field |
| `renderer::NkRender3D::mDessinMasqueShader` | `renderer::NkRender3D::mMaskDrawShader` | field |
| `renderer::NkRender3D::mDessinRayonPx` | `renderer::NkRender3D::mDrawingRadiusPx` | field |
| `renderer::NkRender3D::mMotionMasqueEssaye` | `renderer::NkRender3D::mMotionMaskTried` | field |
| `renderer::NkRender3D::mMotionMasquePipeline` | `renderer::NkRender3D::mMotionMaskPipeline` | field |
| `renderer::NkRender3D::mMotionMasqueShader` | `renderer::NkRender3D::mMotionMaskShader` | field |
| `renderer::NkRender3D::mObjetsRefuses` | `renderer::NkRender3D::mRefusedObjects` | field |
| `renderer::NkRender3D::mOmbreSlots` | `renderer::NkRender3D::mShadowSlots` | field |
| `renderer::NkRender3D::mPoidsRefletF0` | `renderer::NkRender3D::mReflectionWeightF0` | field |
| `renderer::NkRender3D::mRenduH` | `renderer::NkRender3D::mRenderH` | field |
| `renderer::NkRender3D::mRenduW` | `renderer::NkRender3D::mRenderW` | field |
| `renderer::NkRender3D::mSondesCarte` | `renderer::NkRender3D::mProbesCard` | field |
| `renderer::NkRender3D::mSondesDerniere` | `renderer::NkRender3D::mProbesLast` | field |
| `renderer::NkRender3D::mSondesVide` | `renderer::NkRender3D::mProbesEmpty` | field |
| `renderer::NkRender3D::mSondesVideSamp` | `renderer::NkRender3D::mProbesEmptySamp` | field |
| `renderer::NkRender3D::mSsrActif` | `renderer::NkRender3D::mSsrActive` | field |
| `renderer::NkRender3D::mSsrCibles` | `renderer::NkRender3D::mSsrTargets` | field |
| `renderer::NkRender3D::mSsrGeoActif` | `renderer::NkRender3D::mSsrGeoActive` | field |
| `renderer::NkRender3D::mSsrGeoObjets` | `renderer::NkRender3D::mSsrGeoObjects` | field |
| `renderer::NkRender3D::mSsrLiaisonsCreees` | `renderer::NkRender3D::mSsrBindingsCreated` | field |
| `renderer::NkRender3D::mSsrLiaisonsDemandees` | `renderer::NkRender3D::mSsrBindingsRequested` | field |
| `renderer::NkRender3D::mSsrLie` | `renderer::NkRender3D::mSsrBound` | field |
| `renderer::NkRendererImpl::mAgrandirActif` | `renderer::NkRendererImpl::mUpscaleActive` | field |
| `renderer::NkRendererImpl::mEtatReactifDit` | `renderer::NkRendererImpl::mReactiveStateReported` | field |
| `renderer::NkRendererImpl::mFilmDansGraphe` | `renderer::NkRendererImpl::mFilmInGraph` | field |
| `renderer::NkRendererImpl::mMasqueReactifPose` | `renderer::NkRendererImpl::mReactiveMaskSet` | field |
| `renderer::NkRendererImpl::mMsaaActif` | `renderer::NkRendererImpl::mMsaaActive` | field |
| `renderer::NkRendererImpl::mRenduH` | `renderer::NkRendererImpl::mRenderH` | field |
| `renderer::NkRendererImpl::mRenduW` | `renderer::NkRendererImpl::mRenderW` | field |
| `renderer::NkRendererImpl::mSsrActif` | `renderer::NkRendererImpl::mSsrActive` | field |
| `renderer::NkRendererImpl::mSsrHistValide` | `renderer::NkRendererImpl::mSsrHistValid` | field |
| `renderer::NkRendererImpl::mSsrVPAvant` | `renderer::NkRendererImpl::mSsrPreviousVP` | field |
| `renderer::NkRrBilanChargement::actif` | `renderer::NkRrLoadSummary::active` | field |
| `renderer::NkRrBilanChargement::bloc` | `renderer::NkRrLoadSummary::block` | field |
| `renderer::NkRrBilanChargement::fichier` | `renderer::NkRrLoadSummary::file` | field |
| `renderer::NkRrBilanChargement::lecture` | `renderer::NkRrLoadSummary::reading` | field |
| `renderer::NkRrBilanCuisson::carte` | `renderer::NkRrBakeSummary::map` | field |
| `renderer::NkRrBilanCuisson::fichier` | `renderer::NkRrBakeSummary::file` | field |
| `renderer::NkRrChoixSondes::fondu` | `renderer::NkRrProbeChoice::fade` | field |
| `renderer::NkRrChoixSondes::fonduAo` | `renderer::NkRrProbeChoice::aoFade` | field |
| `renderer::NkRrEffetAmbiance::cle` | `renderer::NkRrAmbianceEffect::key` | field |
| `renderer::NkRrEffetAmbiance::sansCiel` | `renderer::NkRrAmbianceEffect::withoutSky` | field |
| `renderer::NkRrEffetAmbiance::sansEmission` | `renderer::NkRrAmbianceEffect::withoutEmission` | field |
| `renderer::NkRrEffetAmbiance::sansSoleil` | `renderer::NkRrAmbianceEffect::withoutSun` | field |
| `renderer::NkRrEffetAmbiance::sppMinTraceur` | `renderer::NkRrAmbianceEffect::tracerMinSpp` | field |
| `renderer::NkRrEmpreinte::milieu` | `renderer::NkRrFingerprint::middle` | field |
| `renderer::NkRrGrille::couverture` | `renderer::NkRrGrid::coverage` | field |
| `renderer::NkRrGrille::echelle` | `renderer::NkRrGrid::scale` | field |
| `renderer::NkRrGrille::filtre` | `renderer::NkRrGrid::filter` | field |
| `renderer::NkRrGrille::niveaux` | `renderer::NkRrGrid::levels` | field |
| `renderer::NkRrGrille::pasOmbre` | `renderer::NkRrGrid::shadowStep` | field |
| `renderer::NkRrLumierePrecalculee::actif` | `renderer::NkRrBakedLight::active` | field |
| `renderer::NkRrLumierePrecalculee::blocs` | `renderer::NkRrBakedLight::blocks` | field |
| `renderer::NkRrLumierePrecalculee::fichier` | `renderer::NkRrBakedLight::file` | field |
| `renderer::NkRrLumierePrecalculee::rayons` | `renderer::NkRrBakedLight::rays` | field |
| `renderer::NkRrLumiereVive::Bilan::cuissonS` | `renderer::NkRrLiveLight::Summary::bakeSeconds` | field |
| `renderer::NkRrLumiereVive::Bilan::pireEtape` | `renderer::NkRrLiveLight::Summary::worstStep` | field |
| `renderer::NkRrLumiereVive::Bilan::pireMs` | `renderer::NkRrLiveLight::Summary::worstMs` | field |
| `renderer::NkRrLumiereVive::Bilan::retours` | `renderer::NkRrLiveLight::Summary::readbacks` | field |
| `renderer::NkRrLumiereVive::Etat::connu` | `renderer::NkRrLiveLight::State::known` | field |
| `renderer::NkRrLumiereVive::mAJour` | `renderer::NkRrLiveLight::mUpToDate` | field |
| `renderer::NkRrLumiereVive::mApplique` | `renderer::NkRrLiveLight::mApplied` | field |
| `renderer::NkRrLumiereVive::mBilan` | `renderer::NkRrLiveLight::mSummary` | field |
| `renderer::NkRrLumiereVive::mBilanVx` | `renderer::NkRrLiveLight::mSummaryVx` | field |
| `renderer::NkRrLumiereVive::mDemande` | `renderer::NkRrLiveLight::mRequest` | field |
| `renderer::NkRrLumiereVive::mFini` | `renderer::NkRrLiveLight::mFinished` | field |
| `renderer::NkRrLumiereVive::mGroupe` | `renderer::NkRrLiveLight::mGroup` | field |
| `renderer::NkRrLumiereVive::mRefusee` | `renderer::NkRrLiveLight::mRefused` | field |
| `renderer::NkRrLumiereVive::mRendu` | `renderer::NkRrLiveLight::mRender` | field |
| `renderer::NkRrLumiereVive::mTrancheGrille` | `renderer::NkRrLiveLight::mGridSlice` | field |
| `renderer::NkRrLumiereVive::mTrancheSondes` | `renderer::NkRrLiveLight::mProbeSlice` | field |
| `renderer::NkRrMatiere::eauDeuxPasses` | `renderer::NkRrMaterial::waterTwoPasses` | field |
| `renderer::NkRrMatiere::forceNormale` | `renderer::NkRrMaterial::normalStrength` | field |
| `renderer::NkRrMatiere::ombre` | `renderer::NkRrMaterial::shadow` | field |
| `renderer::NkRrMorceau::exclu` | `renderer::NkRrPiece::excluded` | field |
| `renderer::NkRrMorceau::moyenne` | `renderer::NkRrPiece::mean` | field |
| `renderer::NkRrMorceau::nom` | `renderer::NkRrPiece::name` | field |
| `renderer::NkRrMorceau::opacite` | `renderer::NkRrPiece::opacity` | field |
| `renderer::NkRrNuitTempsReel::fond` | `renderer::NkRrRealtimeNight::background` | field |
| `renderer::NkRrNuitTempsReel::fondNuit` | `renderer::NkRrRealtimeNight::nightBackground` | field |
| `renderer::NkRrReglagesImage::Brume::couleur` | `renderer::NkRrImageSettings::Brume::color` | field |
| `renderer::NkRrReglagesImage::Brume::debut` | `renderer::NkRrImageSettings::Brume::begin` | field |
| `renderer::NkRrReglagesImage::Brume::fin` | `renderer::NkRrImageSettings::Brume::end` | field |
| `renderer::NkRrReglagesImage::fond` | `renderer::NkRrImageSettings::background` | field |
| `renderer::NkRrReglagesImage::Ombres::tuile` | `renderer::NkRrImageSettings::Ombres::tile` | field |
| `renderer::NkRrReglagesImage::tableBrdfTraceur` | `renderer::NkRrImageSettings::tracerBrdfTable` | field |
| `renderer::NkRrReglagesPrecalcul::rayons` | `renderer::NkRrPrecomputeSettings::rays` | field |
| `renderer::NkRrReglagesPrecalcul::refletsRayons` | `renderer::NkRrPrecomputeSettings::reflectionRays` | field |
| `renderer::NkRrScenePreparee::morceaux` | `renderer::NkRrPreparedScene::pieces` | field |
| `renderer::NkRrSoleilTempsReel::couleur` | `renderer::NkRrRealtimeSun::color` | field |
| `renderer::NkRrSondesDemande::reglages` | `renderer::NkRrProbesRequest::settings` | field |
| `renderer::NkRrSurface::exclu` | `renderer::NkRrSurface::excluded` | field |
| `renderer::NkRrVue::cible` | `renderer::NkRrView::target` | field |
| `renderer::NkRrVue::haut` | `renderer::NkRrView::top` | field |
| `renderer::NkRrVueProgressive::ecrit8` | `renderer::NkRrProgressiveView::written8` | field |
| `renderer::NkRrVueProgressive::graine` | `renderer::NkRrProgressiveView::seed` | field |
| `renderer::NkScArchviz::piecesParNom` | `renderer::NkScArchviz::partsByName` | field |
| `renderer::NkScArchviz::piecesParRegle` | `renderer::NkScArchviz::partsByRule` | field |
| `renderer::NkScArchviz::soleilCosDemiAngle` | `renderer::NkScArchviz::sunCosHalfAngle` | field |
| `renderer::NkScArchviz::soleilCouleur` | `renderer::NkScArchviz::sunColor` | field |
| `renderer::NkScArchviz::sourcesPiecesSombres` | `renderer::NkScArchviz::darkRoomSources` | field |
| `renderer::NkScArchviz::tri` | `renderer::NkScArchviz::sorting` | field |
| `renderer::NkScAttribution::parNom` | `renderer::NkScAttribution::byName` | field |
| `renderer::NkScAttribution::parRegle` | `renderer::NkScAttribution::byRule` | field |
| `renderer::NkScMateriau::carte` | `renderer::NkScMateriau::map` | field |
| `renderer::NkScMateriau::carteEchelle` | `renderer::NkScMateriau::scaleMap` | field |
| `renderer::NkScMateriau::carteNormale` | `renderer::NkScMateriau::normalMap` | field |
| `renderer::NkScMateriau::carteOrm` | `renderer::NkScMateriau::ormMap` | field |
| `renderer::NkScMateriau::couleur` | `renderer::NkScMateriau::color` | field |
| `renderer::NkScMateriau::masque` | `renderer::NkScMateriau::mask` | field |
| `renderer::NkScMateriau::nom` | `renderer::NkScMateriau::name` | field |
| `renderer::NkScMateriau::textureEchelle` | `renderer::NkScMateriau::scaleTexture` | field |
| `renderer::NkScMateriau::tuile` | `renderer::NkScMateriau::tile` | field |
| `renderer::NkScSource::couleur` | `renderer::NkScSource::color` | field |
| `renderer::NkScSource::rayon` | `renderer::NkScSource::radius` | field |
| `renderer::NkSculptTransformParams::aMatrice` | `renderer::NkSculptTransformParams::hasMatrix` | field |
| `renderer::NkSculptTransformParams::matrice` | `renderer::NkSculptTransformParams::matrix` | field |
| `renderer::NkSdReglages::depart` | `renderer::NkSdSettings::start` | field |
| `renderer::NkSdReglages::lotCarte` | `renderer::NkSdSettings::cardBatch` | field |
| `renderer::NkSdReglages::rayons` | `renderer::NkSdSettings::rays` | field |
| `renderer::NkSdReglages::rayonsLot` | `renderer::NkSdSettings::batchRays` | field |
| `renderer::NkSdReglages::seuilDos` | `renderer::NkSdSettings::backThreshold` | field |
| `renderer::NkSdReglages::traceur` | `renderer::NkSdSettings::tracer` | field |
| `renderer::NkSdStats::rayons` | `renderer::NkSdStats::rays` | field |
| `renderer::NkShaderLibrary::mVariantes` | `renderer::NkShaderLibrary::mVariants` | field |
| `renderer::NkSkyParams::echelleStockage` | `renderer::NkSkyParams::storageScale` | field |
| `renderer::NkSrReglages::flouSeaux` | `renderer::NkSrSettings::blurBuckets` | field |
| `renderer::NkSrReglages::nombre` | `renderer::NkSrSettings::number` | field |
| `renderer::NkSrReglages::rayons` | `renderer::NkSrSettings::rays` | field |
| `renderer::NkSrStats::cote` | `renderer::NkSrStats::side` | field |
| `renderer::NkSrStats::lampesVues` | `renderer::NkSrStats::seenLamps` | field |
| `renderer::NkSrStats::rayons` | `renderer::NkSrStats::rays` | field |
| `renderer::NkStyledMaterialDesc::couleur` | `renderer::NkStyledMaterialDesc::color` | field |
| `renderer::NkTableCube::taille` | `renderer::NkTableCube::size` | field |
| `renderer::NkTcCamera::cible` | `renderer::NkTcCamera::target` | field |
| `renderer::NkTcPaquet::carteH` | `renderer::NkTcPacket::mapH` | field |
| `renderer::NkTcPaquet::carteOff` | `renderer::NkTcPacket::mapOff` | field |
| `renderer::NkTcPaquet::carteW` | `renderer::NkTcPacket::mapW` | field |
| `renderer::NkTcPaquet::puissanceTotale` | `renderer::NkTcPacket::totalPower` | field |
| `renderer::NkTcReglages::adaptPlancher` | `renderer::NkTcSettings::adaptFloor` | field |
| `renderer::NkTcReglages::adaptPlancherRel` | `renderer::NkTcSettings::adaptRelativeFloor` | field |
| `renderer::NkTcReglages::adaptSeuil` | `renderer::NkTcSettings::adaptThreshold` | field |
| `renderer::NkTcReglages::cleExpo` | `renderer::NkTcSettings::expoKey` | field |
| `renderer::NkTcReglages::fin` | `renderer::NkTcSettings::end` | field |
| `renderer::NkTcReglages::graineImage` | `renderer::NkTcSettings::imageSeed` | field |
| `renderer::NkTcReglages::gris` | `renderer::NkTcSettings::grey` | field |
| `renderer::NkTcReglages::sansCartes` | `renderer::NkTcSettings::withoutMaps` | field |
| `renderer::NkTcReglages::sansCiel` | `renderer::NkTcSettings::withoutSky` | field |
| `renderer::NkTcReglages::sansSoleil` | `renderer::NkTcSettings::withoutSun` | field |
| `renderer::NkTcReglages::sansSources` | `renderer::NkTcSettings::withoutSources` | field |
| `renderer::NkTcReglages::sansVernis` | `renderer::NkTcSettings::withoutClearcoat` | field |
| `renderer::NkTcReglages::secondesMax` | `renderer::NkTcSettings::maxSeconds` | field |
| `renderer::NkTcReglages::volBoiteDonnee` | `renderer::NkTcSettings::givenBoxVol` | field |
| `renderer::NkTcStats::msRendu` | `renderer::NkTcStats::msRender` | field |
| `renderer::NkTcStats::rayons` | `renderer::NkTcStats::rays` | field |
| `renderer::NkTcStats::sppMoyen` | `renderer::NkTcStats::meanSpp` | field |
| `renderer::NkTerrainParams::canal` | `renderer::NkTerrainParams::channel` | field |
| `renderer::NkTerrainParams::hauteurMin` | `renderer::NkTerrainParams::minHeight` | field |
| `renderer::NkTerrainParams::hauteurParNiveau` | `renderer::NkTerrainParams::heightPerLevel` | field |
| `renderer::NkTerrainSableParams::facteurRelaxation` | `renderer::NkTerrainSandParams::relaxationFactor` | field |
| `renderer::NkTerrainSableParams::largeurBourrelet` | `renderer::NkTerrainSandParams::rimWidth` | field |
| `renderer::NkToonParams::encre` | `renderer::NkToonParams::ink` | field |
| `renderer::NkUVAutoBilan::sommetsApres` | `renderer::NkUVAutoSummary::verticesAfter` | field |
| `renderer::NkUVAutoBilan::sommetsAvant` | `renderer::NkUVAutoSummary::verticesBefore` | field |
| `renderer::NkUVResult::refus` | `renderer::NkUVResult::refusal` | field |
| `renderer::NkUVResult::refusEuler` | `renderer::NkUVResult::eulerRefusal` | field |
| `renderer::NkUVResult::refusIsland` | `renderer::NkUVResult::islandRefusal` | field |
| `renderer::NkVFXSystem::mBlendFallbackDit` | `renderer::NkVFXSystem::mBlendFallbackReported` | field |
| `renderer::NkVirtualShadowMaps::mPlein` | `renderer::NkVirtualShadowMaps::mFull` | field |
| `renderer::NkVirtualShadowMaps::mPleinTait` | `renderer::NkVirtualShadowMaps::mFullSilent` | field |
| `renderer::NkVoxelAOConfig::niveaux` | `renderer::NkVoxelAOConfig::levels` | field |
| `renderer::NkVoxelAOSystem::mAttente` | `renderer::NkVoxelAOSystem::mWaiting` | field |
| `renderer::NkVoxelAOSystem::mAttenteCtx` | `renderer::NkVoxelAOSystem::mWaitingCtx` | field |
| `renderer::NkVoxelAOSystem::mCielRayons` | `renderer::NkVoxelAOSystem::mSkyRays` | field |
| `renderer::NkVoxelAOSystem::mCouverture` | `renderer::NkVoxelAOSystem::mCoverage` | field |
| `renderer::NkVoxelAOSystem::mEchelleVoulue` | `renderer::NkVoxelAOSystem::mWantedScale` | field |
| `renderer::NkVoxelAOSystem::mFiltre` | `renderer::NkVoxelAOSystem::mFilter` | field |
| `renderer::NkVoxelAOSystem::mGroupe` | `renderer::NkVoxelAOSystem::mGroup` | field |
| `renderer::NkVoxelAOSystem::mNiveauxVoulus` | `renderer::NkVoxelAOSystem::mWantedLevels` | field |
| `renderer::NkVoxelAOSystem::mPlanVide` | `renderer::NkVoxelAOSystem::mPlanEmpty` | field |
| `renderer::NkVoxelAOSystem::mRebondsEmpreinte` | `renderer::NkVoxelAOSystem::mBouncesFingerprint` | field |
| `renderer::NkVoxelAOSystem::mTris` | `renderer::NkVoxelAOSystem::mTriangles` | field |
| `renderer::NkVoxelAOSystem::NkVoxelTri::ancienneCouv` | `renderer::NkVoxelAOSystem::NkVoxelTri::oldCoverage` | field |
| `renderer::NkVoxelAOSystem::NkVoxelTri::deuxSens` | `renderer::NkVoxelAOSystem::NkVoxelTri::bothWays` | field |
| `renderer::NkVoxelOccluder::bordDoux` | `renderer::NkVoxelOccluder::softEdge` | field |
| `renderer::NkVoxelOccluder::forme` | `renderer::NkVoxelOccluder::shape` | field |
| `renderer::NkVoxelRayons::Face::couverture` | `renderer::NkVoxelRadii::Face::coverage` | field |
| `renderer::NkVoxelRayons::mCouvertureQuarts` | `renderer::NkVoxelRadii::mQuarterCoverage` | field |
| `renderer::NkVoxelRayons::mOpacite` | `renderer::NkVoxelRadii::mOpacity` | field |
| `renderer::NkVoxelRayons::Touche::quoi` | `renderer::NkVoxelRadii::Hit::what` | field |
| `renderer::NkVxBilan::rayonsReflets` | `renderer::NkVxSummary::reflectionRays` | field |
| `renderer::NkVxBilan::refletsCote` | `renderer::NkVxSummary::reflectionsSide` | field |
| `renderer::NkVxBilan::solDehors` | `renderer::NkVxSummary::groundOutside` | field |
| `renderer::NkVxReglages::budgetRayons` | `renderer::NkVxSettings::rayBudget` | field |
| `renderer::NkVxReglages::couvertureQuarts` | `renderer::NkVxSettings::quarterCoverage` | field |
| `renderer::NkVxReglages::groupe` | `renderer::NkVxSettings::group` | field |
| `renderer::NkVxReglages::rayons` | `renderer::NkVxSettings::rays` | field |
| `renderer::NkVxReglages::rayonsFace` | `renderer::NkVxSettings::faceRays` | field |
| `renderer::NkVxReglages::refletsFlouSeaux` | `renderer::NkVxSettings::reflectionBlurBuckets` | field |
| `renderer::NkVxReglages::refletsRayons` | `renderer::NkVxSettings::reflectionRays` | field |
| `renderer::NkZrZone::demi` | `renderer::NkZrZone::half` | field |
| `renderer::NkZrZone::fondu` | `renderer::NkZrZone::fade` | field |
| `renderer::NkZrZone::nom` | `renderer::NkZrZone::name` | field |
| `renderer::kNkAgrandirNetteteDefaut` | `renderer::kNkUpscaleDefaultSharpness` | variable |
| `renderer::kNkArgileCleReference` | `renderer::kNkClayReferenceKey` | variable |
| `renderer::kNkArgileCleTempsReel` | `renderer::kNkClayRealtimeKey` | variable |
| `renderer::kNkEtalonnageTaille` | `renderer::kNkGradingSize` | variable |
| `renderer::kNkGammaSortieSrgb` | `renderer::kNkOutputGammaSrgb` | variable |
| `renderer::kNkLpHaute` | `renderer::kNkLpTop` | variable |
| `renderer::kNkLpNormale` | `renderer::kNkLpNormal` | variable |
| `renderer::kNkLuminaireRayonOmbreMax` | `renderer::kNkLuminaireMaxShadowRadius` | variable |
| `renderer::kNkRrVueCible` | `renderer::kNkRrViewTarget` | variable |
| `renderer::kNkRrVueLargeurMax` | `renderer::kNkRrViewMaxWidth` | variable |
| `renderer::kScGazonDefaut` | `renderer::kScDefaultGrass` | variable |
| `renderer::kSdTuile` | `renderer::kSdTile` | variable |
| `renderer::kSrNiveaux` | `renderer::kSrLevels` | variable |
| `renderer::matgraph::detail::kCanauxUV` | `renderer::matgraph::detail::kUVChannels` | variable |
| `renderer::matgraph::detail::kCanauxUVCount` | `renderer::matgraph::detail::kUVChannelsCount` | variable |
| `renderer::matgraph::detail::kConvNormale` | `renderer::matgraph::detail::kNormalConv` | variable |
| `renderer::matgraph::detail::kConvNormaleCount` | `renderer::matgraph::detail::kNormalConvCount` | variable |
| `renderer::matgraph::detail::kOpsVecteur` | `renderer::matgraph::detail::kVectorOps` | variable |
| `renderer::matgraph::detail::kOpsVecteurCount` | `renderer::matgraph::detail::kVectorOpsCount` | variable |
| `renderer::matgraph::detail::kOpsVecteurPremierScalaire` | `renderer::matgraph::detail::kVectorOpsFirstScalar` | variable |
| `renderer::matgraph::NK_MAT_GROUPE_PRISES_MAX` | `renderer::matgraph::NK_MAT_GROUP_SOCKETS_MAX` | variable |
| `renderer::matgraph::NK_MAT_GROUPES_MAX` | `renderer::matgraph::NK_MAT_GROUPS_MAX` | variable |
| `renderer::matgraph::NK_MAT_NOM_MAX` | `renderer::matgraph::NK_MAT_NAME_MAX` | variable |
| `renderer::matgraph::NK_MPROP_CANAL_UV` | `renderer::matgraph::NK_MPROP_UV_CHANNEL` | variable |
| `renderer::matgraph::NK_MPROP_SORTIE_ETAGE` | `renderer::matgraph::NK_MPROP_OUTPUT_STAGE` | variable |
| `renderer::matgraph::NK_MPROP_SORTIE_NOM` | `renderer::matgraph::NK_MPROP_OUTPUT_NAME` | variable |
| `renderer::matgraph::NK_SELECT_SEUIL` | `renderer::matgraph::NK_SELECT_THRESHOLD` | variable |
| `renderer::NK_CUBE_ATLAS_LIGNES` | `renderer::NK_CUBE_ATLAS_ROWS` | variable |
| `renderer::NK_R32_CIBLE_MAX` | `renderer::NK_R32_TARGET_MAX` | variable |
| `renderer::NK_R32_NOM_MAX` | `renderer::NK_R32_NAME_MAX` | variable |
| `renderer::NkEditOverlayStyle::kDecalVersCamera` | `renderer::NkEditOverlayStyle::kShiftTowardCamera` | variable |
| `renderer::NkEditOverlayStyle::kFaceDemi` | `renderer::NkEditOverlayStyle::kHalfFace` | variable |
| `renderer::NkEditOverlayStyle::kFaceDemiActif` | `renderer::NkEditOverlayStyle::kHalfFaceActive` | variable |
| `renderer::NkEditOverlayStyle::kFaceDemiSel` | `renderer::NkEditOverlayStyle::kHalfFaceSel` | variable |
| `renderer::NkEditOverlayStyle::kSommetDemi` | `renderer::NkEditOverlayStyle::kHalfVertex` | variable |
| `renderer::NkEditOverlayStyle::kSommetDemiActif` | `renderer::NkEditOverlayStyle::kHalfVertexActive` | variable |
| `renderer::NkEditOverlayStyle::kSommetDemiSel` | `renderer::NkEditOverlayStyle::kHalfVertexSel` | variable |
| `renderer::NkPostProcessStack::kExpoLocaleForceDefaut` | `renderer::NkPostProcessStack::kLocalExpoDefaultStrength` | variable |
| `renderer::NkPostProcessStack::kExpoLocaleHautesPleine` | `renderer::NkPostProcessStack::kLocalExpoFullHighlights` | variable |
| `renderer::NkPostProcessStack::kExpoLocaleOmbresPleine` | `renderer::NkPostProcessStack::kLocalExpoFullShadows` | variable |
| `renderer::NkRefletsEcran::kJeux` | `renderer::NkScreenReflections::kSets` | variable |
| `renderer::NkRender3D::kOmbreSansSlots` | `renderer::NkRender3D::kShadowNoSlots` | variable |
| `renderer::NkRender3D::kSsrJeuxMax` | `renderer::NkRender3D::kSsrMaxSets` | variable |

## The renamed headers

| Former path | New path |
|---|---|
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Core/NkLoiLumiere.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Core/NkLightLaw.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Materials/NkPeintureCarrosserie.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Materials/NkCarPaint.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Mesh/NkCreatureMesures.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Mesh/NkCreatureMeasures.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Mesh/NkCreaturePeau.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Mesh/NkCreatureSkin.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Mesh/NkMeshFamilleFichier.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Mesh/NkMeshFileFamily.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Mesh/NkMeshFamilles.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Mesh/NkMeshFamilies.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Mesh/NkMeshNettoyage.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Mesh/NkMeshCleanup.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Mesh/NkMeshNettoyageParams.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Mesh/NkMeshCleanupParams.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Mesh/NkTerrainSable.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Mesh/NkSandTerrain.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Denoiser/NkPontOIDN.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Denoiser/NkOIDNBridge.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Environment/NkBrumeHorizon.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Environment/NkHorizonHaze.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkCarteLumiere.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkLightMap.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkFinitionImage.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkImageFinishing.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkMatieresPhoto.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkPhotoMaterials.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkMatieresProcedurales.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkProceduralMaterials.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkSondesIrradiance.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkIrradianceProbes.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkSondesReflet.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkReflectionProbes.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkTraceurChemins.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkPathTracerCore.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkTraceurGPU.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkTracerGPU.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkZonesReglage.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkTuningZones.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PostProcess/NkEtalonnage.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PostProcess/NkColorGrading.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PostProcess/NkFilmRendu.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PostProcess/NkRenderFilm.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PostProcess/NkLireReel.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PostProcess/NkReadReal.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PostProcess/NkPostChoix.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PostProcess/NkPostChoice.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PostProcess/NkRefletsEcran.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PostProcess/NkScreenReflections.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkAmbiances.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realistic/NkAmbiences.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkAppliedLight.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realistic/NkAppliedLight.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkArgileReglages.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkClaySettings.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkClaySettings.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realistic/NkClaySettings.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkImageSettings.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realistic/NkImageSettings.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkLiveLight.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realistic/NkLiveLight.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkLumiereAppliquee.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkAppliedLight.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkLumierePrecalculee.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkPrecomputedLight.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkLumiereVive.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkLiveLight.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkPrecomputedLight.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realistic/NkPrecomputedLight.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkProgressiveView.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realistic/NkProgressiveView.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkRealisticRenderEngine.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realistic/NkRealisticRenderEngine.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkReglagesImage.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkImageSettings.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkRenduRealisteMoteur.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkRealisticRenderEngine.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkSceneRealiste.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realistic/NkRealisticScene.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkVueProgressive.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkProgressiveView.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Render3D/NkTriProfondeur.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Render3D/NkDepthSort.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/VoxelAO/NkVoxelSondes.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/VoxelAO/NkVoxelProbes.h` |
