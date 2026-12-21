// reccmp annotations for the DirectShow base-class code (strmbase) in LEGORacers2.exe.
// The code itself is compiled straight from the local DirectX 8.0 SDK (samples\multimedia\directshow\
// baseclasses, see CMakeLists.txt) and is not annotated in place; no SDK source is stored in this repository.
// This header is never included; reccmp scans it through the source-root entry in reccmp-project.yml.
// One entry per function: address, then the decorated symbol name (these objects have no debug information, as in
// Microsoft's release project, so reccmp knows no other name for them). See notes/strmbase_library.md in the local (non-git) notes.
// The IUnknown methods (DECLARE_IUNKNOWN) and the adjustor thunks into them are NOT annotated here: their bodies
// fold (ICF) with identical ones of other classes, so neither a demangled name (reccmp pairs duplicates by address
// order) nor a fixed mangled SYMBOL (the PDB keeps one public name per folded body, and which one moves with
// unrelated objects) pairs them reliably. They are listed in library_folds.txt; tools/foldsyms.py (run by
// tools/cmp.sh) writes their SYMBOL annotations from the current PDB into library_folds_auto.h.

// LIBRARY: LEGORACERS2 0x49b940 SYMBOL
// ??0CBaseRenderer@@QAE@ABU_GUID@@PADPAUIUnknown@@PAJ@Z

// LIBRARY: LEGORACERS2 0x49ba30
// CBaseRenderer::`scalar deleting destructor'

// LIBRARY: LEGORACERS2 0x49ba50 SYMBOL
// ??1CBaseRenderer@@UAE@XZ

// LIBRARY: LEGORACERS2 0x49bb20 SYMBOL
// ?GetMediaPositionInterface@CBaseRenderer@@UAEJABU_GUID@@PAPAX@Z

// LIBRARY: LEGORACERS2 0x49bc50 SYMBOL
// ?NonDelegatingQueryInterface@CBaseRenderer@@UAGJABU_GUID@@PAPAX@Z

// LIBRARY: LEGORACERS2 0x49bcb0 SYMBOL
// ?SourceThreadCanWait@CBaseRenderer@@UAEJH@Z

// LIBRARY: LEGORACERS2 0x49bce0 SYMBOL
// ?WaitForRenderTime@CBaseRenderer@@UAEJXZ

// LIBRARY: LEGORACERS2 0x49bd50 SYMBOL
// ?WaitForReceiveToComplete@CBaseRenderer@@QAEXXZ

// LIBRARY: LEGORACERS2 0x49bdc0 SYMBOL
// ?GetState@CBaseRenderer@@UAGJKPAW4_FilterState@@@Z

// LIBRARY: LEGORACERS2 0x49be10 SYMBOL
// ?CompleteStateChange@CBaseRenderer@@UAEJW4_FilterState@@@Z

// LIBRARY: LEGORACERS2 0x49be80 SYMBOL
// ?Stop@CBaseRenderer@@UAGJXZ

// LIBRARY: LEGORACERS2 0x49bf50 SYMBOL
// ?Pause@CBaseRenderer@@UAGJXZ

// LIBRARY: LEGORACERS2 0x49c040 SYMBOL
// ??1CCritSec@@QAE@XZ

// LIBRARY: LEGORACERS2 0x49c050 SYMBOL
// ??1CAutoLock@@QAE@XZ

// LIBRARY: LEGORACERS2 0x49c060 SYMBOL
// ?Run@CBaseRenderer@@UAGJ_J@Z

// LIBRARY: LEGORACERS2 0x49c170 SYMBOL
// ?GetPin@CBaseRenderer@@UAEPAVCBasePin@@H@Z

// LIBRARY: LEGORACERS2 0x49c230 SYMBOL
// ?FindPin@CBaseRenderer@@UAGJPBGPAPAUIPin@@@Z

// LIBRARY: LEGORACERS2 0x49c2a0 SYMBOL
// ?EndOfStream@CBaseRenderer@@UAEJXZ

// LIBRARY: LEGORACERS2 0x49c2e0 SYMBOL
// ?BeginFlush@CBaseRenderer@@UAEJXZ

// LIBRARY: LEGORACERS2 0x49c320 SYMBOL
// ?EndFlush@CBaseRenderer@@UAEJXZ

// LIBRARY: LEGORACERS2 0x49c340 SYMBOL
// ?CompleteConnect@CBaseRenderer@@UAEJPAUIPin@@@Z

// LIBRARY: LEGORACERS2 0x49c360 SYMBOL
// ?Inactive@CBaseRenderer@@UAEJXZ

// LIBRARY: LEGORACERS2 0x49c380 SYMBOL
// ?BreakConnect@CBaseRenderer@@UAEJXZ

// LIBRARY: LEGORACERS2 0x49c3f0 SYMBOL
// ?GetSampleTimes@CBaseRenderer@@UAEJPAUIMediaSample@@PA_J1@Z

// LIBRARY: LEGORACERS2 0x49c450 SYMBOL
// ?ShouldDrawSampleNow@CBaseRenderer@@UAEJPAUIMediaSample@@PA_J1@Z

// LIBRARY: LEGORACERS2 0x49c460 SYMBOL
// ?SignalTimerFired@CBaseRenderer@@QAEXXZ

// LIBRARY: LEGORACERS2 0x49c470 SYMBOL
// ?CancelNotification@CBaseRenderer@@UAEJXZ

// LIBRARY: LEGORACERS2 0x49c4a0 SYMBOL
// ?ScheduleSample@CBaseRenderer@@UAEHPAUIMediaSample@@@Z

// LIBRARY: LEGORACERS2 0x49c530 SYMBOL
// ?Render@CBaseRenderer@@UAEJPAUIMediaSample@@@Z

// LIBRARY: LEGORACERS2 0x49c580 SYMBOL
// ?HaveCurrentSample@CBaseRenderer@@UAEHXZ

// LIBRARY: LEGORACERS2 0x49c5b0 SYMBOL
// ?GetCurrentSample@CBaseRenderer@@UAEPAUIMediaSample@@XZ

// LIBRARY: LEGORACERS2 0x49c610 SYMBOL
// ?PrepareReceive@CBaseRenderer@@UAEJPAUIMediaSample@@@Z

// LIBRARY: LEGORACERS2 0x49c780 SYMBOL
// ?Receive@CBaseRenderer@@UAEJPAUIMediaSample@@@Z

// LIBRARY: LEGORACERS2 0x49c8e0 SYMBOL
// ?ClearPendingSample@CBaseRenderer@@UAEJXZ

// LIBRARY: LEGORACERS2 0x49c950 SYMBOL
// ?EndOfStreamTimer@@YGXIIKKK@Z

// LIBRARY: LEGORACERS2 0x49c960 SYMBOL
// ?TimerCallback@CBaseRenderer@@QAEXXZ

// LIBRARY: LEGORACERS2 0x49c9c0 SYMBOL
// ?SendEndOfStream@CBaseRenderer@@UAEJXZ

// LIBRARY: LEGORACERS2 0x49ca80 SYMBOL
// ?NotifyEndOfStream@CBaseRenderer@@QAEJXZ

// LIBRARY: LEGORACERS2 0x49cb30 SYMBOL
// ?ResetEndOfStream@CBaseRenderer@@UAEJXZ

// LIBRARY: LEGORACERS2 0x49cb70 SYMBOL
// ?ResetEndOfStreamTimer@CBaseRenderer@@QAEXXZ

// LIBRARY: LEGORACERS2 0x49cb90 SYMBOL
// ?StartStreaming@CBaseRenderer@@UAEJXZ

// LIBRARY: LEGORACERS2 0x49cc40 SYMBOL
// ?StopStreaming@CBaseRenderer@@UAEJXZ

// LIBRARY: LEGORACERS2 0x49ccb0 SYMBOL
// ?SetRepaintStatus@CBaseRenderer@@QAEXH@Z

// LIBRARY: LEGORACERS2 0x49cce0 SYMBOL
// ??0CRendererInputPin@@QAE@PAVCBaseRenderer@@PAJPBG@Z

// LIBRARY: LEGORACERS2 0x49cd30
// CRendererInputPin::`scalar deleting destructor'

// LIBRARY: LEGORACERS2 0x49cd50 SYMBOL
// ??1CRendererInputPin@@UAE@XZ

// LIBRARY: LEGORACERS2 0x49cd60 SYMBOL
// ?EndOfStream@CRendererInputPin@@UAGJXZ

// LIBRARY: LEGORACERS2 0x49ce00 SYMBOL
// ?BeginFlush@CRendererInputPin@@UAGJXZ

// LIBRARY: LEGORACERS2 0x49cea0 SYMBOL
// ?EndFlush@CRendererInputPin@@UAGJXZ

// LIBRARY: LEGORACERS2 0x49cf40 SYMBOL
// ?Receive@CRendererInputPin@@UAGJPAUIMediaSample@@@Z

// LIBRARY: LEGORACERS2 0x49cf60 SYMBOL
// ?BreakConnect@CRendererInputPin@@UAEJXZ

// LIBRARY: LEGORACERS2 0x49cf80 SYMBOL
// ?CompleteConnect@CRendererInputPin@@UAEJPAUIPin@@@Z

// LIBRARY: LEGORACERS2 0x49cfb0 SYMBOL
// ?QueryId@CRendererInputPin@@UAGJPAPAG@Z

// LIBRARY: LEGORACERS2 0x49cff0 SYMBOL
// ?CheckMediaType@CRendererInputPin@@UAEJPBVCMediaType@@@Z

// LIBRARY: LEGORACERS2 0x49d010 SYMBOL
// ?Active@CRendererInputPin@@UAEJXZ

// LIBRARY: LEGORACERS2 0x49d020 SYMBOL
// ?Inactive@CRendererInputPin@@UAEJXZ

// LIBRARY: LEGORACERS2 0x49d030 SYMBOL
// ?SetMediaType@CRendererInputPin@@UAEJPBVCMediaType@@@Z

// LIBRARY: LEGORACERS2 0x49d060 SYMBOL
// ?QueryInternalConnections@CBasePin@@UAGJPAPAUIPin@@PAK@Z

// LIBRARY: LEGORACERS2 0x49d070 SYMBOL
// ??0CBaseVideoRenderer@@QAE@ABU_GUID@@PADPAUIUnknown@@PAJ@Z

// LIBRARY: LEGORACERS2 0x49d110
// CBaseVideoRenderer::`scalar deleting destructor'

// LIBRARY: LEGORACERS2 0x49d130 SYMBOL
// ??1CBaseVideoRenderer@@UAE@XZ

// LIBRARY: LEGORACERS2 0x49d160 SYMBOL
// ?ResetStreamingTimes@CBaseVideoRenderer@@UAEJXZ

// LIBRARY: LEGORACERS2 0x49d240 SYMBOL
// ?OnStartStreaming@CBaseVideoRenderer@@UAEJXZ

// LIBRARY: LEGORACERS2 0x49d250 SYMBOL
// ?OnStopStreaming@CBaseVideoRenderer@@UAEJXZ

// LIBRARY: LEGORACERS2 0x49d270 SYMBOL
// ?PreparePerformanceData@CBaseVideoRenderer@@QAEXHH@Z

// LIBRARY: LEGORACERS2 0x49d290 SYMBOL
// ?RecordFrameLateness@CBaseVideoRenderer@@UAEXHH@Z

// LIBRARY: LEGORACERS2 0x49d3b0 SYMBOL
// ?ThrottleWait@CBaseVideoRenderer@@QAEXXZ

// LIBRARY: LEGORACERS2 0x49d3e0 SYMBOL
// ?OnDirectRender@CBaseVideoRenderer@@UAEXPAUIMediaSample@@@Z

// LIBRARY: LEGORACERS2 0x49d420 SYMBOL
// ?OnRenderStart@CBaseVideoRenderer@@UAEXPAUIMediaSample@@@Z

// LIBRARY: LEGORACERS2 0x49d450 SYMBOL
// ?OnRenderEnd@CBaseVideoRenderer@@UAEXPAUIMediaSample@@@Z

// LIBRARY: LEGORACERS2 0x49d4b0 SYMBOL
// ?SetSink@CBaseVideoRenderer@@UAGJPAUIQualityControl@@@Z

// LIBRARY: LEGORACERS2 0x49d4c0 SYMBOL
// ?Notify@CBaseVideoRenderer@@UAGJPAUIBaseFilter@@UtagQuality@@@Z

// LIBRARY: LEGORACERS2 0x49d500 SYMBOL
// ?SendQuality@CBaseVideoRenderer@@UAEJ_J0@Z

// LIBRARY: LEGORACERS2 0x49d680 SYMBOL
// ?ShouldDrawSampleNow@CBaseVideoRenderer@@UAEJPAUIMediaSample@@PA_J1@Z

// LIBRARY: LEGORACERS2 0x49dae0 SYMBOL
// ?ScheduleSample@CBaseVideoRenderer@@UAEHPAUIMediaSample@@@Z

// LIBRARY: LEGORACERS2 0x49db10 SYMBOL
// ?get_FramesDroppedInRenderer@CBaseVideoRenderer@@UAGJPAH@Z

// LIBRARY: LEGORACERS2 0x49db50 SYMBOL
// ?get_FramesDrawn@CBaseVideoRenderer@@UAGJPAH@Z

// LIBRARY: LEGORACERS2 0x49db90 SYMBOL
// ?get_AvgFrameRate@CBaseVideoRenderer@@UAGJPAH@Z

// LIBRARY: LEGORACERS2 0x49dc10 SYMBOL
// ?get_AvgSyncOffset@CBaseVideoRenderer@@UAGJPAH@Z

// LIBRARY: LEGORACERS2 0x49dca0 SYMBOL
// ?isqrt@@YAHH@Z

// LIBRARY: LEGORACERS2 0x49dd00 SYMBOL
// ?GetStdDev@CBaseVideoRenderer@@QAEJHPAH_J1@Z

// LIBRARY: LEGORACERS2 0x49ddd0 SYMBOL
// ?get_DevSyncOffset@CBaseVideoRenderer@@UAGJPAH@Z

// LIBRARY: LEGORACERS2 0x49de00 SYMBOL
// ?get_Jitter@CBaseVideoRenderer@@UAGJPAH@Z

// LIBRARY: LEGORACERS2 0x49de30 SYMBOL
// ?NonDelegatingQueryInterface@CBaseVideoRenderer@@UAGJABU_GUID@@PAPAX@Z

// LIBRARY: LEGORACERS2 0x49dec0 SYMBOL
// ?JoinFilterGraph@CBaseVideoRenderer@@UAGJPAUIFilterGraph@@PBG@Z

// LIBRARY: LEGORACERS2 0x49df60 SYMBOL
// _CreateMemoryAllocator@4

// LIBRARY: LEGORACERS2 0x49df80 SYMBOL
// ?NonDelegatingQueryInterface@CBaseFilter@@UAGJABU_GUID@@PAPAX@Z

// LIBRARY: LEGORACERS2 0x49e070 SYMBOL
// ??0CBaseFilter@@QAE@PBDPAUIUnknown@@PAVCCritSec@@ABU_GUID@@@Z

// LIBRARY: LEGORACERS2 0x49e0d0 SYMBOL
// ??1CBaseFilter@@UAE@XZ

// LIBRARY: LEGORACERS2 0x49e150 SYMBOL
// ?GetClassID@CBaseFilter@@UAGJPAU_GUID@@@Z

// LIBRARY: LEGORACERS2 0x49e190 SYMBOL
// ?SetSyncSource@CBaseFilter@@UAGJPAUIReferenceClock@@@Z

// LIBRARY: LEGORACERS2 0x49e200 SYMBOL
// ?GetSyncSource@CBaseFilter@@UAGJPAPAUIReferenceClock@@@Z

// LIBRARY: LEGORACERS2 0x49e290 SYMBOL
// ?Stop@CBaseFilter@@UAGJXZ

// LIBRARY: LEGORACERS2 0x49e340 SYMBOL
// ??1CUnknown@@UAE@XZ

// LIBRARY: LEGORACERS2 0x49e350 SYMBOL
// ?Pause@CBaseFilter@@UAGJXZ

// LIBRARY: LEGORACERS2 0x49e400 SYMBOL
// ?Run@CBaseFilter@@UAGJ_J@Z

// LIBRARY: LEGORACERS2 0x49e4f0 SYMBOL
// ?StreamTime@CBaseFilter@@UAEJAAVCRefTime@@@Z

// LIBRARY: LEGORACERS2 0x49e530 SYMBOL
// ?EnumPins@CBaseFilter@@UAGJPAPAUIEnumPins@@@Z

// LIBRARY: LEGORACERS2 0x49e5c0 SYMBOL
// ?QueryFilterInfo@CBaseFilter@@UAGJPAU_FilterInfo@@@Z

// LIBRARY: LEGORACERS2 0x49e610 SYMBOL
// ?JoinFilterGraph@CBaseFilter@@UAGJPAUIFilterGraph@@PBG@Z

// LIBRARY: LEGORACERS2 0x49e6f0
// CBaseFilter::QueryVendorInfo

// LIBRARY: LEGORACERS2 0x49e700 SYMBOL
// ?NotifyEvent@CBaseFilter@@QAEJJJJ@Z

// LIBRARY: LEGORACERS2 0x49e760 SYMBOL
// ?GetPinVersion@CBaseFilter@@UAEJXZ

// LIBRARY: LEGORACERS2 0x49e770 SYMBOL
// ?Register@CBaseFilter@@UAGJXZ

// LIBRARY: LEGORACERS2 0x49e7e0 SYMBOL
// ?Unregister@CBaseFilter@@UAGJXZ

// LIBRARY: LEGORACERS2 0x49e860 SYMBOL
// ??0CEnumPins@@QAE@PAVCBaseFilter@@PAV0@@Z

// LIBRARY: LEGORACERS2 0x49e920
// CEnumPins::`scalar deleting destructor'

// LIBRARY: LEGORACERS2 0x49e950 SYMBOL
// ??1CEnumPins@@UAE@XZ

// LIBRARY: LEGORACERS2 0x49e9b0 SYMBOL
// ?QueryInterface@CEnumPins@@UAGJABU_GUID@@PAPAX@Z

// LIBRARY: LEGORACERS2 0x49ea10 SYMBOL
// ?AddRef@CEnumPins@@UAGKXZ

// LIBRARY: LEGORACERS2 0x49ea30 SYMBOL
// ?Release@CEnumPins@@UAGKXZ

// LIBRARY: LEGORACERS2 0x49ea60 SYMBOL
// ?Clone@CEnumPins@@UAGJPAPAUIEnumPins@@@Z

// LIBRARY: LEGORACERS2 0x49eb10 SYMBOL
// ?Next@CEnumPins@@UAGJKPAPAUIPin@@PAK@Z

// LIBRARY: LEGORACERS2 0x49ec20 SYMBOL
// ?Skip@CEnumPins@@UAGJK@Z

// LIBRARY: LEGORACERS2 0x49ec60 SYMBOL
// ?Reset@CEnumPins@@UAGJXZ

// LIBRARY: LEGORACERS2 0x49ec90 SYMBOL
// ?Refresh@CEnumPins@@AAGJXZ

// LIBRARY: LEGORACERS2 0x49ecc0 SYMBOL
// ??0CEnumMediaTypes@@QAE@PAVCBasePin@@PAV0@@Z

// LIBRARY: LEGORACERS2 0x49ed20
// CEnumMediaTypes::`scalar deleting destructor'

// LIBRARY: LEGORACERS2 0x49ed40 SYMBOL
// ??1CEnumMediaTypes@@UAE@XZ

// LIBRARY: LEGORACERS2 0x49ed60 SYMBOL
// ?QueryInterface@CEnumMediaTypes@@UAGJABU_GUID@@PAPAX@Z

// LIBRARY: LEGORACERS2 0x49edc0 SYMBOL
// ?AddRef@CEnumMediaTypes@@UAGKXZ

// LIBRARY: LEGORACERS2 0x49ede0 SYMBOL
// ?Release@CEnumMediaTypes@@UAGKXZ

// LIBRARY: LEGORACERS2 0x49ee10 SYMBOL
// ?Clone@CEnumMediaTypes@@UAGJPAPAUIEnumMediaTypes@@@Z

// LIBRARY: LEGORACERS2 0x49eec0 SYMBOL
// ?Next@CEnumMediaTypes@@UAGJKPAPAU_AMMediaType@@PAK@Z

// LIBRARY: LEGORACERS2 0x49f040 SYMBOL
// ?Skip@CEnumMediaTypes@@UAGJK@Z

// LIBRARY: LEGORACERS2 0x49f110 SYMBOL
// ?Reset@CEnumMediaTypes@@UAGJXZ

// LIBRARY: LEGORACERS2 0x49f130 SYMBOL
// ??0CBasePin@@QAE@PADPAVCBaseFilter@@PAVCCritSec@@PAJPBGW4_PinDirection@@@Z

// LIBRARY: LEGORACERS2 0x49f220 SYMBOL
// ??1CBasePin@@UAE@XZ

// LIBRARY: LEGORACERS2 0x49f2a0 SYMBOL
// ?NonDelegatingQueryInterface@CBasePin@@UAGJABU_GUID@@PAPAX@Z

// LIBRARY: LEGORACERS2 0x49f330 SYMBOL
// ?NonDelegatingAddRef@CBasePin@@UAGKXZ

// LIBRARY: LEGORACERS2 0x49f350 SYMBOL
// ?NonDelegatingRelease@CBasePin@@UAGKXZ

// LIBRARY: LEGORACERS2 0x49f370 SYMBOL
// ?Connect@CBasePin@@UAGJPAUIPin@@PBU_AMMediaType@@@Z

// LIBRARY: LEGORACERS2 0x49f480 SYMBOL
// ?AttemptConnection@CBasePin@@IAEJPAUIPin@@PBVCMediaType@@@Z

// LIBRARY: LEGORACERS2 0x49f540 SYMBOL
// ?TryMediaTypes@CBasePin@@IAEJPAUIPin@@PBVCMediaType@@PAUIEnumMediaTypes@@@Z

// LIBRARY: LEGORACERS2 0x49f620 SYMBOL
// ?AgreeMediaType@CBasePin@@IAEJPAUIPin@@PBVCMediaType@@@Z

// LIBRARY: LEGORACERS2 0x49f700 SYMBOL
// ?SetMediaType@CBasePin@@UAEJPBVCMediaType@@@Z

// LIBRARY: LEGORACERS2 0x49f720 SYMBOL
// ?CheckConnect@CBasePin@@UAEJPAUIPin@@@Z

// LIBRARY: LEGORACERS2 0x49f750 SYMBOL
// ?ReceiveConnection@CBasePin@@UAGJPAUIPin@@PBU_AMMediaType@@@Z

// LIBRARY: LEGORACERS2 0x49f8c0 SYMBOL
// ?Disconnect@CBasePin@@UAGJXZ

// LIBRARY: LEGORACERS2 0x49f950 SYMBOL
// ?DisconnectInternal@CBasePin@@IAGJXZ

// LIBRARY: LEGORACERS2 0x49f990 SYMBOL
// ?ConnectedTo@CBasePin@@UAGJPAPAUIPin@@@Z

// LIBRARY: LEGORACERS2 0x49f9c0 SYMBOL
// ?ConnectionMediaType@CBasePin@@UAGJPAU_AMMediaType@@@Z

// LIBRARY: LEGORACERS2 0x49fa70 SYMBOL
// ?QueryPinInfo@CBasePin@@UAGJPAU_PinInfo@@@Z

// LIBRARY: LEGORACERS2 0x49fae0 SYMBOL
// ?QueryDirection@CBasePin@@UAGJPAW4_PinDirection@@@Z

// LIBRARY: LEGORACERS2 0x49fb00 SYMBOL
// ?QueryAccept@CBasePin@@UAGJPBU_AMMediaType@@@Z

// LIBRARY: LEGORACERS2 0x49fb30 SYMBOL
// ?EnumMediaTypes@CBasePin@@UAGJPAPAUIEnumMediaTypes@@@Z

// LIBRARY: LEGORACERS2 0x49fbc0 SYMBOL
// ?GetMediaType@CBasePin@@UAEJHPAVCMediaType@@@Z

// LIBRARY: LEGORACERS2 0x49fbd0 SYMBOL
// ?GetMediaTypeVersion@CBasePin@@UAEJXZ

// LIBRARY: LEGORACERS2 0x49fbe0 SYMBOL
// ?Run@CBasePin@@UAEJ_J@Z

// LIBRARY: LEGORACERS2 0x49fbf0 SYMBOL
// ?SetSink@CBasePin@@UAGJPAUIQualityControl@@@Z

// LIBRARY: LEGORACERS2 0x49fc20 SYMBOL
// ?NewSegment@CBasePin@@UAGJ_J0N@Z

// LIBRARY: LEGORACERS2 0x49fc60 SYMBOL
// ??0CBaseInputPin@@QAE@PADPAVCBaseFilter@@PAVCCritSec@@PAJPBG@Z

// LIBRARY: LEGORACERS2 0x49fcc0 SYMBOL
// ??1CBaseInputPin@@UAE@XZ

// LIBRARY: LEGORACERS2 0x49fd20 SYMBOL
// ?NonDelegatingQueryInterface@CBaseInputPin@@UAGJABU_GUID@@PAPAX@Z

// LIBRARY: LEGORACERS2 0x49fd80 SYMBOL
// ?GetAllocator@CBaseInputPin@@UAGJPAPAUIMemAllocator@@@Z

// LIBRARY: LEGORACERS2 0x49fe10 SYMBOL
// ?NotifyAllocator@CBaseInputPin@@UAGJPAUIMemAllocator@@H@Z

// LIBRARY: LEGORACERS2 0x49fe90 SYMBOL
// ?BreakConnect@CBaseInputPin@@UAEJXZ

// LIBRARY: LEGORACERS2 0x49fed0 SYMBOL
// ?Receive@CBaseInputPin@@UAGJPAUIMediaSample@@@Z

// LIBRARY: LEGORACERS2 0x4a0030 SYMBOL
// ?ReceiveMultiple@CBaseInputPin@@UAGJPAPAUIMediaSample@@JPAJ@Z

// LIBRARY: LEGORACERS2 0x4a0080 SYMBOL
// ?ReceiveCanBlock@CBaseInputPin@@UAGJXZ

// LIBRARY: LEGORACERS2 0x4a0140 SYMBOL
// ?BeginFlush@CBaseInputPin@@UAGJXZ

// LIBRARY: LEGORACERS2 0x4a0170 SYMBOL
// ?EndFlush@CBaseInputPin@@UAGJXZ

// LIBRARY: LEGORACERS2 0x4a01a0 SYMBOL
// ?Notify@CBaseInputPin@@UAGJPAUIBaseFilter@@UtagQuality@@@Z

// LIBRARY: LEGORACERS2 0x4a01c0 SYMBOL
// ?CheckStreaming@CBaseInputPin@@UAEJXZ

// LIBRARY: LEGORACERS2 0x4a01f0 SYMBOL
// _AMovieSetupRegisterFilter@12

// LIBRARY: LEGORACERS2 0x4a03d0 SYMBOL
// ??0CBaseObject@@QAE@PBD@Z

// LIBRARY: LEGORACERS2 0x4a03f0 SYMBOL
// ??1CBaseObject@@QAE@XZ

// LIBRARY: LEGORACERS2 0x4a0420 SYMBOL
// ?LoadOLEAut32@@YAPAUHINSTANCE__@@XZ

// LIBRARY: LEGORACERS2 0x4a0440 SYMBOL
// ??0CUnknown@@QAE@PBDPAUIUnknown@@@Z

// LIBRARY: LEGORACERS2 0x4a0480 SYMBOL
// ?NonDelegatingQueryInterface@CUnknown@@UAGJABU_GUID@@PAPAX@Z

// LIBRARY: LEGORACERS2 0x4a04d0 SYMBOL
// ?NonDelegatingAddRef@CUnknown@@UAGKXZ

// LIBRARY: LEGORACERS2 0x4a04f0 SYMBOL
// ?NonDelegatingRelease@CUnknown@@UAGKXZ

// LIBRARY: LEGORACERS2 0x4a0530 SYMBOL
// _GetInterface@8

// LIBRARY: LEGORACERS2 0x4a0560 SYMBOL
// ??0CAMEvent@@QAE@H@Z

// LIBRARY: LEGORACERS2 0x4a0580 SYMBOL
// ??1CAMEvent@@QAE@XZ

// LIBRARY: LEGORACERS2 0x4a0590 SYMBOL
// ?lstrcpyWInternal@@YGPAGPAGPBG@Z

// LIBRARY: LEGORACERS2 0x4a05d0 SYMBOL
// ?lstrcpynWInternal@@YGPAGPAGPBGH@Z

// LIBRARY: LEGORACERS2 0x4a0620 SYMBOL
// ?lstrcmpWInternal@@YGHPBG0@Z

// LIBRARY: LEGORACERS2 0x4a0670 SYMBOL
// ?lstrlenWInternal@@YGHPBG@Z

// LIBRARY: LEGORACERS2 0x4a0690 SYMBOL
// ?llMulDiv@@YG_J_J000@Z

// LIBRARY: LEGORACERS2 0x4a0a20 SYMBOL
// ?WaitDispatchingMessages@@YGKPAXKPAUHWND__@@I0@Z

// LIBRARY: LEGORACERS2 0x4a0c60 SYMBOL
// ?GetTypeInfoCount@CBaseDispatch@@QAGJPAI@Z

// LIBRARY: LEGORACERS2 0x4a0c80 SYMBOL
// ?GetTypeInfo@CBaseDispatch@@QAGJABU_GUID@@IKPAPAUITypeInfo@@@Z

// LIBRARY: LEGORACERS2 0x4a0d90 SYMBOL
// ?GetIDsOfNames@CBaseDispatch@@QAGJABU_GUID@@PAPAGIKPAJ@Z

// LIBRARY: LEGORACERS2 0x4a0fb0
// CPosPassThru::`scalar deleting destructor'

// LIBRARY: LEGORACERS2 0x4a0fe0 SYMBOL
// ??1CPosPassThru@@UAE@XZ

// GUID constants from the DX8 SDK GUID libraries (strmiids.lib, dxguid.lib), referenced by the base classes
// and by game code (DirectPlay 8 in cNetworkManager). Linked prebuilt: their names come from our PDB (b222).
// GLOBAL: LEGORACERS2 0x534b78
extern "C" const GUID IID_IMediaEventSink;

// GLOBAL: LEGORACERS2 0x534b88
extern "C" const GUID IID_IQualityControl;

// GLOBAL: LEGORACERS2 0x534b98
extern "C" const GUID IID_IFilterMapper;

// GLOBAL: LEGORACERS2 0x534bb8
extern "C" const GUID IID_IAMovieSetup;

// GLOBAL: LEGORACERS2 0x534bc8
extern "C" const GUID IID_IMemInputPin;

// GLOBAL: LEGORACERS2 0x534bd8
extern "C" const GUID IID_IMemAllocator;

// GLOBAL: LEGORACERS2 0x534be8
extern "C" const GUID IID_IMediaSample2;

// GLOBAL: LEGORACERS2 0x534c08
extern "C" const GUID IID_IMediaFilter;

// GLOBAL: LEGORACERS2 0x534c18
extern "C" const GUID IID_IEnumMediaTypes;

// GLOBAL: LEGORACERS2 0x534c28
extern "C" const GUID IID_IEnumPins;

// GLOBAL: LEGORACERS2 0x534c38
extern "C" const GUID IID_IPin;

// GLOBAL: LEGORACERS2 0x534c78
extern "C" const GUID IID_IQualProp;

// GLOBAL: LEGORACERS2 0x534c98
extern "C" const GUID CLSID_MemoryAllocator;

// GLOBAL: LEGORACERS2 0x534cd8
extern "C" const GUID CLSID_FilterMapper;

// GLOBAL: LEGORACERS2 0x538268
extern "C" const GUID IID_IUnknown;

// GLOBAL: LEGORACERS2 0x538278
extern "C" const GUID IID_IPersist;

// GLOBAL: LEGORACERS2 0x5382f8
extern "C" const GUID CLSID_DP8SP_TCPIP;

// GLOBAL: LEGORACERS2 0x538308
extern "C" const GUID CLSID_DP8SP_SERIAL;

// GLOBAL: LEGORACERS2 0x538318
extern "C" const GUID CLSID_DP8SP_MODEM;

// GLOBAL: LEGORACERS2 0x538328
extern "C" const GUID CLSID_DP8SP_IPX;

// GLOBAL: LEGORACERS2 0x538358
extern "C" const GUID IID_IDirectPlay8Address;

// GLOBAL: LEGORACERS2 0x538368
extern "C" const GUID CLSID_DirectPlay8Address;

// The head of ctlutil.cpp (CBaseDispatch, CMediaPosition, the CPosPassThru constructor). The whole unit is compiled
// from the SDK file trimmed by tools/sdkpatch.py (cmake/lr2_libs.cmake); from 0x4a1050 on it is annotated in
// ctlutil_wxlist_mtype.h. b225, sdk1.
// LIBRARY: LEGORACERS2 0x4a0c50 SYMBOL
// ??1CBaseDispatch@@QAE@XZ

// LIBRARY: LEGORACERS2 0x4a0de0 SYMBOL
// ??0CMediaPosition@@QAE@PBDPAUIUnknown@@@Z

// LIBRARY: LEGORACERS2 0x4a0e10 SYMBOL
// ?NonDelegatingQueryInterface@CMediaPosition@@UAGJABU_GUID@@PAPAX@Z

// LIBRARY: LEGORACERS2 0x4a0e60 SYMBOL
// ?GetTypeInfoCount@CMediaPosition@@UAGJPAI@Z

// LIBRARY: LEGORACERS2 0x4a0e80 SYMBOL
// ?GetTypeInfo@CMediaPosition@@UAGJIKPAPAUITypeInfo@@@Z

// LIBRARY: LEGORACERS2 0x4a0eb0 SYMBOL
// ?GetIDsOfNames@CMediaPosition@@UAGJABU_GUID@@PAPAGIKPAJ@Z

// LIBRARY: LEGORACERS2 0x4a0ee0 SYMBOL
// ?Invoke@CMediaPosition@@UAGJJABU_GUID@@KGPAUtagDISPPARAMS@@PAUtagVARIANT@@PAUtagEXCEPINFO@@PAI@Z

// LIBRARY: LEGORACERS2 0x4a0f60 SYMBOL
// ??0CPosPassThru@@QAE@PBDPAUIUnknown@@PAJPAUIPin@@@Z

// Run-time helpers linked from the CRT (llMulDiv calls them).
// LIBRARY: LEGORACERS2 0x51a920
// __allshl

// LIBRARY: LEGORACERS2 0x51a940
// __aullrem

// LIBRARY: LEGORACERS2 0x51a9c0
// __aulldiv

// Data of combase.cpp: the object counter and the lazily loaded OleAut32 module.
// GLOBAL: LEGORACERS2 0x57877c SYMBOL
// ?m_cObjects@CBaseObject@@0JA

// GLOBAL: LEGORACERS2 0x578778 SYMBOL
// ?hlibOLEAut32@@3PAUHINSTANCE__@@A

// 0x535078 is szOle32Aut, a static const char array: no symbol without debug information, reccmp finds it as a string.

// Vtables of the base classes whose constructors / destructors are compared (their pointers are stored as immediates).
// VTABLE: LEGORACERS2 0x534d58 CUnknown
// VTABLE: LEGORACERS2 0x534d1c IBaseFilter
// VTABLE: LEGORACERS2 0x534d08 IAMovieSetup
// class CBaseRenderer

// VTABLE: LEGORACERS2 0x534e8c CUnknown
// VTABLE: LEGORACERS2 0x534e44 IPin
// VTABLE: LEGORACERS2 0x534e30 IQualityControl
// VTABLE: LEGORACERS2 0x534e0c
// class CRendererInputPin

// VTABLE: LEGORACERS2 0x534f50 CUnknown
// VTABLE: LEGORACERS2 0x534f14 IBaseFilter
// VTABLE: LEGORACERS2 0x534f00 IAMovieSetup
// VTABLE: LEGORACERS2 0x534edc IQualProp
// VTABLE: LEGORACERS2 0x534ec8 IQualityControl
// class CBaseVideoRenderer

// VTABLE: LEGORACERS2 0x535014
// class IQualProp

// VTABLE: LEGORACERS2 0x535038
// class CEnumPins

// VTABLE: LEGORACERS2 0x535058
// class CEnumMediaTypes

// VTABLE: LEGORACERS2 0x535088
// class INonDelegatingUnknown

// GLOBAL: LEGORACERS2 0x534c58
extern "C" const GUID LIBID_QuartzTypeLib;

// VTABLE: LEGORACERS2 0x535120
// VTABLE: LEGORACERS2 0x5350d8 IMediaPosition
// VTABLE: LEGORACERS2 0x5350c8 CUnknown
// class CPosPassThru
