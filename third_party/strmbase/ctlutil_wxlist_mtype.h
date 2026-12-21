// reccmp annotations for the three strmbase objects the original links right after app.obj: ctlutil.obj,
// wxlist.obj and mtype.obj (DirectShow base classes, DirectX 8.0 SDK samples\multimedia\directshow\baseclasses).
// The code is compiled from the local SDK copy (cmake/lr2_libs.cmake, tools/sdkpatch.py); no SDK source is stored
// in this repository. This header is never included; reccmp scans it through the source-root entry in
// reccmp-project.yml. Every entry is an address and the decorated symbol name (no debug information, so there is no other).
// Keep this file's name sorting before library_folds_auto.h: 0x4a1950 is also written there (a FOLDED entry,
// tools/foldsyms.py), and reccmp keeps the plain entry only when it is read first.
// Notes kept from the former src/ reproductions:
// - ctlutil: CBaseDispatch, CMediaPosition and the CPosPassThru constructor/destructors (below 0x4a1050) are in
//   library_annotations.h; CSourceSeeking / CSourcePosition / CBasicAudio / CMediaControl / CMediaEvent are not in
//   the binary (dropped at /OPT:REF).
// - wxlist: GetHeadPositionI was folded (/OPT:ICF) with sIdPair::GetKey (scPartitionerMobile.cpp, 0x5078b0, which owns the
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

// FUNCTION: LEGORACERS2 0x4a1050 SYMBOL
// ?NonDelegatingQueryInterface@CPosPassThru@@UAGJABU_GUID@@PAPAX@Z

// FUNCTION: LEGORACERS2 0x4a10b0 SYMBOL
// ?GetPeer@CPosPassThru@@AAEJPAPAUIMediaPosition@@@Z

// FUNCTION: LEGORACERS2 0x4a1120 SYMBOL
// ?GetPeerSeeking@CPosPassThru@@AAEJPAPAUIMediaSeeking@@@Z

// FUNCTION: LEGORACERS2 0x4a1190 SYMBOL
// ?GetCapabilities@CPosPassThru@@UAGJPAK@Z

// FUNCTION: LEGORACERS2 0x4a11d0 SYMBOL
// ?CheckCapabilities@CPosPassThru@@UAGJPAK@Z

// FUNCTION: LEGORACERS2 0x4a1210 SYMBOL
// ?IsFormatSupported@CPosPassThru@@UAGJPBU_GUID@@@Z

// FUNCTION: LEGORACERS2 0x4a1250 SYMBOL
// ?QueryPreferredFormat@CPosPassThru@@UAGJPAU_GUID@@@Z

// FUNCTION: LEGORACERS2 0x4a1290 SYMBOL
// ?SetTimeFormat@CPosPassThru@@UAGJPBU_GUID@@@Z

// FUNCTION: LEGORACERS2 0x4a12d0 SYMBOL
// ?GetTimeFormatA@CPosPassThru@@UAGJPAU_GUID@@@Z

// FUNCTION: LEGORACERS2 0x4a1310 SYMBOL
// ?IsUsingTimeFormat@CPosPassThru@@UAGJPBU_GUID@@@Z

// FUNCTION: LEGORACERS2 0x4a1350 SYMBOL
// ?ConvertTimeFormat@CPosPassThru@@UAGJPA_JPBU_GUID@@_J1@Z

// FUNCTION: LEGORACERS2 0x4a13a0 SYMBOL
// ?SetPositions@CPosPassThru@@UAGJPA_JK0K@Z

// FUNCTION: LEGORACERS2 0x4a13f0 SYMBOL
// ?GetPositions@CPosPassThru@@UAGJPA_J0@Z

// FUNCTION: LEGORACERS2 0x4a1430 SYMBOL
// ?GetSeekingLongLong@CPosPassThru@@AAEJP8IMediaSeeking@@AGJPA_J@Z0@Z

// FUNCTION: LEGORACERS2 0x4a1470 SYMBOL
// ?GetCurrentPosition@CPosPassThru@@UAGJPA_J@Z

// FUNCTION: LEGORACERS2 0x4a14b0 SYMBOL
// ?GetStopPosition@CPosPassThru@@UAGJPA_J@Z

// FUNCTION: LEGORACERS2 0x4a14d0 SYMBOL
// ?GetDuration@CPosPassThru@@UAGJPA_J@Z

// FUNCTION: LEGORACERS2 0x4a14f0 SYMBOL
// ?GetPreroll@CPosPassThru@@UAGJPA_J@Z

// FUNCTION: LEGORACERS2 0x4a1510 SYMBOL
// ?GetAvailable@CPosPassThru@@UAGJPA_J0@Z

// FUNCTION: LEGORACERS2 0x4a1550 SYMBOL
// ?GetRate@CPosPassThru@@UAGJPAN@Z

// FUNCTION: LEGORACERS2 0x4a1590 SYMBOL
// ?SetRate@CPosPassThru@@UAGJN@Z

// FUNCTION: LEGORACERS2 0x4a15f0 SYMBOL
// ?get_Duration@CPosPassThru@@UAGJPAN@Z

// FUNCTION: LEGORACERS2 0x4a1630 SYMBOL
// ?get_CurrentPosition@CPosPassThru@@UAGJPAN@Z

// FUNCTION: LEGORACERS2 0x4a1670 SYMBOL
// ?put_CurrentPosition@CPosPassThru@@UAGJN@Z

// FUNCTION: LEGORACERS2 0x4a16b0 SYMBOL
// ?get_StopTime@CPosPassThru@@UAGJPAN@Z

// FUNCTION: LEGORACERS2 0x4a16f0 SYMBOL
// ?put_StopTime@CPosPassThru@@UAGJN@Z

// FUNCTION: LEGORACERS2 0x4a1730 SYMBOL
// ?get_PrerollTime@CPosPassThru@@UAGJPAN@Z

// FUNCTION: LEGORACERS2 0x4a1770 SYMBOL
// ?put_PrerollTime@CPosPassThru@@UAGJN@Z

// FUNCTION: LEGORACERS2 0x4a17b0 SYMBOL
// ?get_Rate@CPosPassThru@@UAGJPAN@Z

// FUNCTION: LEGORACERS2 0x4a17f0 SYMBOL
// ?put_Rate@CPosPassThru@@UAGJN@Z

// FUNCTION: LEGORACERS2 0x4a1850 SYMBOL
// ?CanSeekForward@CPosPassThru@@UAGJPAJ@Z

// FUNCTION: LEGORACERS2 0x4a1890 SYMBOL
// ?CanSeekBackward@CPosPassThru@@UAGJPAJ@Z

// VTABLE: LEGORACERS2 0x5351d8
// VTABLE: LEGORACERS2 0x535190 IMediaPosition
// VTABLE: LEGORACERS2 0x535180 CUnknown
// class CRendererPosPassThru

// FUNCTION: LEGORACERS2 0x4a18d0 SYMBOL
// ??0CRendererPosPassThru@@QAE@PBDPAUIUnknown@@PAJPAUIPin@@@Z

// FUNCTION: LEGORACERS2 0x4a1930 SYMBOL
// ?QueryInterface@CPosPassThru@@UAGJABU_GUID@@PAPAX@Z

// SYNTHETIC: LEGORACERS2 0x4a1950
// CRendererPosPassThru::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x4a1980 SYMBOL
// ?AddRef@CPosPassThru@@UAGKXZ

// FUNCTION: LEGORACERS2 0x4a1990 SYMBOL
// ??1CRendererPosPassThru@@UAE@XZ

// FUNCTION: LEGORACERS2 0x4a1a10 SYMBOL
// ?Release@CPosPassThru@@UAGKXZ

// FUNCTION: LEGORACERS2 0x4a1a20 SYMBOL
// ?RegisterMediaTime@CRendererPosPassThru@@QAEJPAUIMediaSample@@@Z

// FUNCTION: LEGORACERS2 0x4a1ad0 SYMBOL
// ?GetMediaTime@CPosPassThru@@UAEJPA_J0@Z

// FUNCTION: LEGORACERS2 0x4a1ae0 SYMBOL
// ?GetMediaTime@CRendererPosPassThru@@UAEJPA_J0@Z

// FUNCTION: LEGORACERS2 0x4a1ba0 SYMBOL
// ?ResetMediaTime@CRendererPosPassThru@@QAEJXZ

// FUNCTION: LEGORACERS2 0x4a1bd0 SYMBOL
// ?EOS@CRendererPosPassThru@@QAEJXZ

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

// FUNCTION: LEGORACERS2 0x4a1ca0 SYMBOL
// ??0CBaseList@@QAE@PAD@Z

// FUNCTION: LEGORACERS2 0x4a1cc0 SYMBOL
// ??1CBaseList@@QAE@XZ

// FUNCTION: LEGORACERS2 0x4a1d20 SYMBOL
// ?RemoveAll@CBaseList@@QAEXXZ

// FUNCTION: LEGORACERS2 0x5078b0 FOLDED
// CBaseList::GetHeadPositionI

// FUNCTION: LEGORACERS2 0x4a1d60 SYMBOL
// ?GetNextI@CBaseList@@IBEPAXAAPAU__POSITION@@@Z

// FUNCTION: LEGORACERS2 0x4a1d80 SYMBOL
// ?GetI@CBaseList@@IBEPAXPAU__POSITION@@@Z

// FUNCTION: LEGORACERS2 0x4a1da0 SYMBOL
// ?FindI@CBaseList@@IBEPAU__POSITION@@PAX@Z

// FUNCTION: LEGORACERS2 0x4a1de0 SYMBOL
// ?AddTailI@CBaseList@@IAEPAU__POSITION@@PAX@Z

// FUNCTION: LEGORACERS2 0x4a1e50 SYMBOL
// ?AddTail@CBaseList@@QAEHPAV1@@Z

// FUNCTION: LEGORACERS2 0x4a1ea0 SYMBOL
// ??1CNodeCache@CBaseList@@QAE@XZ
// ---- mtype.cpp ----

// GLOBAL: LEGORACERS2 0x538288
// GUID_NULL

// FUNCTION: LEGORACERS2 0x4a1ec0 SYMBOL
// ??1CMediaType@@QAE@XZ

// FUNCTION: LEGORACERS2 0x4a1ed0 SYMBOL
// ??0CMediaType@@QAE@XZ

// FUNCTION: LEGORACERS2 0x4a1ee0 SYMBOL
// ??4CMediaType@@QAEAAV0@ABU_AMMediaType@@@Z

// FUNCTION: LEGORACERS2 0x4a1f00 SYMBOL
// ??4CMediaType@@QAEAAV0@ABV0@@Z

// FUNCTION: LEGORACERS2 0x4a1f20 SYMBOL
// ?InitMediaType@CMediaType@@QAEXXZ

// FUNCTION: LEGORACERS2 0x4a1f40 SYMBOL
// ?IsPartiallySpecified@CMediaType@@QBEHXZ

// FUNCTION: LEGORACERS2 0x4a1f80 SYMBOL
// ?MatchesPartial@CMediaType@@QBEHPBV1@@Z

// FUNCTION: LEGORACERS2 0x4a2050 SYMBOL
// ?DeleteMediaType@@YGXPAU_AMMediaType@@@Z

// FUNCTION: LEGORACERS2 0x4a2070 SYMBOL
// ?CopyMediaType@@YGXPAU_AMMediaType@@PBU1@@Z

// FUNCTION: LEGORACERS2 0x4a20d0 SYMBOL
// ?FreeMediaType@@YGXAAU_AMMediaType@@@Z
