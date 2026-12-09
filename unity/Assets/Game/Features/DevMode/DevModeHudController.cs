using System;
using System.Collections.Generic;
using System.Globalization;
using Game.Core;
using Game.Input;
using Hatogin.Protocol;
using Hatogin.Runtime;
using Unity.Profiling;
using UnityEngine;
using UnityEngine.InputSystem;
using UnityEngine.Profiling;
using UnityEngine.UIElements;

namespace Game.Features.DevMode {
    /// <summary>
    /// Renders authoritative server tick, simulation time, and recent input events behind the Dev Mode toggle.
    /// </summary>
    [RequireComponent(typeof(UIDocument))]
    public sealed class DevModeHudController : MonoBehaviour, IInputLogSink {
        private const string HiddenClass = "dev-hud-root--hidden";
        private const string ConnectedClass = "dev-hud-status--connected";
        private const string ConnectingClass = "dev-hud-status--connecting";
        private const string DisconnectedClass = "dev-hud-status--disconnected";
        private const string PausedClass = "dev-hud-clock--paused";
        private const string LogEntryClass = "dev-hud-log-entry";
        private const string LogEntryLatestClass = "dev-hud-log-entry--latest";
        private const int MaxInputLogEntries = 8;
        private const float MemorySampleIntervalSeconds = 0.5f;
        private const double BytesPerMegabyte = 1024.0 * 1024.0;
        private const double KibPerMegabyte = 1024.0;

        [SerializeField] private HatoginServerClient serverClient;
        [SerializeField] private bool startVisible;
        [SerializeField] private InputAction toggleDevModeAction =
            new InputAction("ToggleDevMode", InputActionType.Button, "<Keyboard>/f3");

        private readonly List<string> inputLog_ = new List<string>(MaxInputLogEntries);
        private readonly List<Label> inputLogLabels_ = new List<Label>(MaxInputLogEntries);
        private readonly FrameTiming[] frameTimings_ = new FrameTiming[1];

        private UIDocument uiDocument_;
        private VisualElement hudRoot_;
        private VisualElement statusBadge_;
        private Label statusLabel_;
        private Label tickValueLabel_;
        private Label simTimeValueLabel_;
        private Label simTimeMsValueLabel_;
        private Label clockStateLabel_;
        private Label fpsValueLabel_;
        private Label cpuTimeValueLabel_;
        private Label gpuTimeValueLabel_;
        private Label chartScaleValueLabel_;
        private Label clientMemValueLabel_;
        private Label managedMemValueLabel_;
        private Label serverMemValueLabel_;
        private Label memChartScaleValueLabel_;
        private Label endpointLabel_;
        private VisualElement inputLogList_;
        private FrameTimingGraphElement timingGraph_;
        private MemoryHistoryGraphElement memoryGraph_;

        private ProfilerRecorder mainThreadRecorder_;
        private IServerSession session_;
        private bool isDevModeVisible_;
        private bool inputLogDirty_ = true;
        private float perfSampleElapsed_;
        private int perfSampleFrames_;
        private float lastCpuMs_;
        private float lastGpuMs_;
        private bool forcePerfRefresh_ = true;

        public VisualElement Root => uiDocument_ != null ? uiDocument_.rootVisualElement : null;
        public bool IsDevModeVisible => isDevModeVisible_;

        private void Awake() {
            uiDocument_ = GetComponent<UIDocument>();
            ResolveSession();
            isDevModeVisible_ = startVisible;
        }

        private void OnEnable() {
            if (!uiDocument_) {
                uiDocument_ = GetComponent<UIDocument>();
            }

            mainThreadRecorder_ = ProfilerRecorder.StartNew(ProfilerCategory.Internal, "Main Thread", 1);

            ResolveSession();
            BindElements();
            ApplyVisibility();
            RefreshView();

            if (toggleDevModeAction == null) {
                toggleDevModeAction = new InputAction("ToggleDevMode", InputActionType.Button, "<Keyboard>/f3");
            } else if (toggleDevModeAction.bindings.Count == 0) {
                toggleDevModeAction.AddBinding("<Keyboard>/f3");
            }

            toggleDevModeAction.performed += OnToggleDevModePerformed;
            toggleDevModeAction.Enable();
        }

        private void OnDisable() {
            if (mainThreadRecorder_.Valid) {
                mainThreadRecorder_.Dispose();
            }

            if (toggleDevModeAction != null) {
                toggleDevModeAction.performed -= OnToggleDevModePerformed;
                toggleDevModeAction.Disable();
            }
        }

        private void Update() {
            RawInputObserver.Poll(LogInput);

            float frameMs = Time.unscaledDeltaTime * 1000f;
            perfSampleElapsed_ += Time.unscaledDeltaTime;
            ++perfSampleFrames_;

            if (!isDevModeVisible_) {
                return;
            }

            SampleFrameTimings(frameMs);
            RefreshView();
        }

        public void SetSession(IServerSession session) {
            session_ = session;
        }

        [ContextMenu("Toggle Dev Mode")]
        public void ToggleDevMode() {
            SetDevModeVisible(!isDevModeVisible_);
        }

        public void SetDevModeVisible(bool visible) {
            isDevModeVisible_ = visible;
            ApplyVisibility();
            if (isDevModeVisible_) {
                inputLogDirty_ = true;
                forcePerfRefresh_ = true;
                RefreshView();
            }
        }

        public void LogInput(string source, string detail) {
            ServerStateSnapshot snapshot = session_ != null ? session_.LatestSnapshot : default;
            string tickPrefix = snapshot.HasState
                ? $"[{snapshot.Tick.ToString(CultureInfo.InvariantCulture)}] "
                : "[--] ";
            string entry = $"{tickPrefix}{source}: {detail}";

            inputLog_.Insert(0, entry);
            if (inputLog_.Count > MaxInputLogEntries) {
                inputLog_.RemoveAt(inputLog_.Count - 1);
            }
            inputLogDirty_ = true;
        }

        public static string FormatSimTime(ulong simTimeMs) {
            TimeSpan elapsed = TimeSpan.FromMilliseconds(simTimeMs);
            int totalHours = (int)elapsed.TotalHours;
            return string.Format(
                CultureInfo.InvariantCulture,
                "{0:00}:{1:00}:{2:00}.{3:000}",
                totalHours,
                elapsed.Minutes,
                elapsed.Seconds,
                elapsed.Milliseconds
            );
        }

        private void OnToggleDevModePerformed(InputAction.CallbackContext _) {
            ToggleDevMode();
            LogInput("Action", isDevModeVisible_ ? "ToggleDevMode (ON)" : "ToggleDevMode (OFF)");
        }

        private void ResolveSession() {
            if (session_ != null) {
                return;
            }
            if (!serverClient) {
                serverClient = FindAnyObjectByType<HatoginServerClient>();
            }
            if (serverClient) {
                session_ = serverClient;
            }
        }

        private void BindElements() {
            VisualElement root = uiDocument_ != null ? uiDocument_.rootVisualElement : null;
            if (root == null) {
                return;
            }

            hudRoot_ = root.Q<VisualElement>("dev-hud-root");
            statusBadge_ = root.Q<VisualElement>("connection-status-badge");
            statusLabel_ = root.Q<Label>("connection-status-label");
            tickValueLabel_ = root.Q<Label>("tick-value");
            simTimeValueLabel_ = root.Q<Label>("sim-time-value");
            simTimeMsValueLabel_ = root.Q<Label>("sim-time-ms-value");
            clockStateLabel_ = root.Q<Label>("clock-state-value");
            fpsValueLabel_ = root.Q<Label>("fps-value");
            cpuTimeValueLabel_ = root.Q<Label>("cpu-time-value");
            gpuTimeValueLabel_ = root.Q<Label>("gpu-time-value");
            chartScaleValueLabel_ = root.Q<Label>("chart-scale-value");
            clientMemValueLabel_ = root.Q<Label>("client-mem-value");
            managedMemValueLabel_ = root.Q<Label>("managed-mem-value");
            serverMemValueLabel_ = root.Q<Label>("server-mem-value");
            memChartScaleValueLabel_ = root.Q<Label>("mem-chart-scale-value");
            endpointLabel_ = root.Q<Label>("server-endpoint-value");
            inputLogList_ = root.Q<VisualElement>("input-log-list");

            VisualElement chartHost = root.Q<VisualElement>("perf-chart-host");
            timingGraph_ = null;
            if (chartHost != null) {
                chartHost.Clear();
                timingGraph_ = new FrameTimingGraphElement();
                chartHost.Add(timingGraph_);
            }

            VisualElement memChartHost = root.Q<VisualElement>("mem-chart-host");
            memoryGraph_ = null;
            if (memChartHost != null) {
                memChartHost.Clear();
                memoryGraph_ = new MemoryHistoryGraphElement();
                memChartHost.Add(memoryGraph_);
            }

            inputLogLabels_.Clear();
            if (inputLogList_ != null) {
                inputLogList_.Clear();
                for (int i = 0; i < MaxInputLogEntries; ++i) {
                    var label = new Label(i == 0 ? "No input yet" : string.Empty) {
                        pickingMode = PickingMode.Ignore
                    };
                    label.AddToClassList(LogEntryClass);
                    if (i == 0) {
                        label.AddToClassList(LogEntryLatestClass);
                    }
                    inputLogList_.Add(label);
                    inputLogLabels_.Add(label);
                }
            }

            inputLogDirty_ = true;
        }

        private void ApplyVisibility() {
            if (hudRoot_ == null) {
                return;
            }

            hudRoot_.EnableInClassList(HiddenClass, !isDevModeVisible_);
        }

        private void RefreshView() {
            if (hudRoot_ == null) {
                BindElements();
                if (hudRoot_ == null) {
                    return;
                }
                ApplyVisibility();
            }

            ResolveSession();

            ServerConnectionStatus status = session_ != null ? session_.Status : ServerConnectionStatus.Disconnected;
            ServerStateSnapshot snapshot = session_ != null ? session_.LatestSnapshot : default;

            UpdateConnectionBadge(status);

            if (endpointLabel_ != null) {
                endpointLabel_.text = session_ != null ? session_.Endpoint : "No server client";
            }

            if (inputLogDirty_) {
                RefreshInputLog();
                inputLogDirty_ = false;
            }

            if (forcePerfRefresh_ || perfSampleElapsed_ >= MemorySampleIntervalSeconds) {
                RefreshPerformanceView(snapshot);
                perfSampleElapsed_ = 0f;
                perfSampleFrames_ = 0;
                forcePerfRefresh_ = false;
            }

            if (!snapshot.HasState) {
                if (tickValueLabel_ != null) {
                    tickValueLabel_.text = "--";
                }
                if (simTimeValueLabel_ != null) {
                    simTimeValueLabel_.text = "--";
                }
                if (simTimeMsValueLabel_ != null) {
                    simTimeMsValueLabel_.text = "--";
                }
                if (clockStateLabel_ != null) {
                    clockStateLabel_.text = "--";
                    clockStateLabel_.RemoveFromClassList(PausedClass);
                }
                return;
            }

            if (tickValueLabel_ != null) {
                tickValueLabel_.text = snapshot.Tick.ToString(CultureInfo.InvariantCulture);
            }
            if (simTimeValueLabel_ != null) {
                simTimeValueLabel_.text = FormatSimTime(snapshot.SimTimeMs);
            }
            if (simTimeMsValueLabel_ != null) {
                simTimeMsValueLabel_.text = snapshot.SimTimeMs.ToString(CultureInfo.InvariantCulture) + " ms";
            }
            if (clockStateLabel_ != null) {
                clockStateLabel_.text = snapshot.Paused ? "PAUSED" : "RUNNING";
                clockStateLabel_.EnableInClassList(PausedClass, snapshot.Paused);
            }
        }

        private void SampleFrameTimings(float frameMs) {
            FrameTimingManager.CaptureFrameTimings();
            uint count = FrameTimingManager.GetLatestTimings(1, frameTimings_);

            float cpuMs = 0f;
            float gpuMs = 0f;
            if (count > 0) {
                cpuMs = (float)frameTimings_[0].cpuFrameTime;
                gpuMs = (float)frameTimings_[0].gpuFrameTime;
            }

            if (cpuMs <= 0.001f && mainThreadRecorder_.Valid && mainThreadRecorder_.LastValue > 0) {
                cpuMs = mainThreadRecorder_.LastValue * 1e-6f;
            }

            if (cpuMs <= 0.001f) {
                cpuMs = frameMs;
            }

            lastCpuMs_ = cpuMs;
            lastGpuMs_ = gpuMs;
            timingGraph_?.AddSample(frameMs, cpuMs, gpuMs);
        }

        private void RefreshPerformanceView(ServerStateSnapshot snapshot) {
            if (fpsValueLabel_ != null) {
                if (perfSampleElapsed_ > 0.0001f && perfSampleFrames_ > 0) {
                    float fps = perfSampleFrames_ / perfSampleElapsed_;
                    float frameMs = (perfSampleElapsed_ / perfSampleFrames_) * 1000f;
                    fpsValueLabel_.text = string.Format(
                        CultureInfo.InvariantCulture,
                        "{0:0} ({1:0.0} ms)",
                        fps,
                        frameMs
                    );
                } else {
                    fpsValueLabel_.text = "--";
                }
            }

            if (cpuTimeValueLabel_ != null) {
                cpuTimeValueLabel_.text = lastCpuMs_ > 0.001f
                    ? string.Format(CultureInfo.InvariantCulture, "CPU {0:0.0}ms", lastCpuMs_)
                    : "CPU --";
            }

            if (gpuTimeValueLabel_ != null) {
                gpuTimeValueLabel_.text = lastGpuMs_ > 0.001f
                    ? string.Format(CultureInfo.InvariantCulture, "GPU {0:0.0}ms", lastGpuMs_)
                    : "GPU --";
            }

            if (chartScaleValueLabel_ != null && timingGraph_ != null) {
                chartScaleValueLabel_.text = string.Format(
                    CultureInfo.InvariantCulture,
                    "{0:0}ms",
                    timingGraph_.CurrentMaxScaleMs
                );
            }

            double allocatedMb = Profiler.GetTotalAllocatedMemoryLong() / BytesPerMegabyte;
            double reservedMb = Profiler.GetTotalReservedMemoryLong() / BytesPerMegabyte;
            if (clientMemValueLabel_ != null) {
                clientMemValueLabel_.text = string.Format(
                    CultureInfo.InvariantCulture,
                    "{0:0.0} / {1:0.0} MB",
                    allocatedMb,
                    reservedMb
                );
            }

            double managedMb = GC.GetTotalMemory(false) / BytesPerMegabyte;
            if (managedMemValueLabel_ != null) {
                int gen0Collections = GC.CollectionCount(0);
                managedMemValueLabel_.text = string.Format(
                    CultureInfo.InvariantCulture,
                    "{0:0.0} MB (GC {1})",
                    managedMb,
                    gen0Collections
                );
            }

            double serverMb = (snapshot.HasState && snapshot.ServerRssKb > 0)
                ? snapshot.ServerRssKb / KibPerMegabyte
                : 0.0;
            if (serverMemValueLabel_ != null) {
                if (serverMb <= 0.0) {
                    serverMemValueLabel_.text = "--";
                } else {
                    serverMemValueLabel_.text = string.Format(
                        CultureInfo.InvariantCulture,
                        "{0:0.0} MB",
                        serverMb
                    );
                }
            }

            if (memoryGraph_ != null) {
                memoryGraph_.AddSample((float)allocatedMb, (float)managedMb, (float)serverMb);
                if (memChartScaleValueLabel_ != null) {
                    memChartScaleValueLabel_.text = string.Format(
                        CultureInfo.InvariantCulture,
                        "{0:0}MB",
                        memoryGraph_.CurrentMaxScaleMb
                    );
                }
            }
        }

        private void RefreshInputLog() {
            if (inputLogLabels_.Count == 0) {
                return;
            }

            if (inputLog_.Count == 0) {
                inputLogLabels_[0].text = "No input yet";
                inputLogLabels_[0].RemoveFromClassList(LogEntryLatestClass);
                for (int i = 1; i < inputLogLabels_.Count; ++i) {
                    inputLogLabels_[i].text = string.Empty;
                }
                return;
            }

            for (int i = 0; i < inputLogLabels_.Count; ++i) {
                bool hasEntry = i < inputLog_.Count;
                inputLogLabels_[i].text = hasEntry ? inputLog_[i] : string.Empty;
                inputLogLabels_[i].EnableInClassList(LogEntryLatestClass, i == 0 && hasEntry);
            }
        }

        private void UpdateConnectionBadge(ServerConnectionStatus status) {
            if (statusBadge_ != null) {
                statusBadge_.EnableInClassList(ConnectedClass, status == ServerConnectionStatus.Connected);
                statusBadge_.EnableInClassList(ConnectingClass, status == ServerConnectionStatus.Connecting);
                statusBadge_.EnableInClassList(DisconnectedClass, status == ServerConnectionStatus.Disconnected);
            }

            if (statusLabel_ != null) {
                statusLabel_.text = status switch {
                    ServerConnectionStatus.Connected => "CONNECTED",
                    ServerConnectionStatus.Connecting => "CONNECTING",
                    _ => "DISCONNECTED"
                };
            }
        }
    }
}
