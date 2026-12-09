using System;
using System.Globalization;
using System.IO;
using System.Net.Sockets;
using System.Threading;
using UnityEngine;

public sealed class HatoginClient : MonoBehaviour {
    [Serializable]
    private struct StateMessage {
        public string type;
        public ulong tick;
        public ulong sim_time_ms;
        public float position;
        public float velocity;
        public float acceleration;
        public bool paused;
    }

    [SerializeField] private string host = "127.0.0.1";
    [SerializeField] private int port = 7777;
    [SerializeField] private float accelStep = 2.0f;

    private TcpClient client_;
    private StreamWriter writer_;
    private Thread readerThread_;
    private volatile bool running_;

    private readonly object stateLock_ = new object();
    private ulong tick_;
    private ulong simTimeMs_;
    private float position_;
    private float velocity_;
    private float acceleration_;
    private bool paused_;

    public ulong Tick {
        get {
            lock (stateLock_) {
                return tick_;
            }
        }
    }

    public ulong SimTimeMs {
        get {
            lock (stateLock_) {
                return simTimeMs_;
            }
        }
    }

    public bool Paused {
        get {
            lock (stateLock_) {
                return paused_;
            }
        }
    }

    private void Start() {
        Connect();
    }

    private void Update() {
        HandleInput();

        float pos;
        lock (stateLock_) {
            pos = position_;
        }
        transform.position = new Vector3(pos, transform.position.y, transform.position.z);
    }

    private void OnDestroy() {
        Disconnect();
    }

    private void Connect() {
        try {
            client_ = new TcpClient(host, port);
            var stream = client_.GetStream();
            writer_ = new StreamWriter(stream) { AutoFlush = true };
            running_ = true;

            readerThread_ = new Thread(() => ReadLoop(stream)) { IsBackground = true };
            readerThread_.Start();
            Debug.Log($"[Hatogin] Connected to {host}:{port}");
        } catch (Exception ex) {
            Debug.LogError($"[Hatogin] Connection failed: {ex.Message}");
        }
    }

    private void Disconnect() {
        running_ = false;
        writer_?.Dispose();
        client_?.Close();
        readerThread_?.Join(200);
    }

    private void HandleInput() {
        var inv = CultureInfo.InvariantCulture;
        if (Input.GetKeyDown(KeyCode.D) || Input.GetKeyDown(KeyCode.RightArrow)) {
            SendCommand($"{{\"type\":\"accel\",\"value\":{accelStep.ToString(inv)}}}");
        } else if (Input.GetKeyDown(KeyCode.A) || Input.GetKeyDown(KeyCode.LeftArrow)) {
            SendCommand($"{{\"type\":\"accel\",\"value\":{(-accelStep).ToString(inv)}}}");
        } else if (Input.GetKeyUp(KeyCode.D) || Input.GetKeyUp(KeyCode.RightArrow) ||
                   Input.GetKeyUp(KeyCode.A) || Input.GetKeyUp(KeyCode.LeftArrow)) {
            SendCommand("{\"type\":\"accel\",\"value\":0}");
        }

        if (Input.GetKeyDown(KeyCode.Space)) {
            SendCommand(Paused ? "{\"type\":\"resume\"}" : "{\"type\":\"pause\"}");
        }

        if (Input.GetKeyDown(KeyCode.R)) {
            SendCommand("{\"type\":\"reset\"}");
        }

        if (Input.GetKeyDown(KeyCode.S)) {
            SendCommand("{\"type\":\"save\"}");
        }
    }

    private void SendCommand(string line) {
        if (writer_ == null) {
            return;
        }
        try {
            writer_.WriteLine(line);
        } catch (Exception ex) {
            Debug.LogWarning($"[Hatogin] Send failed: {ex.Message}");
        }
    }

    private void ReadLoop(NetworkStream stream) {
        using var reader = new StreamReader(stream);
        while (running_) {
            try {
                string line = reader.ReadLine();
                if (line == null) {
                    break;
                }
                ParseState(line);
            } catch {
                break;
            }
        }
    }

    private void ParseState(string line) {
        if (string.IsNullOrWhiteSpace(line) || line[0] != '{') {
            return;
        }
        try {
            StateMessage msg = JsonUtility.FromJson<StateMessage>(line);
            if (!string.Equals(msg.type, "state", StringComparison.Ordinal)) {
                return;
            }
            lock (stateLock_) {
                tick_ = msg.tick;
                simTimeMs_ = msg.sim_time_ms;
                position_ = msg.position;
                velocity_ = msg.velocity;
                acceleration_ = msg.acceleration;
                paused_ = msg.paused;
            }
        } catch (ArgumentException) {
            // Ignore malformed JSON frames.
        }
    }
}
