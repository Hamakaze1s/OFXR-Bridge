#pragma once

#include <d3d11.h>
#include <d3d12.h>

#include <cstdint>

// Versioned process-local ABI used by optional producers including the native ingress.
// The OpenXR layer owns all state and GPU snapshot lifetime; producers only
// publish inputs and send UI requests while both modules share one process.
constexpr std::uint32_t OFXR_PROVIDER_API_VERSION_V1 = 1;
constexpr std::uint32_t OFXR_PROVIDER_API_VERSION_V2 = 2;
constexpr std::uint32_t OFXR_PROVIDER_API_VERSION_V3 = 3;
constexpr std::uint32_t OFXR_PROVIDER_API_VERSION_V4 = 4;
constexpr std::uint32_t OFXR_PROVIDER_API_VERSION_V5 = 5;
struct OFXR_ControlSettingsV1 {
    std::uint32_t struct_size{sizeof(OFXR_ControlSettingsV1)};
    std::int32_t enabled{1};
    std::int32_t backend{};
    std::int32_t preset{1};
    std::int32_t scale{2};
    std::int32_t backward{};
    std::int32_t motion_vectors{};
};

struct OFXR_ControlSnapshotV1 {
    std::uint32_t struct_size{sizeof(OFXR_ControlSnapshotV1)};
    std::uint32_t api_version{OFXR_PROVIDER_API_VERSION_V1};
    OFXR_ControlSettingsV1 desired{};
    std::uint64_t revision{};
    std::uint32_t sessions{};
    std::uint32_t pending{};
    std::uint32_t bypass{};
    std::uint32_t ready{};
    std::uint32_t errors{};
    std::int32_t last_error{};
};

struct OFXR_ControlSettingsV2 {
    std::uint32_t struct_size{sizeof(OFXR_ControlSettingsV2)};
    std::int32_t enabled{1};
    std::int32_t backend{};
    std::int32_t preset{1};
    std::int32_t scale{2};
    std::int32_t backward{};
    std::int32_t motion_vectors{};
    std::int32_t frame_generation{};
};

struct OFXR_ControlSnapshotV2 {
    std::uint32_t struct_size{sizeof(OFXR_ControlSnapshotV2)};
    std::uint32_t api_version{OFXR_PROVIDER_API_VERSION_V2};
    OFXR_ControlSettingsV2 desired{};
    std::uint64_t revision{};
    std::uint32_t sessions{};
    std::uint32_t pending{};
    std::uint32_t bypass{};
    std::uint32_t ready{};
    std::uint32_t errors{};
    std::int32_t last_error{};
    std::uint32_t providers{};
};

// V3: Neural Rendering (DLSS NR) controls, so an in-game producer can drive the
// same settings as the F10 menu. Requests go through the same persisted path.
struct OFXR_NeuralSettingsV3 {
    std::uint32_t struct_size{sizeof(OFXR_NeuralSettingsV3)};
    std::int32_t enabled{};
    std::int32_t preset{};          // 0 Default, 1 A, 2 B, 3 C
    std::int32_t style{};
    float intensity{1.F};
    float local_structure{1.F};
    float local_tone{1.F};
    float global_tone{1.F};
    float skin_structure{-1.F};
    std::int32_t inject_point{2};   // 0 Before SR, 1 After SR, 2 Post-tonemap
    float working_scale{1.F};
    std::int32_t second_pass{};
    std::int32_t foveated{};        // crop NR to the foveal region
    float foveated_center_width{0.45F};
    float foveated_center_height{0.45F};
    float foveated_transition{0.10F};
};

struct OFXR_NeuralSnapshotV3 {
    std::uint32_t struct_size{sizeof(OFXR_NeuralSnapshotV3)};
    std::uint32_t api_version{OFXR_PROVIDER_API_VERSION_V3};
    OFXR_NeuralSettingsV3 desired{};
    std::uint64_t revision{};
    std::int32_t running{};
    std::int32_t model_missing{};
    std::int32_t post_tonemap_fallback{};
    std::int32_t connected{};
};

// V4: one settings block for frame generation and Neural Rendering. A request
// changes only the fields named in mask and can require the revision it was
// based on, so edits from the F10 menu or hotkeys are never overwritten with
// stale values. Requests use the same sanitized, persisted path as the menu.
enum OFXR_SettingsFieldV4 : std::uint64_t {
    OFXR_FIELD_FG_ENABLED = 1ull << 0,          // master frame generation switch (F7)
    OFXR_FIELD_FG_GENERATION = 1ull << 1,       // 0 OFXR, 1 FSR 3, 2 DLSS-G, 3 Hybrid, 4 RIFE
    OFXR_FIELD_FG_MULTIPLIER = 1ull << 2,       // target output factor; the engine clamps it
    OFXR_FIELD_FG_AUTO_MULTIPLIER = 1ull << 3,
    OFXR_FIELD_FG_AUTO_MAX_MULTIPLIER = 1ull << 4,
    OFXR_FIELD_NR_ENABLED = 1ull << 8,
    OFXR_FIELD_NR_PRESET = 1ull << 9,
    OFXR_FIELD_NR_STYLE = 1ull << 10,
    OFXR_FIELD_NR_INTENSITY = 1ull << 11,
    OFXR_FIELD_NR_LOCAL_STRUCTURE = 1ull << 12,
    OFXR_FIELD_NR_LOCAL_TONE = 1ull << 13,
    OFXR_FIELD_NR_GLOBAL_TONE = 1ull << 14,
    OFXR_FIELD_NR_SKIN_STRUCTURE = 1ull << 15,
    OFXR_FIELD_NR_INJECT_POINT = 1ull << 16,
    OFXR_FIELD_NR_WORKING_SCALE = 1ull << 17,
    OFXR_FIELD_NR_SECOND_PASS = 1ull << 18,
    OFXR_FIELD_NR_FOVEATED = 1ull << 19,
    OFXR_FIELD_NR_FOVEATED_REGION = 1ull << 20, // width, height and transition together
    OFXR_FIELD_OVERLAY_ENABLED = 1ull << 32,    // OFXR FPS counter (F6)
};

struct OFXR_SettingsV4 {
    std::uint32_t struct_size{sizeof(OFXR_SettingsV4)};
    std::uint32_t reserved{};
    std::uint64_t mask{};           // OFXR_SettingsFieldV4 bits to apply
    std::uint64_t base_revision{};  // nonzero: refuse unless still current
    std::int32_t fg_enabled{};
    std::int32_t fg_generation{};
    std::int32_t fg_multiplier{2};
    std::int32_t fg_auto_multiplier{};
    std::int32_t fg_auto_max_multiplier{4};
    std::int32_t overlay_enabled{};
    OFXR_NeuralSettingsV3 nr{};
};

// Request results. Anything other than APPLIED leaves the settings unchanged.
enum OFXR_RequestResultV4 : std::int32_t {
    OFXR_REQUEST_APPLIED = 1,           // stored (or already equal); see revision
    OFXR_REQUEST_FAILED = 0,            // lock or save failed; retry later
    OFXR_REQUEST_INVALID = -1,          // bad pointer, size or unknown mask bits
    OFXR_REQUEST_STALE = -2,            // base_revision is no longer current
    OFXR_REQUEST_BENCHMARK = -3,        // a benchmark is running; it owns the settings
};

struct OFXR_StatusV4 {
    std::uint32_t struct_size{sizeof(OFXR_StatusV4)};
    std::uint32_t api_version{OFXR_PROVIDER_API_VERSION_V4};
    OFXR_SettingsV4 desired{};      // mask lists every field, base_revision = revision
    std::uint64_t revision{};
    std::uint64_t applied_revision{}; // last revision the runtime reported applying
    std::int32_t connected{};       // runtime reported within the last five seconds
    std::int32_t benchmark_active{};
    std::int32_t afw_only{};        // frame generation switch is ignored in AFW-only sessions
    std::int32_t independent_pacing{}; // restart-only; auto multiplier needs it
    std::int32_t nr_running{};
    std::int32_t nr_model_missing{};
    std::int32_t nr_post_tonemap_fallback{};
    std::uint32_t generation_state{}; // xrfg::autonomous::GenerationState
    std::uint32_t frame_multiplier{}; // effective output factor reported by the layer
    std::int32_t telemetry_valid{}; // rates below are fresh only while an interface asks for them
    float game_fps{};
    float output_fps{};
    float generated_fps{};
    float display_hz{};
    float gpu_render_ms{};
    float ofxr_time_ms{};
    std::uint64_t telemetry_ms{};   // GetTickCount64 of the telemetry sample
};

struct OFXR_DlssMotionVectorPublicationV1 {
    std::uint32_t struct_size{sizeof(OFXR_DlssMotionVectorPublicationV1)};
    std::uint32_t api_version{OFXR_PROVIDER_API_VERSION_V1};
    std::uint64_t stream{};
    ID3D12Resource* output{};
    ID3D12Resource* motion_vectors{};
    ID3D12CommandQueue* producer_queue{};
    ID3D12GraphicsCommandList* producer_command_list{};
    std::uint32_t output_x{};
    std::uint32_t output_y{};
    std::uint32_t output_width{};
    std::uint32_t output_height{};
    std::uint32_t motion_x{};
    std::uint32_t motion_y{};
    std::uint32_t motion_width{};
    std::uint32_t motion_height{};
    float scale_x{1.0F};
    float scale_y{1.0F};
    float jitter_x{};
    float jitter_y{};
    std::uint32_t resource_state{
        static_cast<std::uint32_t>(
            D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE)};
    std::int32_t jittered{};
    std::int32_t reset{};
};

struct OFXR_DlssMotionVectorStatisticsV1 {
    std::uint32_t struct_size{sizeof(OFXR_DlssMotionVectorStatisticsV1)};
    std::uint32_t api_version{OFXR_PROVIDER_API_VERSION_V1};
    std::uint64_t published{};
    std::uint64_t invalid_publications{};
    std::uint64_t snapshot_copies{};
    std::uint64_t snapshot_failures{};
    std::uint64_t resolve_calls{};
    std::uint64_t resolve_missing_streams{};
    std::uint64_t resolve_stale_pairs{};
    std::uint64_t resolve_queue_mismatches{};
    std::uint64_t matched{};
    std::uint64_t temporal_rejections{};
    std::uint64_t invalid_rejections{};
    std::uint64_t used{};
    std::uint64_t last_used_publication{};
    std::uint32_t status{};
};

struct OFXR_DlssGuidePublicationV2 {
    std::uint32_t struct_size{sizeof(OFXR_DlssGuidePublicationV2)};
    std::uint32_t api_version{OFXR_PROVIDER_API_VERSION_V2};
    std::uint64_t stream{};
    ID3D12Resource* output{};
    ID3D12Resource* motion_vectors{};
    ID3D12CommandQueue* producer_queue{};
    ID3D12GraphicsCommandList* producer_command_list{};
    std::uint32_t output_x{};
    std::uint32_t output_y{};
    std::uint32_t output_width{};
    std::uint32_t output_height{};
    std::uint32_t motion_x{};
    std::uint32_t motion_y{};
    std::uint32_t motion_width{};
    std::uint32_t motion_height{};
    float scale_x{1.0F};
    float scale_y{1.0F};
    float jitter_x{};
    float jitter_y{};
    std::uint32_t resource_state{
        static_cast<std::uint32_t>(
            D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE)};
    std::int32_t jittered{};
    std::int32_t reset{};
    ID3D12Resource* depth{};
    std::uint32_t depth_x{};
    std::uint32_t depth_y{};
    std::uint32_t depth_width{};
    std::uint32_t depth_height{};
    std::uint32_t depth_resource_state{
        static_cast<std::uint32_t>(
            D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE)};
    float frame_time_delta_ms{16.6667F};
    float camera_near{0.1F};
    float camera_far{1000.0F};
    std::int32_t depth_inverted{};
    std::int32_t depth_infinite{};
    // Optional native device already identity-checked by an in-process
    // producer. Appended so older V2 producers and consumers remain ABI-safe
    // through struct_size negotiation.
    ID3D12Device* verified_native_device{};
};

struct OFXR_DlssGuideStatisticsV2 {
    std::uint32_t struct_size{sizeof(OFXR_DlssGuideStatisticsV2)};
    std::uint32_t api_version{OFXR_PROVIDER_API_VERSION_V2};
    std::uint64_t published{};
    std::uint64_t depth_publications{};
    std::uint64_t invalid_publications{};
    std::uint64_t snapshot_copies{};
    std::uint64_t snapshot_failures{};
    std::uint64_t resolve_calls{};
    std::uint64_t resolve_missing_streams{};
    std::uint64_t resolve_stale_pairs{};
    std::uint64_t resolve_queue_mismatches{};
    std::uint64_t matched{};
    std::uint64_t temporal_rejections{};
    std::uint64_t invalid_rejections{};
    std::uint64_t used{};
    std::uint64_t last_used_publication{};
    std::uint32_t status{};
    std::uint64_t fsr_attempts{};
    std::uint64_t fsr_used{};
    std::uint64_t fsr_failures{};
    std::uint32_t fsr_status{};
};

// V5: guides from a D3D11 application that has no NGX evaluation to observe
// (a Unity title rendering its own vectors and depth). Call on the thread
// that owns the device's immediate context, after the frame's vectors and
// depth are rendered and before the eye images are released (OpenVR Submit
// or xrReleaseSwapchainImage). The layer copies both textures on that
// context into resources of its own, so the caller may reuse them as soon as
// the call returns; nothing the caller passes is retained.
//
// output_width x output_height is the released swapchain image the guides
// describe (a side-by-side image covering both eyes, or one eye's image).
// The usual DLSS conventions apply: vectors point from the current pixel to
// its previous position, in output pixels after scale; depth is the raw
// device depth. One stream per producer; serials chain per stream, so publish
// every frame and set reset after any discontinuity (scene load, teleport).
struct OFXR_D3D11GuidePublicationV5 {
    std::uint32_t struct_size{sizeof(OFXR_D3D11GuidePublicationV5)};
    std::uint32_t api_version{OFXR_PROVIDER_API_VERSION_V5};
    std::uint64_t stream{};
    ID3D11Texture2D* motion_vectors{};  // single sample, one slice, one mip
    ID3D11Texture2D* depth{};           // optional; DLSS FG requires it
    std::uint32_t output_width{};
    std::uint32_t output_height{};
    std::uint32_t motion_x{};
    std::uint32_t motion_y{};
    std::uint32_t motion_width{};
    std::uint32_t motion_height{};
    std::uint32_t depth_x{};
    std::uint32_t depth_y{};
    std::uint32_t depth_width{};
    std::uint32_t depth_height{};
    float scale_x{1.0F};
    float scale_y{1.0F};
    float jitter_x{};
    float jitter_y{};
    float frame_time_delta_ms{16.6667F};
    float camera_near{0.1F};
    float camera_far{1000.0F};
    std::int32_t depth_inverted{};
    std::int32_t depth_infinite{};
    std::int32_t jittered{};
    std::int32_t reset{};
};

enum OFXR_GuideResultV5 : std::int32_t {
    OFXR_GUIDES_PUBLISHED = 1,
    OFXR_GUIDES_FAILED = 0,       // copy, submission or registry refusal; see the flight log
    OFXR_GUIDES_INVALID = -1,     // bad pointer, size, version or rectangle
    OFXR_GUIDES_NOT_READY = -2,   // no OpenXR session owns this D3D11 device yet
    OFXR_GUIDES_DISABLED = -3,    // no consumer wants guides now; nothing was copied
};

struct OFXR_D3D11GuideStatusV5 {
    std::uint32_t struct_size{sizeof(OFXR_D3D11GuideStatusV5)};
    std::uint32_t api_version{OFXR_PROVIDER_API_VERSION_V5};
    std::uint64_t calls{};
    std::uint64_t published{};
    std::uint64_t not_ready{};
    std::uint64_t disabled{};
    std::uint64_t invalid{};
    std::uint64_t failed{};
    std::uint64_t transports{};       // transports created (owner changes recreate)
    std::int32_t last_result{};
    std::uint32_t last_hresult{};
    std::uint64_t last_publication{};
};

#if defined(OFXR_PROVIDER_API_EXPORTS)
#define OFXR_LAYER_API __declspec(dllexport)
#else
#define OFXR_LAYER_API
#endif

extern "C" {
OFXR_LAYER_API std::uint32_t OFXR_GetProviderApiVersionV1() noexcept;
OFXR_LAYER_API int OFXR_GetControlSnapshotV1(
    OFXR_ControlSnapshotV1* snapshot) noexcept;
OFXR_LAYER_API int OFXR_RequestControlV1(
    const OFXR_ControlSettingsV1* settings) noexcept;
OFXR_LAYER_API int OFXR_GetLoggingSettingV1() noexcept;
OFXR_LAYER_API int OFXR_SetLoggingSettingV1(int enabled) noexcept;
OFXR_LAYER_API int OFXR_GetOverlaySettingV1() noexcept;
OFXR_LAYER_API int OFXR_SetOverlaySettingV1(int position) noexcept;
OFXR_LAYER_API void OFXR_ConfigureDlssMotionVectorsV1(int enabled) noexcept;
OFXR_LAYER_API int OFXR_PublishDlssMotionVectorsV1(
    const OFXR_DlssMotionVectorPublicationV1* publication) noexcept;
OFXR_LAYER_API void OFXR_RetireDlssMotionVectorStreamV1(
    std::uint64_t stream) noexcept;
OFXR_LAYER_API int OFXR_GetDlssMotionVectorStatisticsV1(
    OFXR_DlssMotionVectorStatisticsV1* statistics) noexcept;
OFXR_LAYER_API std::uint32_t OFXR_GetProviderApiVersionV2() noexcept;
OFXR_LAYER_API int OFXR_GetControlSnapshotV2(
    OFXR_ControlSnapshotV2* snapshot) noexcept;
OFXR_LAYER_API int OFXR_RequestControlV2(
    const OFXR_ControlSettingsV2* settings) noexcept;
OFXR_LAYER_API void OFXR_ConfigureDlssGuidesV2(int enabled) noexcept;
OFXR_LAYER_API int OFXR_PublishDlssGuidesV2(
    const OFXR_DlssGuidePublicationV2* publication) noexcept;
OFXR_LAYER_API void OFXR_RetireDlssGuideStreamV2(
    std::uint64_t stream) noexcept;
OFXR_LAYER_API int OFXR_GetDlssGuideStatisticsV2(
    OFXR_DlssGuideStatisticsV2* statistics) noexcept;
OFXR_LAYER_API std::uint32_t OFXR_GetProviderApiVersionV3() noexcept;
OFXR_LAYER_API int OFXR_GetNeuralSnapshotV3(
    OFXR_NeuralSnapshotV3* snapshot) noexcept;
OFXR_LAYER_API int OFXR_RequestNeuralSettingsV3(
    const OFXR_NeuralSettingsV3* settings) noexcept;
OFXR_LAYER_API std::uint32_t OFXR_GetProviderApiVersionV4() noexcept;
OFXR_LAYER_API int OFXR_GetStatusV4(OFXR_StatusV4* status) noexcept;
OFXR_LAYER_API int OFXR_RequestSettingsV4(
    const OFXR_SettingsV4* settings, std::uint64_t* revision) noexcept;
OFXR_LAYER_API std::uint32_t OFXR_GetProviderApiVersionV5() noexcept;
OFXR_LAYER_API int OFXR_PublishD3D11GuidesV5(
    const OFXR_D3D11GuidePublicationV5* publication, std::uint64_t* published) noexcept;
OFXR_LAYER_API void OFXR_RetireD3D11GuideStreamV5(std::uint64_t stream) noexcept;
OFXR_LAYER_API int OFXR_GetD3D11GuideStatusV5(OFXR_D3D11GuideStatusV5* status) noexcept;
}

#undef OFXR_LAYER_API
