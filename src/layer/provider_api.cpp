#include "xrfg/provider_api.hpp"

#include "xrfg/dlss_motion_vectors.hpp"
#include "xrfg/embedded_control.hpp"
#include "xrfg/autonomous_control.hpp"

#include <algorithm>
#include <cstddef>

namespace {

bool valid_size(std::uint32_t actual, std::size_t expected) noexcept {
    return actual >= expected;
}


}  // namespace


extern "C" __declspec(dllexport) std::uint32_t
OFXR_GetProviderApiVersionV1() noexcept {
    return OFXR_PROVIDER_API_VERSION_V1;
}

extern "C" __declspec(dllexport) int OFXR_GetControlSnapshotV1(
    OFXR_ControlSnapshotV1* output) noexcept {
    try {
        if (output == nullptr ||
            !valid_size(output->struct_size, sizeof(OFXR_ControlSnapshotV1))) {
            return 0;
        }
        const auto source = xrfg::embedded::snapshot();
        OFXR_ControlSnapshotV1 value{};
        value.desired.enabled = source.desired.enabled ? 1 : 0;
        value.desired.backend = source.desired.backend;
        value.desired.preset = source.desired.preset;
        value.desired.scale = source.desired.scale;
        value.desired.backward = source.desired.backward ? 1 : 0;
        value.desired.motion_vectors = source.desired.motion_vectors;
        value.revision = source.revision;
        value.sessions = source.sessions;
        value.pending = source.pending;
        value.bypass = source.bypass;
        value.ready = source.ready;
        value.errors = source.errors;
        value.last_error = source.last_error;
        *output = value;
        return 1;
    } catch (...) {
        return 0;
    }
}

extern "C" __declspec(dllexport) int OFXR_RequestControlV1(
    const OFXR_ControlSettingsV1* input) noexcept {
    try {
        if (input == nullptr ||
            !valid_size(input->struct_size, sizeof(OFXR_ControlSettingsV1))) {
            return 0;
        }
        auto settings = xrfg::embedded::snapshot().desired;
        settings.enabled = input->enabled != 0;
        settings.backend = input->backend;
        settings.preset = input->preset;
        settings.scale = input->scale;
        settings.backward = input->backward != 0;
        settings.motion_vectors = input->motion_vectors;
        return xrfg::embedded::request(settings) ? 1 : 0;
    } catch (...) {
        return 0;
    }
}

extern "C" __declspec(dllexport) int OFXR_GetLoggingSettingV1() noexcept {
    try {
        return xrfg::embedded::logging_setting() ? 1 : 0;
    } catch (...) {
        return 0;
    }
}

extern "C" __declspec(dllexport) int OFXR_SetLoggingSettingV1(
    int enabled) noexcept {
    try {
        return xrfg::embedded::set_logging_setting(enabled != 0) ? 1 : 0;
    } catch (...) {
        return 0;
    }
}

extern "C" __declspec(dllexport) int OFXR_GetOverlaySettingV1() noexcept {
    try {
        return xrfg::embedded::overlay_setting();
    } catch (...) {
        return 0;
    }
}

extern "C" __declspec(dllexport) int OFXR_SetOverlaySettingV1(
    int position) noexcept {
    try {
        return xrfg::embedded::set_overlay_setting(position) ? 1 : 0;
    } catch (...) {
        return 0;
    }
}

extern "C" __declspec(dllexport) void OFXR_ConfigureDlssMotionVectorsV1(
    int enabled) noexcept {
    xrfg::configure_dlss_motion_vector_tracking(enabled != 0);
}

extern "C" __declspec(dllexport) int OFXR_PublishDlssMotionVectorsV1(
    const OFXR_DlssMotionVectorPublicationV1* input) noexcept {
    try {
        if (input == nullptr ||
            input->api_version != OFXR_PROVIDER_API_VERSION_V1 ||
            !valid_size(
                input->struct_size,
                sizeof(OFXR_DlssMotionVectorPublicationV1))) {
            return 0;
        }
        xrfg::DlssMotionVectorPublication pub{};
        pub.stream = input->stream;
        pub.output = input->output;
        pub.motion_vectors = input->motion_vectors;
        pub.producer_queue = input->producer_queue;
        pub.producer_command_list = input->producer_command_list;
        pub.output_x = input->output_x;
        pub.output_y = input->output_y;
        pub.output_width = input->output_width;
        pub.output_height = input->output_height;
        pub.motion_x = input->motion_x;
        pub.motion_y = input->motion_y;
        pub.motion_width = input->motion_width;
        pub.motion_height = input->motion_height;
        pub.scale_x = input->scale_x;
        pub.scale_y = input->scale_y;
        pub.jitter_x = input->jitter_x;
        pub.jitter_y = input->jitter_y;
        pub.resource_state = static_cast<D3D12_RESOURCE_STATES>(input->resource_state);
        pub.jittered = input->jittered != 0;
        pub.reset = input->reset != 0;
        return xrfg::publish_dlss_motion_vectors(pub) ? 1 : 0;
    } catch (...) {
        return 0;
    }
}

extern "C" __declspec(dllexport) void OFXR_RetireDlssMotionVectorStreamV1(
    std::uint64_t stream) noexcept {
    xrfg::retire_dlss_motion_vector_stream(stream);
}

extern "C" __declspec(dllexport) int OFXR_GetDlssMotionVectorStatisticsV1(
    OFXR_DlssMotionVectorStatisticsV1* output) noexcept {
    try {
        if (output == nullptr ||
            !valid_size(
                output->struct_size,
                sizeof(OFXR_DlssMotionVectorStatisticsV1))) {
            return 0;
        }
        const auto source = xrfg::dlss_motion_vector_statistics();
        OFXR_DlssMotionVectorStatisticsV1 value{};
        value.published = source.published;
        value.invalid_publications = source.invalid_publications;
        value.snapshot_copies = source.snapshot_copies;
        value.snapshot_failures = source.snapshot_failures;
        value.resolve_calls = source.resolve_calls;
        value.resolve_missing_streams = source.resolve_missing_streams;
        value.resolve_stale_pairs = source.resolve_stale_pairs;
        value.resolve_queue_mismatches = source.resolve_queue_mismatches;
        value.matched = source.matched;
        value.temporal_rejections = source.temporal_rejections;
        value.invalid_rejections = source.invalid_rejections;
        value.used = source.used;
        value.last_used_publication = source.last_used_publication;
        value.status = static_cast<std::uint32_t>(source.status);
        *output = value;
        return 1;
    } catch (...) {
        return 0;
    }
}

extern "C" __declspec(dllexport) std::uint32_t
OFXR_GetProviderApiVersionV2() noexcept {
    return OFXR_PROVIDER_API_VERSION_V2;
}





extern "C" __declspec(dllexport) int OFXR_GetControlSnapshotV2(
    OFXR_ControlSnapshotV2* output) noexcept {
    try {
        if (output == nullptr ||
            !valid_size(output->struct_size, sizeof(OFXR_ControlSnapshotV2))) {
            return 0;
        }
        const auto source = xrfg::embedded::snapshot();
        OFXR_ControlSnapshotV2 value{};
        value.desired.enabled = source.desired.enabled ? 1 : 0;
        value.desired.backend = source.desired.backend;
        value.desired.preset = source.desired.preset;
        value.desired.scale = source.desired.scale;
        value.desired.backward = source.desired.backward ? 1 : 0;
        value.desired.motion_vectors = source.desired.motion_vectors;
        value.desired.frame_generation = source.desired.frame_generation;
        value.revision = source.revision;
        value.sessions = source.sessions;
        value.pending = source.pending;
        value.bypass = source.bypass;
        value.ready = source.ready;
        value.errors = source.errors;
        value.last_error = source.last_error;
        value.providers = 0;
        *output = value;
        return 1;
    } catch (...) {
        return 0;
    }
}

extern "C" __declspec(dllexport) int OFXR_RequestControlV2(
    const OFXR_ControlSettingsV2* input) noexcept {
    try {
        if (input == nullptr ||
            !valid_size(input->struct_size, sizeof(OFXR_ControlSettingsV2))) {
            return 0;
        }
        auto settings = xrfg::embedded::snapshot().desired;
        settings.enabled = input->enabled != 0;
        settings.backend = input->backend;
        settings.preset = input->preset;
        settings.scale = input->scale;
        settings.backward = input->backward != 0;
        settings.motion_vectors = input->motion_vectors;
        settings.frame_generation = input->frame_generation;
        return xrfg::embedded::request(settings) ? 1 : 0;
    } catch (...) {
        return 0;
    }
}

// Native DLSS Frame Generation's resolution, in percent of each eye's. Kept
// apart from OFXR_ControlSettingsV2, whose size callers already compile in.
extern "C" __declspec(dllexport) int OFXR_GetNativeDlssgScaleV2() noexcept {
    try {
        return xrfg::embedded::snapshot().desired.native_scale;
    } catch (...) {
        return 0;
    }
}

extern "C" __declspec(dllexport) int OFXR_RequestNativeDlssgScaleV2(int percent) noexcept {
    try {
        auto settings = xrfg::embedded::snapshot().desired;
        settings.native_scale = percent;
        return xrfg::embedded::request(settings) ? 1 : 0;
    } catch (...) {
        return 0;
    }
}

extern "C" __declspec(dllexport) void OFXR_ConfigureDlssGuidesV2(
    int enabled) noexcept {
    xrfg::configure_dlss_motion_vector_tracking(enabled != 0);
}

extern "C" __declspec(dllexport) int OFXR_PublishDlssGuidesV2(
    const OFXR_DlssGuidePublicationV2* input) noexcept {
    try {
        if (!input || input->api_version != OFXR_PROVIDER_API_VERSION_V2 ||
            !valid_size(input->struct_size, sizeof(*input))) return 0;
        xrfg::DlssMotionVectorPublication pub{};
                pub.stream = input->stream;
        pub.output = input->output;
        pub.motion_vectors = input->motion_vectors;
        pub.producer_queue = input->producer_queue;
        pub.producer_command_list = input->producer_command_list;
        pub.output_x = input->output_x;
        pub.output_y = input->output_y;
        pub.output_width = input->output_width;
        pub.output_height = input->output_height;
        pub.motion_x = input->motion_x;
        pub.motion_y = input->motion_y;
        pub.motion_width = input->motion_width;
        pub.motion_height = input->motion_height;
        pub.scale_x = input->scale_x;
        pub.scale_y = input->scale_y;
        pub.jitter_x = input->jitter_x;
        pub.jitter_y = input->jitter_y;
        pub.resource_state = static_cast<D3D12_RESOURCE_STATES>(input->resource_state);
        pub.jittered = input->jittered != 0;
        pub.reset = input->reset != 0;
        pub.depth = input->depth;
        pub.depth_x = input->depth_x;
        pub.depth_y = input->depth_y;
        pub.depth_width = input->depth_width;
        pub.depth_height = input->depth_height;
        pub.depth_resource_state = static_cast<D3D12_RESOURCE_STATES>(input->depth_resource_state);
        pub.frame_time_delta_ms = input->frame_time_delta_ms;
        pub.camera_near = input->camera_near;
        pub.camera_far = input->camera_far;
        pub.depth_inverted = input->depth_inverted != 0;
        pub.depth_infinite = input->depth_infinite != 0;
        pub.verified_producer_device = input->verified_native_device;
        return xrfg::publish_dlss_motion_vectors(pub) ? 1 : 0;
    } catch (...) {
        return 0;
    }
}

extern "C" __declspec(dllexport) void OFXR_RetireDlssGuideStreamV2(
    std::uint64_t stream) noexcept {
    xrfg::retire_dlss_motion_vector_stream(stream);
}

extern "C" __declspec(dllexport) int OFXR_GetDlssGuideStatisticsV2(
    OFXR_DlssGuideStatisticsV2* output) noexcept {
    try {
        if (output == nullptr ||
            !valid_size(output->struct_size,
                        sizeof(OFXR_DlssGuideStatisticsV2))) {
            return 0;
        }
        const auto vectors = xrfg::dlss_motion_vector_statistics();
        OFXR_DlssGuideStatisticsV2 value{};
        value.published = vectors.published;
        value.depth_publications = vectors.depth_publications;
        value.invalid_publications = vectors.invalid_publications;
        value.snapshot_copies = vectors.snapshot_copies;
        value.snapshot_failures = vectors.snapshot_failures;
        value.resolve_calls = vectors.resolve_calls;
        value.resolve_missing_streams = vectors.resolve_missing_streams;
        value.resolve_stale_pairs = vectors.resolve_stale_pairs;
        value.resolve_queue_mismatches = vectors.resolve_queue_mismatches;
        value.matched = vectors.matched;
        value.temporal_rejections = vectors.temporal_rejections;
        value.invalid_rejections = vectors.invalid_rejections;
        value.used = vectors.used;
        value.last_used_publication = vectors.last_used_publication;
        value.status = static_cast<std::uint32_t>(vectors.status);
        *output = value;
        return 1;
    } catch (...) {
        return 0;
    }
}

extern "C" __declspec(dllexport) std::uint32_t OFXR_GetProviderApiVersionV3() noexcept {
    return OFXR_PROVIDER_API_VERSION_V3;
}

extern "C" __declspec(dllexport) int OFXR_GetNeuralSnapshotV3(
    OFXR_NeuralSnapshotV3* output) noexcept {
    try {
        if (output == nullptr ||
            !valid_size(output->struct_size, sizeof(OFXR_NeuralSnapshotV3))) {
            return 0;
        }
        const auto source = xrfg::autonomous::snapshot();
        const auto& d = source.desired;
        OFXR_NeuralSnapshotV3 value{};
        value.desired.enabled = d.nr_enabled ? 1 : 0;
        value.desired.preset = d.nr_preset;
        value.desired.style = d.nr_style;
        value.desired.intensity = d.nr_intensity;
        value.desired.local_structure = d.nr_local_structure;
        value.desired.local_tone = d.nr_local_tone;
        value.desired.global_tone = d.nr_global_tone;
        value.desired.skin_structure = d.nr_skin_structure;
        value.desired.inject_point = d.nr_inject_point;
        value.desired.working_scale = d.nr_working_scale;
        value.desired.second_pass = d.nr_second_pass ? 1 : 0;
        value.desired.foveated = d.foveated_nr ? 1 : 0;
        value.desired.foveated_center_width = d.foveated_center_width;
        value.desired.foveated_center_height = d.foveated_center_height;
        value.desired.foveated_transition = d.foveated_transition;
        value.revision = source.revision;
        value.running = source.runtime.nr_running ? 1 : 0;
        value.model_missing = source.runtime.nr_model_missing ? 1 : 0;
        value.post_tonemap_fallback = source.runtime.nr_post_tonemap_fallback ? 1 : 0;
        value.connected = source.connected ? 1 : 0;
        *output = value;
        return 1;
    } catch (...) {
        return 0;
    }
}

extern "C" __declspec(dllexport) int OFXR_RequestNeuralSettingsV3(
    const OFXR_NeuralSettingsV3* input) noexcept {
    try {
        if (input == nullptr ||
            !valid_size(input->struct_size, sizeof(OFXR_NeuralSettingsV3))) {
            return 0;
        }
        const auto base = xrfg::autonomous::snapshot().desired;
        auto edited = base;
        edited.nr_enabled = input->enabled != 0;
        edited.nr_preset = input->preset;
        edited.nr_style = input->style;
        edited.nr_intensity = input->intensity;
        edited.nr_local_structure = input->local_structure;
        edited.nr_local_tone = input->local_tone;
        edited.nr_global_tone = input->global_tone;
        edited.nr_skin_structure = input->skin_structure;
        edited.nr_inject_point = input->inject_point;
        edited.nr_working_scale = input->working_scale;
        edited.nr_second_pass = input->second_pass != 0;
        edited.foveated_nr = input->foveated != 0;
        edited.foveated_center_width = input->foveated_center_width;
        edited.foveated_center_height = input->foveated_center_height;
        edited.foveated_transition = input->foveated_transition;
        // Same path as the menu: sanitizes, persists the profile and bumps the revision.
        return xrfg::autonomous::request_changes(base, edited) ? 1 : 0;
    } catch (...) {
        return 0;
    }
}

namespace {
constexpr std::uint64_t kSettingsFieldsV4 =
    OFXR_FIELD_FG_ENABLED | OFXR_FIELD_FG_GENERATION | OFXR_FIELD_FG_MULTIPLIER |
    OFXR_FIELD_FG_AUTO_MULTIPLIER | OFXR_FIELD_FG_AUTO_MAX_MULTIPLIER |
    OFXR_FIELD_NR_ENABLED | OFXR_FIELD_NR_PRESET | OFXR_FIELD_NR_STYLE | OFXR_FIELD_NR_INTENSITY |
    OFXR_FIELD_NR_LOCAL_STRUCTURE | OFXR_FIELD_NR_LOCAL_TONE | OFXR_FIELD_NR_GLOBAL_TONE |
    OFXR_FIELD_NR_SKIN_STRUCTURE | OFXR_FIELD_NR_INJECT_POINT | OFXR_FIELD_NR_WORKING_SCALE |
    OFXR_FIELD_NR_SECOND_PASS | OFXR_FIELD_NR_FOVEATED | OFXR_FIELD_NR_FOVEATED_REGION |
    OFXR_FIELD_OVERLAY_ENABLED;

OFXR_SettingsV4 settings_v4(const xrfg::autonomous::Settings& d, std::uint64_t revision) noexcept {
    OFXR_SettingsV4 v{};
    v.mask = kSettingsFieldsV4;
    v.base_revision = revision;
    v.fg_enabled = d.enabled ? 1 : 0;
    v.fg_generation = d.frame_generation;
    v.fg_multiplier = d.frame_multiplier;
    v.fg_auto_multiplier = d.auto_multiplier ? 1 : 0;
    v.fg_auto_max_multiplier = d.auto_max_multiplier;
    v.overlay_enabled = d.overlay_enabled ? 1 : 0;
    auto& n = v.nr;
    n.enabled = d.nr_enabled ? 1 : 0;
    n.preset = d.nr_preset;
    n.style = d.nr_style;
    n.intensity = d.nr_intensity;
    n.local_structure = d.nr_local_structure;
    n.local_tone = d.nr_local_tone;
    n.global_tone = d.nr_global_tone;
    n.skin_structure = d.nr_skin_structure;
    n.inject_point = d.nr_inject_point;
    n.working_scale = d.nr_working_scale;
    n.second_pass = d.nr_second_pass ? 1 : 0;
    n.foveated = d.foveated_nr ? 1 : 0;
    n.foveated_center_width = d.foveated_center_width;
    n.foveated_center_height = d.foveated_center_height;
    n.foveated_transition = d.foveated_transition;
    return v;
}

void apply_v4(xrfg::autonomous::Settings& e, const OFXR_SettingsV4& in) noexcept {
    const auto m = in.mask;
    // Switch the engine first: it restores that engine's saved multiplier preferences.
    if ((m & OFXR_FIELD_FG_GENERATION) && in.fg_generation != e.frame_generation)
        xrfg::autonomous::select_generation(e, in.fg_generation, e.backend);
    if (m & OFXR_FIELD_FG_ENABLED) e.enabled = in.fg_enabled != 0;
    if (m & OFXR_FIELD_FG_MULTIPLIER) e.frame_multiplier = in.fg_multiplier;
    if (m & OFXR_FIELD_FG_AUTO_MULTIPLIER) e.auto_multiplier = in.fg_auto_multiplier != 0;
    if (m & OFXR_FIELD_FG_AUTO_MAX_MULTIPLIER) e.auto_max_multiplier = in.fg_auto_max_multiplier;
    if (m & OFXR_FIELD_OVERLAY_ENABLED) e.overlay_enabled = in.overlay_enabled != 0;
    const auto& n = in.nr;
    if (m & OFXR_FIELD_NR_ENABLED) e.nr_enabled = n.enabled != 0;
    if (m & OFXR_FIELD_NR_PRESET) e.nr_preset = n.preset;
    if (m & OFXR_FIELD_NR_STYLE) e.nr_style = n.style;
    if (m & OFXR_FIELD_NR_INTENSITY) e.nr_intensity = n.intensity;
    if (m & OFXR_FIELD_NR_LOCAL_STRUCTURE) e.nr_local_structure = n.local_structure;
    if (m & OFXR_FIELD_NR_LOCAL_TONE) e.nr_local_tone = n.local_tone;
    if (m & OFXR_FIELD_NR_GLOBAL_TONE) e.nr_global_tone = n.global_tone;
    if (m & OFXR_FIELD_NR_SKIN_STRUCTURE) e.nr_skin_structure = n.skin_structure;
    if (m & OFXR_FIELD_NR_INJECT_POINT) e.nr_inject_point = n.inject_point;
    if (m & OFXR_FIELD_NR_WORKING_SCALE) e.nr_working_scale = n.working_scale;
    if (m & OFXR_FIELD_NR_SECOND_PASS) e.nr_second_pass = n.second_pass != 0;
    if (m & OFXR_FIELD_NR_FOVEATED) e.foveated_nr = n.foveated != 0;
    if (m & OFXR_FIELD_NR_FOVEATED_REGION) {
        e.foveated_center_width = n.foveated_center_width;
        e.foveated_center_height = n.foveated_center_height;
        e.foveated_transition = n.foveated_transition;
    }
}
} // namespace

extern "C" __declspec(dllexport) std::uint32_t OFXR_GetProviderApiVersionV4() noexcept {
    return OFXR_PROVIDER_API_VERSION_V4;
}

extern "C" __declspec(dllexport) int OFXR_GetStatusV4(OFXR_StatusV4* output) noexcept {
    try {
        if (output == nullptr || !valid_size(output->struct_size, sizeof(OFXR_StatusV4))) return 0;
        const auto source = xrfg::autonomous::snapshot();
        const auto& r = source.runtime;
        const auto& t = r.telemetry;
        OFXR_StatusV4 value{};
        value.desired = settings_v4(source.desired, source.revision);
        value.revision = source.revision;
        value.applied_revision = r.applied_revision;
        value.connected = source.connected ? 1 : 0;
        value.benchmark_active = xrfg::autonomous::benchmark_active(source.benchmark) ? 1 : 0;
        value.afw_only = source.desired.afw_only ? 1 : 0;
        value.independent_pacing = source.desired.independent_pacing ? 1 : 0;
        value.nr_running = r.nr_running ? 1 : 0;
        value.nr_model_missing = r.nr_model_missing ? 1 : 0;
        value.nr_post_tonemap_fallback = r.nr_post_tonemap_fallback ? 1 : 0;
        value.generation_state = static_cast<std::uint32_t>(r.generation_state);
        value.frame_multiplier = r.frame_multiplier;
        value.telemetry_valid = t.rates_valid ? 1 : 0;
        value.game_fps = t.game_fps;
        value.output_fps = t.output_fps;
        value.generated_fps = t.generated_fps;
        value.display_hz = t.display_hz;
        value.gpu_render_ms = t.gpu_valid ? t.gpu_render_ms : -1.F;
        value.ofxr_time_ms = t.ofxr_time_valid ? t.ofxr_time_ms : -1.F;
        value.telemetry_ms = t.updated_ms;
        *output = value;
        return 1;
    } catch (...) {
        return 0;
    }
}

extern "C" __declspec(dllexport) int OFXR_RequestSettingsV4(
    const OFXR_SettingsV4* input, std::uint64_t* revision) noexcept {
    try {
        if (input == nullptr || !valid_size(input->struct_size, sizeof(OFXR_SettingsV4)) ||
            (input->mask & ~kSettingsFieldsV4) != 0) {
            return OFXR_REQUEST_INVALID;
        }
        // Edit the shared current settings under the lock: a per-thread snapshot can be stale while another peer
        // holds the lock, and a field set back to that stale value would be dropped as "no change".
        return xrfg::autonomous::request_edit_at(
            [](xrfg::autonomous::Settings& e, const void* context) {
                apply_v4(e, *static_cast<const OFXR_SettingsV4*>(context));
            },
            input, input->base_revision, revision);
    } catch (...) {
        return OFXR_REQUEST_FAILED;
    }
}
