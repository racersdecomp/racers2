// reccmp annotations for the three strmbase objects the original links right after app.obj: ctlutil.obj,
// wxlist.obj and mtype.obj (DirectShow base classes, DirectX 8.0 SDK samples\multimedia\directshow\baseclasses).
// The code is compiled from the local SDK copy (cmake/lr2_libs.cmake, tools/sdkpatch.py); no SDK source is stored
// in this repository. This header is never included; reccmp scans it through the source-root entry in
// reccmp-project.yml. Every entry is an address and the name reccmp gives the symbol in our PDB (name lookup).
// Keep this file's name sorting before library_folds_auto.h: 0x4a1950 is also written there (a FOLDED entry,
// tools/foldsyms.py), and reccmp keeps the plain entry only when it is read first.
// Notes kept from the former src/ reproductions:
// - ctlutil: CBaseDispatch, CMediaPosition and the CPosPassThru constructor/destructors (below 0x4a1050) are in
//   library_annotations.h; CSourceSeeking / CSourcePosition / CBasicAudio / CMediaControl / CMediaEvent are not in
//   the binary (dropped at /OPT:REF).
// - wxlist: GetHeadPositionI was folded (/OPT:ICF) with sIdPair::GetKey (sclist32.cpp, 0x5078b0, which owns the
//   address), so FindI and AddTail call 0x5078b0.
// - mtype: the CMediaType members between operator= and InitMediaType in the SDK source (operator==, IsValid,
//   SetType, ...) and CreateMediaType are not in the binary.
// GUIDs: IID_IMediaSeeking, IID_IMediaPosition, TIME_FORMAT_MEDIA_TIME come from strmiids.lib, GUID_NULL from uuid.lib.
// ---- ctlutil.cpp ----

// GLOBAL: LEGORACERS2 0x534ba8
// IID_IMediaSeeking

// GLOBAL: LEGORACERS2 0x534c48
// IID_IMediaPosition

// GLOBAL: LEGORACERS2 0x534c68
// TIME_FORMAT_MEDIA_TIME

// FUNCTION: LEGORACERS2 0x4a1050
// CPosPassThru::NonDelegatingQueryInterface

// FUNCTION: LEGORACERS2 0x4a10b0
// CPosPassThru::GetPeer

// FUNCTION: LEGORACERS2 0x4a1120
// CPosPassThru::GetPeerSeeking

// FUNCTION: LEGORACERS2 0x4a1190
// CPosPassThru::GetCapabilities

// FUNCTION: LEGORACERS2 0x4a11d0
// CPosPassThru::CheckCapabilities

// FUNCTION: LEGORACERS2 0x4a1210
// CPosPassThru::IsFormatSupported

// FUNCTION: LEGORACERS2 0x4a1250
// CPosPassThru::QueryPreferredFormat

// FUNCTION: LEGORACERS2 0x4a1290
// CPosPassThru::SetTimeFormat

// FUNCTION: LEGORACERS2 0x4a12d0
// CPosPassThru::GetTimeFormatA

// FUNCTION: LEGORACERS2 0x4a1310
// CPosPassThru::IsUsingTimeFormat

// FUNCTION: LEGORACERS2 0x4a1350
// CPosPassThru::ConvertTimeFormat

// FUNCTION: LEGORACERS2 0x4a13a0
// CPosPassThru::SetPositions

// FUNCTION: LEGORACERS2 0x4a13f0
// CPosPassThru::GetPositions

// FUNCTION: LEGORACERS2 0x4a1430
// CPosPassThru::GetSeekingLongLong

// FUNCTION: LEGORACERS2 0x4a1470
// CPosPassThru::GetCurrentPosition

// FUNCTION: LEGORACERS2 0x4a14b0
// CPosPassThru::GetStopPosition

// FUNCTION: LEGORACERS2 0x4a14d0
// CPosPassThru::GetDuration

// FUNCTION: LEGORACERS2 0x4a14f0
// CPosPassThru::GetPreroll

// FUNCTION: LEGORACERS2 0x4a1510
// CPosPassThru::GetAvailable

// FUNCTION: LEGORACERS2 0x4a1550
// CPosPassThru::GetRate

// FUNCTION: LEGORACERS2 0x4a1590
// CPosPassThru::SetRate

// FUNCTION: LEGORACERS2 0x4a15f0
// CPosPassThru::get_Duration

// FUNCTION: LEGORACERS2 0x4a1630
// CPosPassThru::get_CurrentPosition

// FUNCTION: LEGORACERS2 0x4a1670
// CPosPassThru::put_CurrentPosition

// FUNCTION: LEGORACERS2 0x4a16b0
// CPosPassThru::get_StopTime

// FUNCTION: LEGORACERS2 0x4a16f0
// CPosPassThru::put_StopTime

// FUNCTION: LEGORACERS2 0x4a1730
// CPosPassThru::get_PrerollTime

// FUNCTION: LEGORACERS2 0x4a1770
// CPosPassThru::put_PrerollTime

// FUNCTION: LEGORACERS2 0x4a17b0
// CPosPassThru::get_Rate

// FUNCTION: LEGORACERS2 0x4a17f0
// CPosPassThru::put_Rate

// FUNCTION: LEGORACERS2 0x4a1850
// CPosPassThru::CanSeekForward

// FUNCTION: LEGORACERS2 0x4a1890
// CPosPassThru::CanSeekBackward

// VTABLE: LEGORACERS2 0x5351d8
// VTABLE: LEGORACERS2 0x535190 IMediaPosition
// VTABLE: LEGORACERS2 0x535180 CUnknown
// class CRendererPosPassThru

// FUNCTION: LEGORACERS2 0x4a18d0
// CRendererPosPassThru::CRendererPosPassThru

// FUNCTION: LEGORACERS2 0x4a1930
// CPosPassThru::QueryInterface

// SYNTHETIC: LEGORACERS2 0x4a1950
// CRendererPosPassThru::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x4a1980
// CPosPassThru::AddRef

// FUNCTION: LEGORACERS2 0x4a1990
// CRendererPosPassThru::~CRendererPosPassThru

// FUNCTION: LEGORACERS2 0x4a1a10
// CPosPassThru::Release

// FUNCTION: LEGORACERS2 0x4a1a20
// CRendererPosPassThru::RegisterMediaTime

// FUNCTION: LEGORACERS2 0x4a1ad0
// CPosPassThru::GetMediaTime

// FUNCTION: LEGORACERS2 0x4a1ae0
// CRendererPosPassThru::GetMediaTime

// FUNCTION: LEGORACERS2 0x4a1ba0
// CRendererPosPassThru::ResetMediaTime

// FUNCTION: LEGORACERS2 0x4a1bd0
// CRendererPosPassThru::EOS

// SYNTHETIC: LEGORACERS2 0x4a1c30 SYMBOL
// ??_9@$BCI@AG

// SYNTHETIC: LEGORACERS2 0x4a1c40 SYMBOL
// ??_9@$BEM@AG

// SYNTHETIC: LEGORACERS2 0x4a1c50 SYMBOL
// ??_9@$BCM@AG

// SYNTHETIC: LEGORACERS2 0x4a1c60 SYMBOL
// ??_9@$BDA@AG

// SYNTHETIC: LEGORACERS2 0x4a1c70 SYMBOL
// ?QueryInterface@CPosPassThru@@W3AGJABU_GUID@@PAPAX@Z

// SYNTHETIC: LEGORACERS2 0x4a1c80 SYMBOL
// ?AddRef@CPosPassThru@@W3AGKXZ

// SYNTHETIC: LEGORACERS2 0x4a1c90 SYMBOL
// ?Release@CPosPassThru@@W3AGKXZ
// ---- wxlist.cpp ----

// FUNCTION: LEGORACERS2 0x4a1ca0
// CBaseList::CBaseList

// FUNCTION: LEGORACERS2 0x4a1cc0
// CBaseList::~CBaseList

// FUNCTION: LEGORACERS2 0x4a1d20
// CBaseList::RemoveAll

// FUNCTION: LEGORACERS2 0x5078b0 FOLDED
// CBaseList::GetHeadPositionI

// FUNCTION: LEGORACERS2 0x4a1d60
// CBaseList::GetNextI

// FUNCTION: LEGORACERS2 0x4a1d80
// CBaseList::GetI

// FUNCTION: LEGORACERS2 0x4a1da0
// CBaseList::FindI

// FUNCTION: LEGORACERS2 0x4a1de0
// CBaseList::AddTailI

// FUNCTION: LEGORACERS2 0x4a1e50
// CBaseList::AddTail

// FUNCTION: LEGORACERS2 0x4a1ea0
// CBaseList::CNodeCache::~CNodeCache
// ---- mtype.cpp ----

// GLOBAL: LEGORACERS2 0x538288
// GUID_NULL

// FUNCTION: LEGORACERS2 0x4a1ec0
// CMediaType::~CMediaType

// FUNCTION: LEGORACERS2 0x4a1ed0
// CMediaType::CMediaType

// FUNCTION: LEGORACERS2 0x4a1ee0 SYMBOL
// ??4CMediaType@@QAEAAV0@ABU_AMMediaType@@@Z

// FUNCTION: LEGORACERS2 0x4a1f00 SYMBOL
// ??4CMediaType@@QAEAAV0@ABV0@@Z

// FUNCTION: LEGORACERS2 0x4a1f20
// CMediaType::InitMediaType

// FUNCTION: LEGORACERS2 0x4a1f40
// CMediaType::IsPartiallySpecified

// FUNCTION: LEGORACERS2 0x4a1f80
// CMediaType::MatchesPartial

// FUNCTION: LEGORACERS2 0x4a2050
// DeleteMediaType

// FUNCTION: LEGORACERS2 0x4a2070
// CopyMediaType

// FUNCTION: LEGORACERS2 0x4a20d0
// FreeMediaType
