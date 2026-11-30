using System.Collections.Generic;
using System.Globalization;
using System.Text.RegularExpressions;
using UnityEngine;

// Loads a hand-made creature model from Resources/Creatures/<id>/<id> (FBX) and converts it
// to the fish contract that Dive already uses for ReefMesh.Fish():
//   one Mesh, head +Z, up +Y, snout at z = +1, total length 2.43 at scale 1,
//   UV0 = texture coordinates, UV1 = (body swing weight, lower-jaw weight).
// Every renderer in the model becomes part of the combined mesh. Objects whose name contains
// "Lower_Lip" or "Jaw" get jaw weight 1 and rotate open around their back-top edge.
// Optional files in the same folder:
//   <id>_LOD1, <id>_LOD2 ... : lighter meshes for distant fish (see CreatureLod). They are
//     placed with the main model's scale and offset and use its materials, so they line up.
//   motion_spec.json : engine-neutral swim numbers; cruise.tail_beat_hz and
//     cruise.tail_amplitude_pp_bl set the shader's swim wave for this species.
// Returns null when the model is missing or unreadable, so callers keep the procedural fish.
public static class CreatureArt {
    public const float SnoutZ = 1f, Length = 2.43f, JawAngle = .6f;
    // LagoonTextured's swim wave when a species has no motion_spec (same as Lagoon.shader).
    public const float DefaultSwimRate = 6f, DefaultSwimScale = 1f;

    public sealed class Model {
        public Mesh mesh;
        public Material[] materials;
        // mesh followed by its lighter versions; null when the model has no LOD files
        public Mesh[] lods;
        public float swimRate = DefaultSwimRate, swimScale = DefaultSwimScale;
    }

    sealed class Parts {
        public readonly List<Vector3> vertices = new List<Vector3>();
        public readonly List<Vector3> normals = new List<Vector3>();
        public readonly List<Vector4> tangents = new List<Vector4>();
        public readonly List<Vector2> uvs = new List<Vector2>();
        public readonly List<bool> jaw = new List<bool>();
        public readonly List<List<int>> submeshes = new List<List<int>>();
        public readonly List<Material> sources = new List<Material>();
        public bool hasTangents = true;
    }

    static readonly int MainTex = Shader.PropertyToID("_MainTex");
    static readonly int BumpMap = Shader.PropertyToID("_BumpMap");
    static readonly int Color = Shader.PropertyToID("_Color");
    static readonly int Gloss = Shader.PropertyToID("_Gloss");
    static readonly int JawHinge = Shader.PropertyToID("_JawHinge");
    static readonly int JawAngleId = Shader.PropertyToID("_JawAngle");
    static readonly int SwimRate = Shader.PropertyToID("_SwimRate");
    static readonly int SwimScale = Shader.PropertyToID("_SwimScale");

    public static Model Load(string id, Shader shader) {
        if (!shader || !shader.isSupported) return null;
        Parts main = Gather(id, id);
        if (main == null || main.vertices.Count == 0) return null;

        // Normalise: snout at +Z, centred on X and Y, total length 2.43.
        var bounds = new Bounds(main.vertices[0], Vector3.zero);
        foreach (var v in main.vertices) bounds.Encapsulate(v);
        float scale = Length / Mathf.Max(bounds.size.z, .0001f);
        Vector3 offset = new Vector3(-bounds.center.x, -bounds.center.y, 0) * scale
            + new Vector3(0, 0, SnoutZ - bounds.max.z * scale);

        Mesh combined = Build(id, main, scale, offset, main.sources, out Vector2 hinge, out float maxSwing);
        var model = new Model { mesh = combined };
        ReadSwim(id, maxSwing, model);

        var result = new Material[main.sources.Count];
        for (int s = 0; s < main.sources.Count; s++) {
            Material source = main.sources[s];
            var material = new Material(shader) { name = source ? source.name : id };
            if (source) {
                if (source.HasProperty(MainTex) && source.GetTexture(MainTex)) material.SetTexture(MainTex, source.GetTexture(MainTex));
                if (source.HasProperty(BumpMap) && source.GetTexture(BumpMap)) material.SetTexture(BumpMap, source.GetTexture(BumpMap));
                if (source.HasProperty(Color)) material.SetColor(Color, source.GetColor(Color));
                if (source.HasProperty("_Glossiness")) material.SetFloat(Gloss, Mathf.Lerp(.25f, 1f, source.GetFloat("_Glossiness")));
            }
            material.SetVector(JawHinge, new Vector4(hinge.x, hinge.y, 0, 0));
            material.SetFloat(JawAngleId, JawAngle);
            material.SetFloat(SwimRate, model.swimRate);
            material.SetFloat(SwimScale, model.swimScale);
            result[s] = material;
        }
        model.materials = result;

        var lods = new List<Mesh> { combined };
        for (int level = 1; level < 8; level++) {
            Parts lod = Gather(id, id + "_LOD" + level);
            if (lod == null) break;
            if (lod.vertices.Count == 0) break;
            lods.Add(Build(id + "_LOD" + level, lod, scale, offset, main.sources, out _, out _));
        }
        if (lods.Count > 1) model.lods = lods.ToArray();
        return model;
    }

    // Reads every renderer of Resources/Creatures/<id>/<file> into one vertex list (model space).
    static Parts Gather(string id, string file) {
        var prefab = Resources.Load<GameObject>("Creatures/" + id + "/" + file);
        if (!prefab) return null;
        var parts = new Parts();
        Matrix4x4 root = prefab.transform.worldToLocalMatrix;
        foreach (var renderer in prefab.GetComponentsInChildren<Renderer>(true)) {
            Mesh mesh = renderer is SkinnedMeshRenderer skinned ? skinned.sharedMesh
                : renderer.GetComponent<MeshFilter>() ? renderer.GetComponent<MeshFilter>().sharedMesh : null;
            if (!mesh) continue;
            if (!mesh.isReadable) {
                Debug.LogWarning($"CreatureArt: mesh '{mesh.name}' in {file} is not readable; using the built-in fish.");
                return null;
            }
            Matrix4x4 toRoot = root * renderer.transform.localToWorldMatrix;
            string name = renderer.name.ToLowerInvariant();
            bool isJaw = name.Contains("lower_lip") || name.Contains("jaw");
            int start = parts.vertices.Count;
            var meshVertices = mesh.vertices;
            var meshNormals = mesh.normals;
            var meshTangents = mesh.tangents;
            var meshUvs = mesh.uv;
            parts.hasTangents &= meshTangents.Length == meshVertices.Length;
            for (int i = 0; i < meshVertices.Length; i++) {
                parts.vertices.Add(toRoot.MultiplyPoint3x4(meshVertices[i]));
                parts.normals.Add(i < meshNormals.Length ? toRoot.MultiplyVector(meshNormals[i]).normalized : Vector3.up);
                if (i < meshTangents.Length) {
                    Vector3 t = toRoot.MultiplyVector(meshTangents[i]).normalized;
                    parts.tangents.Add(new Vector4(t.x, t.y, t.z, meshTangents[i].w));
                } else parts.tangents.Add(new Vector4(1, 0, 0, 1));
                parts.uvs.Add(i < meshUvs.Length ? meshUvs[i] : Vector2.zero);
                parts.jaw.Add(isJaw);
            }
            bool mirrored = toRoot.determinant < 0;
            var materials = renderer.sharedMaterials;
            for (int s = 0; s < mesh.subMeshCount; s++) {
                Material source = s < materials.Length ? materials[s] : null;
                int slot = parts.sources.IndexOf(source);
                if (slot < 0) { slot = parts.sources.Count; parts.sources.Add(source); parts.submeshes.Add(new List<int>()); }
                var triangles = mesh.GetTriangles(s);
                for (int t = 0; t < triangles.Length; t += 3) {
                    parts.submeshes[slot].Add(start + triangles[t]);
                    parts.submeshes[slot].Add(start + (mirrored ? triangles[t + 2] : triangles[t + 1]));
                    parts.submeshes[slot].Add(start + (mirrored ? triangles[t + 1] : triangles[t + 2]));
                }
            }
        }
        return parts;
    }

    // One mesh in the fish contract. Submeshes follow `order` (matched by material name), so a
    // LOD can be drawn with the main model's materials.
    static Mesh Build(string name, Parts parts, float scale, Vector3 offset, List<Material> order,
                      out Vector2 hinge, out float maxSwing) {
        var vertices = new List<Vector3>(parts.vertices.Count);
        var animation = new List<Vector2>(parts.vertices.Count);
        hinge = new Vector2(float.MinValue, float.MaxValue);
        maxSwing = 0;
        for (int i = 0; i < parts.vertices.Count; i++) {
            Vector3 p = parts.vertices[i] * scale + offset;
            vertices.Add(p);
            float swing = .22f * Mathf.Pow(Mathf.Clamp((1 - p.z) * .5f, 0, 1.3f), 3);
            maxSwing = Mathf.Max(maxSwing, swing);
            animation.Add(new Vector2(swing, parts.jaw[i] ? 1 : 0));
            if (parts.jaw[i]) hinge = new Vector2(Mathf.Max(hinge.x, p.y), Mathf.Min(hinge.y, p.z));
        }
        if (hinge.x == float.MinValue) hinge = new Vector2(-.022f, .69f);

        var mesh = new Mesh { name = name };
        if (vertices.Count > 65535) mesh.indexFormat = UnityEngine.Rendering.IndexFormat.UInt32;
        mesh.SetVertices(vertices);
        mesh.SetNormals(parts.normals);
        mesh.SetUVs(0, parts.uvs);
        mesh.SetUVs(1, animation);
        mesh.subMeshCount = order.Count;
        for (int s = 0; s < order.Count; s++) {
            int own = order == parts.sources ? s : parts.sources.FindIndex(m => SameMaterial(m, order[s]));
            mesh.SetTriangles(own >= 0 ? parts.submeshes[own] : new List<int>(), s);
        }
        if (parts.hasTangents) mesh.SetTangents(parts.tangents); else mesh.RecalculateTangents();
        mesh.RecalculateBounds();
        return mesh;
    }

    static bool SameMaterial(Material a, Material b) =>
        a == b || (a && b && a.name == b.name);

    // Pulls the cruise tail beat out of motion_spec.json. The shader's wave is
    // _SwimScale * swing * sin(t * _SwimRate + ...), so the rate is 2*pi*Hz and the scale maps the
    // spec's peak-to-peak tail swing (fraction of body length) onto this mesh's swing weights.
    static void ReadSwim(string id, float maxSwing, Model model) {
        var spec = Resources.Load<TextAsset>("Creatures/" + id + "/motion_spec");
        if (!spec || maxSwing <= 0) return;
        if (!TryReadCruise(spec.text, out float hz, out float peakToPeak)) {
            Debug.LogWarning($"CreatureArt: {id}/motion_spec has no cruise tail_beat_hz / tail_amplitude_pp_bl; using the default swim.");
            return;
        }
        model.swimRate = Mathf.Clamp(2 * Mathf.PI * hz, .5f, 20f);
        model.swimScale = Mathf.Clamp(peakToPeak / (2 * maxSwing / Length), .1f, 3f);
    }

    internal static bool TryReadCruise(string json, out float hz, out float peakToPeak) {
        hz = peakToPeak = 0;
        Match cruise = Regex.Match(json ?? "", "\"cruise\"\\s*:\\s*\\{([^{}]*)\\}");
        if (!cruise.Success) return false;
        return TryNumber(cruise.Groups[1].Value, "tail_beat_hz", out hz) && hz > 0
            && TryNumber(cruise.Groups[1].Value, "tail_amplitude_pp_bl", out peakToPeak) && peakToPeak > 0;
    }

    static bool TryNumber(string block, string key, out float value) {
        value = 0;
        Match m = Regex.Match(block, "\"" + key + "\"\\s*:\\s*(-?[0-9]+(?:\\.[0-9]+)?(?:[eE][-+]?[0-9]+)?)");
        return m.Success && float.TryParse(m.Groups[1].Value, NumberStyles.Float, CultureInfo.InvariantCulture, out value);
    }
}
