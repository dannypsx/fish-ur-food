using System.Collections.Generic;
using UnityEngine;

internal sealed class RampageRound
{
    internal enum Result { Playing, Won, Timeout }

    readonly RampageRules rules;
    readonly Queue<double> meals = new Queue<double>();
    double elapsed;
    float frenzyRemaining, protectionRemaining;
    internal float Remaining => Mathf.Max(0, rules.roundSeconds - (float)elapsed);
    internal float RespawnRemaining { get; private set; }
    internal float Nutrition { get; private set; }
    internal int HighestStage { get; private set; } = 1;
    internal int Deaths { get; private set; }
    internal Result Outcome { get; private set; }
    internal bool Respawning => RespawnRemaining > 0;
    internal bool Protected => Respawning || protectionRemaining > 0;
    internal bool Frenzied => frenzyRemaining > 0;
    internal float FrenzyRemaining => frenzyRemaining;
    internal int Stage => Nutrition >= rules.stageFour ? 4
        : Nutrition >= rules.stageThree ? 3 : Nutrition >= rules.stageTwo ? 2 : 1;
    internal int Score => (HighestStage - 1) * rules.pointsPerGrowth
        + (Outcome == Result.Won ? rules.winBonus : 0);
    internal float SizeProgress => Mathf.Clamp01(Nutrition / rules.stageFour);
    internal float StageProgress => Stage == 4 ? 1
        : Mathf.InverseLerp(rules.NutritionAtStage(Stage), rules.NutritionAtStage(Stage + 1), Nutrition);
    internal float SpeedMultiplier => Frenzied ? rules.frenzySpeed : 1;
    internal float DamageMultiplier => Frenzied ? rules.frenzyDamage : 1;
    internal float DigestionRate { get; }

    internal RampageRound(RampageRules rules, bool clownfish)
    {
        this.rules = rules;
        DigestionRate = clownfish ? rules.clownfishDigestion : rules.grouperDigestion;
    }

    // Returns true once, when the existing round should put the fish back in the water.
    internal bool Advance(float seconds)
    {
        if (Outcome != Result.Playing || seconds <= 0) return false;
        elapsed = System.Math.Min(rules.roundSeconds, elapsed + seconds);
        if (Remaining <= 0)
        {
            Outcome = Result.Timeout;
            return false;
        }

        frenzyRemaining = Mathf.Max(0, frenzyRemaining - seconds);
        protectionRemaining = Mathf.Max(0, protectionRemaining - seconds);
        if (!Respawning) return false;
        RespawnRemaining = Mathf.Max(0, RespawnRemaining - seconds);
        if (Respawning) return false;
        protectionRemaining = rules.spawnProtectionSeconds;
        return true;
    }

    internal void Digest(float amount)
    {
        if (Outcome != Result.Playing || Respawning || amount <= 0) return;
        Nutrition = Mathf.Min(rules.stageFour, Nutrition + amount);
        HighestStage = Mathf.Max(HighestStage, Stage);
        if (Stage == 4) Outcome = Result.Won;
    }

    internal void RegisterMeal()
    {
        if (Outcome != Result.Playing || Respawning || Frenzied) return;
        while (meals.Count > 0 && elapsed - meals.Peek() > rules.frenzyWindow) meals.Dequeue();
        meals.Enqueue(elapsed);
        if (meals.Count < rules.frenzyMeals) return;
        meals.Clear();
        frenzyRemaining = rules.frenzySeconds;
    }

    internal bool Die()
    {
        if (Outcome != Result.Playing || Protected) return false;
        Deaths++;
        Nutrition *= 1 - rules.nutritionLostOnDeath;
        RespawnRemaining = rules.respawnSeconds;
        frenzyRemaining = 0;
        meals.Clear();
        return true;
    }
}
