using UnityEngine;
using Unity.Profiling;

internal sealed class FishAI
{
    static readonly ProfilerMarker SwimMarker = new ProfilerMarker("FishUrFood.FishAI.Swim");
    const float AttackWindup = .24f;

    internal readonly Transform model;
    internal readonly MeshRenderer renderer;
    internal readonly SpeciesDefinition profile;
    internal readonly Vector3 home;
    internal readonly int spawnOrder;
    internal FishAI opponent;
    internal int hp, portions, gridCell;
    internal float timer, fear, phase, windup, carcassLife, gut;
    internal bool aimingAtPlayer;
    internal Vector3 recoil;

    bool retired;
    internal bool Dead => retired || hp <= 0;

    internal FishAI(Transform model, SpeciesDefinition profile, int spawnOrder, float phase)
    {
        this.model = model;
        this.profile = profile;
        this.spawnOrder = spawnOrder;
        this.phase = phase;
        renderer = model.GetComponent<MeshRenderer>();
        home = model.position;
        hp = profile.spawnHealth;
        portions = profile.carcassPortions;
    }

    internal Vector3 AdvanceRecoil(float dt, float decay)
    {
        Vector3 offset = recoil * dt;
        recoil *= decay;
        return offset;
    }

    internal void AdvanceVitals(float dt)
    {
        timer -= dt;
        fear -= dt;
        gut = Mathf.Max(0, gut - dt * profile.digestionPerSecond);
    }

    internal void Sink(float dt, Vector3 recoilOffset, ReefClearance clearance)
    {
        carcassLife -= dt;
        if (carcassLife <= 0)
        {
            portions = 0;
            return;
        }

        Vector3 position = model.position;
        Vector3 desired = position + recoilOffset + Vector3.down * (.25f * dt);
        float scale = model.localScale.x;
        model.position = LagoonWorld.Swim(position, desired, model.forward, scale, clearance);
        Quaternion rest = Quaternion.Slerp(model.rotation, Quaternion.Euler(0, model.eulerAngles.y, 83), dt * 3);
        TryTurn(model.position, rest, scale, clearance);
    }

    internal void Swim(Vector3 direction, float speed, float dt, Vector3 recoilOffset, ReefClearance clearance)
    {
        using var measurement = SwimMarker.Auto();
        Vector3 position = model.position;
        float scale = model.localScale.x;
        if (direction.sqrMagnitude > .001f)
        {
            Quaternion turn = Quaternion.RotateTowards(model.rotation, Quaternion.LookRotation(direction), dt * profile.npcTurnSpeed);
            TryTurn(position, turn, scale, clearance);
        }

        Vector3 forward = model.forward;
        Vector3 moved = LagoonWorld.Swim(position, position + recoilOffset + forward * (speed * dt), forward, scale, clearance);
        if ((moved - position).sqrMagnitude < .09f * speed * speed * dt * dt)
        {
            Vector3 flank = (model.right * (Mathf.Sin(phase) > 0 ? 1 : -1) + Vector3.up * .55f).normalized;
            moved = LagoonWorld.Swim(position, position + flank * (speed * .8f * dt), forward, scale, clearance);
        }
        model.position = moved;
    }

    void TryTurn(Vector3 position, Quaternion facing, float scale, ReefClearance clearance)
    {
        if (clearance.IsClear(position, position, scale) || LagoonWorld.CanFit(position, facing * Vector3.forward, scale))
            model.rotation = facing;
    }

    internal bool ApplyDamage(int damage)
    {
        hp -= damage;
        fear = 5;
        if (!Dead) return false;
        CancelAttack();
        carcassLife = 85;
        return true;
    }

    internal void Retire()
    {
        retired = true;
        portions = 0;
        CancelAttack();
    }

    internal void CancelAttack()
    {
        windup = 0;
        opponent = null;
    }

    internal void TryStartAttack(Transform player, bool attacksPlayer, FishAI targetFish)
    {
        if (timer > 0 || (!attacksPlayer && targetFish == null)) return;
        Transform target = attacksPlayer ? player : targetFish.model;
        Vector3 delta = target.position - model.position;
        float biteRange = 1.12f * model.localScale.x + .65f * target.localScale.x;
        if (delta.sqrMagnitude > biteRange * biteRange || Vector3.Dot(model.forward, delta.normalized) < .56f) return;
        aimingAtPlayer = attacksPlayer;
        opponent = targetFish;
        windup = AttackWindup;
        timer = 1.25f;
    }

    internal float AdvanceAttack(float dt)
    {
        windup -= dt;
        return windup > 0 ? Mathf.SmoothStep(0, 1, 1 - windup / AttackWindup) : 0;
    }
}
