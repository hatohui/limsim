using Hatogin.Protocol;
using Hatogin.Transport;
using UnityEngine;

namespace Hatogin.Runtime {
    /// <summary>
    /// Thin Unity lifecycle bridge around TcpServerTransport.
    /// Owns no simulation clock or gameplay state.
    /// </summary>
    public sealed class HatoginServerClient : MonoBehaviour, IServerSession {
        [SerializeField] private string host = "127.0.0.1";
        [SerializeField] private int port = 7777;
        [SerializeField] private float reconnectDelaySeconds = 1.5f;
        [SerializeField] private bool connectOnStart = true;

        private TcpServerTransport transport_;

        public string Host => host;
        public int Port => port;
        public string Endpoint => transport_ != null ? transport_.Endpoint : $"{host}:{port}";
        public ServerConnectionStatus Status =>
            transport_ != null ? transport_.Status : ServerConnectionStatus.Disconnected;
        public ServerStateSnapshot LatestSnapshot =>
            transport_ != null ? transport_.LatestSnapshot : default;

        private void Start() {
            if (connectOnStart) {
                StartClient();
            }
        }

        private void OnDisable() {
            StopClient();
        }

        private void OnDestroy() {
            StopClient();
        }

        private void OnApplicationQuit() {
            StopClient();
        }

        public void StartClient() {
            if (transport_ != null) {
                return;
            }

            int retryDelayMs = Mathf.Max(250, Mathf.RoundToInt(reconnectDelaySeconds * 1000f));
            transport_ = new TcpServerTransport(host, port, retryDelayMs);
            transport_.Start();
        }

        public void StopClient() {
            TcpServerTransport current = transport_;
            transport_ = null;
            current?.Dispose();
        }

        public bool SendLine(string line) {
            return transport_ != null && transport_.SendLine(line);
        }
    }
}
