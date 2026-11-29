using System.Collections.Generic;
using UnityEngine;

internal sealed class FishSpatialGrid
{
    const float CellSize = 8f;
    const int CellsPerAxis = 1 + (int)(LagoonWorld.Edge * 2 / CellSize);
    readonly List<FishAI>[] cells = new List<FishAI>[CellsPerAxis * CellsPerAxis];

    internal void Clear()
    {
        foreach (List<FishAI> cell in cells) cell?.Clear();
    }

    internal void Add(FishAI fish) => Add(fish, CellAt(fish.model.position));

    internal void Remove(FishAI fish) => cells[fish.gridCell].Remove(fish);

    internal void UpdatePosition(FishAI fish)
    {
        int cell = CellAt(fish.model.position);
        if (cell == fish.gridCell) return;
        Remove(fish);
        Add(fish, cell);
    }

    internal void Collect(Vector3 center, float radius, List<FishAI> results)
    {
        results.Clear();
        int minX = AxisCell(center.x - radius);
        int maxX = AxisCell(center.x + radius);
        int minZ = AxisCell(center.z - radius);
        int maxZ = AxisCell(center.z + radius);
        for (int z = minZ; z <= maxZ; z++)
        {
            int row = z * CellsPerAxis;
            for (int x = minX; x <= maxX; x++)
            {
                List<FishAI> cell = cells[row + x];
                if (cell != null) results.AddRange(cell);
            }
        }
    }

    void Add(FishAI fish, int cell)
    {
        fish.gridCell = cell;
        (cells[cell] ??= new List<FishAI>()).Add(fish);
    }

    static int CellAt(Vector3 position) => AxisCell(position.z) * CellsPerAxis + AxisCell(position.x);

    static int AxisCell(float coordinate) =>
        Mathf.Clamp(Mathf.FloorToInt((coordinate + LagoonWorld.Edge) / CellSize), 0, CellsPerAxis - 1);
}
