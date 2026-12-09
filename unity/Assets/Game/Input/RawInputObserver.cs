using System;
using UnityEngine;
using UnityEngine.InputSystem;
using UnityEngine.InputSystem.Controls;

namespace Game.Input {
    /// <summary>
    /// Captures raw Unity Input System keyboard and mouse transitions each frame
    /// for diagnostic overlays without coupling UI directly to device enumeration.
    /// </summary>
    public static class RawInputObserver {
        public static void Poll(Action<string, string> onEvent) {
            if (onEvent == null) {
                return;
            }

            Keyboard keyboard = Keyboard.current;
            if (keyboard != null) {
                var allKeys = keyboard.allKeys;
                for (int i = 0; i < allKeys.Count; ++i) {
                    KeyControl key = allKeys[i];
                    if (key == null) {
                        continue;
                    }
                    if (key.wasPressedThisFrame) {
                        onEvent("Key", $"{key.name} DOWN");
                    } else if (key.wasReleasedThisFrame) {
                        onEvent("Key", $"{key.name} UP");
                    }
                }
            }

            Mouse mouse = Mouse.current;
            if (mouse != null) {
                PollButton("Mouse", "LMB", mouse.leftButton, onEvent);
                PollButton("Mouse", "RMB", mouse.rightButton, onEvent);
                PollButton("Mouse", "MMB", mouse.middleButton, onEvent);

                Vector2 scroll = mouse.scroll.ReadValue();
                if (Mathf.Abs(scroll.y) > 0.01f) {
                    onEvent("Mouse", scroll.y > 0f ? "Scroll UP" : "Scroll DOWN");
                }
            }
        }

        private static void PollButton(string source, string label, ButtonControl button, Action<string, string> onEvent) {
            if (button == null) {
                return;
            }
            if (button.wasPressedThisFrame) {
                onEvent(source, $"{label} DOWN");
            } else if (button.wasReleasedThisFrame) {
                onEvent(source, $"{label} UP");
            }
        }
    }
}
