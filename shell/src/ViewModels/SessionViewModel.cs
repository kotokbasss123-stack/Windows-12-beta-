namespace W12Shell.ViewModels;

public sealed class SessionViewModel
{
    public event EventHandler<bool>? PresenceChanged;

    public bool Unlocked { get; private set; }

    public async void WatchPresence()
    {
        while (true)
        {
            bool unlocked = await PresenceProbe.ReadAsync();
            if (unlocked != Unlocked)
            {
                Unlocked = unlocked;
                PresenceChanged?.Invoke(this, unlocked);
            }
            await Task.Delay(TimeSpan.FromMilliseconds(250));
        }
    }
}

internal static class PresenceProbe
{
    public static async Task<bool> ReadAsync()
    {
        await Task.Yield();
        return KernelInterop.PresenceCurrent() != KernelInterop.PresenceState.Left;
    }
}

internal static class KernelInterop
{
    public enum PresenceState
    {
        Left = 0,
        Near = 1,
        AtDesk = 2,
    }

    public static PresenceState PresenceCurrent()
    {
        return PresenceState.Left;
    }
}
