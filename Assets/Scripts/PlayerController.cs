using UnityEngine;

internal sealed class PlayerController
{
    readonly Transform fish;
    readonly MeshFilter mesh;
    SpeciesDefinition profile;
    float yaw;
    float pitch;

    internal float Pace { get; private set; }
    internal float SpeedMultiplier { get; set; } = 1;

    internal PlayerController(Transform fish)
    {
        this.fish = fish;
        mesh = fish.GetComponent<MeshFilter>();
    }

    internal void Reset(Vector3 spawn, SpeciesDefinition species, Mesh model, float nutrition = 0, float sizeMultiplier = 1)
    {
        profile = species;
        float scale = species.SizeAtNutrition(nutrition) * sizeMultiplier;
        fish.localScale = Vector3.one * scale;
        fish.SetPositionAndRotation(LagoonWorld.FindOpenWater(spawn, scale), Quaternion.identity);
        mesh.sharedMesh = model;
        fish.name = "Player • " + species.displayName;
        yaw = pitch = Pace = 0;
        SpeedMultiplier = 1;
    }

    internal void FaceOnSpawn(Vector3 target)
    {
        yaw = Vector3.SignedAngle(Vector3.forward, target - fish.position, Vector3.up);
        TryTurn(Quaternion.Euler(0, yaw, 0));
    }

    internal void Look(float horizontal, float vertical, float dt)
    {
        yaw += horizontal * 2.15f;
        pitch = Mathf.Clamp(pitch - vertical * 1.9f, -65, 65);
        TryTurn(Quaternion.RotateTowards(fish.rotation, Quaternion.Euler(pitch, yaw, 0), profile.turnSpeed * dt));
    }

    void TryTurn(Quaternion facing)
    {
        if (LagoonWorld.CanFit(fish.position, facing * Vector3.forward, fish.localScale.x))
            fish.rotation = facing;
    }

    internal void Accelerate(float input, bool sprint, float dt)
    {
        Pace = Mathf.MoveTowards(Pace, input * (sprint ? profile.sprintSpeed : profile.swimSpeed) * SpeedMultiplier, dt * 8);
    }

    internal void Swim(float lunge, float dt)
    {
        Vector3 desired = fish.position + fish.forward * (Pace + lunge) * dt;
        fish.position = LagoonWorld.Swim(fish.position, desired, fish.forward, fish.localScale.x);
    }

    internal void Grow(float scale)
    {
        if (scale > fish.localScale.x && LagoonWorld.CanFit(fish.position, fish.forward, scale))
            fish.localScale = Vector3.one * scale;
    }

    internal void Preview(Vector3 position, Mesh model, float scale, float time)
    {
        mesh.sharedMesh = model;
        fish.localScale = Vector3.one * scale;
        fish.SetPositionAndRotation(position, Quaternion.Euler(-5, 112 + 9 * Mathf.Sin(time * .51f), -4));
    }
}
