namespace W12Shell.ViewModels;

public sealed record Scenario(string Title, string Subtitle, string Action);

public sealed class StartMenuViewModel
{
    private static readonly Scenario[] All =
    {
        new("Продолжить вчерашнее", "документ, вкладки, письмо", "restore-session"),
        new("Открыть проект", "код + терминал в Snap Layout", "open-project"),
        new("Позвонить маме", "звонок в один клик", "call-contact"),
        new("Созвон через 40 минут", "подготовить заметки", "prep-meeting"),
    };

    public IEnumerable<Scenario> Scenarios(string? query = null)
    {
        if (string.IsNullOrWhiteSpace(query))
            return All;
        return All.Where(s =>
            s.Title.Contains(query, StringComparison.OrdinalIgnoreCase) ||
            s.Subtitle.Contains(query, StringComparison.OrdinalIgnoreCase));
    }

    public async Task RunAsync(Scenario scenario)
    {
        await Task.Yield();
        Console.WriteLine($"scenario: {scenario.Action}");
    }
}
