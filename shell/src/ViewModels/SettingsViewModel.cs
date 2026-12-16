namespace W12Shell.ViewModels;

public sealed record SettingResult(string Question, string Action, string Value);

public sealed class SettingsViewModel
{
    private static readonly SettingResult[] All =
    {
        new("где отключить звук уведомлений", "notifications.sound", "off"),
        new("как включить тёмную тему", "theme", "dark"),
        new("почему тормозит", "performance.diagnostics", "run"),
        new("как отключить телеметрию", "privacy.telemetry", "already off by default"),
        new("как поставить обновление без перезагрузки", "updates.background", "install-then-ask"),
    };

    public IEnumerable<SettingResult> Search(string? query)
    {
        if (string.IsNullOrWhiteSpace(query))
            return All;
        return All.Where(r => r.Question.Contains(query, StringComparison.OrdinalIgnoreCase));
    }

    public void Apply(SettingResult result)
    {
        Console.WriteLine($"apply: {result.Action} = {result.Value}");
    }
}
