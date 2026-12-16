using System.Windows;
using System.Windows.Controls;
using W12Shell.ViewModels;

namespace W12Shell.Views;

public partial class LiveTileView : UserControl
{
    public static readonly DependencyProperty TileProperty =
        DependencyProperty.Register(nameof(Tile), typeof(LiveTileViewModel), typeof(LiveTileView),
            new PropertyMetadata(null, OnTileChanged));

    public LiveTileView()
    {
        InitializeComponent();
    }

    public LiveTileViewModel? Tile
    {
        get => (LiveTileViewModel?)GetValue(TileProperty);
        set => SetValue(TileProperty, value);
    }

    private static void OnTileChanged(DependencyObject d, DependencyPropertyChangedEventArgs e)
    {
        var view = (LiveTileView)d;
        var tile = (LiveTileViewModel?)e.NewValue;
        if (tile is null)
            return;
        view.TileTitle.Text = tile.Title;
        tile.BodyChanged += (_, body) => view.TileBody.Text = body;
        view.TileBody.Text = tile.Body;
    }
}
