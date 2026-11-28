using System;
using UnityEngine;

[CreateAssetMenu(menuName = "Fish Ur Food/Species")]
public sealed class SpeciesDefinition : ScriptableObject
{
    [Flags]
    public enum Food { None = 0, Flesh = 1, Plankton = 2 }

    public enum Behaviour { Schooling, Forager, Sentinel, Hunter }

    [Serializable]
    public struct GrowthStage
    {
        public float nutrition;
        public float scale;
        public int biteDamage;
    }

    public string id;
    public string displayName;
    public Behaviour behaviour;
    [Range(0, 3)] public int prototypeMesh;
    public Food diet;
    [Header("Mouth and body")]
    [Min(.01f)] public float bodyWidth = .26f;
    public Vector3 mouthOffset = new Vector3(0, -.045f, .91f);
    [Min(0)] public float biteReach = .28f;
    [Tooltip("Largest prey scale relative to the consumer when swallowing whole.")]
    [Min(0)] public float maxWholePreyScale = .5f;
    [Min(0)] public float wholePreyNutrition = .30f;

    [Header("Population")]
    [Min(.01f)] public float spawnScale = 1;
    [Min(1)] public int spawnHealth = 24;
    [Min(0)] public int carcassPortions = 3;
    [Tooltip("Minimum consumer stage. Zero disables swallowing this species whole.")]
    [Min(0)] public int minimumSwallowStage;
    [Tooltip("Requires prey to be defeated before swallowing it whole.")]
    public bool swallowAfterDeath;
    [Min(0)] public float npcSwimSpeed = .82f;
    [Min(0)] public float npcChaseSpeed = 3.2f;
    [Min(0)] public float npcScavengeSpeed = 2.45f;
    [Min(0)] public float npcFleeSpeed = 2.7f;
    [Min(0)] public float npcTurnSpeed = 100;
    [Min(0)] public float damageToPlayer;
    [Min(0)] public int damageToFish;

    [Header("Digestion")]
    [Min(0)] public float digestionPerSecond = .04f;

    [Header("Player")]
    [Min(1)] public float playerHealth = 100;
    [Min(0)] public float previewScale = 1;
    [Min(0)] public float swimSpeed = 3.7f;
    [Min(0)] public float sprintSpeed = 7;
    [Min(0)] public float turnSpeed = 190;
    public GrowthStage[] growthStages;

    internal bool Eats(Food food) => (diet & food) != 0;

    internal float NutritionForStage(int stage) =>
        growthStages[Mathf.Clamp(stage - 1, 0, growthStages.Length - 1)].nutrition;

    internal static SpeciesDefinition LoadNursery(string name)
    {
        var profile = Resources.Load<SpeciesDefinition>("NurseryRules/" + name);
        if (!profile)
            throw new InvalidOperationException($"Missing Nursery species profile '{name}'.");
        return profile;
    }

    public float SizeAtNutrition(float nutrition)
    {
        if (growthStages == null || growthStages.Length == 0) return spawnScale;
        for (int i = 1; i < growthStages.Length; i++)
        {
            GrowthStage upper = growthStages[i];
            if (nutrition > upper.nutrition) continue;
            GrowthStage lower = growthStages[i - 1];
            return Mathf.Lerp(lower.scale, upper.scale,
                Mathf.InverseLerp(lower.nutrition, upper.nutrition, nutrition));
        }
        return growthStages[growthStages.Length - 1].scale;
    }

    public int BiteDamageAtStage(int stage) =>
        growthStages[Mathf.Clamp(stage - 1, 0, growthStages.Length - 1)].biteDamage;
}
