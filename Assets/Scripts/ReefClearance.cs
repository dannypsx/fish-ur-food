using System.Collections.Generic;
using UnityEngine;

/// <summary>
/// Caches which expanded cells are clear of reef geometry during the school update.
/// A sweep outside the checked box always falls back to normal collision queries.
/// </summary>
internal sealed class ReefClearance
{
    const float CellSize = 4;
    const float HalfExtent = 3.55f;
    static readonly Vector3 ProbeExtent = Vector3.one * HalfExtent;
    readonly Dictionary<Vector3Int, bool> clearCells = new Dictionary<Vector3Int, bool>();

    internal void BeginFrame() => clearCells.Clear();

    internal bool IsClear(Vector3 start, Vector3 destination, float scale)
    {
        var cell = new Vector3Int(
            Mathf.FloorToInt(start.x / CellSize),
            Mathf.FloorToInt(start.y / CellSize),
            Mathf.FloorToInt(start.z / CellSize));
        Vector3 center = (Vector3)cell * CellSize + Vector3.one * (CellSize * .5f);

        // Include both capsule dimensions, the sweep's contact skin, and a small boundary margin.
        float margin = (LagoonWorld.CapsuleHalfSegment + LagoonWorld.CapsuleRadius) * scale
            + LagoonWorld.ContactSkin + .001f;
        float limit = HalfExtent - margin;
        Vector3 offset = start - center;
        Vector3 endOffset = destination - center;
        if (Mathf.Abs(offset.x) > limit || Mathf.Abs(offset.y) > limit || Mathf.Abs(offset.z) > limit
            || Mathf.Abs(endOffset.x) > limit || Mathf.Abs(endOffset.y) > limit || Mathf.Abs(endOffset.z) > limit)
            return false;

        if (!clearCells.TryGetValue(cell, out bool clear))
        {
            clear = !Physics.CheckBox(center, ProbeExtent, Quaternion.identity, LagoonWorld.ReefMask,
                QueryTriggerInteraction.Ignore);
            clearCells.Add(cell, clear);
        }
        return clear;
    }
}
