using System.Windows;
using System.Windows.Controls;
using W12Shell.ViewModels;

namespace W12Shell;

public partial class MainWindow : Window
{
    private readonly SessionViewModel _session = new();

    public MainWindow()
    {
        InitializeComponent();
        _session.PresenceChanged += (_, unlocked) =>
            Dispatcher.Invoke(() =>
            {
                ContextHint.Text = unlocked ? "продолжить вчерашнее" : string.Empty;
                Opacity = unlocked ? 1.0 : 0.6;
            });
        _session.WatchPresence();
    }

    private void OnToggleStart(object sender, RoutedEventArgs e)
    {
        StartMenu.Visibility = StartMenu.Visibility == Visibility.Visible
            ? Visibility.Collapsed
            : Visibility.Visible;
    }
}
