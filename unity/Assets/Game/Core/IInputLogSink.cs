namespace Game.Core {
    /// <summary>
    /// Shared diagnostic sink implemented by DevMode so feature modules can report
    /// handled actions without referencing Game.Features.DevMode directly.
    /// </summary>
    public interface IInputLogSink {
        void LogInput(string source, string detail);
    }
}
