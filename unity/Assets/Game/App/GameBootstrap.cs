using Game.Features.DevMode;
using Hatogin.Runtime;
using UnityEngine;

namespace Game.App {
    /// <summary>
    /// Thin scene composition root wiring the server integration bridge to active game features.
    /// </summary>
    public sealed class GameBootstrap : MonoBehaviour {
        [SerializeField] private HatoginServerClient serverClient;
        [SerializeField] private DevModeHudController devModeHud;

        private void Awake() {
            if (!serverClient) {
                serverClient = FindAnyObjectByType<HatoginServerClient>();
            }
            if (!devModeHud) {
                devModeHud = FindAnyObjectByType<DevModeHudController>();
            }

            if (devModeHud && serverClient) {
                devModeHud.SetSession(serverClient);
            }
        }
    }
}
