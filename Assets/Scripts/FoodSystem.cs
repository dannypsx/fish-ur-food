using System;
using System.Collections.Generic;
using UnityEngine;
using Kind = SpeciesDefinition.Food;

internal sealed class FoodSystem : IDisposable
{
    internal sealed class Piece
    {
        internal readonly Transform Model;
        internal readonly Kind FoodKind;
        internal readonly object Source;
        internal float Life = 65;

        internal Piece(Transform model, Kind kind, object source)
        {
            Model = model;
            FoodKind = kind;
            Source = source;
        }
    }

    internal const float StomachCapacity = .61f;
    internal const float PortionAmount = .15f;
    readonly List<Piece> pieces = new List<Piece>();
    readonly Mesh fleshMesh;
    readonly Mesh planktonMesh;
    readonly ModelPool models;

    internal int Count => pieces.Count;
    internal int ModelCount => models.CountAll;

    internal FoodSystem(Mesh fleshMesh, Mesh planktonMesh, Material material)
    {
        this.fleshMesh = fleshMesh;
        this.planktonMesh = planktonMesh;
        models = new ModelPool(material, 96);
    }

    internal void Clear()
    {
        foreach (Piece piece in pieces) models.Release(piece.Model);
        pieces.Clear();
    }

    public void Dispose()
    {
        Clear();
        models.Dispose();
    }

    internal void Drop(Vector3 position, Kind kind, object source = null)
    {
        bool plankton = kind == Kind.Plankton;
        Transform model = models.Rent(plankton ? "Zooplankton patch" : "Edible flesh",
            plankton ? planktonMesh : fleshMesh, position);
        pieces.Add(new Piece(model, kind, source));
    }

    internal int Advance(float dt)
    {
        int plankton = 0;
        for (int i = pieces.Count - 1; i >= 0; i--)
        {
            Piece piece = pieces[i];
            piece.Life -= dt;
            if (piece.Life <= 0)
            {
                pieces.RemoveAt(i);
                models.Release(piece.Model);
                continue;
            }
            if (piece.FoodKind == Kind.Plankton)
            {
                plankton++;
                continue;
            }
            Vector3 position = piece.Model.position;
            position.y = Mathf.Max(LagoonWorld.Bed(position.x, position.z) + .13f, position.y - dt * .08f);
            piece.Model.position = position;
            piece.Model.Rotate(0, dt * 13, 0);
        }
        return plankton;
    }

    internal Piece FirstPlankton() => pieces.Find(piece => piece.FoodKind == Kind.Plankton);

    internal Piece FindGuidePlankton(Vector3 position, float range)
    {
        Piece closest = null;
        float best = range * range;
        foreach (Piece piece in pieces)
        {
            if (piece.FoodKind != Kind.Plankton) continue;
            Vector3 target = piece.Model.position;
            float distance = (target - position).sqrMagnitude;
            if (distance >= best || LagoonWorld.BlocksSight(position, target)) continue;
            best = distance;
            closest = piece;
        }
        return closest;
    }

    internal bool HasPieceFrom(object source) =>
        pieces.Exists(piece => ReferenceEquals(piece.Source, source));

    internal Piece FindNear(Transform fish, SpeciesDefinition profile)
    {
        Vector3 mouth = BiteResolver.Mouth(fish, profile);
        if (LagoonWorld.BlocksSight(fish.position, mouth)) return null;
        Piece closest = null;
        float best = 1.15f;
        foreach (Piece piece in pieces)
        {
            if (!profile.Eats(piece.FoodKind) || !CanReachPiece(fish, mouth, piece, best, out float distance)) continue;
            best = distance;
            closest = piece;
        }
        return closest;
    }

    static bool CanReachPiece(Transform fish, Vector3 mouth, Piece piece, float reach, out float distance)
    {
        Vector3 offset = piece.Model.position - mouth;
        distance = offset.magnitude;
        return distance < reach && (distance < .24f || Vector3.Dot(fish.forward, offset.normalized) > .15f)
            && !LagoonWorld.BlocksSight(mouth, piece.Model.position);
    }

    internal bool TryEat(Transform fish, SpeciesDefinition profile, Piece piece, ref float gut)
    {
        if (piece == null || !profile.Eats(piece.FoodKind) || !CanStore(gut, PortionAmount)) return false;
        int index = pieces.IndexOf(piece);
        if (index < 0) return false;

        Vector3 mouth = BiteResolver.Mouth(fish, profile);
        if (LagoonWorld.BlocksSight(fish.position, mouth) || !CanReachPiece(fish, mouth, piece, 1.15f, out _))
            return false;

        // Only the active piece is claimable, even if its model has already been reused.
        pieces.RemoveAt(index);
        gut += PortionAmount;
        models.Release(piece.Model);
        return true;
    }

    internal static bool CanSwallow(Transform consumer, SpeciesDefinition consumerProfile,
        Transform prey, SpeciesDefinition preyProfile, int stage, bool dead, int portions, out float distanceSquared)
    {
        distanceSquared = float.PositiveInfinity;
        if (!consumerProfile.Eats(Kind.Flesh) || preyProfile.minimumSwallowStage == 0
            || stage < preyProfile.minimumSwallowStage || dead != preyProfile.swallowAfterDeath
            || (dead && portions <= 0)
            || prey.localScale.x > consumer.localScale.x * consumerProfile.maxWholePreyScale)
            return false;

        Vector3 mouth = BiteResolver.Mouth(consumer, consumerProfile);
        return BiteResolver.TryGetBiteContact(consumer, consumerProfile, mouth, mouth, prey, preyProfile, out distanceSquared, out _);
    }

    internal bool TryTear(Transform carcass, object source, ref int portions, Vector3 position)
    {
        if (portions <= 0) return false;
        Drop(position, Kind.Flesh, source);
        RemovePortion(carcass, ref portions);
        return true;
    }

    internal static bool TryEatCarcassPortion(Transform carcass, ref int portions, ref float gut)
    {
        if (portions <= 0 || !TryStore(PortionAmount, ref gut)) return false;
        RemovePortion(carcass, ref portions);
        return true;
    }

    static void RemovePortion(Transform carcass, ref int portions)
    {
        portions--;
        carcass.localScale *= .93f;
    }

    internal static bool CanStore(float gut, float amount) => amount > 0 && gut + amount <= StomachCapacity;

    internal static bool TryStore(float amount, ref float gut)
    {
        if (!CanStore(gut, amount)) return false;
        gut += amount;
        return true;
    }
}
