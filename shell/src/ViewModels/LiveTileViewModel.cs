namespace W12Shell.ViewModels;

public sealed class LiveTileViewModel
{
    private string _body = string.Empty;

    public required string Title { get; init; }

    public string Body
    {
        get => _body;
        set
        {
            _body = value;
            BodyChanged?.Invoke(this, value);
        }
    }

    public event EventHandler<string>? BodyChanged;
}

public sealed class TileBoard
{
    public LiveTileViewModel Calendar { get; } = new() { Title = "Календарь" };
    public LiveTileViewModel Mail { get; } = new() { Title = "Почта" };
    public LiveTileViewModel Weather { get; } = new() { Title = "Погода" };

    public void Apply(ContextFeed feed)
    {
        Calendar.Body = feed.NextMeeting is { } meeting
            ? $"через {meeting.InMinutes} минут: {meeting.Title}"
            : "встреч нет";
        Mail.Body = feed.Unread == 0
            ? "всё прочитано"
            : $"{feed.Unread} непрочитанных, от {string.Join(", ", feed.Senders)}";
        Weather.Body = feed.RainInHours is { } hours
            ? $"через {hours} часа дождь, возьми зонт"
            : "ясно";
    }
}
