using UnityEngine;

// Swaps a pooled fish's mesh between the LODs CreatureArt loaded, by how tall the fish is on
// screen. Only the MeshFilter changes: renderer, materials and the jaw property block stay, so
// biting and the swim wave keep working at every level.
[DisallowMultipleComponent]
public sealed class CreatureLod : MonoBehaviour {
    // Screen-height fraction (fish length / view height) below which LOD1, LOD2 ... are used.
    public static readonly float[] Thresholds = { .30f, .12f, .05f };
    // A fish must grow this much past a threshold before switching back to the finer mesh.
    public const float Hysteresis = 1.15f;

    Mesh[] meshes;
    MeshFilter filter;
    int level;

    public int Level => level;

    public void Configure(Mesh[] lods) {
        if (!filter) filter = GetComponent<MeshFilter>();
        meshes = lods != null && lods.Length > 1 ? lods : null;
        level = 0;
        enabled = meshes != null;
    }

    public static float ScreenHeight(float fishLength, float distance, float verticalFov) =>
        fishLength / (2f * Mathf.Max(distance, .01f) * Mathf.Tan(verticalFov * .5f * Mathf.Deg2Rad));

    public static int Select(float screenHeight, int current, int count) {
        int target = 0;
        for (int i = 0; i < Thresholds.Length && i < count - 1; i++)
            if (screenHeight < Thresholds[i]) target = i + 1;
        if (target >= current) return target;
        int finer = current;
        while (finer > target && screenHeight > Thresholds[finer - 1] * Hysteresis) finer--;
        return finer;
    }

    void LateUpdate() {
        Camera view = Camera.main;
        if (!view || meshes == null) return;
        float distance = Vector3.Distance(view.transform.position, transform.position);
        float height = ScreenHeight(CreatureArt.Length * transform.localScale.x, distance, view.fieldOfView);
        int next = Select(height, level, meshes.Length);
        if (next == level) return;
        level = next;
        filter.sharedMesh = meshes[level];
    }
}
