using System.Collections.Generic;
using UnityEngine;

// Loads a hand-made creature model from Resources/Creatures/<id>/<id> (FBX) and converts it
// to the fish contract that Dive already uses for ReefMesh.Fish():
//   one Mesh, head +Z, up +Y, snout at z = +1, total length 2.43 at scale 1,
//   UV0 = texture coordinates, UV1 = (body swing weight, lower-jaw weight).
// Every renderer in the model becomes part of the combined mesh. Objects whose name contains
// "Lower_Lip" or "Jaw" get jaw weight 1 and rotate open around their back-top edge.
// Returns null when the model is missing or unreadable, so callers keep the procedural fish.
public static class CreatureArt {
    public const float SnoutZ = 1f, Length = 2.43f, JawAngle = .6f;

    public sealed class Model {
        public Mesh mesh;
        public Material[] materials;
    }

    static readonly int MainTex = Shader.PropertyToID("_MainTex");
    static readonly int BumpMap = Shader.PropertyToID("_BumpMap");
    static readonly int Color = Shader.PropertyToID("_Color");
    static readonly int Gloss = Shader.PropertyToID("_Gloss");
    static readonly int JawHinge = Shader.PropertyToID("_JawHinge");
    static readonly int JawAngleId = Shader.PropertyToID("_JawAngle");

    public static Model Load(string id, Shader shader) {
        var prefab = Resources.Load<GameObject>("Creatures/" + id + "/" + id);
        if (!prefab || !shader || !shader.isSupported) return null;

        var vertices = new List<Vector3>();
        var normals = new List<Vector3>();
        var tangents = new List<Vector4>();
        var uvs = new List<Vector2>();
        var jaw = new List<bool>();
        var submeshes = new List<List<int>>();
        var sources = new List<Material>();
        bool hasTangents = true;
        Matrix4x4 root = prefab.transform.worldToLocalMatrix;

        foreach (var renderer in prefab.GetComponentsInChildren<Renderer>(true)) {
            Mesh mesh = renderer is SkinnedMeshRenderer skinned ? skinned.sharedMesh
                : renderer.GetComponent<MeshFilter>() ? renderer.GetComponent<MeshFilter>().sharedMesh : null;
            if (!mesh) continue;
            if (!mesh.isReadable) {
                Debug.LogWarning($"CreatureArt: mesh '{mesh.name}' in {id} is not readable; using the built-in fish.");
                return null;
            }
            Matrix4x4 toRoot = root * renderer.transform.localToWorldMatrix;
            string name = renderer.name.ToLowerInvariant();
            bool isJaw = name.Contains("lower_lip") || name.Contains("jaw");
            int start = vertices.Count;
            var meshVertices = mesh.vertices;
            var meshNormals = mesh.normals;
            var meshTangents = mesh.tangents;
            var meshUvs = mesh.uv;
            hasTangents &= meshTangents.Length == meshVertices.Length;
            for (int i = 0; i < meshVertices.Length; i++) {
                vertices.Add(toRoot.MultiplyPoint3x4(meshVertices[i]));
                normals.Add(i < meshNormals.Length ? toRoot.MultiplyVector(meshNormals[i]).normalized : Vector3.up);
                if (i < meshTangents.Length) {
                    Vector3 t = toRoot.MultiplyVector(meshTangents[i]).normalized;
                    tangents.Add(new Vector4(t.x, t.y, t.z, meshTangents[i].w));
                } else tangents.Add(new Vector4(1, 0, 0, 1));
                uvs.Add(i < meshUvs.Length ? meshUvs[i] : Vector2.zero);
                jaw.Add(isJaw);
            }
            bool mirrored = toRoot.determinant < 0;
            var materials = renderer.sharedMaterials;
            for (int s = 0; s < mesh.subMeshCount; s++) {
                Material source = s < materials.Length ? materials[s] : null;
                int slot = sources.IndexOf(source);
                if (slot < 0) { slot = sources.Count; sources.Add(source); submeshes.Add(new List<int>()); }
                var triangles = mesh.GetTriangles(s);
                for (int t = 0; t < triangles.Length; t += 3) {
                    submeshes[slot].Add(start + triangles[t]);
                    submeshes[slot].Add(start + (mirrored ? triangles[t + 2] : triangles[t + 1]));
                    submeshes[slot].Add(start + (mirrored ? triangles[t + 1] : triangles[t + 2]));
                }
            }
        }
        if (vertices.Count == 0) return null;

        // Normalise: snout at +Z, centred on X and Y, total length 2.43.
        var bounds = new Bounds(vertices[0], Vector3.zero);
        foreach (var v in vertices) bounds.Encapsulate(v);
        float scale = Length / Mathf.Max(bounds.size.z, .0001f);
        Vector3 offset = new Vector3(-bounds.center.x, -bounds.center.y, 0) * scale
            + new Vector3(0, 0, SnoutZ - bounds.max.z * scale);
        var animation = new List<Vector2>(vertices.Count);
        Vector2 hinge = new Vector2(float.MinValue, float.MaxValue);
        for (int i = 0; i < vertices.Count; i++) {
            Vector3 p = vertices[i] * scale + offset;
            vertices[i] = p;
            float swing = .22f * Mathf.Pow(Mathf.Clamp((1 - p.z) * .5f, 0, 1.3f), 3);
            animation.Add(new Vector2(swing, jaw[i] ? 1 : 0));
            if (jaw[i]) hinge = new Vector2(Mathf.Max(hinge.x, p.y), Mathf.Min(hinge.y, p.z));
        }
        if (hinge.x == float.MinValue) hinge = new Vector2(-.022f, .69f);

        var combined = new Mesh { name = id };
        if (vertices.Count > 65535) combined.indexFormat = UnityEngine.Rendering.IndexFormat.UInt32;
        combined.SetVertices(vertices);
        combined.SetNormals(normals);
        combined.SetUVs(0, uvs);
        combined.SetUVs(1, animation);
        combined.subMeshCount = submeshes.Count;
        for (int s = 0; s < submeshes.Count; s++) combined.SetTriangles(submeshes[s], s);
        if (hasTangents) combined.SetTangents(tangents); else combined.RecalculateTangents();
        combined.RecalculateBounds();

        var result = new Material[sources.Count];
        for (int s = 0; s < sources.Count; s++) {
            var material = new Material(shader) { name = sources[s] ? sources[s].name : id };
            Material source = sources[s];
            if (source) {
                if (source.HasProperty(MainTex) && source.GetTexture(MainTex)) material.SetTexture(MainTex, source.GetTexture(MainTex));
                if (source.HasProperty(BumpMap) && source.GetTexture(BumpMap)) material.SetTexture(BumpMap, source.GetTexture(BumpMap));
                if (source.HasProperty(Color)) material.SetColor(Color, source.GetColor(Color));
                if (source.HasProperty("_Glossiness")) material.SetFloat(Gloss, Mathf.Lerp(.25f, 1f, source.GetFloat("_Glossiness")));
            }
            material.SetVector(JawHinge, new Vector4(hinge.x, hinge.y, 0, 0));
            material.SetFloat(JawAngleId, JawAngle);
            result[s] = material;
        }
        return new Model { mesh = combined, materials = result };
    }
}
