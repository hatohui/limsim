namespace Hatogin.Protocol {
    public readonly struct ServerStateSnapshot {
        public ulong Tick { get; }
        public ulong SimTimeMs { get; }
        public bool Paused { get; }
        public ulong ServerRssKb { get; }
        public bool HasState { get; }

        public ServerStateSnapshot(ulong tick, ulong simTimeMs, bool paused, ulong serverRssKb = 0) {
            Tick = tick;
            SimTimeMs = simTimeMs;
            Paused = paused;
            ServerRssKb = serverRssKb;
            HasState = true;
        }
    }
}
