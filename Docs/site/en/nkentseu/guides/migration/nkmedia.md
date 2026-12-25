---
titre: Migrating NKMedia: former and new names
resume: The former names of NKMedia and their English names, taken from the renaming tables.
ordre: 91
versions: dev
cles: migration renaming former names new names english enumerations headers nkmedia
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

The whole guide and the method: [Moving to the English names](@/guides/migration-noms-anglais).

## The names

| Former name | New name | Kind |
|---|---|---|
| `media::EntreeZip` | `media::ZipEntry` | struct |
| `media::NkH264Encoder::Profil` | `media::NkH264Encoder::Profile` | struct |
| `media::PageAspiree` | `media::CrawledPage` | struct |
| `media::pdf::NkPdfBloc` | `media::pdf::NkPdfBlock` | struct |
| `media::pdf::NkPdfDocColonnes` | `media::pdf::NkPdfDocColumns` | struct |
| `media::pdf::NkPdfPageColonnes` | `media::pdf::NkPdfPageColumns` | struct |
| `media::pdf::NkPdfStructIndex::Entree` | `media::pdf::NkPdfStructIndex::Entry` | struct |
| `media::pdf::NkPdfType1::Glyphe` | `media::pdf::NkPdfType1::Glyph` | struct |
| `media::ReglesAspiration` | `media::CrawlRules` | struct |
| `media::NkAmrMode::NK_AMR_MR102` | `media::NkAmrMode::NK_AmrMode_MR102` | enum value |
| `media::NkAmrMode::NK_AMR_MR122` | `media::NkAmrMode::NK_AmrMode_MR122` | enum value |
| `media::NkAmrMode::NK_AMR_MR475` | `media::NkAmrMode::NK_AmrMode_MR475` | enum value |
| `media::NkAmrMode::NK_AMR_MR515` | `media::NkAmrMode::NK_AmrMode_MR515` | enum value |
| `media::NkAmrMode::NK_AMR_MR59` | `media::NkAmrMode::NK_AmrMode_MR59` | enum value |
| `media::NkAmrMode::NK_AMR_MR67` | `media::NkAmrMode::NK_AmrMode_MR67` | enum value |
| `media::NkAmrMode::NK_AMR_MR74` | `media::NkAmrMode::NK_AmrMode_MR74` | enum value |
| `media::NkAmrMode::NK_AMR_MR795` | `media::NkAmrMode::NK_AmrMode_MR795` | enum value |
| `media::NkAmrMode::NK_AMR_NO_DATA` | `media::NkAmrMode::NK_AmrMode_No_Data` | enum value |
| `media::NkAmrMode::NK_AMR_SID` | `media::NkAmrMode::NK_AmrMode_SID` | enum value |
| `media::NkAv1FrameType::kAv1InterFrame` | `media::NkAv1FrameType::NK_Av1FrameType_Inter_Frame` | enum value |
| `media::NkAv1FrameType::kAv1IntraOnlyFrame` | `media::NkAv1FrameType::NK_Av1FrameType_Intra_Only_Frame` | enum value |
| `media::NkAv1FrameType::kAv1KeyFrame` | `media::NkAv1FrameType::NK_Av1FrameType_Key_Frame` | enum value |
| `media::NkAv1FrameType::kAv1SwitchFrame` | `media::NkAv1FrameType::NK_Av1FrameType_Switch_Frame` | enum value |
| `media::NkAv1ObuType::kAv1ObuFrame` | `media::NkAv1ObuType::NK_Av1ObuType_Frame` | enum value |
| `media::NkAv1ObuType::kAv1ObuFrameHeader` | `media::NkAv1ObuType::NK_Av1ObuType_Frame_Header` | enum value |
| `media::NkAv1ObuType::kAv1ObuMetadata` | `media::NkAv1ObuType::NK_Av1ObuType_Metadata` | enum value |
| `media::NkAv1ObuType::kAv1ObuPadding` | `media::NkAv1ObuType::NK_Av1ObuType_Padding` | enum value |
| `media::NkAv1ObuType::kAv1ObuRedundantFrameHeader` | `media::NkAv1ObuType::NK_Av1ObuType_Redundant_Frame_Header` | enum value |
| `media::NkAv1ObuType::kAv1ObuReserved0` | `media::NkAv1ObuType::NK_Av1ObuType_Reserved_0` | enum value |
| `media::NkAv1ObuType::kAv1ObuSequenceHeader` | `media::NkAv1ObuType::NK_Av1ObuType_Sequence_Header` | enum value |
| `media::NkAv1ObuType::kAv1ObuTemporalDelimiter` | `media::NkAv1ObuType::NK_Av1ObuType_Temporal_Delimiter` | enum value |
| `media::NkAv1ObuType::kAv1ObuTileGroup` | `media::NkAv1ObuType::NK_Av1ObuType_Tile_Group` | enum value |
| `media::NkAv1ObuType::kAv1ObuTileList` | `media::NkAv1ObuType::NK_Av1ObuType_Tile_List` | enum value |
| `media::NkHevcCtxIdx::kHevcContextCount` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_HEVC_Context_Count` | enum value |
| `media::NkHevcCtxIdx::kHevcCtxAbsMvdGreater0` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Abs_Mvd_Greater_0` | enum value |
| `media::NkHevcCtxIdx::kHevcCtxAbsMvdGreater1` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Abs_Mvd_Greater_1` | enum value |
| `media::NkHevcCtxIdx::kHevcCtxCbfCbCr` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Cbf_Cb_CR` | enum value |
| `media::NkHevcCtxIdx::kHevcCtxCbfLuma` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Cbf_Luma` | enum value |
| `media::NkHevcCtxIdx::kHevcCtxCoeffAbsGreater1` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Coeff_Abs_Greater_1` | enum value |
| `media::NkHevcCtxIdx::kHevcCtxCoeffAbsGreater2` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Coeff_Abs_Greater_2` | enum value |
| `media::NkHevcCtxIdx::kHevcCtxCuChromaQpOffsetFlag` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Cu_Chroma_Qp_Offset_Flag` | enum value |
| `media::NkHevcCtxIdx::kHevcCtxCuChromaQpOffsetIdx` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Cu_Chroma_Qp_Offset_Idx` | enum value |
| `media::NkHevcCtxIdx::kHevcCtxCuQpDelta` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Cu_Qp_Delta` | enum value |
| `media::NkHevcCtxIdx::kHevcCtxCuTransquantBypass` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Cu_Transquant_Bypass` | enum value |
| `media::NkHevcCtxIdx::kHevcCtxExplicitRdpcmDir` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Explicit_Rdpcm_Dir` | enum value |
| `media::NkHevcCtxIdx::kHevcCtxExplicitRdpcmFlag` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Explicit_Rdpcm_Flag` | enum value |
| `media::NkHevcCtxIdx::kHevcCtxInterPredIdc` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Inter_Pred_Idc` | enum value |
| `media::NkHevcCtxIdx::kHevcCtxIntraChromaPredMode` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Intra_Chroma_Pred_Mode` | enum value |
| `media::NkHevcCtxIdx::kHevcCtxLastSigCoeffXPrefix` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Last_Sig_Coeff_X_Prefix` | enum value |
| `media::NkHevcCtxIdx::kHevcCtxLastSigCoeffYPrefix` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Last_Sig_Coeff_Y_Prefix` | enum value |
| `media::NkHevcCtxIdx::kHevcCtxLog2ResScaleAbs` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Log_2_Res_Scale_Abs` | enum value |
| `media::NkHevcCtxIdx::kHevcCtxMergeFlag` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Merge_Flag` | enum value |
| `media::NkHevcCtxIdx::kHevcCtxMergeIdx` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Merge_Idx` | enum value |
| `media::NkHevcCtxIdx::kHevcCtxMvpLxFlag` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Mvp_LX_Flag` | enum value |
| `media::NkHevcCtxIdx::kHevcCtxNoResidualData` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_No_Residual_Data` | enum value |
| `media::NkHevcCtxIdx::kHevcCtxPartMode` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Part_Mode` | enum value |
| `media::NkHevcCtxIdx::kHevcCtxPredModeFlag` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Pred_Mode_Flag` | enum value |
| `media::NkHevcCtxIdx::kHevcCtxPrevIntraLumaPred` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Prev_Intra_Luma_Pred` | enum value |
| `media::NkHevcCtxIdx::kHevcCtxRefIdxL0` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Ref_Idx_L0` | enum value |
| `media::NkHevcCtxIdx::kHevcCtxRefIdxL1` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Ref_Idx_L1` | enum value |
| `media::NkHevcCtxIdx::kHevcCtxResScaleSign` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Res_Scale_Sign` | enum value |
| `media::NkHevcCtxIdx::kHevcCtxSaoMergeFlag` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Sao_Merge_Flag` | enum value |
| `media::NkHevcCtxIdx::kHevcCtxSaoTypeIdx` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Sao_Type_Idx` | enum value |
| `media::NkHevcCtxIdx::kHevcCtxSigCoeffFlag` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Sig_Coeff_Flag` | enum value |
| `media::NkHevcCtxIdx::kHevcCtxSigCoeffGroupFlag` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Sig_Coeff_Group_Flag` | enum value |
| `media::NkHevcCtxIdx::kHevcCtxSkipFlag` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Skip_Flag` | enum value |
| `media::NkHevcCtxIdx::kHevcCtxSplitCuFlag` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Split_Cu_Flag` | enum value |
| `media::NkHevcCtxIdx::kHevcCtxSplitTransform` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Split_Transform` | enum value |
| `media::NkHevcCtxIdx::kHevcCtxTransformSkip` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Transform_Skip` | enum value |
| `media::NkHevcNalType::kHevcNalAud` | `media::NkHevcNalType::NK_HevcNalType_Aud` | enum value |
| `media::NkHevcNalType::kHevcNalBlaNLp` | `media::NkHevcNalType::NK_HevcNalType_Bla_N_Lp` | enum value |
| `media::NkHevcNalType::kHevcNalBlaWLp` | `media::NkHevcNalType::NK_HevcNalType_Bla_W_Lp` | enum value |
| `media::NkHevcNalType::kHevcNalBlaWRadl` | `media::NkHevcNalType::NK_HevcNalType_Bla_W_Radl` | enum value |
| `media::NkHevcNalType::kHevcNalCra` | `media::NkHevcNalType::NK_HevcNalType_Cra` | enum value |
| `media::NkHevcNalType::kHevcNalEob` | `media::NkHevcNalType::NK_HevcNalType_Eob` | enum value |
| `media::NkHevcNalType::kHevcNalEos` | `media::NkHevcNalType::NK_HevcNalType_Eos` | enum value |
| `media::NkHevcNalType::kHevcNalFd` | `media::NkHevcNalType::NK_HevcNalType_Fd` | enum value |
| `media::NkHevcNalType::kHevcNalIdrNLp` | `media::NkHevcNalType::NK_HevcNalType_Idr_N_Lp` | enum value |
| `media::NkHevcNalType::kHevcNalIdrWRadl` | `media::NkHevcNalType::NK_HevcNalType_Idr_W_Radl` | enum value |
| `media::NkHevcNalType::kHevcNalPps` | `media::NkHevcNalType::NK_HevcNalType_Pps` | enum value |
| `media::NkHevcNalType::kHevcNalPrefixSei` | `media::NkHevcNalType::NK_HevcNalType_Prefix_Sei` | enum value |
| `media::NkHevcNalType::kHevcNalRadlN` | `media::NkHevcNalType::NK_HevcNalType_Radl_N` | enum value |
| `media::NkHevcNalType::kHevcNalRadlR` | `media::NkHevcNalType::NK_HevcNalType_Radl_R` | enum value |
| `media::NkHevcNalType::kHevcNalRaslN` | `media::NkHevcNalType::NK_HevcNalType_Rasl_N` | enum value |
| `media::NkHevcNalType::kHevcNalRaslR` | `media::NkHevcNalType::NK_HevcNalType_Rasl_R` | enum value |
| `media::NkHevcNalType::kHevcNalSps` | `media::NkHevcNalType::NK_HevcNalType_Sps` | enum value |
| `media::NkHevcNalType::kHevcNalStsaN` | `media::NkHevcNalType::NK_HevcNalType_Stsa_N` | enum value |
| `media::NkHevcNalType::kHevcNalStsaR` | `media::NkHevcNalType::NK_HevcNalType_Stsa_R` | enum value |
| `media::NkHevcNalType::kHevcNalSuffixSei` | `media::NkHevcNalType::NK_HevcNalType_Suffix_Sei` | enum value |
| `media::NkHevcNalType::kHevcNalTrailN` | `media::NkHevcNalType::NK_HevcNalType_Trail_N` | enum value |
| `media::NkHevcNalType::kHevcNalTrailR` | `media::NkHevcNalType::NK_HevcNalType_Trail_R` | enum value |
| `media::NkHevcNalType::kHevcNalTsaN` | `media::NkHevcNalType::NK_HevcNalType_Tsa_N` | enum value |
| `media::NkHevcNalType::kHevcNalTsaR` | `media::NkHevcNalType::NK_HevcNalType_Tsa_R` | enum value |
| `media::NkHevcNalType::kHevcNalVps` | `media::NkHevcNalType::NK_HevcNalType_Vps` | enum value |
| `media::NkHevcSliceType::kHevcSliceB` | `media::NkHevcSliceType::NK_HevcSliceType_B` | enum value |
| `media::NkHevcSliceType::kHevcSliceI` | `media::NkHevcSliceType::NK_HevcSliceType_I` | enum value |
| `media::NkHevcSliceType::kHevcSliceP` | `media::NkHevcSliceType::NK_HevcSliceType_P` | enum value |
| `media::NkImageSeqFormat::BMP` | `media::NkImageSeqFormat::NK_ImageSeqFormat_BMP` | enum value |
| `media::NkImageSeqFormat::JPEG` | `media::NkImageSeqFormat::NK_ImageSeqFormat_JPEG` | enum value |
| `media::NkImageSeqFormat::PNG` | `media::NkImageSeqFormat::NK_ImageSeqFormat_PNG` | enum value |
| `media::NkImageSeqFormat::QOI` | `media::NkImageSeqFormat::NK_ImageSeqFormat_QOI` | enum value |
| `media::NkImageSeqFormat::TGA` | `media::NkImageSeqFormat::NK_ImageSeqFormat_TGA` | enum value |
| `media::NkMediaContainer::NK_FLAC` | `media::NkMediaContainer::NK_MediaContainer_FLAC` | enum value |
| `media::NkMediaContainer::NK_MP3` | `media::NkMediaContainer::NK_MediaContainer_MP3` | enum value |
| `media::NkMediaContainer::NK_MP4` | `media::NkMediaContainer::NK_MediaContainer_MP4` | enum value |
| `media::NkMediaContainer::NK_OGG` | `media::NkMediaContainer::NK_MediaContainer_OGG` | enum value |
| `media::NkMediaContainer::NK_UNKNOWN` | `media::NkMediaContainer::NK_MediaContainer_Unknown` | enum value |
| `media::NkMediaContainer::NK_WAV` | `media::NkMediaContainer::NK_MediaContainer_WAV` | enum value |
| `media::NkMediaContainer::NK_WEBM` | `media::NkMediaContainer::NK_MediaContainer_WebM` | enum value |
| `media::NkMediaTrackType::NK_AUDIO` | `media::NkMediaTrackType::NK_MediaTrackType_Audio` | enum value |
| `media::NkMediaTrackType::NK_UNKNOWN` | `media::NkMediaTrackType::NK_MediaTrackType_Unknown` | enum value |
| `media::NkMediaTrackType::NK_VIDEO` | `media::NkMediaTrackType::NK_MediaTrackType_Video` | enum value |
| `media::NkOpusBandwidth::NK_FB` | `media::NkOpusBandwidth::NK_OpusBandwidth_Fb` | enum value |
| `media::NkOpusBandwidth::NK_MB` | `media::NkOpusBandwidth::NK_OpusBandwidth_Mb` | enum value |
| `media::NkOpusBandwidth::NK_NB` | `media::NkOpusBandwidth::NK_OpusBandwidth_Nb` | enum value |
| `media::NkOpusBandwidth::NK_SWB` | `media::NkOpusBandwidth::NK_OpusBandwidth_Swb` | enum value |
| `media::NkOpusBandwidth::NK_WB` | `media::NkOpusBandwidth::NK_OpusBandwidth_Wb` | enum value |
| `media::NkOpusMode::NK_CELT_ONLY` | `media::NkOpusMode::NK_OpusMode_Celt_Only` | enum value |
| `media::NkOpusMode::NK_HYBRID` | `media::NkOpusMode::NK_OpusMode_Hybrid` | enum value |
| `media::NkOpusMode::NK_SILK_ONLY` | `media::NkOpusMode::NK_OpusMode_Silk_Only` | enum value |
| `media::NkRecorderCodec::H264` | `media::NkRecorderCodec::NK_RecorderCodec_H264` | enum value |
| `media::NkRecorderCodec::MJPEG` | `media::NkRecorderCodec::NK_RecorderCodec_MJPEG` | enum value |
| `media::NkVideoCodec::MJPEG` | `media::NkVideoCodec::NK_VideoCodec_MJPEG` | enum value |
| `media::NkVideoCodec::MPEG1` | `media::NkVideoCodec::NK_VideoCodec_MPEG1` | enum value |
| `media::NkVideoCodec::RAW_BGR` | `media::NkVideoCodec::NK_VideoCodec_Raw_BGR` | enum value |
| `media::NkVideoContainer::AVI` | `media::NkVideoContainer::NK_VideoContainer_AVI` | enum value |
| `media::NkVideoContainer::ELEMENTARY` | `media::NkVideoContainer::NK_VideoContainer_Elementary` | enum value |
| `media::NkVideoContainer::MOV` | `media::NkVideoContainer::NK_VideoContainer_MOV` | enum value |
| `media::NkVideoInputFormat::BGR24` | `media::NkVideoInputFormat::NK_VideoInputFormat_BGR24` | enum value |
| `media::NkVideoInputFormat::RGB24` | `media::NkVideoInputFormat::NK_VideoInputFormat_RGB24` | enum value |
| `media::NkVideoInputFormat::RGBA32` | `media::NkVideoInputFormat::NK_VideoInputFormat_RGBA32` | enum value |
| `media::NkVp9FrameType::kVp9KeyFrame` | `media::NkVp9FrameType::NK_Vp9FrameType_Key_Frame` | enum value |
| `media::NkVp9FrameType::kVp9NonKeyFrame` | `media::NkVp9FrameType::NK_Vp9FrameType_Non_Key_Frame` | enum value |
| `media::NkVp9InterpFilter::kVp9Bilinear` | `media::NkVp9InterpFilter::NK_Vp9InterpFilter_Bilinear` | enum value |
| `media::NkVp9InterpFilter::kVp9Eighttap` | `media::NkVp9InterpFilter::NK_Vp9InterpFilter_Eight_Tap` | enum value |
| `media::NkVp9InterpFilter::kVp9EighttapSharp` | `media::NkVp9InterpFilter::NK_Vp9InterpFilter_Eight_Tap_Sharp` | enum value |
| `media::NkVp9InterpFilter::kVp9EighttapSmooth` | `media::NkVp9InterpFilter::NK_Vp9InterpFilter_Eight_Tap_Smooth` | enum value |
| `media::NkVp9InterpFilter::kVp9Switchable` | `media::NkVp9InterpFilter::NK_Vp9InterpFilter_Switchable` | enum value |
| `media::NkVp9ReferenceMode::kVp9CompoundReference` | `media::NkVp9ReferenceMode::NK_Vp9ReferenceMode_Compound_Reference` | enum value |
| `media::NkVp9ReferenceMode::kVp9ReferenceModeSelect` | `media::NkVp9ReferenceMode::NK_Vp9ReferenceMode_Select` | enum value |
| `media::NkVp9ReferenceMode::kVp9SingleReference` | `media::NkVp9ReferenceMode::NK_Vp9ReferenceMode_Single_Reference` | enum value |
| `media::NkWebmAudioCodec::NONE` | `media::NkWebmAudioCodec::NK_WebmAudioCodec_None` | enum value |
| `media::NkWebmAudioCodec::OPUS` | `media::NkWebmAudioCodec::NK_WebmAudioCodec_Opus` | enum value |
| `media::NkWebmVideoCodec::NONE` | `media::NkWebmVideoCodec::NK_WebmVideoCodec_None` | enum value |
| `media::NkWebmVideoCodec::VP8` | `media::NkWebmVideoCodec::NK_WebmVideoCodec_VP8` | enum value |
| `media::NkWebmVideoCodec::VP9` | `media::NkWebmVideoCodec::NK_WebmVideoCodec_VP9` | enum value |
| `media::pdf::NkPdfFont::NkBaseEnc::NK_ENC_MACROMAN` | `media::pdf::NkPdfFont::NkBaseEnc::NK_BaseEnc_Mac_Roman` | enum value |
| `media::pdf::NkPdfFont::NkBaseEnc::NK_ENC_NONE` | `media::pdf::NkPdfFont::NkBaseEnc::NK_BaseEnc_None` | enum value |
| `media::pdf::NkPdfFont::NkBaseEnc::NK_ENC_STANDARD` | `media::pdf::NkPdfFont::NkBaseEnc::NK_BaseEnc_Standard` | enum value |
| `media::pdf::NkPdfFont::NkBaseEnc::NK_ENC_WINANSI` | `media::pdf::NkPdfFont::NkBaseEnc::NK_BaseEnc_Win_Ansi` | enum value |
| `media::pdf::NkPdfKind::NK_PDF_ARRAY` | `media::pdf::NkPdfKind::NK_PdfKind_Array` | enum value |
| `media::pdf::NkPdfKind::NK_PDF_BOOL` | `media::pdf::NkPdfKind::NK_PdfKind_Bool` | enum value |
| `media::pdf::NkPdfKind::NK_PDF_DICT` | `media::pdf::NkPdfKind::NK_PdfKind_Dict` | enum value |
| `media::pdf::NkPdfKind::NK_PDF_INT` | `media::pdf::NkPdfKind::NK_PdfKind_Int` | enum value |
| `media::pdf::NkPdfKind::NK_PDF_NAME` | `media::pdf::NkPdfKind::NK_PdfKind_Name` | enum value |
| `media::pdf::NkPdfKind::NK_PDF_NULL` | `media::pdf::NkPdfKind::NK_PdfKind_Null` | enum value |
| `media::pdf::NkPdfKind::NK_PDF_REAL` | `media::pdf::NkPdfKind::NK_PdfKind_Real` | enum value |
| `media::pdf::NkPdfKind::NK_PDF_REF` | `media::pdf::NkPdfKind::NK_PdfKind_Ref` | enum value |
| `media::pdf::NkPdfKind::NK_PDF_STREAM` | `media::pdf::NkPdfKind::NK_PdfKind_Stream` | enum value |
| `media::pdf::NkPdfKind::NK_PDF_STRING` | `media::pdf::NkPdfKind::NK_PdfKind_String` | enum value |
| `media::pdf::NkPdfStatus::NK_PDF_ERR_ENCRYPTED` | `media::pdf::NkPdfStatus::NK_PdfStatus_Err_Encrypted` | enum value |
| `media::pdf::NkPdfStatus::NK_PDF_ERR_OPEN` | `media::pdf::NkPdfStatus::NK_PdfStatus_Err_Open` | enum value |
| `media::pdf::NkPdfStatus::NK_PDF_ERR_SIGNATURE` | `media::pdf::NkPdfStatus::NK_PdfStatus_Err_Signature` | enum value |
| `media::pdf::NkPdfStatus::NK_PDF_ERR_STRUCTURE` | `media::pdf::NkPdfStatus::NK_PdfStatus_Err_Structure` | enum value |
| `media::pdf::NkPdfStatus::NK_PDF_ERR_XREF` | `media::pdf::NkPdfStatus::NK_PdfStatus_Err_Xref` | enum value |
| `media::pdf::NkPdfStatus::NK_PDF_OK` | `media::pdf::NkPdfStatus::NK_PdfStatus_OK` | enum value |
| `media::BlocDArticle` | `media::ArticleBlock` | function |
| `media::CheminInterdit` | `media::IsPathDisallowed` | function |
| `media::CommandeAGarderLArgument` | `media::CommandKeepsArgument` | function |
| `media::DossierDe` | `media::FolderOf` | function |
| `media::EnvironnementAJeter` | `media::EnvironmentToDrop` | function |
| `media::EstPageLisible` | `media::IsReadablePage` | function |
| `media::ExtraireEntree` | `media::ExtractEntry` | function |
| `media::HoteDe` | `media::HostOf` | function |
| `media::LatexVersTexte` | `media::LatexToText` | function |
| `media::Lire16` | `media::Read16` | function |
| `media::Lire32` | `media::Read32` | function |
| `media::LireArchive` | `media::ReadArchive` | function |
| `media::LireCatalogueZip` | `media::ReadZipCatalog` | function |
| `media::LireEpub` | `media::ReadEpub` | function |
| `media::LireFichierBrut` | `media::ReadRawFile` | function |
| `media::LireLatex` | `media::ReadLatex` | function |
| `media::LireRobots` | `media::ReadRobots` | function |
| `media::MemeMot` | `media::SameWord` | function |
| `media::PageWebVersTexte` | `media::WebPageToText` | function |
| `media::pdf::AjouterUtf8` | `media::pdf::AppendUtf8` | function |
| `media::pdf::LireEntier` | `media::pdf::ReadInteger` | function |
| `media::pdf::LongueurC` | `media::pdf::CStringLength` | function |
| `media::pdf::NkPdfAnalyserColonnesPage` | `media::pdf::NkPdfAnalyzePageColumns` | function |
| `media::pdf::NkPdfAnalyserDate` | `media::pdf::NkPdfParseDate` | function |
| `media::pdf::NkPdfChaineVersUtf8` | `media::pdf::NkPdfStringToUtf8` | function |
| `media::pdf::NkPdfDetecterColonnes` | `media::pdf::NkPdfDetectColumns` | function |
| `media::pdf::NkPdfLireInfo` | `media::pdf::NkPdfReadInfo` | function |
| `media::pdf::NkPdfPartHorsStructure` | `media::pdf::NkPdfPartOutsideStructure` | function |
| `media::RacineDe` | `media::RootOf` | function |
| `media::ReleverLiens` | `media::CollectLinks` | function |
| `media::ResoudreLien` | `media::ResolveLink` | function |
| `media::RessembleADuTexte` | `media::LooksLikeText` | function |
| `media::XhtmlVersTexte` | `media::XhtmlToText` | function |
| `media::NkAacEncoder::DernierFacteur` | `media::NkAacEncoder::LastFactor` | method |
| `media::NkH264Encoder::ActiverProfil` | `media::NkH264Encoder::EnableProfile` | method |
| `media::NkH264Encoder::EcrireEnteteTranche` | `media::NkH264Encoder::WriteSliceHeader` | method |
| `media::NkH264Encoder::EncoderTrancheI` | `media::NkH264Encoder::EncodeSliceI` | method |
| `media::NkH264Encoder::EncoderTrancheP` | `media::NkH264Encoder::EncodeSliceP` | method |
| `media::NkH264Encoder::ForcerImageCle` | `media::NkH264Encoder::ForceKeyFrame` | method |
| `media::NkH264Encoder::LireProfil` | `media::NkH264Encoder::ReadProfile` | method |
| `media::NkH264Encoder::McLumaBorne` | `media::NkH264Encoder::McLumaBounded` | method |
| `media::NkH264Encoder::PreparerPlans` | `media::NkH264Encoder::PreparePlanes` | method |
| `media::NkH264Encoder::ProfilCourant` | `media::NkH264Encoder::CurrentProfile` | method |
| `media::NkH264Encoder::ProfilMaintenantMs` | `media::NkH264Encoder::ProfileNowMs` | method |
| `media::NkH264Encoder::RechercheRapide` | `media::NkH264Encoder::FastSearch` | method |
| `media::NkH264Encoder::TranchesEffectives` | `media::NkH264Encoder::EffectiveSlices` | method |
| `media::NkVideoReader::SelfTestCouleurs` | `media::NkVideoReader::SelfTestColors` | method |
| `media::pdf::NkPdfFont::AvaitToUnicode` | `media::pdf::NkPdfFont::HadToUnicode` | method |
| `media::pdf::NkPdfFont::NbEntreesUni` | `media::pdf::NkPdfFont::UniEntryCount` | method |
| `media::pdf::NkPdfStructIndex::Construire` | `media::pdf::NkPdfStructIndex::Build` | method |
| `media::pdf::NkPdfStructIndex::Parcourir` | `media::pdf::NkPdfStructIndex::Walk` | method |
| `media::pdf::NkPdfStructIndex::Rang` | `media::pdf::NkPdfStructIndex::Rank` | method |
| `media::pdf::NkPdfStructIndex::Taille` | `media::pdf::NkPdfStructIndex::Size` | method |
| `media::pdf::NkPdfStructIndex::Valide` | `media::pdf::NkPdfStructIndex::IsValid` | method |
| `media::pdf::NkPdfType1::Executer` | `media::pdf::NkPdfType1::Execute` | method |
| `media::DiagArchive::catalogueIllisible` | `media::DiagArchive::unreadableCatalog` | field |
| `media::DiagArchive::decompressionRatee` | `media::DiagArchive::decompressionFailed` | field |
| `media::DiagArchive::dossiers` | `media::DiagArchive::folders` | field |
| `media::DiagArchive::mauvaiseExtension` | `media::DiagArchive::badExtension` | field |
| `media::DiagArchive::pasDuTexte` | `media::DiagArchive::notText` | field |
| `media::DiagArchive::tropGros` | `media::DiagArchive::tooLarge` | field |
| `media::EntreeZip::methode` | `media::ZipEntry::method` | field |
| `media::EntreeZip::nom` | `media::ZipEntry::name` | field |
| `media::EntreeZip::tailleComp` | `media::ZipEntry::compressedSize` | field |
| `media::EntreeZip::tailleDecomp` | `media::ZipEntry::uncompressedSize` | field |
| `media::NkAacEncoder::mDernierFacteur` | `media::NkAacEncoder::mLastFactor` | field |
| `media::NkAacEncoder::mOuvert` | `media::NkAacEncoder::mOpen` | field |
| `media::NkAacEncoder::mutationSansFacteurDeux` | `media::NkAacEncoder::mutationWithoutFactorTwo` | field |
| `media::NkH264Encoder::mDepuisIdr` | `media::NkH264Encoder::mSinceIdr` | field |
| `media::NkH264Encoder::mForcerIdr` | `media::NkH264Encoder::mForceIdr` | field |
| `media::NkH264Encoder::mPlanLignes` | `media::NkH264Encoder::mPlaneLines` | field |
| `media::NkH264Encoder::mPlansPrets` | `media::NkH264Encoder::mPlanesReady` | field |
| `media::NkH264Encoder::mProfil` | `media::NkH264Encoder::mProfile` | field |
| `media::NkH264Encoder::mProfilActif` | `media::NkH264Encoder::mProfileActive` | field |
| `media::NkH264Encoder::mutationPlansArrondi` | `media::NkH264Encoder::mutationRoundedPlanes` | field |
| `media::NkH264Encoder::mutationRechercheZero` | `media::NkH264Encoder::mutationZeroSearch` | field |
| `media::NkH264Encoder::Profil::deblocageMs` | `media::NkH264Encoder::Profile::deblockingMs` | field |
| `media::NkH264Encoder::Profil::mbSautes` | `media::NkH264Encoder::Profile::mbSkipped` | field |
| `media::NkH264Encoder::Profil::mouvementMs` | `media::NkH264Encoder::Profile::motionMs` | field |
| `media::NkH264Encoder::Profil::positionsEntieres` | `media::NkH264Encoder::Profile::integerPositions` | field |
| `media::NkH264Encoder::Profil::residuMs` | `media::NkH264Encoder::Profile::residualMs` | field |
| `media::NkH264Encoder::Profil::sautMs` | `media::NkH264Encoder::Profile::skipMs` | field |
| `media::NkH264Encoder::rechercheExhaustive` | `media::NkH264Encoder::exhaustiveSearch` | field |
| `media::NkH264Encoder::tranches` | `media::NkH264Encoder::slices` | field |
| `media::NkVideoReaderInfo::matrice` | `media::NkVideoReaderInfo::matrix` | field |
| `media::NkVideoReaderInfo::pleinePlage` | `media::NkVideoReaderInfo::fullRange` | field |
| `media::NkVideoRecorder::Item::imageCle` | `media::NkVideoRecorder::Item::keyFrame` | field |
| `media::PageAspiree::blocsGardes` | `media::CrawledPage::keptBlocks` | field |
| `media::PageAspiree::blocsJetes` | `media::CrawledPage::droppedBlocks` | field |
| `media::PageAspiree::texte` | `media::CrawledPage::text` | field |
| `media::pdf::NkPdfBloc::niveau` | `media::pdf::NkPdfBlock::level` | field |
| `media::pdf::NkPdfBloc::texte` | `media::pdf::NkPdfBlock::text` | field |
| `media::pdf::NkPdfDate::aFuseau` | `media::pdf::NkPdfDate::hasTimeZone` | field |
| `media::pdf::NkPdfDate::annee` | `media::pdf::NkPdfDate::year` | field |
| `media::pdf::NkPdfDate::brut` | `media::pdf::NkPdfDate::raw` | field |
| `media::pdf::NkPdfDate::fuseauMin` | `media::pdf::NkPdfDate::timeZoneMinutes` | field |
| `media::pdf::NkPdfDate::heure` | `media::pdf::NkPdfDate::hour` | field |
| `media::pdf::NkPdfDate::jour` | `media::pdf::NkPdfDate::day` | field |
| `media::pdf::NkPdfDate::mois` | `media::pdf::NkPdfDate::month` | field |
| `media::pdf::NkPdfDate::seconde` | `media::pdf::NkPdfDate::second` | field |
| `media::pdf::NkPdfDate::valide` | `media::pdf::NkPdfDate::valid` | field |
| `media::pdf::NkPdfDocColonnes::hauteurMediane` | `media::pdf::NkPdfDocColumns::medianHeight` | field |
| `media::pdf::NkPdfDocColonnes::multiColonnes` | `media::pdf::NkPdfDocColumns::multiColumn` | field |
| `media::pdf::NkPdfDocColonnes::pagesAnalysees` | `media::pdf::NkPdfDocColumns::pagesAnalyzed` | field |
| `media::pdf::NkPdfDocColonnes::pagesMultiColonnes` | `media::pdf::NkPdfDocColumns::multiColumnPages` | field |
| `media::pdf::NkPdfDocInfo::auteur` | `media::pdf::NkPdfDocInfo::author` | field |
| `media::pdf::NkPdfDocInfo::createur` | `media::pdf::NkPdfDocInfo::creator` | field |
| `media::pdf::NkPdfDocInfo::langue` | `media::pdf::NkPdfDocInfo::language` | field |
| `media::pdf::NkPdfDocInfo::motsCles` | `media::pdf::NkPdfDocInfo::keywords` | field |
| `media::pdf::NkPdfDocInfo::producteur` | `media::pdf::NkPdfDocInfo::producer` | field |
| `media::pdf::NkPdfDocInfo::sujet` | `media::pdf::NkPdfDocInfo::subject` | field |
| `media::pdf::NkPdfDocInfo::titre` | `media::pdf::NkPdfDocInfo::title` | field |
| `media::pdf::NkPdfFont::mAvaitToUnicode` | `media::pdf::NkPdfFont::mHadToUnicode` | field |
| `media::pdf::NkPdfFont::mCffIndexe` | `media::pdf::NkPdfFont::mCffIndexed` | field |
| `media::pdf::NkPdfPageColonnes::gouttiereLargeur` | `media::pdf::NkPdfPageColumns::gutterWidth` | field |
| `media::pdf::NkPdfPageColonnes::gouttiereX` | `media::pdf::NkPdfPageColumns::gutterX` | field |
| `media::pdf::NkPdfPageColonnes::multiColonnes` | `media::pdf::NkPdfPageColumns::multiColumn` | field |
| `media::pdf::NkPdfRenderer::Stats::nSondeCodes` | `media::pdf::NkPdfRenderer::Stats::nProbeCodes` | field |
| `media::pdf::NkPdfRenderer::Stats::nSondeTable` | `media::pdf::NkPdfRenderer::Stats::nProbeTable` | field |
| `media::pdf::NkPdfRenderer::Stats::sondeCodes` | `media::pdf::NkPdfRenderer::Stats::probeCodes` | field |
| `media::pdf::NkPdfRenderer::Stats::sondeEntrees` | `media::pdf::NkPdfRenderer::Stats::probeEntries` | field |
| `media::pdf::NkPdfRenderer::Stats::sondeFont` | `media::pdf::NkPdfRenderer::Stats::probeFont` | field |
| `media::pdf::NkPdfRenderer::Stats::sondeFontName` | `media::pdf::NkPdfRenderer::Stats::probeFontName` | field |
| `media::pdf::NkPdfRenderer::Stats::sondeTable` | `media::pdf::NkPdfRenderer::Stats::probeTable` | field |
| `media::pdf::NkPdfRenderer::Stats::sondeTwoByte` | `media::pdf::NkPdfRenderer::Stats::probeTwoByte` | field |
| `media::pdf::NkPdfRenderer::Stats::tuDeclaree` | `media::pdf::NkPdfRenderer::Stats::tuDeclared` | field |
| `media::pdf::NkPdfStructIndex::Entree::niveau` | `media::pdf::NkPdfStructIndex::Entry::level` | field |
| `media::pdf::NkPdfStructIndex::Entree::rang` | `media::pdf::NkPdfStructIndex::Entry::rank` | field |
| `media::pdf::NkPdfStructIndex::mEntrees` | `media::pdf::NkPdfStructIndex::mEntries` | field |
| `media::pdf::NkPdfStructIndex::mPageObjets` | `media::pdf::NkPdfStructIndex::mPageObjects` | field |
| `media::pdf::NkPdfType1::Glyphe::debut` | `media::pdf::NkPdfType1::Glyph::start` | field |
| `media::pdf::NkPdfType1::Glyphe::longueur` | `media::pdf::NkPdfType1::Glyph::length` | field |
| `media::pdf::NkPdfType1::Glyphe::nom` | `media::pdf::NkPdfType1::Glyph::name` | field |
| `media::pdf::NkPdfType1::mEncodage` | `media::pdf::NkPdfType1::mEncoding` | field |
| `media::pdf::NkPdfType1::mEncodageStandard` | `media::pdf::NkPdfType1::mStandardEncoding` | field |
| `media::pdf::NkPdfType1::mGlyphes` | `media::pdf::NkPdfType1::mGlyphs` | field |
| `media::pdf::NkPdfType1::mMatrice` | `media::pdf::NkPdfType1::mMatrix` | field |
| `media::pdf::NkPdfType1::mPrive` | `media::pdf::NkPdfType1::mPrivate` | field |
| `media::pdf::NkPdfType1::mSubrDebut` | `media::pdf::NkPdfType1::mSubrStart` | field |
| `media::pdf::NkPdfType1::mSubrLongueur` | `media::pdf::NkPdfType1::mSubrLength` | field |
| `media::pdf::NkPdfType1::mValide` | `media::pdf::NkPdfType1::mValid` | field |
| `media::ReglesAspiration::delaiMs` | `media::CrawlRules::delayMs` | field |
| `media::ReglesAspiration::longueurMini` | `media::CrawlRules::minLength` | field |
| `media::ReglesAspiration::profondeurMax` | `media::CrawlRules::maxDepth` | field |
| `media::NkH264Decoder::sMutationBanc` | `media::NkH264Decoder::sBenchMutation` | variable |
| `media::NkH264Encoder::kPlanMarge` | `media::NkH264Encoder::kPlaneMargin` | variable |
| `media::NkVideoReader::sMutationCouleurs` | `media::NkVideoReader::sColorsMutation` | variable |
| `media::pdf::kNkPdfSeuilHorsStructure` | `media::pdf::kNkPdfOutsideStructureThreshold` | variable |
| `media::pdf::kNkPdfSeuilPagesColonnes` | `media::pdf::kNkPdfColumnPagesThreshold` | variable |
| `NK_MEDIA_ASPIRATEUR_H` | `NK_MEDIA_CRAWLER_H` | macro |

## The renamed headers

| Former path | New path |
|---|---|
| `Kernel/Runtime/NKMedia/src/NKMedia/Document/NkAspirateur.h` | `Kernel/Runtime/NKMedia/src/NKMedia/Document/NkCrawler.h` |
| `Kernel/Runtime/NKMedia/src/NKMedia/Document/NkPageWeb.h` | `Kernel/Runtime/NKMedia/src/NKMedia/Document/NkWebPage.h` |
| `Kernel/Runtime/NKMedia/src/NKMedia/Pdf/NkPdfColonnes.h` | `Kernel/Runtime/NKMedia/src/NKMedia/Pdf/NkPdfColumns.h` |
