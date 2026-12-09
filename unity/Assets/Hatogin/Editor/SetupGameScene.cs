using System;
using System.IO;
using System.Linq;
using Game.App;
using Game.Features.DevMode;
using Hatogin.Runtime;
using UnityEditor;
using UnityEditor.SceneManagement;
using UnityEngine;
using UnityEngine.SceneManagement;
using UnityEngine.UIElements;

public static class SetupGameScene {
    private const string LegacyScenePath = "Assets/Scenes/SampleScene.unity";
    private const string ScenePath = "Assets/Scenes/Main.unity";
    private const string ThemePath = "Assets/Game/Core/UI/DefaultRuntimeTheme.tss";
    private const string PanelSettingsPath = "Assets/Game/Core/UI/PanelSettings.asset";
    private const string DevModeHudUxmlPath = "Assets/Game/Features/DevMode/DevModeHud.uxml";

    private const string SystemsGroup = "--- Systems ---";
    private const string CamerasGroup = "--- Cameras ---";
    private const string LightingGroup = "--- Lighting ---";
    private const string WorldGroup = "--- World ---";
    private const string UiGroup = "--- UI ---";

    [MenuItem("Hatogin/Setup/Setup Game Scene")]
    public static void SetupFromMenu() {
        if (EditorApplication.isPlaying) {
            Debug.LogWarning("[Hatogin] Exit Play Mode first, then run Hatogin -> Setup -> Setup Game Scene.");
            return;
        }
        RunSetup();
        Debug.Log("[Hatogin] Game scene configured and saved: " + ScenePath);
    }

    public static void RunBatchSetup() {
        try {
            RunSetup();
            Debug.Log("[SetupGameScene] Game scene configured and saved.");
        } catch (Exception ex) {
            Debug.LogException(ex);
            EditorApplication.Exit(1);
        }
    }

    private static void RunSetup() {
        EnsureMainSceneAsset();
        EnsureSharedUiAssets();
        AssetDatabase.SaveAssets();

        Scene scene = EditorSceneManager.OpenScene(ScenePath, OpenSceneMode.Single);
        RemoveMissingScriptsFromScene(scene);

        PanelSettings panelSettings = AssetDatabase.LoadAssetAtPath<PanelSettings>(PanelSettingsPath);
        if (!panelSettings) {
            throw new InvalidOperationException($"Missing PanelSettings asset at {PanelSettingsPath}");
        }

        // Create deterministic top-level scene sections.
        Transform systemsRoot = EnsureRootGroup(scene, SystemsGroup, 0);
        Transform camerasRoot = EnsureRootGroup(scene, CamerasGroup, 1);
        Transform lightingRoot = EnsureRootGroup(scene, LightingGroup, 2);
        Transform worldRoot = EnsureRootGroup(scene, WorldGroup, 3);
        Transform uiRoot = EnsureRootGroup(scene, UiGroup, 4);

        // Organize world and UI subgroups.
        EnsureChildGroup(worldRoot, "Environment", 0);
        EnsureChildGroup(worldRoot, "Actors", 1);
        EnsureChildGroup(worldRoot, "Interactables", 2);

        EnsureChildGroup(uiRoot, "HUD", 0);
        EnsureChildGroup(uiRoot, "Menus", 1);
        Transform uiDebugRoot = EnsureChildGroup(uiRoot, "Debug", 2);

        // Reparent existing scene objects into their matching sections.
        OrganizeExistingSceneObjects(camerasRoot, lightingRoot);

        // Wire systems and active features.
        HatoginServerClient serverClient = EnsureServerClient(systemsRoot);
        DevModeHudController devModeHud = EnsureDevModeFeature(uiDebugRoot, panelSettings, serverClient);
        EnsureGameBootstrap(systemsRoot, serverClient, devModeHud);

        EditorSceneManager.MarkSceneDirty(scene);
        if (!EditorSceneManager.SaveScene(scene, ScenePath)) {
            throw new InvalidOperationException($"Failed to save scene at {ScenePath}");
        }

        EnsureSceneInBuildSettings(ScenePath);
        AssetDatabase.SaveAssets();
        AssetDatabase.Refresh();
    }

    private static void EnsureMainSceneAsset() {
        bool hasMain = File.Exists(Path.Combine(Application.dataPath, "Scenes", "Main.unity"));
        bool hasLegacy = File.Exists(Path.Combine(Application.dataPath, "Scenes", "SampleScene.unity"));
        if (!hasMain && hasLegacy) {
            string error = AssetDatabase.MoveAsset(LegacyScenePath, ScenePath);
            if (!string.IsNullOrEmpty(error)) {
                throw new InvalidOperationException($"Failed to rename {LegacyScenePath} to {ScenePath}: {error}");
            }
            AssetDatabase.Refresh();
        }
    }

    private static Transform EnsureRootGroup(Scene scene, string name, int siblingIndex) {
        GameObject found = scene.GetRootGameObjects()
            .FirstOrDefault(go => string.Equals(go.name, name, StringComparison.Ordinal));
        if (!found) {
            found = new GameObject(name);
            SceneManager.MoveGameObjectToScene(found, scene);
        }

        ResetLocalTransform(found.transform);
        found.transform.SetSiblingIndex(siblingIndex);
        return found.transform;
    }

    private static Transform EnsureChildGroup(Transform parent, string name, int siblingIndex) {
        Transform child = parent.Find(name);
        if (!child) {
            var childGo = new GameObject(name);
            child = childGo.transform;
            child.SetParent(parent, false);
        }

        ResetLocalTransform(child);
        child.SetSiblingIndex(siblingIndex);
        return child;
    }

    private static void OrganizeExistingSceneObjects(Transform camerasRoot, Transform lightingRoot) {
        Camera mainCamera = UnityEngine.Object.FindAnyObjectByType<Camera>();
        if (mainCamera && mainCamera.transform.parent != camerasRoot) {
            mainCamera.transform.SetParent(camerasRoot, true);
        }

        foreach (Light light in UnityEngine.Object.FindObjectsByType<Light>()) {
            if (light.transform.parent == null) {
                light.transform.SetParent(lightingRoot, true);
            }
        }

        GameObject globalVolume = GameObject.Find("Global Volume");
        if (globalVolume && globalVolume.transform.parent == null) {
            globalVolume.transform.SetParent(lightingRoot, true);
        }
    }

    private static HatoginServerClient EnsureServerClient(Transform systemsRoot) {
        HatoginServerClient serverClient = UnityEngine.Object.FindAnyObjectByType<HatoginServerClient>();
        GameObject clientGo;
        if (!serverClient) {
            Transform existing = systemsRoot.Find("HatoginServerClient");
            clientGo = existing ? existing.gameObject : GameObject.Find("HatoginServerClient");
            if (!clientGo) {
                clientGo = new GameObject("HatoginServerClient");
            }
            serverClient = clientGo.AddComponent<HatoginServerClient>();
        } else {
            clientGo = serverClient.gameObject;
        }

        clientGo.name = "HatoginServerClient";
        clientGo.transform.SetParent(systemsRoot, false);
        ResetLocalTransform(clientGo.transform);
        clientGo.transform.SetSiblingIndex(1);
        return serverClient;
    }

    private static DevModeHudController EnsureDevModeFeature(
        Transform uiDebugRoot,
        PanelSettings panelSettings,
        HatoginServerClient serverClient
    ) {
        VisualTreeAsset hudTree = AssetDatabase.LoadAssetAtPath<VisualTreeAsset>(DevModeHudUxmlPath);
        if (!hudTree) {
            throw new InvalidOperationException($"Missing UXML asset at {DevModeHudUxmlPath}");
        }

        DevModeHudController hudController = UnityEngine.Object.FindAnyObjectByType<DevModeHudController>();
        GameObject hudGo;
        if (!hudController) {
            Transform existing = uiDebugRoot.Find("DevModeHUD");
            hudGo = existing ? existing.gameObject : GameObject.Find("DevModeHUD");
            if (!hudGo) {
                hudGo = new GameObject("DevModeHUD");
            }
            if (!hudGo.GetComponent<UIDocument>()) {
                hudGo.AddComponent<UIDocument>();
            }
            hudController = hudGo.AddComponent<DevModeHudController>();
        } else {
            hudGo = hudController.gameObject;
        }

        hudGo.name = "DevModeHUD";
        hudGo.transform.SetParent(uiDebugRoot, false);
        ResetLocalTransform(hudGo.transform);

        UIDocument uiDocument = hudGo.GetComponent<UIDocument>();
        if (!uiDocument) {
            uiDocument = hudGo.AddComponent<UIDocument>();
        }

        uiDocument.panelSettings = panelSettings;
        uiDocument.visualTreeAsset = hudTree;

        var docSerialized = new SerializedObject(uiDocument);
        SerializedProperty panelProp = docSerialized.FindProperty("m_PanelSettings");
        if (panelProp != null) {
            panelProp.objectReferenceValue = panelSettings;
        }
        SerializedProperty sourceProp = docSerialized.FindProperty("sourceAsset")
            ?? docSerialized.FindProperty("m_SourceAsset");
        if (sourceProp != null) {
            sourceProp.objectReferenceValue = hudTree;
        }
        docSerialized.ApplyModifiedPropertiesWithoutUndo();
        EditorUtility.SetDirty(uiDocument);

        var controllerSerialized = new SerializedObject(hudController);
        controllerSerialized.FindProperty("serverClient").objectReferenceValue = serverClient;
        controllerSerialized.FindProperty("startVisible").boolValue = false;
        controllerSerialized.ApplyModifiedPropertiesWithoutUndo();
        EditorUtility.SetDirty(hudController);

        return hudController;
    }

    private static void EnsureGameBootstrap(
        Transform systemsRoot,
        HatoginServerClient serverClient,
        DevModeHudController devModeHud
    ) {
        GameBootstrap bootstrap = UnityEngine.Object.FindAnyObjectByType<GameBootstrap>();
        GameObject appGo;
        if (!bootstrap) {
            Transform existing = systemsRoot.Find("GameBootstrap");
            appGo = existing ? existing.gameObject : GameObject.Find("GameApp");
            if (!appGo) {
                appGo = new GameObject("GameBootstrap");
            }
            bootstrap = appGo.AddComponent<GameBootstrap>();
        } else {
            appGo = bootstrap.gameObject;
        }

        appGo.name = "GameBootstrap";
        appGo.transform.SetParent(systemsRoot, false);
        ResetLocalTransform(appGo.transform);
        appGo.transform.SetSiblingIndex(0);

        var serialized = new SerializedObject(bootstrap);
        serialized.FindProperty("serverClient").objectReferenceValue = serverClient;
        serialized.FindProperty("devModeHud").objectReferenceValue = devModeHud;
        serialized.ApplyModifiedPropertiesWithoutUndo();
        EditorUtility.SetDirty(bootstrap);
    }

    private static void ResetLocalTransform(Transform transform) {
        transform.localPosition = Vector3.zero;
        transform.localRotation = Quaternion.identity;
        transform.localScale = Vector3.one;
    }

    private static void RemoveMissingScriptsFromScene(Scene scene) {
        foreach (GameObject root in scene.GetRootGameObjects()) {
            foreach (Transform child in root.GetComponentsInChildren<Transform>(true)) {
                GameObjectUtility.RemoveMonoBehavioursWithMissingScript(child.gameObject);
            }
        }
    }

    private static void EnsureSharedUiAssets() {
        string sharedDir = Path.Combine(Application.dataPath, "Game", "Core", "UI");
        Directory.CreateDirectory(sharedDir);

        string themeDiskPath = Path.Combine(sharedDir, "DefaultRuntimeTheme.tss");
        if (!File.Exists(themeDiskPath)) {
            File.WriteAllText(themeDiskPath, "@import url(\"unity-theme://default\");\n");
            AssetDatabase.ImportAsset(ThemePath, ImportAssetOptions.ForceUpdate);
        }

        ThemeStyleSheet theme = AssetDatabase.LoadAssetAtPath<ThemeStyleSheet>(ThemePath);
        PanelSettings panelSettings = AssetDatabase.LoadAssetAtPath<PanelSettings>(PanelSettingsPath);
        if (!panelSettings) {
            panelSettings = ScriptableObject.CreateInstance<PanelSettings>();
            panelSettings.scaleMode = PanelScaleMode.ScaleWithScreenSize;
            panelSettings.referenceResolution = new Vector2Int(1920, 1080);
            panelSettings.screenMatchMode = PanelScreenMatchMode.MatchWidthOrHeight;
            panelSettings.match = 0.5f;
            panelSettings.themeStyleSheet = theme;
            AssetDatabase.CreateAsset(panelSettings, PanelSettingsPath);
        } else if (!panelSettings.themeStyleSheet && theme) {
            panelSettings.themeStyleSheet = theme;
            EditorUtility.SetDirty(panelSettings);
        }
    }

    private static void EnsureSceneInBuildSettings(string scenePath) {
        var scenes = EditorBuildSettings.scenes
            .Where(s => !string.Equals(s.path, LegacyScenePath, StringComparison.OrdinalIgnoreCase))
            .ToList();
        if (scenes.Any(s => string.Equals(s.path, scenePath, StringComparison.OrdinalIgnoreCase))) {
            EditorBuildSettings.scenes = scenes.ToArray();
            return;
        }

        scenes.Insert(0, new EditorBuildSettingsScene(scenePath, true));
        EditorBuildSettings.scenes = scenes.ToArray();
    }
}
