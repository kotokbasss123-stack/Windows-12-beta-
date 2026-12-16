using System.Windows;
using System.Windows.Controls;
using W12Shell.ViewModels;

namespace W12Shell.Views;

public partial class SettingsWindow : Window
{
    private readonly SettingsViewModel _viewModel = new();

    public SettingsWindow()
    {
        InitializeComponent();
        Render(_viewModel.Search(string.Empty));
    }

    private void OnSearchChanged(object sender, TextChangedEventArgs e)
    {
        Render(_viewModel.Search(SearchBox.Text));
    }

    private void Render(IEnumerable<SettingResult> results)
    {
        Results.Children.Clear();
        foreach (var result in results)
        {
            var button = new Button
            {
                Content = result.Question,
                HorizontalContentAlignment = System.Windows.HorizontalAlignment.Left,
                Margin = new System.Windows.Thickness(0, 4, 0, 4)
            };
            var captured = result;
            button.Click += (_, _) => _viewModel.Apply(captured);
            Results.Children.Add(button);
        }
    }
}
