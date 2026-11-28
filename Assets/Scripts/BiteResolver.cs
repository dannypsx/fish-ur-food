using System;
using UnityEngine;

internal sealed class BiteResolver
{
    internal const float Windup = .14f;
    const float ContactEnd = .25f;
    const float Finish = .49f;
    const float RecoveryDuration = .32f;
    const float StaminaCost = 10f;

    bool resolved;
    Vector3 lastMouth;
    internal float Elapsed { get; private set; } = -1;
    internal float Recovery { get; private set; }
    internal float Opening { get; private set; }
    internal bool Active => Elapsed >= 0;
    internal float Lunge => Active ? Mathf.Clamp01(1 - Mathf.Abs(Elapsed - .17f) / .10f) * 2.4f : 0;

    internal void Reset()
    {
        Elapsed = -1;
        Recovery = Opening = 0;
        resolved = false;
    }

    internal void Recover(float dt) => Recovery = Mathf.Max(0, Recovery - dt);

    internal void TryStart(ref float stamina, Vector3 mouth)
    {
        if (Active || Recovery > 0 || stamina < StaminaCost) return;
        stamina -= StaminaCost;
        Elapsed = 0;
        resolved = false;
        lastMouth = mouth;
    }

    // Return true only on the frame that confirms a miss.
    internal bool Advance(float dt, Vector3 mouth, Func<Vector3, Vector3, bool> tryContact)
    {
        if (!Active || dt <= 0) return false;
        float previousTime = Elapsed;
        Elapsed += dt;
        if (!resolved && Elapsed >= Windup && previousTime <= ContactEnd)
        {
            float from = Mathf.Clamp01((Windup - previousTime) / dt);
            float to = Mathf.Clamp01((ContactEnd - previousTime) / dt);
            resolved = tryContact(Vector3.Lerp(lastMouth, mouth, from), Vector3.Lerp(lastMouth, mouth, to));
        }

        bool missed = !resolved && Elapsed >= ContactEnd;
        if (missed) resolved = true;

        lastMouth = mouth;
        Opening = Elapsed < Windup ? Mathf.SmoothStep(0, 1, Elapsed / Windup)
            : 1 - Mathf.SmoothStep(0, 1, (Elapsed - Windup) / .095f);
        if (Elapsed >= Finish)
        {
            Elapsed = -1;
            Recovery = RecoveryDuration;
        }
        return missed;
    }

    internal static Vector3 Mouth(Transform fish){
        return fish.TransformPoint(0,-.045f,.91f);
    }
    internal static bool TryGetBiteContact(Transform attacker,Vector3 previous,Vector3 current,Transform fish,
        float bodyWidth,out float distanceSquared,out Vector3 contact){
        Vector3 axis=fish.forward;
        float scale=fish.localScale.x;
        Vector3 center=fish.position;
        float reach=.28f*attacker.localScale.x+bodyWidth*scale;
        distanceSquared=reach*reach;
        contact=Vector3.zero;
        bool found=false;
        for(int sample=0;sample<3;sample++){
            Vector3 mouth=Vector3.Lerp(previous,current,sample*.5f);
            float along=Mathf.Clamp(Vector3.Dot(mouth-center,axis),-.64f*scale,.58f*scale);
            Vector3 body=center+axis*along;
            float distance=(body-mouth).sqrMagnitude;
            if(!(distance<distanceSquared)||Vector3.Dot(body-attacker.position,attacker.forward)<.51f*attacker.localScale.x
                ||LagoonWorld.BlocksSight(attacker.position,mouth)||LagoonWorld.BlocksSight(mouth,body))continue;
            distanceSquared=distance;
            contact=(mouth+body)*.5f;
            found=true;
        }
        return found;
    }
    internal static float BodyWidth(int speciesIndex){
        switch(speciesIndex){
            case 1:return .36f;
            case 2:return .41f;
            case 3:return .30f;
            default:return .26f;
        }
    }
}
