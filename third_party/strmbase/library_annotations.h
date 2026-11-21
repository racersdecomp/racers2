// reccmp annotations for the DirectShow base-class code (strmbase) in LEGORacers2.exe.
// The code itself is compiled straight from the local DirectX 8.0 SDK (samples\multimedia\directshow\
// baseclasses, see CMakeLists.txt) and is not annotated in place; no SDK source is stored in this repository.
// This header is never included; reccmp scans it through the source-root entry in reccmp-project.yml.
// One entry per function: address, then the symbol name. See notes/strmbase_library.md in the local (non-git) notes.
// The IUnknown methods (DECLARE_IUNKNOWN) and the adjustor thunks into them are NOT annotated here: their bodies
// fold (ICF) with identical ones of other classes, so neither a demangled name (reccmp pairs duplicates by address
// order) nor a fixed mangled SYMBOL (the PDB keeps one public name per folded body, and which one moves with
// unrelated objects) pairs them reliably. They are listed in library_folds.txt; tools/foldsyms.py (run by
// tools/cmp.sh) writes their SYMBOL annotations from the current PDB into library_folds_auto.h.

// LIBRARY: LEGORACERS2 0x49b940
// CBaseRenderer::CBaseRenderer

// LIBRARY: LEGORACERS2 0x49ba30
// CBaseRenderer::`scalar deleting destructor'

// LIBRARY: LEGORACERS2 0x49ba50
// CBaseRenderer::~CBaseRenderer

// LIBRARY: LEGORACERS2 0x49bb20
// CBaseRenderer::GetMediaPositionInterface

// LIBRARY: LEGORACERS2 0x49bc50
// CBaseRenderer::NonDelegatingQueryInterface

// LIBRARY: LEGORACERS2 0x49bcb0
// CBaseRenderer::SourceThreadCanWait

// LIBRARY: LEGORACERS2 0x49bce0
// CBaseRenderer::WaitForRenderTime

// LIBRARY: LEGORACERS2 0x49bd50
// CBaseRenderer::WaitForReceiveToComplete

// LIBRARY: LEGORACERS2 0x49bdc0
// CBaseRenderer::GetState

// LIBRARY: LEGORACERS2 0x49be10
// CBaseRenderer::CompleteStateChange

// LIBRARY: LEGORACERS2 0x49be80
// CBaseRenderer::Stop

// LIBRARY: LEGORACERS2 0x49bf50
// CBaseRenderer::Pause

// LIBRARY: LEGORACERS2 0x49c040
// CCritSec::~CCritSec

// LIBRARY: LEGORACERS2 0x49c050
// CAutoLock::~CAutoLock

// LIBRARY: LEGORACERS2 0x49c060
// CBaseRenderer::Run

// LIBRARY: LEGORACERS2 0x49c170
// CBaseRenderer::GetPin

// LIBRARY: LEGORACERS2 0x49c230
// CBaseRenderer::FindPin

// LIBRARY: LEGORACERS2 0x49c2a0
// CBaseRenderer::EndOfStream

// LIBRARY: LEGORACERS2 0x49c2e0
// CBaseRenderer::BeginFlush

// LIBRARY: LEGORACERS2 0x49c320
// CBaseRenderer::EndFlush

// LIBRARY: LEGORACERS2 0x49c340
// CBaseRenderer::CompleteConnect

// LIBRARY: LEGORACERS2 0x49c360
// CBaseRenderer::Inactive

// LIBRARY: LEGORACERS2 0x49c380
// CBaseRenderer::BreakConnect

// LIBRARY: LEGORACERS2 0x49c3f0
// CBaseRenderer::GetSampleTimes

// LIBRARY: LEGORACERS2 0x49c450
// CBaseRenderer::ShouldDrawSampleNow

// LIBRARY: LEGORACERS2 0x49c460
// CBaseRenderer::SignalTimerFired

// LIBRARY: LEGORACERS2 0x49c470
// CBaseRenderer::CancelNotification

// LIBRARY: LEGORACERS2 0x49c4a0
// CBaseRenderer::ScheduleSample

// LIBRARY: LEGORACERS2 0x49c530
// CBaseRenderer::Render

// LIBRARY: LEGORACERS2 0x49c580
// CBaseRenderer::HaveCurrentSample

// LIBRARY: LEGORACERS2 0x49c5b0
// CBaseRenderer::GetCurrentSample

// LIBRARY: LEGORACERS2 0x49c610
// CBaseRenderer::PrepareReceive

// LIBRARY: LEGORACERS2 0x49c780
// CBaseRenderer::Receive

// LIBRARY: LEGORACERS2 0x49c8e0
// CBaseRenderer::ClearPendingSample

// LIBRARY: LEGORACERS2 0x49c950
// EndOfStreamTimer

// LIBRARY: LEGORACERS2 0x49c960
// CBaseRenderer::TimerCallback

// LIBRARY: LEGORACERS2 0x49c9c0
// CBaseRenderer::SendEndOfStream

// LIBRARY: LEGORACERS2 0x49ca80
// CBaseRenderer::NotifyEndOfStream

// LIBRARY: LEGORACERS2 0x49cb30
// CBaseRenderer::ResetEndOfStream

// LIBRARY: LEGORACERS2 0x49cb70
// CBaseRenderer::ResetEndOfStreamTimer

// LIBRARY: LEGORACERS2 0x49cb90
// CBaseRenderer::StartStreaming

// LIBRARY: LEGORACERS2 0x49cc40
// CBaseRenderer::StopStreaming

// LIBRARY: LEGORACERS2 0x49ccb0
// CBaseRenderer::SetRepaintStatus

// LIBRARY: LEGORACERS2 0x49cce0
// CRendererInputPin::CRendererInputPin

// LIBRARY: LEGORACERS2 0x49cd30
// CRendererInputPin::`scalar deleting destructor'

// LIBRARY: LEGORACERS2 0x49cd50
// CRendererInputPin::~CRendererInputPin

// LIBRARY: LEGORACERS2 0x49cd60
// CRendererInputPin::EndOfStream

// LIBRARY: LEGORACERS2 0x49ce00
// CRendererInputPin::BeginFlush

// LIBRARY: LEGORACERS2 0x49cea0
// CRendererInputPin::EndFlush

// LIBRARY: LEGORACERS2 0x49cf40
// CRendererInputPin::Receive

// LIBRARY: LEGORACERS2 0x49cf60
// CRendererInputPin::BreakConnect

// LIBRARY: LEGORACERS2 0x49cf80
// CRendererInputPin::CompleteConnect

// LIBRARY: LEGORACERS2 0x49cfb0
// CRendererInputPin::QueryId

// LIBRARY: LEGORACERS2 0x49cff0
// CRendererInputPin::CheckMediaType

// LIBRARY: LEGORACERS2 0x49d010
// CRendererInputPin::Active

// LIBRARY: LEGORACERS2 0x49d020
// CRendererInputPin::Inactive

// LIBRARY: LEGORACERS2 0x49d030
// CRendererInputPin::SetMediaType

// LIBRARY: LEGORACERS2 0x49d060
// CBasePin::QueryInternalConnections

// LIBRARY: LEGORACERS2 0x49d070
// CBaseVideoRenderer::CBaseVideoRenderer

// LIBRARY: LEGORACERS2 0x49d110
// CBaseVideoRenderer::`scalar deleting destructor'

// LIBRARY: LEGORACERS2 0x49d130
// CBaseVideoRenderer::~CBaseVideoRenderer

// LIBRARY: LEGORACERS2 0x49d160
// CBaseVideoRenderer::ResetStreamingTimes

// LIBRARY: LEGORACERS2 0x49d240
// CBaseVideoRenderer::OnStartStreaming

// LIBRARY: LEGORACERS2 0x49d250
// CBaseVideoRenderer::OnStopStreaming

// LIBRARY: LEGORACERS2 0x49d270
// CBaseVideoRenderer::PreparePerformanceData

// LIBRARY: LEGORACERS2 0x49d290
// CBaseVideoRenderer::RecordFrameLateness

// LIBRARY: LEGORACERS2 0x49d3b0
// CBaseVideoRenderer::ThrottleWait

// LIBRARY: LEGORACERS2 0x49d3e0
// CBaseVideoRenderer::OnDirectRender

// LIBRARY: LEGORACERS2 0x49d420
// CBaseVideoRenderer::OnRenderStart

// LIBRARY: LEGORACERS2 0x49d450
// CBaseVideoRenderer::OnRenderEnd

// LIBRARY: LEGORACERS2 0x49d4b0
// CBaseVideoRenderer::SetSink

// LIBRARY: LEGORACERS2 0x49d4c0
// CBaseVideoRenderer::Notify

// LIBRARY: LEGORACERS2 0x49d500
// CBaseVideoRenderer::SendQuality

// LIBRARY: LEGORACERS2 0x49d680
// CBaseVideoRenderer::ShouldDrawSampleNow

// LIBRARY: LEGORACERS2 0x49dae0
// CBaseVideoRenderer::ScheduleSample

// LIBRARY: LEGORACERS2 0x49db10
// CBaseVideoRenderer::get_FramesDroppedInRenderer

// LIBRARY: LEGORACERS2 0x49db50
// CBaseVideoRenderer::get_FramesDrawn

// LIBRARY: LEGORACERS2 0x49db90
// CBaseVideoRenderer::get_AvgFrameRate

// LIBRARY: LEGORACERS2 0x49dc10
// CBaseVideoRenderer::get_AvgSyncOffset

// LIBRARY: LEGORACERS2 0x49dca0
// isqrt

// LIBRARY: LEGORACERS2 0x49dd00
// CBaseVideoRenderer::GetStdDev

// LIBRARY: LEGORACERS2 0x49ddd0
// CBaseVideoRenderer::get_DevSyncOffset

// LIBRARY: LEGORACERS2 0x49de00
// CBaseVideoRenderer::get_Jitter

// LIBRARY: LEGORACERS2 0x49de30
// CBaseVideoRenderer::NonDelegatingQueryInterface

// LIBRARY: LEGORACERS2 0x49dec0
// CBaseVideoRenderer::JoinFilterGraph

// LIBRARY: LEGORACERS2 0x49df60
// CreateMemoryAllocator

// LIBRARY: LEGORACERS2 0x49df80
// CBaseFilter::NonDelegatingQueryInterface

// LIBRARY: LEGORACERS2 0x49e070
// CBaseFilter::CBaseFilter

// LIBRARY: LEGORACERS2 0x49e0d0
// CBaseFilter::~CBaseFilter

// LIBRARY: LEGORACERS2 0x49e150
// CBaseFilter::GetClassID

// LIBRARY: LEGORACERS2 0x49e190
// CBaseFilter::SetSyncSource

// LIBRARY: LEGORACERS2 0x49e200
// CBaseFilter::GetSyncSource

// LIBRARY: LEGORACERS2 0x49e290
// CBaseFilter::Stop

// LIBRARY: LEGORACERS2 0x49e340
// CUnknown::~CUnknown

// LIBRARY: LEGORACERS2 0x49e350
// CBaseFilter::Pause

// LIBRARY: LEGORACERS2 0x49e400
// CBaseFilter::Run

// LIBRARY: LEGORACERS2 0x49e4f0
// CBaseFilter::StreamTime

// LIBRARY: LEGORACERS2 0x49e530
// CBaseFilter::EnumPins

// LIBRARY: LEGORACERS2 0x49e5c0
// CBaseFilter::QueryFilterInfo

// LIBRARY: LEGORACERS2 0x49e610
// CBaseFilter::JoinFilterGraph

// LIBRARY: LEGORACERS2 0x49e6f0
// CBaseFilter::QueryVendorInfo

// LIBRARY: LEGORACERS2 0x49e700
// CBaseFilter::NotifyEvent

// LIBRARY: LEGORACERS2 0x49e760
// CBaseFilter::GetPinVersion

// LIBRARY: LEGORACERS2 0x49e770
// CBaseFilter::Register

// LIBRARY: LEGORACERS2 0x49e7e0
// CBaseFilter::Unregister

// LIBRARY: LEGORACERS2 0x49e860
// CEnumPins::CEnumPins

// LIBRARY: LEGORACERS2 0x49e920
// CEnumPins::`scalar deleting destructor'

// LIBRARY: LEGORACERS2 0x49e950
// CEnumPins::~CEnumPins

// LIBRARY: LEGORACERS2 0x49e9b0
// CEnumPins::QueryInterface

// LIBRARY: LEGORACERS2 0x49ea10
// CEnumPins::AddRef

// LIBRARY: LEGORACERS2 0x49ea30
// CEnumPins::Release

// LIBRARY: LEGORACERS2 0x49ea60
// CEnumPins::Clone

// LIBRARY: LEGORACERS2 0x49eb10
// CEnumPins::Next

// LIBRARY: LEGORACERS2 0x49ec20
// CEnumPins::Skip

// LIBRARY: LEGORACERS2 0x49ec60
// CEnumPins::Reset

// LIBRARY: LEGORACERS2 0x49ec90
// CEnumPins::Refresh

// LIBRARY: LEGORACERS2 0x49ecc0
// CEnumMediaTypes::CEnumMediaTypes

// LIBRARY: LEGORACERS2 0x49ed20
// CEnumMediaTypes::`scalar deleting destructor'

// LIBRARY: LEGORACERS2 0x49ed40
// CEnumMediaTypes::~CEnumMediaTypes

// LIBRARY: LEGORACERS2 0x49ed60
// CEnumMediaTypes::QueryInterface

// LIBRARY: LEGORACERS2 0x49edc0
// CEnumMediaTypes::AddRef

// LIBRARY: LEGORACERS2 0x49ede0
// CEnumMediaTypes::Release

// LIBRARY: LEGORACERS2 0x49ee10
// CEnumMediaTypes::Clone

// LIBRARY: LEGORACERS2 0x49eec0
// CEnumMediaTypes::Next

// LIBRARY: LEGORACERS2 0x49f040
// CEnumMediaTypes::Skip

// LIBRARY: LEGORACERS2 0x49f110
// CEnumMediaTypes::Reset

// LIBRARY: LEGORACERS2 0x49f130
// CBasePin::CBasePin

// LIBRARY: LEGORACERS2 0x49f220
// CBasePin::~CBasePin

// LIBRARY: LEGORACERS2 0x49f2a0
// CBasePin::NonDelegatingQueryInterface

// LIBRARY: LEGORACERS2 0x49f330
// CBasePin::NonDelegatingAddRef

// LIBRARY: LEGORACERS2 0x49f350
// CBasePin::NonDelegatingRelease

// LIBRARY: LEGORACERS2 0x49f370
// CBasePin::Connect

// LIBRARY: LEGORACERS2 0x49f480
// CBasePin::AttemptConnection

// LIBRARY: LEGORACERS2 0x49f540
// CBasePin::TryMediaTypes

// LIBRARY: LEGORACERS2 0x49f620
// CBasePin::AgreeMediaType

// LIBRARY: LEGORACERS2 0x49f700
// CBasePin::SetMediaType

// LIBRARY: LEGORACERS2 0x49f720
// CBasePin::CheckConnect

// LIBRARY: LEGORACERS2 0x49f750
// CBasePin::ReceiveConnection

// LIBRARY: LEGORACERS2 0x49f8c0
// CBasePin::Disconnect

// LIBRARY: LEGORACERS2 0x49f950
// CBasePin::DisconnectInternal

// LIBRARY: LEGORACERS2 0x49f990
// CBasePin::ConnectedTo

// LIBRARY: LEGORACERS2 0x49f9c0
// CBasePin::ConnectionMediaType

// LIBRARY: LEGORACERS2 0x49fa70
// CBasePin::QueryPinInfo

// LIBRARY: LEGORACERS2 0x49fae0
// CBasePin::QueryDirection

// LIBRARY: LEGORACERS2 0x49fb00
// CBasePin::QueryAccept

// LIBRARY: LEGORACERS2 0x49fb30
// CBasePin::EnumMediaTypes

// LIBRARY: LEGORACERS2 0x49fbc0
// CBasePin::GetMediaType

// LIBRARY: LEGORACERS2 0x49fbd0
// CBasePin::GetMediaTypeVersion

// LIBRARY: LEGORACERS2 0x49fbe0
// CBasePin::Run

// LIBRARY: LEGORACERS2 0x49fbf0
// CBasePin::SetSink

// LIBRARY: LEGORACERS2 0x49fc20
// CBasePin::NewSegment

// LIBRARY: LEGORACERS2 0x49fc60
// CBaseInputPin::CBaseInputPin

// LIBRARY: LEGORACERS2 0x49fcc0
// CBaseInputPin::~CBaseInputPin

// LIBRARY: LEGORACERS2 0x49fd20
// CBaseInputPin::NonDelegatingQueryInterface

// LIBRARY: LEGORACERS2 0x49fd80
// CBaseInputPin::GetAllocator

// LIBRARY: LEGORACERS2 0x49fe10
// CBaseInputPin::NotifyAllocator

// LIBRARY: LEGORACERS2 0x49fe90
// CBaseInputPin::BreakConnect

// LIBRARY: LEGORACERS2 0x49fed0
// CBaseInputPin::Receive

// LIBRARY: LEGORACERS2 0x4a0030
// CBaseInputPin::ReceiveMultiple

// LIBRARY: LEGORACERS2 0x4a0080
// CBaseInputPin::ReceiveCanBlock

// LIBRARY: LEGORACERS2 0x4a0140
// CBaseInputPin::BeginFlush

// LIBRARY: LEGORACERS2 0x4a0170
// CBaseInputPin::EndFlush

// LIBRARY: LEGORACERS2 0x4a01a0
// CBaseInputPin::Notify

// LIBRARY: LEGORACERS2 0x4a01c0
// CBaseInputPin::CheckStreaming

// LIBRARY: LEGORACERS2 0x4a01f0
// AMovieSetupRegisterFilter

// LIBRARY: LEGORACERS2 0x4a03d0
// CBaseObject::CBaseObject

// LIBRARY: LEGORACERS2 0x4a03f0
// CBaseObject::~CBaseObject

// LIBRARY: LEGORACERS2 0x4a0420
// LoadOLEAut32

// LIBRARY: LEGORACERS2 0x4a0440
// CUnknown::CUnknown

// LIBRARY: LEGORACERS2 0x4a0480
// CUnknown::NonDelegatingQueryInterface

// LIBRARY: LEGORACERS2 0x4a04d0
// CUnknown::NonDelegatingAddRef

// LIBRARY: LEGORACERS2 0x4a04f0
// CUnknown::NonDelegatingRelease

// LIBRARY: LEGORACERS2 0x4a0530
// GetInterface

// LIBRARY: LEGORACERS2 0x4a0560
// CAMEvent::CAMEvent

// LIBRARY: LEGORACERS2 0x4a0580
// CAMEvent::~CAMEvent

// LIBRARY: LEGORACERS2 0x4a0590
// lstrcpyWInternal

// LIBRARY: LEGORACERS2 0x4a05d0
// lstrcpynWInternal

// LIBRARY: LEGORACERS2 0x4a0620
// lstrcmpWInternal

// LIBRARY: LEGORACERS2 0x4a0670
// lstrlenWInternal

// LIBRARY: LEGORACERS2 0x4a0690
// llMulDiv

// LIBRARY: LEGORACERS2 0x4a0a20
// WaitDispatchingMessages

// LIBRARY: LEGORACERS2 0x4a0c60
// CBaseDispatch::GetTypeInfoCount

// LIBRARY: LEGORACERS2 0x4a0c80
// CBaseDispatch::GetTypeInfo

// LIBRARY: LEGORACERS2 0x4a0d90
// CBaseDispatch::GetIDsOfNames

// LIBRARY: LEGORACERS2 0x4a0fb0
// CPosPassThru::`scalar deleting destructor'

// LIBRARY: LEGORACERS2 0x4a0fe0
// CPosPassThru::~CPosPassThru

// GUID constants from the DX8 SDK GUID libraries (strmiids.lib, dxguid.lib), referenced by the base classes
// and by game code (DirectPlay 8 in cNetwork). Linked prebuilt: their names come from our PDB (b222).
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

// The head of ctlutil.cpp (CBaseDispatch, CMediaPosition, the CPosPassThru constructor) is compiled from the SDK
// file cut at CPosPassThru::NonDelegatingQueryInterface (tools/sdkpatch.py, cmake/lr2_libs.cmake). b225.
// LIBRARY: LEGORACERS2 0x4a0c50
// CBaseDispatch::~CBaseDispatch

// LIBRARY: LEGORACERS2 0x4a0de0
// CMediaPosition::CMediaPosition

// LIBRARY: LEGORACERS2 0x4a0e10
// CMediaPosition::NonDelegatingQueryInterface

// LIBRARY: LEGORACERS2 0x4a0e60
// CMediaPosition::GetTypeInfoCount

// LIBRARY: LEGORACERS2 0x4a0e80
// CMediaPosition::GetTypeInfo

// LIBRARY: LEGORACERS2 0x4a0eb0
// CMediaPosition::GetIDsOfNames

// LIBRARY: LEGORACERS2 0x4a0ee0
// CMediaPosition::Invoke

// LIBRARY: LEGORACERS2 0x4a0f60
// CPosPassThru::CPosPassThru

// Run-time helpers linked from the CRT (llMulDiv calls them).
// LIBRARY: LEGORACERS2 0x51a870
// __alldiv

// LIBRARY: LEGORACERS2 0x51a920
// __allshl

// LIBRARY: LEGORACERS2 0x51a940
// __aullrem

// LIBRARY: LEGORACERS2 0x51a9c0
// __aulldiv

// LIBRARY: LEGORACERS2 0x51aa30
// __allmul

// Data of combase.cpp: the object counter and the lazily loaded OleAut32 module.
// GLOBAL: LEGORACERS2 0x57877c
long CBaseObject::m_cObjects;

// GLOBAL: LEGORACERS2 0x578778
static HINSTANCE hlibOLEAut32;

// GLOBAL: LEGORACERS2 0x535078
extern const char szOle32Aut[13];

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
