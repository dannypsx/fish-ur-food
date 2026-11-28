using UnityEngine;

[RequireComponent(typeof(Camera))]
public sealed class ReefBloom : MonoBehaviour {
    Material material;

    void OnRenderImage(RenderTexture source, RenderTexture destination) {
        if (!material) {
            Shader shader=Resources.Load<Shader>("ReefBloom");
            if (shader && shader.isSupported) material=new Material(shader);
        }
        if (!material) {
            Graphics.Blit(source,destination);
            return;
        }

        int width=Mathf.Max(1,source.width/4),height=Mathf.Max(1,source.height/4);
        var descriptor=source.descriptor;
        descriptor.width=width;
        descriptor.height=height;
        descriptor.depthBufferBits=0;
        descriptor.msaaSamples=1;
        RenderTexture highlights=RenderTexture.GetTemporary(descriptor);
        RenderTexture softened=RenderTexture.GetTemporary(descriptor);
        try {
            highlights.filterMode=FilterMode.Bilinear;
            softened.filterMode=FilterMode.Bilinear;
            Graphics.Blit(source,highlights,material,0);
            material.SetVector("_BlurAxis",new Vector4(1,0,0,0));
            Graphics.Blit(highlights,softened,material,1);
            material.SetVector("_BlurAxis",new Vector4(0,1,0,0));
            Graphics.Blit(softened,highlights,material,1);
            material.SetTexture("_ReefBloomTex",highlights);
            Graphics.Blit(source,destination,material,2);
        } finally {
            RenderTexture.ReleaseTemporary(softened);
            RenderTexture.ReleaseTemporary(highlights);
        }
    }

    void OnDestroy() {
        if (material) Destroy(material);
    }
}
