// Provider API V5: guides published by a D3D11 application itself.
//
// The NGX ingress (d3d11_native_ingress.cpp) captures vectors and depth from
// an observed DLSS evaluation. A title without one (Unity through
// OpenComposite) renders its own guides and hands them here instead. The same
// D3D11GuideTransport copies them, on the caller's immediate context, into
// resources of the OpenXR session's DX12 bridge, and the publication enters
// the ordinary registry on that bridge's queue, where release-time lookup by
// size resolves it like any other stream. No receipt, no NGX hook, no claim:
// the device stays on the size path that the eye images already use.
//
// Ownership: the layer owns every DX12 resource and the transport. The caller
// keeps its textures; each call copies them before returning. Thread: the
// thread that owns the device's immediate context (Unity's render thread).
// Reset: an owner generation change (session recreated) rebuilds the stream's
// transport and publishes with reset. Retire drains the transport's last
// submission before releasing it.

#include "xrfg/provider_api.hpp"

#include "xrfg/d3d11_dlss_guides.hpp"
#include "xrfg/d3d11_guide_transport.hpp"
#include "xrfg/dlss_motion_vectors.hpp"

#include <wrl/client.h>

#include <atomic>
#include <cmath>
#include <map>
#include <memory>
#include <mutex>

namespace {
using Microsoft::WRL::ComPtr;

struct Stream {
    std::unique_ptr<xrfg::D3D11GuideTransport> transport;
    std::uint64_t owner{};
    bool reset_next{true};
};

struct Intake {
    std::mutex mutex;
    std::map<std::uint64_t, Stream> streams;
    std::atomic<std::uint64_t> calls{}, published{}, not_ready{}, disabled{}, invalid{}, failed{}, transports{};
    std::atomic<std::int32_t> last_result{};
    std::atomic<std::uint32_t> last_hresult{};
    std::atomic<std::uint64_t> last_publication{};
};

Intake& intake() {
    static auto* value = new Intake;  // outlives late render-thread calls at exit
    return *value;
}

int finish(int result, HRESULT hr = S_OK) {
    auto& s = intake();
    switch (result) {
        case OFXR_GUIDES_PUBLISHED: ++s.published; break;
        case OFXR_GUIDES_NOT_READY: ++s.not_ready; break;
        case OFXR_GUIDES_DISABLED: ++s.disabled; break;
        case OFXR_GUIDES_INVALID: ++s.invalid; break;
        default: ++s.failed; break;
    }
    s.last_result.store(result, std::memory_order_relaxed);
    s.last_hresult.store(static_cast<std::uint32_t>(hr), std::memory_order_relaxed);
    return result;
}

bool inside(std::uint32_t x, std::uint32_t y, std::uint32_t w, std::uint32_t h, const D3D11_TEXTURE2D_DESC& d) {
    return w != 0 && h != 0 && std::uint64_t(x) + w <= d.Width && std::uint64_t(y) + h <= d.Height;
}

bool plain(const D3D11_TEXTURE2D_DESC& d) {
    return d.ArraySize == 1 && d.MipLevels == 1 && d.SampleDesc.Count == 1;
}

}  // namespace

extern "C" __declspec(dllexport) std::uint32_t OFXR_GetProviderApiVersionV5() noexcept {
    return OFXR_PROVIDER_API_VERSION_V5;
}

extern "C" __declspec(dllexport) int OFXR_PublishD3D11GuidesV5(
    const OFXR_D3D11GuidePublicationV5* input, std::uint64_t* published) noexcept {
    try {
        auto& s = intake();
        ++s.calls;
        if (published) *published = 0;
        if (!input || input->api_version != OFXR_PROVIDER_API_VERSION_V5 ||
            input->struct_size < sizeof(OFXR_D3D11GuidePublicationV5) ||
            !input->stream || !input->motion_vectors || !input->output_width || !input->output_height ||
            !std::isfinite(input->scale_x) || !std::isfinite(input->scale_y) ||
            !std::isfinite(input->jitter_x) || !std::isfinite(input->jitter_y))
            return finish(OFXR_GUIDES_INVALID, E_INVALIDARG);
        D3D11_TEXTURE2D_DESC motion_desc{}, depth_desc{};
        input->motion_vectors->GetDesc(&motion_desc);
        if (!plain(motion_desc) ||
            !inside(input->motion_x, input->motion_y, input->motion_width, input->motion_height, motion_desc))
            return finish(OFXR_GUIDES_INVALID, E_INVALIDARG);
        if (input->depth) {
            input->depth->GetDesc(&depth_desc);
            if (!plain(depth_desc) ||
                !inside(input->depth_x, input->depth_y, input->depth_width, input->depth_height, depth_desc))
                return finish(OFXR_GUIDES_INVALID, E_INVALIDARG);
        }
        // The registry needs a resource whose identity stands for the output.
        // Nothing reads it on the size path; it must only cover the rectangle.
        // Use whichever owned guide copy is at least the output's size.
        const bool motion_covers = motion_desc.Width >= input->output_width && motion_desc.Height >= input->output_height;
        const bool depth_covers = input->depth && depth_desc.Width >= input->output_width &&
            depth_desc.Height >= input->output_height;
        if (!motion_covers && !depth_covers) return finish(OFXR_GUIDES_INVALID, E_INVALIDARG);

        // No consumer: copy nothing. The layer turns tracking on with Hybrid,
        // DLSS FG and Neural Rendering's guide use.
        if (!xrfg::dlss_motion_vector_tracking_enabled()) return finish(OFXR_GUIDES_DISABLED);

        ComPtr<ID3D11Device> device11;
        input->motion_vectors->GetDevice(device11.GetAddressOf());
        if (input->depth) {
            ComPtr<ID3D11Device> depth_device;
            input->depth->GetDevice(depth_device.GetAddressOf());
            if (!xrfg::same_d3d11_device(device11.Get(), depth_device.Get()))
                return finish(OFXR_GUIDES_INVALID, E_INVALIDARG);
        }
        ComPtr<ID3D11DeviceContext> context;
        device11->GetImmediateContext(context.GetAddressOf());
        ComPtr<ID3D12Device> device;
        ComPtr<ID3D12CommandQueue> queue;
        std::uint64_t generation{};
        const HRESULT owner = xrfg::acquire_d3d11_guide_owner(device11.Get(), device.GetAddressOf(),
            queue.GetAddressOf(), &generation);
        if (FAILED(owner)) return finish(OFXR_GUIDES_NOT_READY, owner);

        std::scoped_lock lock(s.mutex);
        auto& stream = s.streams[input->stream];
        if (stream.transport && stream.owner != generation) {
            (void)stream.transport->drain();
            stream.transport.reset();
        }
        if (!stream.transport) {
            auto transport = std::make_unique<xrfg::D3D11GuideTransport>();
            const HRESULT created = transport->initialize(context.Get(), device.Get(), queue.Get());
            if (FAILED(created)) return finish(OFXR_GUIDES_FAILED, created);
            stream.transport = std::move(transport);
            stream.owner = generation;
            stream.reset_next = true;
            ++s.transports;
        }
        auto& t = *stream.transport;
        HRESULT hr = t.begin();
        if (FAILED(hr)) return finish(OFXR_GUIDES_FAILED, hr);
        const auto abandon = [&](HRESULT why) {
            (void)t.submit();
            stream.reset_next = true;
            return finish(OFXR_GUIDES_FAILED, why);
        };
        hr = t.copy(xrfg::D3D11GuideTransport::motion, input->motion_vectors);
        if (FAILED(hr)) return abandon(hr);
        if (input->depth) {
            hr = t.copy(xrfg::D3D11GuideTransport::depth, input->depth);
            if (FAILED(hr)) return abandon(hr);
        }

        xrfg::DlssMotionVectorPublication g{};
        g.stream = input->stream;
        g.motion_vectors = t.resource(xrfg::D3D11GuideTransport::motion);
        g.depth = input->depth ? t.resource(xrfg::D3D11GuideTransport::depth) : nullptr;
        g.output = motion_covers ? g.motion_vectors : g.depth;
        g.producer_queue = queue.Get();
        g.producer_command_list = t.list();
        g.verified_producer_device = device.Get();
        g.resource_state = g.depth_resource_state = g.output_resource_state = D3D12_RESOURCE_STATE_COMMON;
        g.output_width = input->output_width;
        g.output_height = input->output_height;
        g.motion_x = input->motion_x;
        g.motion_y = input->motion_y;
        g.motion_width = input->motion_width;
        g.motion_height = input->motion_height;
        g.depth_x = input->depth_x;
        g.depth_y = input->depth_y;
        g.depth_width = input->depth_width;
        g.depth_height = input->depth_height;
        g.scale_x = input->scale_x;
        g.scale_y = input->scale_y;
        g.jitter_x = input->jitter_x;
        g.jitter_y = input->jitter_y;
        g.jittered = input->jittered != 0;
        g.reset = input->reset != 0 || stream.reset_next;
        g.frame_time_delta_ms = input->frame_time_delta_ms > 0.0F && input->frame_time_delta_ms <= 1000.0F
            ? input->frame_time_delta_ms : 16.6667F;
        g.camera_near = input->camera_near;
        g.camera_far = input->camera_far;
        g.depth_inverted = input->depth_inverted != 0;
        g.depth_infinite = input->depth_infinite != 0;
        const auto frame = xrfg::publish_dlss_motion_vectors(g);
        hr = t.submit();
        if (!frame) {
            stream.reset_next = true;
            return finish(OFXR_GUIDES_FAILED, FAILED(hr) ? hr : E_FAIL);
        }
        if (FAILED(hr)) {
            // The snapshot copies never executed: the registry must not join
            // this publication with the next one.
            xrfg::invalidate_dlss_motion_vector_stream_history(input->stream);
            stream.reset_next = true;
            return finish(OFXR_GUIDES_FAILED, hr);
        }
        stream.reset_next = false;
        s.last_publication.store(frame->publication, std::memory_order_relaxed);
        if (published) *published = frame->publication;
        return finish(OFXR_GUIDES_PUBLISHED);
    } catch (...) {
        return finish(OFXR_GUIDES_FAILED, E_FAIL);
    }
}

extern "C" __declspec(dllexport) void OFXR_RetireD3D11GuideStreamV5(std::uint64_t stream) noexcept {
    try {
        std::unique_ptr<xrfg::D3D11GuideTransport> transport;
        {
            auto& s = intake();
            std::scoped_lock lock(s.mutex);
            const auto found = s.streams.find(stream);
            if (found == s.streams.end()) return;
            transport = std::move(found->second.transport);
            s.streams.erase(found);
        }
        if (transport) (void)transport->drain();
        transport.reset();
        xrfg::retire_dlss_motion_vector_stream(stream);
    } catch (...) {}
}

extern "C" __declspec(dllexport) int OFXR_GetD3D11GuideStatusV5(OFXR_D3D11GuideStatusV5* output) noexcept {
    try {
        if (!output || output->struct_size < sizeof(OFXR_D3D11GuideStatusV5)) return 0;
        auto& s = intake();
        OFXR_D3D11GuideStatusV5 value{};
        value.calls = s.calls.load();
        value.published = s.published.load();
        value.not_ready = s.not_ready.load();
        value.disabled = s.disabled.load();
        value.invalid = s.invalid.load();
        value.failed = s.failed.load();
        value.transports = s.transports.load();
        value.last_result = s.last_result.load();
        value.last_hresult = s.last_hresult.load();
        value.last_publication = s.last_publication.load();
        *output = value;
        return 1;
    } catch (...) {
        return 0;
    }
}
