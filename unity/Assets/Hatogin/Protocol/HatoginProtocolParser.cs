using System;
using UnityEngine;

namespace Hatogin.Protocol {
    public static class HatoginProtocolParser {
        [Serializable]
        private struct StateEnvelope {
            public string type;
            public ulong tick;
            public ulong sim_time_ms;
            public bool paused;
            public ulong server_rss_kb;
        }

        public static bool TryParseStateLine(string line, out ServerStateSnapshot snapshot) {
            snapshot = default;
            if (string.IsNullOrWhiteSpace(line)) {
                return false;
            }

            string trimmed = line.Trim();
            if (trimmed.Length < 2 || trimmed[0] != '{' || trimmed[trimmed.Length - 1] != '}') {
                return false;
            }

            try {
                StateEnvelope envelope = JsonUtility.FromJson<StateEnvelope>(trimmed);
                if (!string.Equals(envelope.type, "state", StringComparison.Ordinal)) {
                    return false;
                }

                snapshot = new ServerStateSnapshot(
                    envelope.tick,
                    envelope.sim_time_ms,
                    envelope.paused,
                    envelope.server_rss_kb
                );
                return true;
            } catch (ArgumentException) {
                return false;
            }
        }
    }
}
