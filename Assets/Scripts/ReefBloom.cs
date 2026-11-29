using UnityEngine;

[RequireComponent(typeof(Camera))]
public sealed class ReefBloom : MonoBehaviour {
    Material material;
    Camera view;

    void Awake() => view = GetComponent<Camera>();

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
            float vertical = Mathf.Tan(view.fieldOfView * Mathf.Deg2Rad * .5f);
            material.SetVector("_ReefViewRight", transform.right * (vertical * view.aspect));
            material.SetVector("_ReefViewUp", transform.up * vertical);
            material.SetVector("_ReefViewForward", transform.forward);
            material.SetVector("_ReefViewPosition", transform.position);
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
