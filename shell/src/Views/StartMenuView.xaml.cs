using System.Windows.Controls;
using W12Shell.ViewModels;

namespace W12Shell.Views;

public partial class StartMenuView : UserControl
{
    private readonly StartMenuViewModel _viewModel = new();

    public StartMenuView()
    {
        InitializeComponent();
        Render(_viewModel.Scenarios());
    }

    private void OnSearchChanged(object sender, TextChangedEventArgs e)
    {
        Render(_viewModel.Scenarios(SearchBox.Text));
    }

    private void Render(IEnumerable<Scenario> scenarios)
    {
        Scenarios.Items.Clear();
        foreach (var scenario in scenarios)
        {
            var button = new Button
            {
                Content = $"{scenario.Title} — {scenario.Subtitle}",
                Margin = new System.Windows.Thickness(0, 6, 0, 0),
                HorizontalContentAlignment = System.Windows.HorizontalAlignment.Left
            };
            var captured = scenario;
            button.Click += async (_, _) => await _viewModel.RunAsync(captured);
            Scenarios.Items.Add(button);
        }
    }
}
