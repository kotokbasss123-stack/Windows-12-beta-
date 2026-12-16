import { ContextFeed } from "./contextFeed.js";
import { calendarTile } from "./tiles/calendarTile.js";
import { mailTile } from "./tiles/mailTile.js";
import { weatherTile } from "./tiles/weatherTile.js";

export interface FeedSource {
  nextMeeting: { title: string; inMinutes: number } | null;
  unread: number;
  senders: string[];
  rainInHours: number | null;
}

export function renderAll(source: FeedSource): string[] {
  const feed = ContextFeed.from(
    source.nextMeeting,
    source.unread,
    source.rainInHours,
  );

  return [
    calendarTile.render({ nextMeeting: source.nextMeeting }),
    mailTile.render({ unread: source.unread, senders: source.senders }),
    weatherTile.render({ rainInHours: source.rainInHours }),
    ...feed.top(3).map((e) => e.summary),
  ];
}
