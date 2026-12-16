namespace W12Shell.ViewModels;

public sealed record ContextFeed(
    MeetingHint? NextMeeting,
    int Unread,
    string[] Senders,
    int? RainInHours);

public sealed record MeetingHint(string Title, int InMinutes);

public sealed record ScenarioProfile(string Name, string Theme, string SoundLevel, bool GpuPriority, bool NotificationsSilent);

public sealed class ProfileViewModel
{
    public static readonly ScenarioProfile Work = new("Работа", "light", "normal", GpuPriority: false, NotificationsSilent: false);
    public static readonly ScenarioProfile Game = new("Игра", "dark", "full", GpuPriority: true, NotificationsSilent: true);
    public static readonly ScenarioProfile Movie = new("Кино", "dark", "full", GpuPriority: true, NotificationsSilent: true);

    public ScenarioProfile Current { get; private set; } = Work;

    public event EventHandler<ScenarioProfile>? ProfileChanged;

    public void SwitchTo(string name)
    {
        Current = name switch
        {
            "Игра" => Game,
            "Кино" => Movie,
            _ => Work,
        };
        ProfileChanged?.Invoke(this, Current);
    }

    public static ContextFeed SampleFeed() => new(
        new MeetingHint("созвон", 40),
        3,
        new[] { "Маша", "Коля", "работа" },
        RainInHours: 2);
}
