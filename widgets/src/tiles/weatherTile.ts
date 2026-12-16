export interface WeatherTileModel {
  render(feed: { rainInHours: number | null }): string;
}

export const weatherTile: WeatherTileModel = {
  render({ rainInHours }) {
    return rainInHours === null ? "ясно" : `через ${rainInHours} часа дождь, возьми зонт`;
  },
};
