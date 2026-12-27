"""Adapt a VRify v1.2.1+gaku.2 source copy after prepare_vrify_photo_peer.py.

Only edit the VRify-owned sources. build.ps1 regenerates the staging tree.
"""
from hashlib import sha256
from pathlib import Path
import sys


INPUTS = {
    "host/GakuVrifyPlugin.cpp": "6e48baf856c7835c0ffdbe082ee3b24af62f2497490dbc8ac40e750fd263affa",
    "vr/VrRuntime.cpp": "4985d48e2c882c9a481a1597222ceec5028438d96fd4c336a9f482f12280adc7",
    "vr/VrRuntime.hpp": "9de84f27a687131e1abf40b2e700ad0b979803374da08d383d8df7254fef6e08",
    "vr/d3d11/D3D11Capture.cpp": "e800f064b8a33b38a3a9791db252dbf0d5b62baaabbbeeb38681fa9ac8fe1c20",
    "vr/d3d11/D3D11Capture.hpp": "73898a2f36b22e34b581c2482e9a8a60c25fada428a5f2a3eaecd1b417244c59",
}


def adapt(root):
    sources = {}
    for relative, digest in INPUTS.items():
        source = (root / "src" / relative).read_bytes().replace(b"\r\n", b"\n")
        if sha256(source).hexdigest() != digest:
            raise ValueError(f"Expected v1.2.1+gaku.2 with Live photo peer: {relative}")
        sources[relative] = source.decode()

    def change(old, new, count=1):
        if sources[file].count(old) != count:
            raise ValueError(f"Unexpected anchor in {file}: {old!r}")
        sources[file] = sources[file].replace(old, new)

    # Keep hook installation and shared swapchain ownership independent of HMD
    # state. Only publish the destination after OpenXR has accepted a system.
    file = "vr/d3d11/D3D11Capture.hpp"
    change("    void WakeWorker() noexcept;", """    void BeginCapture() noexcept;
    std::uint64_t CopyCount() const noexcept;
    void WakeWorker() noexcept;""")
    change("    std::condition_variable captureChanged_;", """    std::condition_variable captureChanged_;
    bool wakeRequested_ = false;
    std::uint64_t copyCount_ = 0;""")

    file = "vr/d3d11/D3D11Capture.cpp"
    # Hosted VR reads the policy set by Loader before swap-chain dispatch.
    # A device may arrive from CreateDeviceAndSwapChain before first Present.
    change("        multithread->SetMultithreadProtected(TRUE);", """#if !defined(GAKU_VRIFY_HOSTED)
        multithread->SetMultithreadProtected(TRUE);
#endif""")
    change("    IDXGIDevice* dxgiDevice = nullptr;", """#if defined(GAKU_VRIFY_HOSTED)
    if (!multithreadProtected) {
        // Do not publish or cache the unprotected device. Retry on Present.
        context->Release();
        device->Release();
        return;
    }
#endif
    IDXGIDevice* dxgiDevice = nullptr;""")
    change("    Detach();\n    std::lock_guard lock(captureMutex_);\n    ReleaseCapturedLocked();",
           "    Detach();")
    change("            active_.store(this, std::memory_order_release);\n", "")
    change("    active_.store(this, std::memory_order_release);\n", "")
    change("        ReleaseCapturedLocked();\n        capturedDevice_ = device;", """        // A detour may have read active_ before teardown and obtained its
        // own COM references while Detach was draining the previous capture.
        if (active_.load(std::memory_order_acquire) != this) {
            swapChain->Release();
            context->Release();
            device->Release();
            return;
        }
        ReleaseCapturedLocked();
        capturedDevice_ = device;""")
    change("            capturedContext_->CopyResource(capturedFrame_, backBuffer);",
           "            capturedContext_->CopyResource(capturedFrame_, backBuffer);\n            ++copyCount_;")
    change("                    capturedContext_->CopyResource(replacement, backBuffer);",
           "                    capturedContext_->CopyResource(replacement, backBuffer);\n                    ++copyCount_;")
    change("        return generation_ > lastGeneration", """        if (wakeRequested_) return true;
        return generation_ > lastGeneration""")
    change("    if (!changed) {\n        return false;", """    if (!changed || wakeRequested_) {
        wakeRequested_ = false;
        return false;""")
    change("void D3D11Capture::WakeWorker() noexcept {", """void D3D11Capture::BeginCapture() noexcept {
    active_.store(this, std::memory_order_release);
}

std::uint64_t D3D11Capture::CopyCount() const noexcept {
    std::lock_guard lock(captureMutex_);
    return copyCount_;
}

void D3D11Capture::WakeWorker() noexcept {
    {
        std::lock_guard lock(captureMutex_);
        wakeRequested_ = true;
    }""")
    change("    WakeWorker();\n}", """    std::lock_guard lock(captureMutex_);
    transparentBackbufferClear_.store(false, std::memory_order_release);
    transparentClearPending_.clear();
    transparentClearPendingDirty_ = false;
    ReleaseCapturedLocked();
    wakeRequested_ = true;
    captureChanged_.notify_all();
}""")

    file = "vr/VrRuntime.hpp"
    change("    void Stop() noexcept;", """    struct StopStats {
        long long joinUs = 0;
        long long dispatchUs = 0;
        long long resetUs = 0;
        unsigned long long copies = 0;
        bool retained = false;
    };
    void Stop(StopStats* stats = nullptr) noexcept;""")
    change("    std::thread worker_;", """    std::thread worker_;
    // Written by the worker, observed only after joining it.
    bool workerReset_ = false;
    long long dispatchUs_ = 0;
    long long resetUs_ = 0;""")
    change("inline void StopVrRuntime() noexcept {\n    VrRuntime::Instance().Stop();",
           "inline void StopVrRuntime(VrRuntime::StopStats* stats = nullptr) noexcept {\n"
           "    VrRuntime::Instance().Stop(stats);")

    file = "vr/VrRuntime.cpp"
    change("    stopRequested_.store(false, std::memory_order_release);", """    workerReset_ = false;
    dispatchUs_ = resetUs_ = 0;
    stopRequested_.store(false, std::memory_order_release);""")
    change("            gameQuitRequested_.store(true, std::memory_order_release);", """            {
                std::lock_guard waitLock(waitMutex_);
                gameQuitRequested_.store(true, std::memory_order_release);
            }""")
    change("""void VrRuntime::Stop() noexcept {
    std::unique_lock lifecycleLock(lifecycleMutex_);
    stopRequested_.store(true, std::memory_order_release);""", """void VrRuntime::Stop(StopStats* stats) noexcept {
    using namespace std::chrono;
    // Only Start and Stop take this lock. Keep the worker exclusively owned
    // through join so a concurrent restart cannot publish a second session.
    std::lock_guard lifecycleLock(lifecycleMutex_);
    {
        std::lock_guard waitLock(waitMutex_);
        stopRequested_.store(true, std::memory_order_release);
    }""")
    change("""    if (worker_.joinable()) {
        std::thread worker = std::move(worker_);
        lifecycleLock.unlock();
        worker.join();
        lifecycleLock.lock();
    }

    if (!endDispatch_.WaitForIdle(std::chrono::seconds(2))) {""", """    const auto joining = steady_clock::now();
    const bool joined = worker_.joinable();
    if (joined) worker_.join();
    if (stats) {
        stats->joinUs = duration_cast<microseconds>(steady_clock::now() - joining).count();
        stats->dispatchUs = dispatchUs_;
        stats->resetUs = resetUs_;
        stats->copies = d3d11Capture_.CopyCount();
    }

    // WorkerMain already closed dispatch and gave the outstanding callback
    // its full grace period. Only recheck, never free a still-owned ticket.
    if (!endDispatch_.WaitForIdle(joined ? milliseconds(0) : milliseconds(2000))) {
        if (stats) stats->retained = true;""")
    change("""    d3d11Capture_.Detach();
    graphicsHooksSnapshot_.store(false);
    ReleasePointerDrag();
    ResetThumbstickScroll("runtime-stop");
    {
        std::lock_guard xrLock(xrLifecycleMutex_);
        sessionPublished_.store(false, std::memory_order_release);
        openXr_.Reset();
    }""", """    if (!workerReset_) {
        cameraInputMailbox_.Invalidate();
        ReleasePointerDrag();
        ResetThumbstickScroll("runtime-stop");
        {
            std::lock_guard xrLock(xrLifecycleMutex_);
            sessionPublished_.store(false, std::memory_order_release);
            openXr_.Reset();
        }
        d3d11Capture_.Detach();
    }
    // This singleton deliberately outlives DLL detach. Release the frame,
    // device and swapchain references while Unity is still alive.
    queuedSourceFrame_.Reset();
    activeSourceFrame_.Reset();
    sessionGraphics_.Reset();
    graphicsHooksSnapshot_.store(false);""")
    change("""        while (!stopRequested_.load(std::memory_order_acquire))
            stopChanged_.wait_for(waitLock, std::chrono::milliseconds(50));""",
           """        stopChanged_.wait(waitLock, [this] { return stopRequested_.load(); });""")
    change("""    endDispatch_.Close();
    if (!endDispatch_.WaitForIdle(std::chrono::seconds(2))) {""", """    endDispatch_.Close();
    using namespace std::chrono;
    const auto draining = steady_clock::now();
    const bool idle = endDispatch_.WaitForIdle(seconds(2));
    dispatchUs_ = duration_cast<microseconds>(steady_clock::now() - draining).count();
    if (!idle) {""")
    change("""    ResetThumbstickScroll("worker-stop");
    {""", """    ResetThumbstickScroll("worker-stop");
    const auto resetting = steady_clock::now();
    {""")
    change("""    d3d11Capture_.Detach();
    if (State() != VrRuntimeState::Faulted""", """    d3d11Capture_.Detach();
    workerReset_ = true;
    resetUs_ = duration_cast<microseconds>(steady_clock::now() - resetting).count();
    if (State() != VrRuntimeState::Faulted""")
    change("        d3d11::D3D11Capture::Snapshot graphics;", """        // Present and Present1 stay registered throughout headset polling.
        // Start collecting the eight stable frames before xrCreateSession,
        // which needs that snapshot and must never gate its own input.
        d3d11Capture_.BeginCapture();
        d3d11::D3D11Capture::Snapshot graphics;""")
    change("""            openXr_.ResetInstance();
            capturedGeneration = 0;""", """            openXr_.ResetInstance();
            d3d11Capture_.Detach();
            capturedGeneration = 0;""")

    file = "host/GakuVrifyPlugin.cpp"
    change("#include <atomic>", "#include <atomic>\n#include <chrono>\n#include <cstdio>")
    change("    if (!activated.load() || stopping.exchange(true)) return;", """    if (!activated.load() || stopping.exchange(true)) return;
    using namespace std::chrono;
    const auto start = steady_clock::now();""")
    change("""    // Stop/join before releasing our leases; never call this under loader lock.
    gakumas::vr::StopVrRuntime();""", """    // Stop/join before releasing our leases; never call this under loader lock.
    const auto admitted = steady_clock::now();
    gakumas::vr::VrRuntime::StopStats stats;
    gakumas::vr::StopVrRuntime(&stats);""")
    change("""    GakumasVR::Hooks::Shutdown();
    lifecyclePhase.store(GAKU_VRIFY_PHASE_STOPPED);""", """    const auto releasing = steady_clock::now();
    GakumasVR::Hooks::Shutdown();
    const auto done = steady_clock::now();
    lifecyclePhase.store(GAKU_VRIFY_PHASE_STOPPED);
    char message[320];
    std::snprintf(message, sizeof(message),
        "VRify shutdown admission_us=%lld runtime_us=%lld join_us=%lld "
        "worker_dispatch_us=%lld worker_reset_us=%lld hooks_us=%lld copies=%llu retained=%d",
        duration_cast<microseconds>(admitted - start).count(),
        duration_cast<microseconds>(releasing - admitted).count(), stats.joinUs,
        stats.dispatchUs, stats.resetUs, duration_cast<microseconds>(done - releasing).count(),
        stats.copies, int(stats.retained));
    Log(stats.retained ? GAKU_LOG_WARNING : GAKU_LOG_INFO, message);""")
    return sources


if __name__ == "__main__":
    directory = Path(sys.argv[1])
    for name, text in adapt(directory).items():
        (directory / "src" / name).write_text(text, encoding="utf-8", newline="\n")
