namespace Hatogin.Protocol {
    public interface IServerSession {
        string Endpoint { get; }
        ServerConnectionStatus Status { get; }
        ServerStateSnapshot LatestSnapshot { get; }
        bool SendLine(string line);
    }
}
