using System;
using UnityEngine;

internal sealed class GameSession
{
    internal enum State { Title, Dive, Paused, Dead, Won }

    readonly Action resetRound;
    internal State Current { get; private set; }

    internal GameSession(Action resetRound)
    {
        this.resetRound = resetRound;
    }

    internal void Initialize()
    {
        resetRound();
        ShowSpeciesPicker();
    }

    internal void StartRound()
    {
        resetRound();
        SetState(State.Dive);
    }

    internal void TogglePause()
    {
        if (Current == State.Dive) SetState(State.Paused);
        else if (Current == State.Paused) SetState(State.Dive);
    }

    internal void EndRound(bool completed)
    {
        SetState(completed ? State.Won : State.Dead);
    }

    internal void ResumeOrRetry()
    {
        if (Current == State.Dead) StartRound();
        else SetState(State.Dive);
    }

    internal void ShowSpeciesPicker() => SetState(State.Title);

    void SetState(State state)
    {
        Current = state;
        bool lockMouse = state == State.Dive;
        Cursor.lockState = lockMouse ? CursorLockMode.Locked : CursorLockMode.None;
        Cursor.visible = !lockMouse;
    }
}
