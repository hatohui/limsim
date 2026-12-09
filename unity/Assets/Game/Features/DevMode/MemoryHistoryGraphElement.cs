using System;
using UnityEngine;
using UnityEngine.UIElements;

namespace Game.Features.DevMode {
    /// <summary>
    /// Rolling Painter2D line chart tracking Client Allocated, Managed Heap, and Server RSS memory (MB) over time.
    /// Uses fixed-capacity ring buffers for zero per-sample managed allocations.
    /// </summary>
    public sealed class MemoryHistoryGraphElement : VisualElement {
        private const int SampleCapacity = 90;
        private const float MinScaleMb = 64f;

        private static Color MidGridColor => new Color(0.58f, 0.64f, 0.72f, 0.20f);
        private static Color ClientSeriesColor => new Color(0.98f, 0.75f, 0.14f, 0.95f);
        private static Color ManagedSeriesColor => new Color(0.20f, 0.83f, 0.60f, 0.95f);
        private static Color ServerSeriesColor => new Color(0.98f, 0.44f, 0.52f, 0.95f);

        private readonly float[] clientMbSamples_ = new float[SampleCapacity];
        private readonly float[] managedMbSamples_ = new float[SampleCapacity];
        private readonly float[] serverMbSamples_ = new float[SampleCapacity];

        private int writeIndex_;
        private int sampleCount_;
        private bool hasServerSamples_;

        public float CurrentMaxScaleMb { get; private set; } = MinScaleMb;

        public MemoryHistoryGraphElement() {
            pickingMode = PickingMode.Ignore;
            AddToClassList("dev-hud-chart");
            generateVisualContent += OnGenerateVisualContent;
        }

        public void AddSample(float clientMb, float managedMb, float serverMb) {
            clientMbSamples_[writeIndex_] = Mathf.Max(0f, clientMb);
            managedMbSamples_[writeIndex_] = Mathf.Max(0f, managedMb);
            serverMbSamples_[writeIndex_] = Mathf.Max(0f, serverMb);

            if (serverMb > 0.001f) {
                hasServerSamples_ = true;
            }

            writeIndex_ = (writeIndex_ + 1) % SampleCapacity;
            if (sampleCount_ < SampleCapacity) {
                ++sampleCount_;
            }

            MarkDirtyRepaint();
        }

        public void ClearSamples() {
            Array.Clear(clientMbSamples_, 0, SampleCapacity);
            Array.Clear(managedMbSamples_, 0, SampleCapacity);
            Array.Clear(serverMbSamples_, 0, SampleCapacity);
            writeIndex_ = 0;
            sampleCount_ = 0;
            hasServerSamples_ = false;
            CurrentMaxScaleMb = MinScaleMb;
            MarkDirtyRepaint();
        }

        private void OnGenerateVisualContent(MeshGenerationContext mgc) {
            Rect rect = contentRect;
            if (rect.width < 1f || rect.height < 1f) {
                return;
            }

            Painter2D painter = mgc.painter2D;
            float maxMb = ComputeScaleMaxMb();
            CurrentMaxScaleMb = maxMb;

            // Midpoint horizontal guide line (50% of current scale).
            float midY = rect.y + rect.height * 0.5f;
            painter.BeginPath();
            painter.strokeColor = MidGridColor;
            painter.lineWidth = 1f;
            painter.MoveTo(new Vector2(rect.x, midY));
            painter.LineTo(new Vector2(rect.x + rect.width, midY));
            painter.Stroke();

            if (sampleCount_ < 2) {
                return;
            }

            DrawSeries(painter, rect, clientMbSamples_, maxMb, ClientSeriesColor, 1.75f);
            DrawSeries(painter, rect, managedMbSamples_, maxMb, ManagedSeriesColor, 1.75f);
            if (hasServerSamples_) {
                DrawSeries(painter, rect, serverMbSamples_, maxMb, ServerSeriesColor, 1.75f);
            }
        }

        private float ComputeScaleMaxMb() {
            float peak = MinScaleMb;
            for (int i = 0; i < sampleCount_; ++i) {
                if (clientMbSamples_[i] > peak) {
                    peak = clientMbSamples_[i];
                }
                if (managedMbSamples_[i] > peak) {
                    peak = managedMbSamples_[i];
                }
                if (serverMbSamples_[i] > peak) {
                    peak = serverMbSamples_[i];
                }
            }

            if (peak <= MinScaleMb) {
                return MinScaleMb;
            }
            return Mathf.Ceil(peak * 1.15f / 64f) * 64f;
        }

        private void DrawSeries(
            Painter2D painter,
            Rect rect,
            float[] buffer,
            float maxMb,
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
                float normalized = Mathf.Clamp01(buffer[idx] / maxMb);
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
