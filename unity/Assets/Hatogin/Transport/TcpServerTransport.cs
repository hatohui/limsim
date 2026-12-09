using System;
using System.IO;
using System.Net.Sockets;
using System.Text;
using System.Threading;
using Hatogin.Protocol;

namespace Hatogin.Transport {
    /// <summary>
    /// Pure C# TCP client for apps/server. Manages background connection, auto-reconnect,
    /// and a thread-safe mailbox for the latest authoritative ServerStateSnapshot.
    /// </summary>
    public sealed class TcpServerTransport : IServerSession, IDisposable {
        private readonly string host_;
        private readonly int port_;
        private readonly int retryDelayMs_;

        private readonly object stateLock_ = new object();
        private readonly object writeLock_ = new object();

        private ServerStateSnapshot latestSnapshot_;
        private ServerConnectionStatus status_ = ServerConnectionStatus.Disconnected;

        private CancellationTokenSource shutdownCts_;
        private Thread workerThread_;
        private TcpClient activeClient_;
        private StreamWriter activeWriter_;

        public string Host => host_;
        public int Port => port_;
        public string Endpoint => $"{host_}:{port_}";

        public ServerConnectionStatus Status {
            get {
                lock (stateLock_) {
                    return status_;
                }
            }
        }

        public ServerStateSnapshot LatestSnapshot {
            get {
                lock (stateLock_) {
                    return latestSnapshot_;
                }
            }
        }

        public TcpServerTransport(string host, int port, int retryDelayMs = 1500) {
            host_ = string.IsNullOrWhiteSpace(host) ? "127.0.0.1" : host;
            port_ = port;
            retryDelayMs_ = Math.Max(250, retryDelayMs);
        }

        public void Start() {
            if (workerThread_ != null && workerThread_.IsAlive) {
                return;
            }

            shutdownCts_ = new CancellationTokenSource();
            CancellationToken token = shutdownCts_.Token;
            workerThread_ = new Thread(() => ConnectionLoop(token)) {
                Name = "HatoginTcpTransport",
                IsBackground = true
            };
            workerThread_.Start();
        }

        public void Stop() {
            CancellationTokenSource cts = shutdownCts_;
            shutdownCts_ = null;
            if (cts != null) {
                try {
                    cts.Cancel();
                } catch (ObjectDisposedException) {
                    // Already disposed during teardown.
                }
            }

            CloseActiveSocket();

            Thread worker = workerThread_;
            workerThread_ = null;
            if (worker != null && worker.IsAlive) {
                worker.Join(300);
            }

            cts?.Dispose();
            SetStatus(ServerConnectionStatus.Disconnected);
        }

        public void Dispose() {
            Stop();
        }

        public bool SendLine(string line) {
            if (string.IsNullOrEmpty(line)) {
                return false;
            }

            lock (writeLock_) {
                if (activeWriter_ == null) {
                    return false;
                }

                try {
                    activeWriter_.WriteLine(line);
                    return true;
                } catch (IOException) {
                    return false;
                } catch (ObjectDisposedException) {
                    return false;
                }
            }
        }

        private void ConnectionLoop(CancellationToken token) {
            while (!token.IsCancellationRequested) {
                SetStatus(ServerConnectionStatus.Connecting);
                TcpClient client = null;

                try {
                    client = new TcpClient { NoDelay = true };
                    var connectTask = client.ConnectAsync(host_, port_);
                    if (!connectTask.Wait(2000, token) || connectTask.IsFaulted || !client.Connected) {
                        client.Close();
                        client = null;
                        SetStatus(ServerConnectionStatus.Disconnected);
                        WaitBeforeRetry(token);
                        continue;
                    }

                    NetworkStream stream = client.GetStream();
                    var utf8NoBom = new UTF8Encoding(false);
                    var writer = new StreamWriter(stream, utf8NoBom) { AutoFlush = true, NewLine = "\n" };

                    lock (writeLock_) {
                        activeClient_ = client;
                        activeWriter_ = writer;
                    }

                    SetStatus(ServerConnectionStatus.Connected);

                    using var reader = new StreamReader(stream, utf8NoBom);
                    while (!token.IsCancellationRequested) {
                        string line = reader.ReadLine();
                        if (line == null) {
                            break;
                        }

                        if (HatoginProtocolParser.TryParseStateLine(line, out ServerStateSnapshot snapshot)) {
                            lock (stateLock_) {
                                latestSnapshot_ = snapshot;
                            }
                        }
                    }
                } catch (OperationCanceledException) {
                    break;
                } catch (Exception) {
                    // Server unavailable or connection dropped; retry after delay.
                } finally {
                    CloseActiveSocket();
                    client?.Close();
                    SetStatus(ServerConnectionStatus.Disconnected);
                }

                WaitBeforeRetry(token);
            }
        }

        private void CloseActiveSocket() {
            lock (writeLock_) {
                try {
                    activeWriter_?.Dispose();
                } catch (Exception) {
                    // Ignore teardown exceptions.
                }
                activeWriter_ = null;

                try {
                    activeClient_?.Close();
                } catch (Exception) {
                    // Ignore teardown exceptions.
                }
                activeClient_ = null;
            }
        }

        private void SetStatus(ServerConnectionStatus status) {
            lock (stateLock_) {
                status_ = status;
            }
        }

        private void WaitBeforeRetry(CancellationToken token) {
            if (token.IsCancellationRequested) {
                return;
            }

            try {
                token.WaitHandle.WaitOne(retryDelayMs_);
            } catch (ObjectDisposedException) {
                // Token disposed on shutdown.
            }
        }
    }
}
