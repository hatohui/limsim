using System;
using System.IO;
using System.Linq;
using UnityEditor;
using UnityEditor.Build.Reporting;
using UnityEngine;

public static class BuildScript {
    public static void PerformBuild() {
        string targetArg = GetArg("-buildTarget");
        string outputArg = GetArg("-buildOutput");

        if (string.IsNullOrWhiteSpace(targetArg) || string.IsNullOrWhiteSpace(outputArg)) {
            Debug.LogError("BuildScript requires -buildTarget and -buildOutput arguments.");
            EditorApplication.Exit(1);
            return;
        }

        if (!Enum.TryParse(targetArg, out BuildTarget target)) {
            Debug.LogError($"Unknown buildTarget: {targetArg}");
            EditorApplication.Exit(1);
            return;
        }

        string[] scenes = EditorBuildSettings.scenes
            .Where(s => s.enabled && !string.IsNullOrEmpty(s.path))
            .Select(s => s.path)
            .ToArray();

        if (scenes.Length == 0) {
            scenes = AssetDatabase.FindAssets("t:Scene", new[] { "Assets/Scenes" })
                .Select(AssetDatabase.GUIDToAssetPath)
                .ToArray();
        }

        if (scenes.Length == 0) {
            Debug.LogError("No scenes found to build.");
            EditorApplication.Exit(1);
            return;
        }

        string outputDir = Path.GetDirectoryName(outputArg);
        if (!string.IsNullOrEmpty(outputDir)) {
            Directory.CreateDirectory(outputDir);
        }

        var options = new BuildPlayerOptions {
            scenes = scenes,
            locationPathName = outputArg,
            target = target,
            options = BuildOptions.None,
        };

        BuildReport report = BuildPipeline.BuildPlayer(options);
        if (report.summary.result != BuildResult.Succeeded) {
            Debug.LogError($"Build failed: {report.summary.result}");
            EditorApplication.Exit(1);
            return;
        }

        Debug.Log($"Build succeeded: {outputArg} ({report.summary.totalSize} bytes)");
    }

    private static string GetArg(string name) {
        string[] args = Environment.GetCommandLineArgs();
        for (int i = 0; i < args.Length - 1; ++i) {
            if (string.Equals(args[i], name, StringComparison.Ordinal)) {
                return args[i + 1];
            }
        }
        return null;
    }
}
