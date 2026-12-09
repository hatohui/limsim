using System;
using UnityEngine;
using UnityEngine.UIElements;

namespace Game.Features.DevMode {
    /// <summary>
    /// Rolling Painter2D sparkline chart displaying Frame, CPU, and GPU timings in milliseconds.
    /// Uses fixed-capacity ring buffers for zero per-frame managed allocations.
    /// </summary>
    public sealed class FrameTimingGraphElement : VisualElement {
        private const int SampleCapacity = 90;
        private const float Target60FpsMs = 16.67f;
        private const float Target30FpsMs = 33.33f;

        private static Color GridLine60Color => new Color(0.20f, 0.83f, 0.60f, 0.28f);
        private static Color GridLine30Color => new Color(0.98f, 0.75f, 0.14f, 0.28f);
        private static Color FrameSeriesColor => new Color(0.89f, 0.91f, 0.94f, 0.55f);
        private static Color CpuSeriesColor => new Color(0.22f, 0.74f, 0.97f, 0.95f);
        private static Color GpuSeriesColor => new Color(0.75f, 0.52f, 0.99f, 0.95f);

        private readonly float[] frameSamples_ = new float[SampleCapacity];
        private readonly float[] cpuSamples_ = new float[SampleCapacity];
        private readonly float[] gpuSamples_ = new float[SampleCapacity];

        private int writeIndex_;
        private int sampleCount_;
        private bool hasGpuSamples_;

        public float CurrentMaxScaleMs { get; private set; } = Target30FpsMs;

        public FrameTimingGraphElement() {
            pickingMode = PickingMode.Ignore;
            AddToClassList("dev-hud-chart");
            generateVisualContent += OnGenerateVisualContent;
        }

        public void AddSample(float frameMs, float cpuMs, float gpuMs) {
            frameSamples_[writeIndex_] = Mathf.Max(0f, frameMs);
            cpuSamples_[writeIndex_] = Mathf.Max(0f, cpuMs);
            gpuSamples_[writeIndex_] = Mathf.Max(0f, gpuMs);

            if (gpuMs > 0.001f) {
                hasGpuSamples_ = true;
            }

            writeIndex_ = (writeIndex_ + 1) % SampleCapacity;
            if (sampleCount_ < SampleCapacity) {
                ++sampleCount_;
            }

            MarkDirtyRepaint();
        }

        public void ClearSamples() {
            Array.Clear(frameSamples_, 0, SampleCapacity);
            Array.Clear(cpuSamples_, 0, SampleCapacity);
            Array.Clear(gpuSamples_, 0, SampleCapacity);
            writeIndex_ = 0;
            sampleCount_ = 0;
            hasGpuSamples_ = false;
            CurrentMaxScaleMs = Target30FpsMs;
            MarkDirtyRepaint();
        }

        private void OnGenerateVisualContent(MeshGenerationContext mgc) {
            Rect rect = contentRect;
            if (rect.width < 1f || rect.height < 1f) {
                return;
            }

            Painter2D painter = mgc.painter2D;
            float maxMs = ComputeScaleMaxMs();
            CurrentMaxScaleMs = maxMs;

            DrawReferenceLine(painter, rect, Target60FpsMs, maxMs, GridLine60Color);
            DrawReferenceLine(painter, rect, Target30FpsMs, maxMs, GridLine30Color);

            if (sampleCount_ < 2) {
                return;
            }

            DrawSeries(painter, rect, frameSamples_, maxMs, FrameSeriesColor, 1.25f);
            DrawSeries(painter, rect, cpuSamples_, maxMs, CpuSeriesColor, 1.75f);
            if (hasGpuSamples_) {
                DrawSeries(painter, rect, gpuSamples_, maxMs, GpuSeriesColor, 1.75f);
            }
        }

        private float ComputeScaleMaxMs() {
            float peak = Target30FpsMs;
            for (int i = 0; i < sampleCount_; ++i) {
                if (frameSamples_[i] > peak) {
                    peak = frameSamples_[i];
                }
                if (cpuSamples_[i] > peak) {
                    peak = cpuSamples_[i];
                }
                if (gpuSamples_[i] > peak) {
                    peak = gpuSamples_[i];
                }
            }

            if (peak <= Target30FpsMs) {
                return Target30FpsMs;
            }
            return Mathf.Min(100f, Mathf.Ceil(peak * 1.15f / 10f) * 10f);
        }

        private static void DrawReferenceLine(
            Painter2D painter,
            Rect rect,
            float valueMs,
            float maxMs,
            Color color
        ) {
            if (valueMs > maxMs) {
                return;
            }

            float y = rect.y + rect.height * (1f - Mathf.Clamp01(valueMs / maxMs));
            painter.BeginPath();
            painter.strokeColor = color;
            painter.lineWidth = 1f;
            painter.MoveTo(new Vector2(rect.x, y));
            painter.LineTo(new Vector2(rect.x + rect.width, y));
            painter.Stroke();
        }

        private void DrawSeries(
            Painter2D painter,
            Rect rect,
            float[] buffer,
            float maxMs,
            Color color,
            float lineWidth
        ) {
            int oldestIndex = sampleCount_ < SampleCapacity ? 0 : writeIndex_;
            float stepX = rect.width / (SampleCapacity - 1);
            float startX = rect.x + (SampleCapacity - sampleCount_) * stepX;

            painter.BeginPath();
            painter.strokeColor = color;
            painter.lineWidth = lineWidth;
            painter.lineJoin = LineJoin.Round;
            painter.lineCap = LineCap.Round;

            for (int i = 0; i < sampleCount_; ++i) {
                int idx = (oldestIndex + i) % SampleCapacity;
                float normalized = Mathf.Clamp01(buffer[idx] / maxMs);
                float x = startX + i * stepX;
                float y = rect.y + rect.height * (1f - normalized);
                var pt = new Vector2(x, y);
                if (i == 0) {
                    painter.MoveTo(pt);
                } else {
                    painter.LineTo(pt);
                }
            }

            painter.Stroke();
        }
    }
}
