using UnityEngine;

[CreateAssetMenu(menuName = "FISH UR FOOD/Rampage Rules")]
public sealed class RampageRules : ScriptableObject
{
    [Min(1)] public float roundSeconds = 600;
    [Min(.01f)] public float stageTwo = .5f;
    [Min(.02f)] public float stageThree = 1.5f;
    [Min(.03f)] public float stageFour = 3.5f;
    [Min(.01f)] public float clownfishDigestion = .27f;
    [Min(.01f)] public float grouperDigestion = .12f;
    [Min(1)] public int frenzyMeals = 3;
    [Min(.01f)] public float frenzyWindow = 15;
    [Min(.01f)] public float frenzySeconds = 8;
    [Min(1)] public float frenzySpeed = 1.20f;
    [Min(1)] public float frenzyDamage = 1.25f;
    [Min(.01f)] public float respawnSeconds = 3;
    [Range(0, 1)] public float nutritionLostOnDeath = .25f;
    [Min(0)] public float spawnProtectionSeconds = 1.5f;
    [Min(0)] public int pointsPerGrowth = 25;
    [Min(0)] public int winBonus = 25;

    [Header("Free Swim")]
    [Min(.01f)] public float freeSwimGrowthStep = 2f;
    [Min(0)] public float freeSwimExtraScale = .65f;
    [Min(.1f)] public float preyRefillSeconds = 4f;
    [Min(1)] public int preyRefillFloor = 42;
    [Min(.1f)] public float retaliationSeconds = 5f;

    internal float NutritionAtStage(int stage)
    {
        switch (stage)
        {
            case 1: return 0;
            case 2: return stageTwo;
            case 3: return stageThree;
            default: return stageFour;
        }
    }

    void OnValidate()
    {
        stageThree = Mathf.Max(stageTwo + .01f, stageThree);
        stageFour = Mathf.Max(stageThree + .01f, stageFour);
    }
}
