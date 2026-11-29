using UnityEngine;

internal sealed class ChaseCamera
{
    const float DiveFieldOfView = 69;
    static readonly int ReefWaterColor = Shader.PropertyToID("_ReefWaterColor");
    static readonly Color ShallowWater = LagoonWorld.Tint("237DAD");
    static readonly Color NurseryWater = LagoonWorld.Tint("237D88");
    static readonly Color DeepWater = LagoonWorld.Tint("123354");

    internal Camera View { get; }

    internal ChaseCamera()
    {
        View = Camera.main;
        if (!View) View = new GameObject("Dive camera").AddComponent<Camera>();
        View.clearFlags = CameraClearFlags.SolidColor;
        View.nearClipPlane = .05f;
        View.farClipPlane = 100;
        View.fieldOfView = DiveFieldOfView;
        View.allowHDR = true;
        View.depthTextureMode |= DepthTextureMode.Depth;
        View.gameObject.AddComponent<ReefBloom>();
        if (!Object.FindObjectOfType<AudioListener>()) View.gameObject.AddComponent<AudioListener>();
    }

    internal void Reset(Transform fish, Vector3 mouth)
    {
        View.fieldOfView = DiveFieldOfView;
        View.transform.position = fish.position - fish.forward * 4 + Vector3.up;
        Follow(fish, mouth, 0, 1);
    }

    internal void Follow(Transform fish, Vector3 mouth, float bitePunch, float blend)
    {
        Vector3 forward = fish.forward;
        float scale = fish.localScale.x;
        Vector3 desired = fish.position - forward * (2.7f + scale * 1.15f + bitePunch * .22f)
            + Vector3.up * (.77f + scale * .40f) + fish.right * (.42f + scale * .50f);
        desired.y = Mathf.Clamp(desired.y, LagoonWorld.Bed(desired.x, desired.z) + .42f, .70f);
        Vector3 anchor = fish.position + Vector3.up * .26f;
        desired = LagoonWorld.ClearCamera(anchor, desired);

        Transform camera = View.transform;
        camera.position = LagoonWorld.ClearCamera(anchor, Vector3.Lerp(camera.position, desired, blend));
        Vector3 aim = mouth + forward * 2.15f + Vector3.up * .21f;
        if ((aim - camera.position).sqrMagnitude > .001f) camera.LookAt(aim);

        float sheltered = 1 - Mathf.SmoothStep(0, 1, Mathf.InverseLerp(-3, 19, camera.position.z));
        Color shallows = Color.Lerp(ShallowWater, NurseryWater, sheltered);
        SetWaterColor(Color.Lerp(shallows, DeepWater, Mathf.InverseLerp(-2, -13, camera.position.y)));
    }

    internal void ShowPreview(Vector3 fishPosition)
    {
        Vector3 offset = new Vector3(.72f, .58f, -4.18f);
        View.transform.position = fishPosition + offset;
        Vector3 screenRight = Vector3.Cross(Vector3.up, -offset).normalized;
        View.transform.LookAt(fishPosition - screenRight * 1.37f);
        View.fieldOfView = 52;
        SetWaterColor(NurseryWater);
    }

    void SetWaterColor(Color color)
    {
        Shader.SetGlobalColor(ReefWaterColor, color);
        View.backgroundColor = color;
    }
}
